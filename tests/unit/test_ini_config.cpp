#include <catch2/catch_test_macros.hpp>

#include "IniConfig.hpp"
#include "TestHelpers.hpp"

#include <fstream>

namespace {
void write_file(const std::filesystem::path& path, const std::string& contents)
{
    std::ofstream out(path, std::ios::binary);
    out << contents;
}
} // namespace

TEST_CASE("IniConfig parses sections, keys, comments, and whitespace")
{
    TempDir dir;
    const auto ini_path = dir.path() / "config.ini";
    write_file(ini_path,
               "; leading comment\n"
               "# hash comment\n"
               "\n"
               "[general]\n"
               "  name  =  AI File Sorter  \n"
               "empty=\n"
               "[network]\n"
               "timeout = 30\n"
               "= orphan value without key\n");

    IniConfig config;
    REQUIRE(config.load(ini_path.string()));

    CHECK(config.getValue("general", "name") == "AI File Sorter");
    CHECK(config.getValue("general", "empty") == "");
    CHECK(config.getValue("network", "timeout") == "30");
    CHECK(config.hasValue("general", "name"));
    CHECK(config.hasValue("general", "empty"));
    CHECK_FALSE(config.hasValue("general", "missing"));
    CHECK_FALSE(config.hasValue("no-such-section", "name"));
}

TEST_CASE("IniConfig getValue returns the provided default for missing entries")
{
    IniConfig config;
    CHECK(config.getValue("missing", "key", "fallback") == "fallback");
    CHECK(config.getValue("missing", "key") == "");
}

TEST_CASE("IniConfig load reports failure for a nonexistent file")
{
    TempDir dir;
    const auto missing = dir.path() / "does-not-exist.ini";
    IniConfig config;
    CHECK_FALSE(config.load(missing.string()));
}

TEST_CASE("IniConfig setValue overwrites existing values")
{
    IniConfig config;
    config.setValue("section", "key", "first");
    CHECK(config.getValue("section", "key") == "first");
    config.setValue("section", "key", "second");
    CHECK(config.getValue("section", "key") == "second");
    CHECK(config.hasValue("section", "key"));
}

TEST_CASE("IniConfig round-trips values through save and load")
{
    TempDir dir;
    const auto ini_path = dir.path() / "roundtrip.ini";

    IniConfig writer;
    writer.setValue("general", "name", "AI File Sorter");
    writer.setValue("general", "version", "1.8.0");
    writer.setValue("network", "timeout", "30");
    REQUIRE(writer.save(ini_path.string()));

    IniConfig reader;
    REQUIRE(reader.load(ini_path.string()));
    CHECK(reader.getValue("general", "name") == "AI File Sorter");
    CHECK(reader.getValue("general", "version") == "1.8.0");
    CHECK(reader.getValue("network", "timeout") == "30");
}

TEST_CASE("IniConfig save reports failure for an unwritable path")
{
    IniConfig config;
    config.setValue("section", "key", "value");
    const auto bad_path =
        (std::filesystem::path("/aifs-nonexistent-dir") / "nested" / "config.ini").string();
    CHECK_FALSE(config.save(bad_path));
}
