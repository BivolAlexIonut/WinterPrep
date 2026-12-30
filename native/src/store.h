/** Settings, saves and maps, as small files in the player's own folder. */
#pragma once
#include "json.h"
struct Store {
  std::string dir;
  J settings = J::obj();
  void open(const std::string& dir);
  J read(const std::string& name) const; /** writes beside the old file first, so a crash never loses it */
  bool write(const std::string& name, const J& j) const;
  void remove(const std::string& name) const;
  void keep() const { write("settings.json", settings); }
  double num(const char* k, double d) const { return settings[k].num(d); }
  std::string str(const char* k, const char* d) const { return settings[k].isStr() ? settings[k].str() : d; }
  bool yes(const char* k, bool d) const { return settings[k].isNull() ? d : (bool)settings[k]; }
  void set(const char* k, J v) {
    settings.set(k, std::move(v));
    keep();
  }
};
