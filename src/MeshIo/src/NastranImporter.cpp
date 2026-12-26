#include "NastranImporter.h"

#include <array>
#include <charconv>
#include <cmath>
#include <map>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ImportSupport.h"

namespace meshio {

    using meshcore::CellType;
    using meshcore::Vec3;

    namespace {
        struct ElementKind {
            std::string_view name;
            CellType type;
            size_t corners;
            size_t maxNodes; // Including mid-edge points.
        };

        constexpr ElementKind ElementKinds[] = {
            {"CTRIA3", CellType::Triangle, 3, 3}, {"CQUAD4", CellType::Quad, 4, 4},
            {"CTETRA", CellType::Tetra, 4, 10},   {"CHEXA", CellType::Hexa, 8, 20},
            {"CPENTA", CellType::Prism, 6, 15},   {"CPYRAM", CellType::Pyramid, 5, 13},
        };

        // Elements the user should know are missing. Other cards, such as loads and
        // materials, do not describe the mesh and are ignored.
        constexpr std::string_view SkippedElements[] = {
            "CTRIA6", "CTRIAR", "CTRIAX", "CTRIAX6", "CQUAD8", "CQUADR", "CQUAD", "CQUADX", "CSHEAR",
            "CBAR", "CBEAM", "CBEAM3", "CBEND", "CROD", "CONROD", "CTUBE", "CBUSH", "CBUSH1D", "CGAP",
            "CELAS1", "CELAS2", "CELAS3", "CELAS4", "CDAMP1", "CDAMP2", "CDAMP3", "CDAMP4",
            "CWELD", "CFAST", "CSEAM", "CONM1", "CONM2", "CMASS1", "CMASS2", "CMASS3", "CMASS4",
            "RBAR", "RBE1", "RBE2", "RBE3", "RROD", "RSPLINE", "PLOTEL",
        };

        std::string_view Trim(std::string_view text) {
            while (!text.empty() && detail::IsSpace(text.front())) text.remove_prefix(1);
            while (!text.empty() && detail::IsSpace(text.back())) text.remove_suffix(1);
            return text;
        }

        bool ParseId(std::string_view text, uint32_t& id) {
            const char* end = text.data() + text.size();
            const auto [last, error] = std::from_chars(text.data(), end, id);
            return error == std::errc{} && last == end && id > 0;
        }

        // Nastran allows D exponents and exponents without a letter: 1.5-3 is 0.0015.
        bool ParseReal(std::string_view text, double& value) {
            if (!text.empty() && text.front() == '+') {
                text.remove_prefix(1);
            }
            std::array<char, 64> buffer;
            size_t size = 0;
            for (size_t i = 0; i < text.size(); ++i) {
                if (size + 2 > buffer.size()) {
                    return false;
                }
                const char c = detail::ToUpper(text[i]);
                if ((c == '+' || c == '-') && i > 0 && buffer[size - 1] != 'E') {
                    buffer[size++] = 'E';
                }
                buffer[size++] = c == 'D' ? 'E' : c;
            }
            const auto [last, error] = std::from_chars(buffer.data(), buffer.data() + size, value);
            return error == std::errc{} && last == buffer.data() + size && std::isfinite(value);
        }

        // One bulk data entry with its continuation lines joined.
        struct Card {
            std::string name;
            std::vector<std::string> fields; // Without the name.
            uint64_t line = 0;

            [[nodiscard]] std::string_view Field(size_t i) const {
                return i < fields.size() ? std::string_view(fields[i]) : std::string_view();
            }
        };

        class Reader {
        public:
            Reader(std::ifstream& file, const detail::ProgressReporter& progress)
                : file_(file), progress_(progress) {}

            void Read(ImportResult& result) {
                ReadCards();
                ConnectElements();
                result.mesh = std::move(mesh_);
                AddWarnings(result.warnings);
            }

        private:
            [[noreturn]] static void Fail(uint64_t line, const std::string& reason) {
                throw std::runtime_error("Line " + std::to_string(line) + ": " + reason);
            }

            void ReadCards() {
                uint64_t bytes = 0;
                uint64_t nextReport = detail::ProgressStep;
                std::string text;
                while (std::getline(file_, text)) {
                    ++lineNumber_;
                    bytes += text.size() + 1;
                    if (bytes >= nextReport) {
                        progress_.Report(bytes);
                        nextReport = bytes + detail::ProgressStep;
                    }
                    if (!ReadLine(text)) {
                        break;
                    }
                }
                if (file_.bad()) {
                    throw std::runtime_error("The file could not be read to the end.");
                }
                FinishCard();
            }

