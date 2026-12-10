#pragma once
#include <Preferences.h>
// Separate namespace; only write changed values.
inline uint32_t KiraGet(const char* key, uint32_t fallback) {
  Preferences p; if (!p.begin("KIRA_SET", true)) return fallback;
  uint32_t v=p.getUInt(key,fallback); p.end(); return v;
}
inline void KiraSave(const char* key,uint32_t value) {
  Preferences p; if (!p.begin("KIRA_SET", false)) return;
  if (!p.isKey(key) || p.getUInt(key)!=value) p.putUInt(key,value);
  p.end();
}
inline bool KiraClear(const char* ns) {
  Preferences p; if (!p.begin(ns,false)) return false;
  bool ok=p.clear(); p.end(); return ok;
}
