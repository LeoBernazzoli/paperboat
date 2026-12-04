#include "paperboat/version.hpp"

#include <array>
#include <charconv>
#include <optional>
#include <vector>

namespace paperboat {
namespace {

using Version = std::array<long, 3>;

std::string_view trim(std::string_view s) {
  while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
  while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.remove_suffix(1);
  return s;
}

// The first three numbers of v1.2.3[-anything]; none when there aren't three.
std::optional<Version> read_version(std::string_view s) {
  if (s.starts_with('v')) s.remove_prefix(1);
  Version v{};
  for (std::size_t i = 0; i < 3; ++i) {
    if (i > 0) {
      if (!s.starts_with('.')) return std::nullopt;
      s.remove_prefix(1);
    }
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), v[i]);
    if (ec != std::errc{} || end == s.data()) return std::nullopt;
    s.remove_prefix(static_cast<std::size_t>(end - s.data()));
  }
  return v;
}

struct Part {
  std::string_view op;  // "^", ">=", "<=", "<", "=" or "*"
  Version v{};
};

std::optional<std::vector<Part>> read_range(std::string_view range) {
  std::vector<Part> parts;
  if (trim(range).empty()) return parts;
  for (;;) {
    const auto comma = range.find(',');
    std::string_view p = trim(range.substr(0, comma));
    if (p.empty()) return std::nullopt;
    Part part{.op = "="};
    if (p == "*") {
      part.op = "*";
    } else {
      for (std::string_view op : {">=", "<=", "^", "<", "="})
        if (p.starts_with(op)) {
          part.op = op;
          p.remove_prefix(op.size());
          break;
        }
      const auto v = read_version(trim(p));
      if (!v) return std::nullopt;
      part.v = *v;
    }
    parts.push_back(part);
    if (comma == std::string_view::npos) return parts;
    range.remove_prefix(comma + 1);
  }
}

}  // namespace

bool fits(std::string_view version, std::string_view range) {
  if (trim(range).empty()) return true;
  const auto have = read_version(trim(version));
  if (!have) return true;  // dev, a checkout: as the .pss check does, before the range is read
  const auto parts = read_range(range);
  if (!parts) return false;
  for (const auto& [op, want] : *parts) {
    const bool ok = op == "*"    ? true
                    : op == "^"  ? (*have)[0] == want[0] && *have >= want
                    : op == ">=" ? *have >= want
                    : op == "<=" ? *have <= want
                    : op == "<"  ? *have < want
                                 : *have == want;
    if (!ok) return false;
  }
  return true;
}

bool valid_range(std::string_view range) { return read_range(range).has_value(); }

bool valid_version(std::string_view version) { return read_version(version).has_value(); }

}  // namespace paperboat
