#pragma once

#include <string_view>

namespace paperboat {

// The one version rule (pb#253): whether `version` is in `range`. The same rule as @paperboat/client's fits() and
// Simplicial's .pss toolkit check (simplicial#237); tests/data/fits.json holds the cases both pass.
//   ^1.2.3    1.2.3 or newer with the same major (0.x is not locked to its minor, unlike npm)
//   >=, <=, <  against that version;  1.2.3 or =1.2.3  exactly;  *  any;  parts joined by commas must all fit
// A version is read by its first three numbers (v1.2.3, 0.1.0-beta.19). No range, or a version that isn't one
// (dev, a checkout), fits; a range it can't read fits nothing.
bool fits(std::string_view version, std::string_view range);

// Whether fits() can read `range` (the empty range is any version).
bool valid_range(std::string_view range);

// Whether `version` is one: three numbers, optionally a leading v and a suffix (1.2.3, v1.2.3, 0.1.0-beta.19).
bool valid_version(std::string_view version);

}  // namespace paperboat
