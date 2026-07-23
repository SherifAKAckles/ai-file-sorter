#include "UpdateArchiveExtractor.hpp"

#include "ZipArchiveUtils.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <zip.h>

namespace {

bool is_installer_entry(const std::string& entry_name)
{
    const std::string extension =
        zip_archive_utils::ascii_lower_copy(std::filesystem::path(entry_name).extension().string());
    return extension == ".exe" || extension == ".msi";
}

} // namespace

bool UpdateArchiveExtractor::supports_archive(const std::filesystem::path& package_path)
{
    return zip_archive_utils::ascii_lower_copy(package_path.extension().string()) == ".zip";
}

UpdateArchiveExtractor::ExtractionResult UpdateArchiveExtractor::extract_installer(
    const std::filesystem::path& archive_path,
    const std::filesystem::path& destination_root)
{
    if (!supports_archive(archive_path)) {
        return ExtractionResult::failure("Only ZIP update packages are supported.");
    }

    int error_code = 0;
    zip_t* archive = zip_open(archive_path.string().c_str(), ZIP_RDONLY, &error_code);
    if (!archive) {
        zip_error_t error;
        zip_error_init_with_code(&error, error_code);
        const char* message = zip_error_strerror(&error);
        const std::string error_message = message ? std::string(message) : std::string("Failed to open ZIP archive.");
        zip_error_fini(&error);
        return ExtractionResult::failure(error_message);
    }

    std::vector<std::pair<zip_uint64_t, std::filesystem::path>> installer_candidates;
    const zip_int64_t entry_count = zip_get_num_entries(archive, 0);
    if (entry_count < 0) {
        const std::string error_message = zip_archive_utils::archive_error_message(archive);
        zip_close(archive);
        return ExtractionResult::failure(error_message);
    }
    for (zip_uint64_t index = 0; index < static_cast<zip_uint64_t>(entry_count); ++index) {
        const char* raw_name = zip_get_name(archive, index, 0);
        if (!raw_name) {
            continue;
        }

        const std::string entry_name(raw_name);
        if (zip_archive_utils::is_directory_entry(entry_name) || !is_installer_entry(entry_name)) {
            continue;
        }

        const auto sanitized = zip_archive_utils::sanitize_archive_path(entry_name);
        if (!sanitized) {
            zip_close(archive);
            return ExtractionResult::failure("The ZIP archive contains an unsafe installer path.");
        }

        installer_candidates.emplace_back(index, *sanitized);
    }

    if (installer_candidates.empty()) {
        zip_close(archive);
        return ExtractionResult::failure(
            "The ZIP archive does not contain an installer (.exe or .msi).");
    }

    if (installer_candidates.size() > 1) {
        zip_close(archive);
        return ExtractionResult::failure(
            "The ZIP archive contains multiple installer candidates. Keep only one .exe or .msi file in the package.");
    }

    const auto [index, relative_path] = installer_candidates.front();
    std::string extraction_error;
    const bool extracted =
        zip_archive_utils::extract_entry(archive, index, destination_root, relative_path, false, &extraction_error);
    zip_close(archive);
    if (!extracted) {
        return ExtractionResult::failure(extraction_error);
    }
    return ExtractionResult::success(destination_root / relative_path);
}
