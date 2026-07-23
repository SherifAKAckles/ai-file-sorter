#include <catch2/catch_test_macros.hpp>

#include "CloudPathSupport.hpp"
#include "TestHelpers.hpp"

namespace {
const std::vector<std::string> kNoMarkers{};
const std::vector<std::string> kNoEnv{};
} // namespace

TEST_CASE("detect_cloud_path_match returns no match for an empty root path")
{
    const auto match = detect_cloud_path_match("", {"Dropbox"}, {"HOME"});
    CHECK_FALSE(match.matched);
    CHECK(match.confidence == 0);
}

TEST_CASE("detect_cloud_path_match recognizes a path marker segment")
{
    const auto match =
        detect_cloud_path_match("/home/user/Dropbox/project", {"Dropbox"}, kNoEnv);
    CHECK(match.matched);
    CHECK(match.confidence == 70);
}

TEST_CASE("detect_cloud_path_match requires marker segment boundaries")
{
    const auto match =
        detect_cloud_path_match("/home/user/DropboxBackup/files", {"Dropbox"}, kNoEnv);
    CHECK_FALSE(match.matched);
    CHECK(match.confidence == 0);
}

TEST_CASE("detect_cloud_path_match matches an environment root and its children")
{
    TempDir dir;
    EnvVarGuard guard("AIFS_TEST_CLOUD_ROOT", dir.path().string());

    const auto exact = detect_cloud_path_match(dir.path().string(), kNoMarkers,
                                               {"AIFS_TEST_CLOUD_ROOT"});
    CHECK(exact.matched);
    CHECK(exact.confidence == 100);

    const auto child_path = (dir.path() / "nested" / "file.txt").string();
    const auto child = detect_cloud_path_match(child_path, kNoMarkers,
                                               {"AIFS_TEST_CLOUD_ROOT"});
    CHECK(child.matched);
    CHECK(child.confidence == 100);
}

TEST_CASE("detect_cloud_path_match ignores unset or empty environment variables")
{
    EnvVarGuard unset_guard("AIFS_TEST_CLOUD_UNSET", std::nullopt);
    EnvVarGuard empty_guard("AIFS_TEST_CLOUD_EMPTY", std::string{});

    const auto match = detect_cloud_path_match(
        "/home/user/data", kNoMarkers,
        {"AIFS_TEST_CLOUD_UNSET", "AIFS_TEST_CLOUD_EMPTY"});
    CHECK_FALSE(match.matched);
    CHECK(match.confidence == 0);
}

TEST_CASE("detect_cloud_path_match prefers the highest available confidence")
{
    TempDir dir;
    EnvVarGuard guard("AIFS_TEST_CLOUD_MIXED", dir.path().string());

    const auto match = detect_cloud_path_match(dir.path().string(), {"Dropbox"},
                                               {"AIFS_TEST_CLOUD_MIXED"});
    CHECK(match.matched);
    CHECK(match.confidence == 100);
}

TEST_CASE("detect_cloud_path_match does not match unrelated environment roots")
{
    TempDir dir;
    EnvVarGuard guard("AIFS_TEST_CLOUD_OTHER", (dir.path() / "cloud").string());

    const auto match = detect_cloud_path_match((dir.path() / "local").string(),
                                               kNoMarkers, {"AIFS_TEST_CLOUD_OTHER"});
    CHECK_FALSE(match.matched);
    CHECK(match.confidence == 0);
}