            // Returns false at the end of the bulk data.
            bool ReadLine(std::string& text) {
                text.resize(std::min(text.size(), text.find('$'))); // Remove the comment.
                ExpandTabs(text);
                const std::string_view line = text;
                if (Trim(line).empty()) {
                    return true;
                }

                const bool commas = line.find(',') != std::string_view::npos;
                std::string_view first = Trim(commas ? line.substr(0, line.find(',')) : line.substr(0, 8));
                const bool continues = first.empty() || first.front() == '+' || first.front() == '*';
                const bool isLong = !first.empty() && (first.front() == '*' || first.back() == '*');

                if (!continues) {
                    FinishCard();
                    if (isLong) {
                        first = Trim(first.substr(0, first.size() - 1));
                    }
                    StartCard(first);
                    if (card_.name == "ENDDATA") {
                        return false;
                    }
                }
                if (wanted_) {
                    commas ? AddCommaFields(line, isLong) : AddColumnFields(line, isLong);
                }
                return true;
            }

            static void ExpandTabs(std::string& text) {
                for (size_t tab = text.find('\t'); tab != std::string::npos; tab = text.find('\t', tab)) {
                    text.replace(tab, 1, 8 - tab % 8, ' ');
                }
            }

            void AddColumnFields(std::string_view line, bool isLong) {
                const size_t width = isLong ? 16 : 8;
                for (size_t start = 8; start < 72; start += width) {
                    card_.fields.emplace_back(
                        start < line.size() ? Trim(line.substr(start, width)) : std::string_view());
                }
            }

            void AddCommaFields(std::string_view line, bool isLong) {
                const size_t count = isLong ? 4 : 8;
                size_t comma = line.find(',');
                for (size_t i = 0; i < count; ++i) {
                    std::string_view field;
                    if (comma != std::string_view::npos) {
                        const size_t next = line.find(',', comma + 1);
                        field = Trim(line.substr(comma + 1, next == std::string_view::npos ? next : next - comma - 1));
                        comma = next;
                        if (comma == std::string_view::npos && (field == "+" || field == "*")) {
                            field = {}; // Marks a continuation; not data.
                        }
                    }
                    card_.fields.emplace_back(field);
                }
            }

            void StartCard(std::string_view name) {
                card_.name.assign(name);
                std::transform(card_.name.begin(), card_.name.end(), card_.name.begin(), detail::ToUpper);
                card_.fields.clear();
                card_.line = lineNumber_;

                kind_ = nullptr;
                for (const ElementKind& kind : ElementKinds) {
                    if (kind.name == card_.name) {
                        kind_ = &kind;
                    }
                }
                wanted_ = kind_ || card_.name == "GRID" || card_.name == "GRDSET";
                if (wanted_) {
                    return;
                }
                if (std::find(std::begin(SkippedElements), std::end(SkippedElements), card_.name) !=
                    std::end(SkippedElements)) {
                    ++skipped_[card_.name];
                } else if (card_.name.compare(0, 7, "INCLUDE") == 0) {
                    hasInclude_ = true;
                }
            }

            void FinishCard() {
                if (!wanted_) {
                    return;
                }
                wanted_ = false;
                if (kind_) {
                    AddElement(*kind_);
                } else if (card_.name == "GRID") {
                    AddGrid();
                } else {
                    defaultSystem_ = !IsBasicSystem(card_.Field(1)) && !card_.Field(1).empty();
                }
            }

            static bool IsBasicSystem(std::string_view field) { return field == "0"; }

