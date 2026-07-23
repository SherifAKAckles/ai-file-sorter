#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include <zip.h>

// Shared helpers for reading and extracting entries from ZIP archives.
// Used by the storage-plugin and updater archive extractors so the low-level
// libzip handling lives in a single place.
namespace zip_archive_utils {

std::string ascii_lower_copy(std::string value);

bool is_directory_entry(const std::string& entry_name);

// Normalizes an in-archive entry name into a safe relative path, rejecting
// absolute paths and any component that escapes the destination root ("..").
std::optional<std::filesystem::path> sanitize_archive_path(const std::string& entry_name);

std::string archive_error_message(zip_t* archive);

// Applies the entry's stored UNIX permissions to the extracted file when the
// archive carries them. No-op (returns true) for non-UNIX opsys entries.
bool apply_zip_permissions(zip_t* archive, zip_uint64_t index, const std::filesystem::path& destination_path);

// Extracts a single archive entry to destination_root / relative_path via a
// ".part" temporary file that is atomically renamed on success. When
// apply_permissions is true, stored UNIX permissions are applied afterwards.
// Returns false and populates *error (when non-null) on failure.
bool extract_entry(zip_t* archive,
                   zip_uint64_t index,
                   const std::filesystem::path& destination_root,
                   const std::filesystem::path& relative_path,
                   bool apply_permissions,
                   std::string* error);

} // namespace zip_archive_utils
