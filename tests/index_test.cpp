// Indexes (pb#256): a folder (or a git repository) of packages/<name>/<version>.toml manifests, read and checked.
#include "paperboat/index.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <filesystem>
#include <fstream>
#include <random>

using namespace paperboat;
using Catch::Matchers::ContainsSubstring;
namespace fs = std::filesystem;

namespace {

struct TempIndex {
  fs::path root = fs::temp_directory_path() / ("pb-index-test-" + std::to_string(std::random_device{}()));
  TempIndex() {
    fs::create_directories(root / "packages");
    put("index.toml", "paperboat-index = 1\nname = \"lab\"\ndescription = \"A test index\"\n");
  }
  ~TempIndex() {
    std::error_code ec;
    fs::remove_all(root, ec);
  }
  void put(const fs::path& rel, const std::string& text) {
    fs::create_directories((root / rel).parent_path());
    std::ofstream(root / rel) << text;
  }
  void package(const std::string& name, const std::string& version, const std::string& extra = "") {
    put(fs::path("packages") / name / (version + ".toml"),
        "paperboat-package = 1\n[package]\nname = \"" + name + "\"\nversion = \"" + version + "\"\ndescription = \"" + name + " blocks\"\n" + extra +
            "[[addon]]\nkind = \"toolkit\"\nname = \"" + name + "\"\nprovides = [\"" + name + "_block\"]\n"
            "source = { git = \"https://example.org/" + name + ".git\", tag = \"v" + version + "\", commit = \"0123456789abcdef0123456789abcdef01234567\" }\n");
  }
};

}  // namespace

TEST_CASE("an index reads: every version of every package, checked", "[index]") {
  TempIndex t;
  t.package("control", "0.2.0");
  t.package("control", "0.3.0", "[dependencies]\noptimization = \"^0.1.0\"\n");
  t.package("optimization", "0.1.1");
  const Index i = load_index(t.root);
  CHECK(i.name == "lab");
  CHECK(i.description == "A test index");
  CHECK(i.entries.size() == 3);
  const auto* newest = i.newest("control", "");
  REQUIRE(newest);
  CHECK(newest->version == "0.3.0");
  CHECK(i.newest("control", "<0.3.0")->version == "0.2.0");
  CHECK(i.newest("control", "^1.0.0") == nullptr);
  CHECK(i.newest("nothing", "") == nullptr);
}

TEST_CASE("an index refuses what isn't one", "[index]") {
  {
    TempIndex t;
    t.put("index.toml", "paperboat-index = 2\nname = \"lab\"\n");
    CHECK_THROWS_WITH(load_index(t.root), ContainsSubstring("format 2"));
  }
  {
    TempIndex t;
    t.package("control", "0.3.0");
    t.put("packages/control/0.4.0.toml", "paperboat-package = 1\n[package]\nname = \"control\"\nversion = \"0.5.0\"\n");
    CHECK_THROWS_WITH(load_index(t.root), ContainsSubstring("0.4.0.toml says control 0.5.0"));
  }
  {
    TempIndex t;
    t.put("packages/x/1.0.0.toml", "paperboat-package = 1\n[package]\nname = \"x\"\nversion = \"1.0.0\"\n"
                                   "[[addon]]\nkind = \"toolkit\"\nname = \"x\"\nsource = { path = \"x\" }\n");
    CHECK_THROWS_WITH(load_index(t.root), ContainsSubstring("a path source"));  // an entry has no folder of its own
  }
  {
    TempIndex t;  // signing is reserved in the format; until it is checked, a signed index is never read unchecked
    t.put("index.toml", "paperboat-index = 1\nname = \"lab\"\n[signing]\nkey = \"ed25519:abc\"\n");
    CHECK_THROWS_WITH(load_index(t.root), ContainsSubstring("signed"));
  }
  {
    TempIndex t;
    t.put("index.toml", "paperboat-index = 1\nname = \"Not A Name\"\n");
    CHECK_THROWS_WITH(load_index(t.root), ContainsSubstring("name"));
  }
}
