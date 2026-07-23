#include <catch2/catch_test_macros.hpp>

#include "ArtifactCategoryPolicy.hpp"

TEST_CASE("is_supported_artifact_file_name recognizes software and archive families")
{
    CHECK(ArtifactCategoryPolicy::is_supported_artifact_file_name("installer.exe"));
    CHECK(ArtifactCategoryPolicy::is_supported_artifact_file_name("driver.msi"));
    CHECK(ArtifactCategoryPolicy::is_supported_artifact_file_name("backup.zip"));
    CHECK(ArtifactCategoryPolicy::is_supported_artifact_file_name("bundle.tar.gz"));
    CHECK_FALSE(ArtifactCategoryPolicy::is_supported_artifact_file_name("photo.jpg"));
    CHECK_FALSE(ArtifactCategoryPolicy::is_supported_artifact_file_name("report.pdf"));
}

TEST_CASE("normalize_category_labels canonicalizes broad artifact main categories")
{
    const auto labels =
        ArtifactCategoryPolicy::normalize_category_labels("setup.exe", "Application", "Games");
    REQUIRE(labels.has_value());
    CHECK(labels->category == "Software");
    CHECK(labels->subcategory == "Games");

    const auto installers =
        ArtifactCategoryPolicy::normalize_category_labels("driver.msi", "installers", "Chipset");
    REQUIRE(installers.has_value());
    CHECK(installers->category == "Installers");
    CHECK(installers->subcategory == "Chipset");
}

TEST_CASE("normalize_category_labels falls back to a General subcategory")
{
    const auto empty_sub =
        ArtifactCategoryPolicy::normalize_category_labels("setup.exe", "Software", "");
    REQUIRE(empty_sub.has_value());
    CHECK(empty_sub->category == "Software");
    CHECK(empty_sub->subcategory == "General");

    const auto low_info =
        ArtifactCategoryPolicy::normalize_category_labels("setup.exe", "Other", "Miscellaneous");
    REQUIRE(low_info.has_value());
    CHECK(low_info->category == "Other");
    CHECK(low_info->subcategory == "General");

    const auto echoes_main =
        ArtifactCategoryPolicy::normalize_category_labels("setup.exe", "Software", "software");
    REQUIRE(echoes_main.has_value());
    CHECK(echoes_main->subcategory == "General");
}

TEST_CASE("normalize_category_labels returns nullopt for unsupported files")
{
    CHECK_FALSE(
        ArtifactCategoryPolicy::normalize_category_labels("photo.jpg", "Software", "Editors")
            .has_value());
}

TEST_CASE("normalize_category_labels returns nullopt for non-artifact main categories")
{
    CHECK_FALSE(
        ArtifactCategoryPolicy::normalize_category_labels("setup.exe", "Photography", "Portraits")
            .has_value());
}
