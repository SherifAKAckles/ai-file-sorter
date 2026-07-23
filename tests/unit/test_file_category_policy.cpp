#include <catch2/catch_test_macros.hpp>

#include "FileCategoryPolicy.hpp"

#include <algorithm>

namespace {
bool contains(const std::vector<std::string>& values, const std::string& value)
{
    return std::find(values.begin(), values.end(), value) != values.end();
}
} // namespace

TEST_CASE("determine_main_category_selection classifies known file families")
{
    using FileCategoryPolicy::determine_main_category_selection;

    CHECK(determine_main_category_selection("photo.jpg", FileType::File).family_name == "image");
    CHECK(determine_main_category_selection("report.pdf", FileType::File).family_name == "document");
    CHECK(determine_main_category_selection("setup.exe", FileType::File).family_name == "software");
    CHECK(determine_main_category_selection("backup.zip", FileType::File).family_name == "archive");
    CHECK(determine_main_category_selection("song.mp3", FileType::File).family_name == "audio");
    CHECK(determine_main_category_selection("clip.mkv", FileType::File).family_name == "video");
    CHECK(determine_main_category_selection("novel.epub", FileType::File).family_name == "ebook");
    CHECK(determine_main_category_selection("typeface.ttf", FileType::File).family_name == "font");
    CHECK(determine_main_category_selection("mystery.xyz", FileType::File).family_name == "generic");
    CHECK(determine_main_category_selection("no-extension", FileType::File).family_name == "generic");
}

TEST_CASE("determine_main_category_selection populates ordered candidate categories")
{
    const auto image = FileCategoryPolicy::determine_main_category_selection("photo.jpg", FileType::File);
    CHECK(image.categories == std::vector<std::string>{"Images"});

    const auto software = FileCategoryPolicy::determine_main_category_selection("setup.exe", FileType::File);
    REQUIRE_FALSE(software.categories.empty());
    CHECK(software.categories.front() == "Software");
    CHECK(contains(software.categories, "Installers"));

    const auto generic = FileCategoryPolicy::determine_main_category_selection("mystery.xyz", FileType::File);
    CHECK(contains(generic.categories, "Other"));
    CHECK(contains(generic.categories, "Documents"));
}

TEST_CASE("determine_main_category_selection returns an empty selection for directories")
{
    const auto selection =
        FileCategoryPolicy::determine_main_category_selection("Downloads", FileType::Directory);
    CHECK(selection.family_name.empty());
    CHECK(selection.categories.empty());
}

TEST_CASE("is_supported_image_file_name matches image extensions case-insensitively")
{
    CHECK(FileCategoryPolicy::is_supported_image_file_name("holiday.JPG"));
    CHECK(FileCategoryPolicy::is_supported_image_file_name("diagram.svg"));
    CHECK(FileCategoryPolicy::is_supported_image_file_name("scan.heic"));
    CHECK_FALSE(FileCategoryPolicy::is_supported_image_file_name("notes.txt"));
    CHECK_FALSE(FileCategoryPolicy::is_supported_image_file_name("archive.zip"));
}

TEST_CASE("is_supported_document_file_name matches modern and legacy document extensions")
{
    CHECK(FileCategoryPolicy::is_supported_document_file_name("report.pdf"));
    CHECK(FileCategoryPolicy::is_supported_document_file_name("legacy.doc"));
    CHECK(FileCategoryPolicy::is_supported_document_file_name("sheet.xlsx"));
    CHECK(FileCategoryPolicy::is_supported_document_file_name("settings.ini"));
    CHECK_FALSE(FileCategoryPolicy::is_supported_document_file_name("photo.png"));
    CHECK_FALSE(FileCategoryPolicy::is_supported_document_file_name("clip.mp4"));
}

TEST_CASE("preferred_main_category_for_file_name maps extensions to stable categories")
{
    using FileCategoryPolicy::preferred_main_category_for_file_name;

    CHECK(preferred_main_category_for_file_name("photo.jpg") == "Images");
    CHECK(preferred_main_category_for_file_name("report.pdf") == "Documents");
    CHECK(preferred_main_category_for_file_name("slides.pptx") == "Presentations");
    CHECK(preferred_main_category_for_file_name("budget.xlsx") == "Spreadsheets");
    CHECK(preferred_main_category_for_file_name("export.csv") == "Data Exports");
    CHECK(preferred_main_category_for_file_name("app.conf") == "Configs");
    CHECK_FALSE(preferred_main_category_for_file_name("archive.zip").has_value());
    CHECK_FALSE(preferred_main_category_for_file_name("mystery.xyz").has_value());
}

TEST_CASE("preferred_main_category_for_file_name ignores content after a newline")
{
    CHECK(FileCategoryPolicy::preferred_main_category_for_file_name("report.pdf\nignored.exe")
          == "Documents");
}
