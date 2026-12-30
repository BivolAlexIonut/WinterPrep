#include "host.h"
#include <cstring>
/** letters of any language, digits and a few marks; sixteen at most */
Str cleanName(const Str& s) {
  Str o;
  int n = 0;
  for (size_t i = 0; i < s.size() && n < 16;) {
    const unsigned char c = s[i];
    const int l = c < 0x80 ? 1 : c >> 5 == 6 ? 2 : c >> 4 == 14 ? 3 : c >> 3 == 30 ? 4 : 0;
    if (!l || i + l > s.size()) {
      i++;
      continue;
    }
    if (l > 1 || isalnum(c) || (c && strchr(" _.-'", c))) {
      if (!(c == ' ' && o.empty())) {
        o += s.substr(i, l);
        n++;
      }
    }
    i += l;
  }
  while (!o.empty() && o.back() == ' ') o.pop_back();
  return o.empty() ? "Survivor" : o;
}
