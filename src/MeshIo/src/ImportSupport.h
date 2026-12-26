#pragma once
#include <algorithm>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <new>
#include <stdexcept>
#include <string>
#include <system_error>

#include "MeshImport.h"

// Shared by the importers; not part of the public interface.
namespace meshio::detail {
    constexpr uint64_t ProgressStep = 256 * 1024; // Bytes between progress reports.

    struct Cancelled {};

    class ProgressReporter {
    public:
        ProgressReporter(const ProgressCallback& callback, uint64_t total)
            : callback_(callback), total_(total) {}

        // Throws Cancelled if the callback asks to stop.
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

    // Opens a file that must not be empty and returns its size.
    inline uint64_t OpenFile(const std::filesystem::path& path, std::ifstream& file) {
        file.open(path, std::ios::binary);
        std::error_code error;
        const uint64_t size = std::filesystem::file_size(path, error);
        if (!file || error) {
            throw std::runtime_error("The file could not be opened.");
        }
        if (size == 0) {
            throw std::runtime_error("The file is empty.");
        }
        return size;
    }

    // Runs read(result), turning exceptions into a status and message.
    template <typename Read>
    ImportResult RunImport(const Read& read) {
        ImportResult result;
        try {
            read(result);
            result.status = ImportStatus::Ok;
            return result;
        } catch (const Cancelled&) {
            result.status = ImportStatus::Cancelled;
        } catch (const std::bad_alloc&) {
            result.error = "There is not enough memory to load this file.";
        } catch (const std::exception& e) {
            result.error = e.what();
        }
        result.mesh = {};
        result.warnings.clear();
        return result;
    }

    inline bool IsSpace(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
    inline char ToUpper(char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c; }
}
