#include "paperboat/index.hpp"

#include "paperboat/manifest.hpp"
#include "paperboat/version.hpp"

#include <toml++/toml.hpp>

#include <algorithm>
#include <regex>

namespace paperboat {

namespace fs = std::filesystem;

const PackageManifest* Index::newest(const std::string& package, const std::string& range) const {
  const bool pre = range.find('-') != std::string::npos;  // 1.2.0-beta.1 in the range: pre-releases may fit
  const PackageManifest* best = nullptr;
  for (const auto& e : entries)
    if (e.name() == package && fits(e.version(), range) && (pre || e.version().find('-') == std::string::npos) &&
        (!best || compare_versions(e.version(), best->version) > 0))
      best = &e.manifest;
  return best;
}

Index load_index(const fs::path& root) {
  static const std::regex kName(R"([a-z0-9][a-z0-9-]{0,63})");
  Index i;
  i.root = root;
  const fs::path head = root / "index.toml";
  toml::table t;
  try {
    t = toml::parse_file(head.string());
  } catch (const toml::parse_error& e) {
    throw IndexError(head.string() + ": " + std::string(e.description()));
  }
  const auto format = t["paperboat-index"].value<int64_t>();
  if (!format) throw IndexError(head.string() + ": paperboat-index: missing (the format version: paperboat-index = 1)");
  if (*format != 1) throw IndexError(head.string() + ": paperboat-index: format " + std::to_string(*format) + " isn't known to this paperboat: update it");
  i.name = t["name"].value_or(std::string());
  i.description = t["description"].value_or(std::string());
  if (!std::regex_match(i.name, kName)) throw IndexError(head.string() + ": name: '" + i.name + "' isn't an index name (a-z, 0-9 and -)");
  if (t.contains("signing"))  // reserved: a signed index is checked once signatures are (pb#256), never read unchecked before
    throw IndexError(head.string() + ": this index is signed, and this paperboat can't check signatures yet: update it");
  std::error_code ec;
  for (const auto& dir : fs::directory_iterator(root / "packages", ec)) {
    if (!dir.is_directory()) continue;
    for (const auto& f : fs::directory_iterator(dir.path(), ec)) {
      if (f.path().extension() != ".toml") continue;
      PackageManifest m;
      try {
        m = load_package(f.path());
      } catch (const PackageError& e) {
        throw IndexError(e.what());
      }
      const std::string rel = (fs::path(dir.path().filename()) / f.path().filename()).generic_string();
      if (m.name != dir.path().filename().string() || m.version != f.path().stem().string())
        throw IndexError(f.path().string() + ": " + rel + " says " + m.name + " " + m.version + ": the file is packages/<name>/<version>.toml");
      for (const auto& a : m.addons)
        if (a.source.type == "path") throw IndexError(f.path().string() + ": " + a.kind + " " + a.name + " has a path source, and an index entry has no folder");
      i.entries.push_back({std::move(m), f.path()});
    }
  }
  std::ranges::sort(i.entries, [](const IndexEntry& a, const IndexEntry& b) {
    return a.name() != b.name() ? a.name() < b.name() : compare_versions(a.version(), b.version()) < 0;
  });
  return i;
}

}  // namespace paperboat
