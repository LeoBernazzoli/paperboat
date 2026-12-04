#pragma once

// A Paperboat index (pb#256): where packages are found by name. A folder (or a git repository cloned into one) with
//   index.toml                              paperboat-index = 1, name, description; [signing] is reserved
//   packages/<name>/<version>.toml          a package manifest (paperboat-package.toml) for that version
// Several indexes are read together; the platform's default one is only an entry in a list. Nothing here knows where
// an index lives. Signing is part of the format but not checked yet, so an index that declares it is refused rather
// than read unchecked.

#include "paperboat/package.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace paperboat {

struct IndexError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

struct IndexEntry {
  PackageManifest manifest;
  std::filesystem::path file;  // packages/<name>/<version>.toml
  const std::string& name() const { return manifest.name; }
  const std::string& version() const { return manifest.version; }
};

struct Index {
  std::string name, description;
  std::filesystem::path root;
  std::vector<IndexEntry> entries;

  // The highest version of `package` in `range` (the version rule), or none. Pre-releases only when the range names one.
  const PackageManifest* newest(const std::string& package, const std::string& range) const;
};

// Reads and checks every entry: the file's name and version are the manifest's, and no source is a path (an entry
// has no folder of its own). An IndexError names the file and what is wrong.
Index load_index(const std::filesystem::path& root);

}  // namespace paperboat
