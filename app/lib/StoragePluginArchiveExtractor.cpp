#include "StoragePluginArchiveExtractor.hpp"

#include "ZipArchiveUtils.hpp"

#include <filesystem>
#include <optional>
#include <string>

#include <zip.h>

bool StoragePluginArchiveExtractor::supports_archive(const std::filesystem::path& package_path)
{
    const auto extension = zip_archive_utils::ascii_lower_copy(package_path.extension().string());
    return extension == ".aifsplugin" || extension == ".zip";
}

StoragePluginArchiveExtractor::ExtractionResult StoragePluginArchiveExtractor::extract_archive(
    const std::filesystem::path& archive_path,
    const std::filesystem::path& destination_root)
{
    if (!supports_archive(archive_path)) {
        return ExtractionResult::failure("Only .aifsplugin and .zip plugin packages are supported.");
    }

    int error_code = 0;
    zip_t* archive = zip_open(archive_path.string().c_str(), ZIP_RDONLY, &error_code);
    if (!archive) {
        zip_error_t error;
        zip_error_init_with_code(&error, error_code);
        const char* message = zip_error_strerror(&error);
        const std::string error_message = message ? std::string(message) : std::string("Failed to open plugin archive.");
        zip_error_fini(&error);
        return ExtractionResult::failure(error_message);
    }

    std::optional<std::filesystem::path> manifest_path;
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
        const auto sanitized = zip_archive_utils::sanitize_archive_path(entry_name);
        if (!sanitized) {
            zip_close(archive);
            return ExtractionResult::failure("The plugin archive contains an unsafe path.");
        }

        if (zip_archive_utils::is_directory_entry(entry_name)) {
            std::error_code ec;
            std::filesystem::create_directories(destination_root / *sanitized, ec);
            if (ec) {
                zip_close(archive);
                return ExtractionResult::failure("Failed to create extracted plugin directory: " + ec.message());
            }
            continue;
        }

        std::string extraction_error;
        if (!zip_archive_utils::extract_entry(archive, index, destination_root, *sanitized, true,
                                              &extraction_error)) {
            zip_close(archive);
            return ExtractionResult::failure(extraction_error);
        }

        if (sanitized->filename() == "manifest.json") {
            if (manifest_path.has_value()) {
                zip_close(archive);
                return ExtractionResult::failure("The plugin archive contains multiple manifest.json files.");
            }
            manifest_path = destination_root / *sanitized;
        }
    }

    zip_close(archive);

    if (!manifest_path.has_value()) {
        return ExtractionResult::failure("The plugin archive does not contain a manifest.json file.");
    }

    return ExtractionResult::success(destination_root, *manifest_path);
}
