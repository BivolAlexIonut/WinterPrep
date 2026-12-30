/** A small JSON value: used for the data tables, saves and everything the host tells its players. */
#pragma once
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
class J {
  public:
  enum Type : unsigned char { Null, Bool, Num, Str, Arr, Obj };
  using Field = std::pair<std::string, J>;
  J() {}
  J(std::nullptr_t) {}
  J(bool b) : t(Bool), n(b) {}
  J(int v) : t(Num), n(v) {}
  J(unsigned v) : t(Num), n(v) {}
  J(long long v) : t(Num), n((double)v) {}
  J(double v) : t(Num), n(v) {}
  J(const char* v) : t(Str), s(v) {}
  J(std::string v) : t(Str), s(std::move(v)) {}
  static J arr() {
    J j;
    j.t = Arr;
    return j;
  }
  static J obj() {
    J j;
    j.t = Obj;
    return j;
  }
  static J arr(std::initializer_list<J> l) {
    J j;
    j.t = Arr;
    j.a = l;
    return j;
  }
  /** J::obj({{"m", "toast"}, {"x", text}}) */
  static J obj(std::initializer_list<Field> l) {
    J j;
    j.t = Obj;
    j.o = l;
    return j;
  }
  template <class T> static J list(const std::vector<T>& l) {
    J j = arr();
    for (const auto& v : l) j.a.emplace_back(v);
    return j;
  }
  Type type() const { return t; }
  bool isNull() const { return t == Null; }
  bool isObj() const { return t == Obj; }
  bool isArr() const { return t == Arr; }
  bool isStr() const { return t == Str; }
  bool isNum() const { return t == Num; }
  explicit operator bool() const { return t == Bool || t == Num ? n != 0 : t == Str ? !s.empty() : t != Null; }
  double num(double d = 0) const { return t == Num || t == Bool ? n : d; }
  int i(int d = 0) const { return t == Num || t == Bool ? (int)n : d; }
  const std::string& str() const { return s; }
  std::string str(const char* d) const { return t == Str ? s : d; }
  const J& operator[](std::string_view k) const;
  J& operator[](std::string_view k);
  const J& operator[](const char* k) const { return (*this)[std::string_view(k)]; }
  J& operator[](const char* k) { return (*this)[std::string_view(k)]; }
  const J& at(size_t k) const { return k < a.size() ? a[k] : none(); }
  size_t size() const { return t == Obj ? o.size() : a.size(); }
  bool has(std::string_view k) const { return !(*this)[k].isNull(); }
  void push(J v) {
    t = Arr;
    a.push_back(std::move(v));
  }
  void set(std::string_view k, J v) { (*this)[k] = std::move(v); }
  const std::vector<J>& items() const { return a; }
  std::vector<J>& items() { return a; }
  const std::vector<Field>& fields() const { return o; }
  std::string dump() const {
    std::string r;
    write(r);
    return r;
  }
  void write(std::string& r) const;
  /** returns null and sets ok to false when the text is not valid */
  static J parse(std::string_view text, bool* ok = nullptr);

  private:
  static const J& none();
  Type t = Null;
  double n = 0;
  std::string s;
  std::vector<J> a;
  std::vector<Field> o;
};
