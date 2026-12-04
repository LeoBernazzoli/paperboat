// The one version rule (pb#253): whether a version is in a range. The same rule as the C++ fits()
// (paperboat/version.hpp) and Simplicial's .pss toolkit check (simplicial#237); tests/data/fits.json holds the cases
// both pass.
//   ^1.2.3    1.2.3 or newer with the same major (0.x is not locked to its minor, unlike npm)
//   >=, <=, <  against that version;  1.2.3 or =1.2.3  exactly;  *  any;  parts joined by commas must all fit
// A version is read by its first three numbers (v1.2.3, 0.1.0-beta.19). No range, or a version that isn't one
// (dev, a checkout), fits; a range it can't read fits nothing.

type Version = [number, number, number];
type Part = {op: string; v: Version};

const readVersion = (s: string): Version | null => {
  const m = /^v?(\d+)\.(\d+)\.(\d+)/.exec(s);
  return m ? [+m[1], +m[2], +m[3]] : null;
};
const cmp = (a: Version, b: Version) => a[0] - b[0] || a[1] - b[1] || a[2] - b[2];

const readRange = (range: string): Part[] | null => {
  if (!range.trim()) return [];
  const parts: Part[] = [];
  for (const raw of range.split(',')) {
    const p = raw.trim();
    if (p === '*') {
      parts.push({op: '*', v: [0, 0, 0]});
      continue;
    }
    const m = /^(>=|<=|\^|<|=)?\s*(.*)$/.exec(p), v = m && p ? readVersion(m[2]) : null;
    if (!m || !v) return null;
    parts.push({op: m[1] ?? '=', v});
  }
  return parts;
};

/** Whether `version` is in `range` (see the rule above). */
export function fits(version: string | undefined, range: string | undefined): boolean {
  if (!range?.trim()) return true;
  const have = readVersion((version ?? '').trim());
  if (!have) return true; // dev, a checkout: as the .pss check does, before the range is read
  const parts = readRange(range);
  if (!parts) return false;
  return parts.every(({op, v}) => {
    const c = cmp(have, v);
    return op === '*' ? true : op === '^' ? have[0] === v[0] && c >= 0 : op === '>=' ? c >= 0 : op === '<=' ? c <= 0 : op === '<' ? c < 0 : c === 0;
  });
}

/** Whether fits() can read `range` (the empty range is any version). */
export const validRange = (range: string): boolean => readRange(range) !== null;
