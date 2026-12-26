#include "StlImporter.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <new>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "MeshBuilder.h"

namespace meshio {

    using meshcore::Vec3;

    namespace {
        constexpr uint64_t HeaderSize = 84;   // 80-byte comment + triangle count.
        constexpr uint64_t TriangleSize = 50; // Normal, 3 corners, 2 spare bytes.
        constexpr uint64_t ProgressStep = 256 * 1024;

        struct Cancelled {};

        struct PositionHash {
            size_t operator()(const std::array<double, 3>& p) const noexcept {
                uint64_t hash = 0;
                for (const double value : p) {
                    uint64_t bits;
                    std::memcpy(&bits, &value, sizeof bits);
                    hash = (hash ^ bits) * 0x9E3779B97F4A7C15ull;
                    hash ^= hash >> 32;
                }
                return static_cast<size_t>(hash);
            }
        };

        class ProgressReporter {
        public:
            ProgressReporter(const ProgressCallback& callback, uint64_t total)
                : callback_(callback), total_(total) {}

            void Report(uint64_t done) const {
                const double fraction = static_cast<double>(std::min(done, total_)) / static_cast<double>(total_);
                if (callback_ && !callback_(fraction)) {
                    throw Cancelled{};
                }
            }

        private:
            const ProgressCallback& callback_;
            uint64_t total_;
        };

        // Collects triangles and merges corners that share a position.
        class TriangleCollector {
        public:
            void Reserve(size_t triangles) {
                // A closed triangle mesh has about half as many vertices as triangles.
                builder_.Reserve(triangles / 2, triangles);
                ids_.reserve(triangles / 2);
            }

            void Add(const std::array<Vec3, 3>& corners) {
                const uint32_t a = VertexId(corners[0]);
                const uint32_t b = VertexId(corners[1]);
                const uint32_t c = VertexId(corners[2]);
                builder_.AddTriangle(a, b, c);
            }

            meshcore::Mesh Take() {
                if (builder_.GetMesh().Empty()) {
                    throw std::runtime_error("The file contains no triangles.");
                }
                return builder_.Move();
            }

        private:
            uint32_t VertexId(const Vec3& p) {
                // Adding 0.0 turns -0.0 into 0.0, so both match.
                const std::array<double, 3> key = {p.x + 0.0, p.y + 0.0, p.z + 0.0};
                const auto found = ids_.find(key);
                if (found != ids_.end()) {
                    return found->second;
                }
                if (ids_.size() >= std::numeric_limits<uint32_t>::max()) {
                    throw std::runtime_error("The mesh has too many vertices.");
                }
                const uint32_t id = builder_.AddVertex({key[0], key[1], key[2]});
                ids_.emplace(key, id);
                return id;
            }

            meshcore::MeshBuilder builder_;
            std::unordered_map<std::array<double, 3>, uint32_t, PositionHash> ids_;
        };

