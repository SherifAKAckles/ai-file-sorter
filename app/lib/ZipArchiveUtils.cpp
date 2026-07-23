#include "ZipArchiveUtils.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <system_error>

namespace zip_archive_utils {

std::string ascii_lower_copy(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

bool is_directory_entry(const std::string& entry_name)
{
    return !entry_name.empty() && entry_name.back() == '/';
}

std::optional<std::filesystem::path> sanitize_archive_path(const std::string& entry_name)
{
    const std::filesystem::path normalized = std::filesystem::path(entry_name).lexically_normal();
    if (normalized.empty() || normalized.has_root_name() || normalized.has_root_directory()) {
        return std::nullopt;
    }

    std::filesystem::path sanitized;
    for (const auto& component : normalized) {
        if (component == "." || component.empty()) {
            continue;
        }
        if (component == "..") {
            return std::nullopt;
        }
        sanitized /= component;
    }

    if (sanitized.empty()) {
        return std::nullopt;
    }
    return sanitized;
}

std::string archive_error_message(zip_t* archive)
{
    const char* message = zip_strerror(archive);
    return message ? std::string(message) : std::string("Unknown ZIP archive error.");
}

bool apply_zip_permissions(zip_t* archive, zip_uint64_t index, const std::filesystem::path& destination_path)
{
    zip_uint8_t opsys = ZIP_OPSYS_DEFAULT;
    zip_uint32_t attributes = 0;
    if (zip_file_get_external_attributes(archive, index, 0, &opsys, &attributes) != 0) {
        return true;
    }

    if (opsys != ZIP_OPSYS_UNIX) {
        return true;
    }

    const auto mode = static_cast<std::filesystem::perms>((attributes >> 16) & 07777);
    if (mode == std::filesystem::perms::none) {
        return true;
    }

    std::error_code ec;
    std::filesystem::permissions(destination_path, mode, std::filesystem::perm_options::replace, ec);
    return !ec;
}

bool extract_entry(zip_t* archive,
                   zip_uint64_t index,
                   const std::filesystem::path& destination_root,
                   const std::filesystem::path& relative_path,
                   bool apply_permissions,
                   std::string* error)
{
    const auto destination_path = destination_root / relative_path;
    const auto partial_path = std::filesystem::path(destination_path.string() + ".part");

    std::error_code ec;
    std::filesystem::create_directories(destination_path.parent_path(), ec);
    if (ec) {
        if (error) {
            *error = "Failed to create archive extraction directory: " + ec.message();
        }
        return false;
    }

    zip_file_t* file = zip_fopen_index(archive, index, 0);
    if (!file) {
        if (error) {
            *error = "Failed to open archive entry.";
        }
        return false;
    }

    std::ofstream out(partial_path, std::ios::binary | std::ios::trunc);
    if (!out) {
        zip_fclose(file);
        if (error) {
            *error = "Failed to create the extracted archive file.";
        }
        return false;
    }

    std::array<char, 64 * 1024> buffer{};
    while (true) {
        const zip_int64_t read = zip_fread(file, buffer.data(), buffer.size());
        if (read < 0) {
            out.close();
            zip_fclose(file);
            std::filesystem::remove(partial_path, ec);
            if (error) {
                *error = archive_error_message(archive);
            }
            return false;
        }
        if (read == 0) {
            break;
        }
        out.write(buffer.data(), static_cast<std::streamsize>(read));
        if (!out) {
            out.close();
            zip_fclose(file);
            std::filesystem::remove(partial_path, ec);
            if (error) {
                *error = "Failed while writing the extracted archive data.";
            }
            return false;
        }
    }

    out.close();
    zip_fclose(file);

    std::filesystem::remove(destination_path, ec);
    ec.clear();
    std::filesystem::rename(partial_path, destination_path, ec);
    if (ec) {
        std::filesystem::remove(partial_path, ec);
        if (error) {
            *error = "Failed to finalize the extracted archive file: " + ec.message();
        }
        return false;
    }

    if (apply_permissions && !apply_zip_permissions(archive, index, destination_path)) {
        if (error) {
            *error = "Failed to apply archive permissions to the extracted file.";
        }
        return false;
    }

    return true;
}

} // namespace zip_archive_utils