            void AddGrid() {
                uint32_t id = 0;
                if (!ParseId(card_.Field(0), id)) {
                    Fail(card_.line, "GRID has an invalid ID '" + std::string(card_.Field(0)) + "'.");
                }
                const std::string_view system = card_.Field(1);
                if (system.empty()) {
                    usesDefaultSystem_ = true;
                } else if (!IsBasicSystem(system)) {
                    Fail(card_.line, "GRID " + std::to_string(id) + " uses coordinate system " +
                                         std::string(system) + ". Local coordinate systems are not supported yet.");
                }

                std::array<double, 3> p = {0.0, 0.0, 0.0};
                for (size_t i = 0; i < 3; ++i) {
                    const std::string_view field = card_.Field(2 + i);
                    if (!field.empty() && !ParseReal(field, p[i])) {
                        Fail(card_.line, "GRID " + std::to_string(id) + " has an invalid coordinate '" +
                                             std::string(field) + "'.");
                    }
                }

                const auto [found, added] = grids_.emplace(id, static_cast<uint32_t>(mesh_.vertices.size()));
                if (added) {
                    mesh_.vertices.push_back({Vec3{p[0], p[1], p[2]}});
                    return;
                }
                const Vec3& old = mesh_.vertices[found->second].position;
                if (old.x != p[0] || old.y != p[1] || old.z != p[2]) {
                    Fail(card_.line, "GRID " + std::to_string(id) + " is defined twice with different positions.");
                }
            }

            // Stores the Nastran point IDs; ConnectElements replaces them, because
            // elements may come before their points.
            void AddElement(const ElementKind& kind) {
                const std::string label = card_.name + " " + std::string(card_.Field(0));
                meshcore::Cell cell;
                cell.type = kind.type;
                if (!ParseId(card_.Field(0), cell.originalId)) {
                    Fail(card_.line, card_.name + " has an invalid ID '" + std::string(card_.Field(0)) + "'.");
                }
                cell.indices.resize(kind.corners);
                for (size_t i = 0; i < kind.corners; ++i) {
                    if (!ParseId(card_.Field(2 + i), cell.indices[i])) {
                        Fail(card_.line, label + " has a missing or invalid point ID (point " +
                                             std::to_string(i + 1) + ").");
                    }
                }
                for (size_t i = kind.corners; i < kind.maxNodes; ++i) {
                    if (!card_.Field(2 + i).empty()) {
                        ++curved_;
                        break;
                    }
                }
                mesh_.cells.push_back(std::move(cell));
            }

            void ConnectElements() {
                if (mesh_.cells.empty()) {
                    std::string reason = "The file contains no elements that can be shown.";
                    if (!skipped_.empty()) {
                        reason += " It has only: " + SkippedList() + ".";
                    }
                    throw std::runtime_error(reason);
                }
                if (defaultSystem_ && usesDefaultSystem_) {
                    throw std::runtime_error("GRDSET puts points in a local coordinate system, "
                                             "which is not supported yet.");
                }
                for (auto& cell : mesh_.cells) {
                    for (auto& index : cell.indices) {
                        const auto grid = grids_.find(index);
                        if (grid == grids_.end()) {
                            throw std::runtime_error("Element " + std::to_string(cell.originalId) + " uses GRID " +
                                                     std::to_string(index) + ", which is not in the file.");
                        }
                        index = grid->second;
                    }
                }
            }

            [[nodiscard]] std::string SkippedList() const {
                std::string list;
                for (const auto& [name, count] : skipped_) {
                    list += (list.empty() ? "" : ", ") + name + " (" + std::to_string(count) + ")";
                }
                return list;
            }

            void AddWarnings(std::vector<std::string>& warnings) const {
                if (!skipped_.empty()) {
                    warnings.push_back("These element types are not shown: " + SkippedList() + ".");
                }
                if (curved_ > 0) {
                    warnings.push_back("Elements with mid-edge points are shown with straight edges: " +
                                       std::to_string(curved_) + ".");
                }
                if (hasInclude_) {
                    warnings.push_back("The file refers to INCLUDE files, which were not read.");
                }
            }

            std::ifstream& file_;
            const detail::ProgressReporter& progress_;
            uint64_t lineNumber_ = 0;

            Card card_;
            const ElementKind* kind_ = nullptr;
            bool wanted_ = false; // The current card is one we read.

            meshcore::Mesh mesh_;
            std::unordered_map<uint32_t, uint32_t> grids_; // Nastran ID to vertex index.
            std::map<std::string, size_t> skipped_;
            size_t curved_ = 0;
            bool hasInclude_ = false;
            bool defaultSystem_ = false;
            bool usesDefaultSystem_ = false;
        };
    }

    ImportResult NastranImporter::Import(const std::filesystem::path& path, const ProgressCallback& progress) const {
        return detail::RunImport([&](ImportResult& result) {
            std::ifstream file;
            const uint64_t size = detail::OpenFile(path, file);
            const detail::ProgressReporter reporter(progress, size);
            reporter.Report(0);
            Reader(file, reporter).Read(result);
            reporter.Report(size);
        });
    }
}