        bool IsSpace(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

        // Removes and returns the first word of the line.
        std::string_view NextWord(std::string_view& line) {
            size_t begin = 0;
            while (begin < line.size() && IsSpace(line[begin])) ++begin;
            size_t end = begin;
            while (end < line.size() && !IsSpace(line[end])) ++end;
            const std::string_view word = line.substr(begin, end - begin);
            line.remove_prefix(end);
            return word;
        }

        // The keyword must be given in lower case.
        bool IsKeyword(std::string_view word, std::string_view keyword) {
            return std::equal(word.begin(), word.end(), keyword.begin(), keyword.end(), [](char a, char b) {
                return (a >= 'A' && a <= 'Z' ? static_cast<char>(a - 'A' + 'a') : a) == b;
            });
        }

        bool ParseNumber(std::string_view word, double& value) {
            if (!word.empty() && word.front() == '+') {
                word.remove_prefix(1);
            }
            const char* end = word.data() + word.size();
            const auto [last, error] = std::from_chars(word.data(), end, value);
            return error == std::errc{} && last == end && std::isfinite(value);
        }

        meshcore::Mesh ReadBinary(std::ifstream& file, uint64_t fileSize, uint32_t count,
                                  const ProgressReporter& progress) {
            const uint64_t available = (fileSize - HeaderSize) / TriangleSize;
            if (available < count) {
                throw std::runtime_error("The file is cut short: it should hold " + std::to_string(count) +
                                         " triangles but has only " + std::to_string(available) + ".");
            }

            TriangleCollector triangles;
            triangles.Reserve(count);
            file.seekg(static_cast<std::streamoff>(HeaderSize));

            std::vector<char> buffer(static_cast<size_t>(ProgressStep / TriangleSize * TriangleSize));
            const uint64_t perBuffer = buffer.size() / TriangleSize;
            for (uint64_t done = 0; done < count;) {
                const uint64_t batch = std::min<uint64_t>(perBuffer, count - done);
                if (!file.read(buffer.data(), static_cast<std::streamsize>(batch * TriangleSize))) {
                    throw std::runtime_error("The file could not be read to the end.");
                }
                for (uint64_t i = 0; i < batch; ++i) {
                    float v[9]; // STL is little-endian, like every platform we build for.
                    std::memcpy(v, buffer.data() + i * TriangleSize + 12, sizeof v);
                    if (!std::all_of(std::begin(v), std::end(v), [](float x) { return std::isfinite(x); })) {
                        throw std::runtime_error("Triangle " + std::to_string(done + i + 1) +
                                                 " has an invalid coordinate.");
                    }
                    triangles.Add({Vec3{v[0], v[1], v[2]}, Vec3{v[3], v[4], v[5]}, Vec3{v[6], v[7], v[8]}});
                }
                done += batch;
                progress.Report(HeaderSize + done * TriangleSize);
            }
            return triangles.Take();
        }

        meshcore::Mesh ReadText(std::ifstream& file, const ProgressReporter& progress) {
            TriangleCollector triangles;
            std::array<Vec3, 3> corners;
            size_t cornerCount = 0;
            bool inSolid = false;
            bool inFacet = false;

            uint64_t lineNumber = 0;
            uint64_t bytes = 0;
            uint64_t nextReport = ProgressStep;
            const auto fail = [&lineNumber](const std::string& reason) {
                throw std::runtime_error("Line " + std::to_string(lineNumber) + ": " + reason);
            };

            std::string text;
            while (std::getline(file, text)) {
                ++lineNumber;
                bytes += text.size() + 1;
                if (bytes >= nextReport) {
                    progress.Report(bytes);
                    nextReport = bytes + ProgressStep;
                }

                std::string_view line = text;
                const std::string_view word = NextWord(line);
                if (word.empty()) {
                    continue;
                }
                if (IsKeyword(word, "vertex")) {
                    if (!inFacet) fail("found a vertex outside a facet.");
                    if (cornerCount == 3) fail("a facet has more than 3 vertices.");
                    Vec3& p = corners[cornerCount++];
                    if (!ParseNumber(NextWord(line), p.x) || !ParseNumber(NextWord(line), p.y) ||
                        !ParseNumber(NextWord(line), p.z)) {
                        fail("expected three numbers after 'vertex'.");
                    }
                } else if (IsKeyword(word, "facet")) {
                    if (!inSolid || inFacet) fail("unexpected 'facet'.");
                    inFacet = true;
                    cornerCount = 0;
                } else if (IsKeyword(word, "endfacet")) {
                    if (!inFacet) fail("unexpected 'endfacet'.");
                    if (cornerCount != 3) fail("a facet has fewer than 3 vertices.");
                    triangles.Add(corners);
                    inFacet = false;
                } else if (IsKeyword(word, "solid")) {
                    if (inSolid) fail("unexpected 'solid'.");
                    inSolid = true;
                } else if (IsKeyword(word, "endsolid")) {
                    if (!inSolid || inFacet) fail("unexpected 'endsolid'.");
                    inSolid = false;
                } else if (!IsKeyword(word, "outer") && !IsKeyword(word, "endloop")) {
                    fail("this is not valid STL text.");
                }
            }
            if (file.bad()) {
                throw std::runtime_error("The file could not be read to the end.");
            }
            if (inSolid) {
                throw std::runtime_error("The file is cut short: 'endsolid' is missing.");
            }
            return triangles.Take();
        }

        meshcore::Mesh Read(const std::filesystem::path& path, const ProgressCallback& callback) {
            std::ifstream file(path, std::ios::binary);
            std::error_code error;
            const uint64_t size = std::filesystem::file_size(path, error);
            if (!file || error) {
                throw std::runtime_error("The file could not be opened.");
            }
            if (size == 0) {
                throw std::runtime_error("The file is empty.");
            }

            const ProgressReporter progress(callback, size);
            progress.Report(0);

            std::string start(static_cast<size_t>(std::min<uint64_t>(size, 1024)), '\0');
            if (!file.read(start.data(), static_cast<std::streamsize>(start.size()))) {
                throw std::runtime_error("The file could not be read.");
            }
            file.seekg(0);

            uint32_t count = 0;
            if (size >= HeaderSize) {
                std::memcpy(&count, start.data() + 80, sizeof count);
            }

            // Some binary files also start with "solid", so check the size first.
            // Text never contains zero bytes, which catches damaged binary files.
            const bool exactBinarySize = size >= HeaderSize && size == HeaderSize + count * TriangleSize;
            std::string_view firstLine = start;
            const bool looksLikeText = IsKeyword(NextWord(firstLine), "solid") &&
                                       start.find('\0') == std::string::npos;

            meshcore::Mesh mesh;
            if (!exactBinarySize && looksLikeText) {
                mesh = ReadText(file, progress);
            } else if (size >= HeaderSize) {
                mesh = ReadBinary(file, size, count, progress);
            } else {
                throw std::runtime_error("This is not an STL file.");
            }
            progress.Report(size);
            return mesh;
        }
    }

    ImportResult StlImporter::Import(const std::filesystem::path& path, const ProgressCallback& progress) const {
        ImportResult result;
        try {
            result.mesh = Read(path, progress);
            result.status = ImportStatus::Ok;
        } catch (const Cancelled&) {
            result.status = ImportStatus::Cancelled;
        } catch (const std::bad_alloc&) {
            result.error = "There is not enough memory to load this file.";
        } catch (const std::exception& e) {
            result.error = e.what();
        }
        return result;
    }
}
