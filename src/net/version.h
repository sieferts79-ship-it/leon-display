#pragma once

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

// Release tags: v1.2.3 or v1.2.3-beta.1. Header only and free of Arduino code.
namespace version {

struct Parsed {
  bool valid = false;
  long part[3] = {0, 0, 0};
  const char* pre = "";  // points into the parsed string
};

inline Parsed parse(const char* text) {
  Parsed v;
  if (*text != 'v') return v;
  const char* p = text + 1;
  for (int i = 0; i < 3; ++i) {
    if (!isdigit(static_cast<unsigned char>(*p))) return v;
    char* end;
    v.part[i] = strtol(p, &end, 10);
    p = end;
    if (i < 2 && *p++ != '.') return v;
  }
  if (*p == '-' && p[1]) {
    v.pre = p + 1;
  } else if (*p) {
    return v;
  }
  v.valid = true;
  return v;
}

inline int comparePre(const char* a, const char* b) {
  if (!*a || !*b) return (*a ? 0 : 1) - (*b ? 0 : 1);  // a release beats its pre-releases
  while (*a && *b) {
    if (isdigit(static_cast<unsigned char>(*a)) && isdigit(static_cast<unsigned char>(*b))) {
      char *endA, *endB;
      const long x = strtol(a, &endA, 10), y = strtol(b, &endB, 10);
      if (x != y) return x < y ? -1 : 1;
      a = endA;
      b = endB;
    } else {
      if (*a != *b) return *a < *b ? -1 : 1;
      ++a;
      ++b;
    }
  }
  return (*a ? 1 : 0) - (*b ? 1 : 0);
}

// True when candidate is a valid tag and newer. A build without a tag counts as oldest.
inline bool isNewer(const char* candidate, const char* installed) {
  const Parsed c = parse(candidate), i = parse(installed);
  if (!c.valid) return false;
  if (!i.valid) return true;
  for (int k = 0; k < 3; ++k) {
    if (c.part[k] != i.part[k]) return c.part[k] > i.part[k];
  }
  return comparePre(c.pre, i.pre) > 0;
}

}  // namespace version
