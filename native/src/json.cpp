#include "json.h"
#include "util.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
const J& J::none() {
  static const J n;
  return n;
}
const J& J::operator[](std::string_view k) const {
  for (const auto& f : o)
    if (f.first == k) return f.second;
  return none();
}
J& J::operator[](std::string_view k) {
  t = Obj;
  for (auto& f : o)
    if (f.first == k) return f.second;
  o.emplace_back(std::string(k), J());
  return o.back().second;
}
static void quote(std::string& r, const std::string& s) {
  r += '"';
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') {
      r += '\\';
      r += (char)c;
    } else if (c == '\n') r += "\\n";
    else if (c < 32) {
      char b[8];
      snprintf(b, sizeof b, "\\u%04x", c);
      r += b;
    } else r += (char)c;
  }
  r += '"';
}
void J::write(std::string& r) const {
  switch (t) {
    case Null: r += "null"; break;
    case Bool: r += n ? "true" : "false"; break;
    case Str: quote(r, s); break;
    case Num: {
      if (!std::isfinite(n)) {
        r += "null";
        break;
      }
      if (n == std::floor(n) && std::fabs(n) < 1e15) {
        char b[32];
        snprintf(b, sizeof b, "%.0f", n == 0 ? 0. : n);
        r += b;
        break;
      }
      char b[32];
      for (int p = 6; p <= 17; p++) {
        snprintf(b, sizeof b, "%.*g", p, n);
        if (strtod(b, nullptr) == n) break;
      }
      r += b;
      break;
    }
    case Arr: {
      r += '[';
      bool f = true;
      for (const auto& v : a) {
        if (!f) r += ',';
        f = false;
        v.write(r);
      }
      r += ']';
      break;
    }
    case Obj: {
      r += '{';
      bool f = true;
      for (const auto& v : o) {
        if (!f) r += ',';
        f = false;
        quote(r, v.first);
        r += ':';
        v.second.write(r);
      }
      r += '}';
      break;
    }
  }
}
namespace {
struct Parser {
  const char *p, *e;
  bool ok = true;
  int depth = 0;
  void ws() {
    while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++;
  }
  J fail() {
    ok = false;
    p = e;
    return {};
  }
  static void utf8(std::string& s, unsigned c) {
    if (c < 0x80) s += (char)c;
    else if (c < 0x800) {
      s += (char)(0xC0 | c >> 6);
      s += (char)(0x80 | (c & 63));
    } else if (c < 0x10000) {
      s += (char)(0xE0 | c >> 12);
      s += (char)(0x80 | (c >> 6 & 63));
      s += (char)(0x80 | (c & 63));
    } else {
      s += (char)(0xF0 | c >> 18);
      s += (char)(0x80 | (c >> 12 & 63));
      s += (char)(0x80 | (c >> 6 & 63));
      s += (char)(0x80 | (c & 63));
    }
  }
  unsigned hex() {
    unsigned v = 0;
    for (int i = 0; i < 4; i++) {
      if (p >= e) {
        ok = false;
        return 0;
      }
      const char c = *p++;
      v = v * 16 + (c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : (ok = false, 0));
    }
    return v;
  }
  std::string string() {
    std::string s;
    p++;
    while (p < e && *p != '"') {
      if (*p == '\\') {
        if (++p >= e) break;
        const char c = *p++;
        switch (c) {
          case 'n': s += '\n'; break;
          case 't': s += '\t'; break;
          case 'r': s += '\r'; break;
          case 'b': s += '\b'; break;
          case 'f': s += '\f'; break;
          case 'u': {
            unsigned v = hex();
            if (v >= 0xD800 && v < 0xDC00 && e - p > 6 && p[0] == '\\' && p[1] == 'u') {
              p += 2;
              v = 0x10000 + ((v - 0xD800) << 10) + (hex() - 0xDC00);
            }
            utf8(s, v);
            break;
          }
          default: s += c;
        }
      } else s += *p++;
    }
    if (p >= e) ok = false;
    else p++;
    return s;
  }
  J value() {
    ws();
    if (p >= e || depth > 60) return fail();
    if (*p == '"') return J(string());
    if (*p == '{') {
      J j = J::obj();
      p++;
      depth++;
      ws();
      if (p < e && *p == '}') {
        p++;
        depth--;
        return j;
      }
      while (ok) {
        ws();
        if (p >= e || *p != '"') return fail();
        std::string k = string();
        ws();
        if (p >= e || *p++ != ':') return fail();
        J v = value();
        j.set(k, std::move(v));
        ws();
        if (p >= e) return fail();
        if (*p == ',') {
          p++;
          continue;
        }
        if (*p == '}') {
          p++;
          break;
        }
        return fail();
      }
      depth--;
      return j;
    }
    if (*p == '[') {
      J j = J::arr();
      p++;
      depth++;
      ws();
      if (p < e && *p == ']') {
        p++;
        depth--;
        return j;
      }
      while (ok) {
        j.push(value());
        ws();
        if (p >= e) return fail();
        if (*p == ',') {
          p++;
          continue;
        }
        if (*p == ']') {
          p++;
          break;
        }
        return fail();
      }
      depth--;
      return j;
    }
    if (e - p >= 4 && !memcmp(p, "true", 4)) {
      p += 4;
      return J(true);
    }
    if (e - p >= 5 && !memcmp(p, "false", 5)) {
      p += 5;
      return J(false);
    }
    if (e - p >= 4 && !memcmp(p, "null", 4)) {
      p += 4;
      return {};
    }
    char b[48];
    int n = 0;
    while (p < e && n < 47 && (strchr("+-.eE", *p) || (*p >= '0' && *p <= '9'))) b[n++] = *p++;
    b[n] = 0;
    if (!n) return fail();
    char* end;
    const double v = strtod(b, &end);
    if (*end) return fail();
    return J(v);
  }
};
}
J J::parse(std::string_view x, bool* ok) {
  Parser q{x.data(), x.data() + x.size()};
  J j = q.value();
  q.ws();
  const bool good = q.ok && q.p == q.e;
  if (ok) *ok = good;
  return good ? j : J();
}
std::string num(double v, int d) {
  char b[48];
  snprintf(b, sizeof b, "%.*f", d, v);
  std::string s = b;
  if (s.find('.') != std::string::npos) {
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
  }
  return s == "-0" ? "0" : s;
}
std::string fmt(const char* f, ...) {
  va_list a;
  va_start(a, f);
  char b[1024];
  vsnprintf(b, sizeof b, f, a);
  va_end(a);
  return b;
}
