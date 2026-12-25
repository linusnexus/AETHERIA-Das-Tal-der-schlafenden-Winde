// Kleiner strenger JSON-Leser fuer Tests: liest, was die Oberflaeche bekommt, und nennt die Stelle des ersten Fehlers.
#pragma once
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
struct JVal {
	enum K { Null, Bool, Num, Str, Arr, Obj } k = Null; double n = 0; bool b = false; std::string s; std::vector<JVal> a; std::map<std::string, JVal> o;
	const JVal& operator[](const std::string& key) const { static const JVal none; const auto i = o.find(key); return i == o.end() ? none : i->second; }
	const JVal& operator[](size_t i) const { static const JVal none; return i < a.size() ? a[i] : none; }
	bool has(const std::string& key) const { return o.count(key) > 0; } size_t size() const { return k == Obj ? o.size() : a.size(); } int i() const { return int(n); }
};
struct JRead {
	const std::string& t; size_t p = 0; std::string bad; explicit JRead(const std::string& s) : t(s) {}
	bool fail(const char* w) { if (bad.empty()) bad = std::string(w) + " bei Zeichen " + std::to_string(p) + ": " + t.substr(p > 30 ? p - 30 : 0, 60); return false; }
	void gap() { while (p < t.size() && (t[p] == ' ' || t[p] == '\n' || t[p] == '\t')) ++p; }
	bool text(std::string& o) { if (p >= t.size() || t[p] != '"') return fail("Text fehlt"); ++p; for (; p < t.size() && t[p] != '"'; ++p) { const auto c = static_cast<unsigned char>(t[p]); if (c < 32) return fail("Steuerzeichen"); if (c == '\\') { ++p; if (p >= t.size()) return fail("Ende im Text"); if (t[p] == 'u') { if (p + 4 >= t.size()) return fail("\\u"); o += char(std::strtol(t.substr(p + 1, 4).c_str(), nullptr, 16)); p += 4; } else if (t[p] == '"' || t[p] == '\\' || t[p] == '/') o += t[p]; else if (t[p] == 'n') o += '\n'; else return fail("Fluchtzeichen"); } else o += char(c); } if (p >= t.size()) return fail("Text ohne Ende"); ++p; return true; }
	bool value(JVal& v, int deep = 0) {
		if (deep > 40) return fail("zu tief"); gap(); if (p >= t.size()) return fail("Ende"); const char c = t[p];
		if (c == '{') { v.k = JVal::Obj; ++p; gap(); if (p < t.size() && t[p] == '}') { ++p; return true; } for (;;) { gap(); std::string key; if (!text(key)) return false; if (v.o.count(key)) return fail("Name doppelt"); gap(); if (p >= t.size() || t[p] != ':') return fail("Doppelpunkt"); ++p; if (!value(v.o[key], deep + 1)) return false; gap(); if (p < t.size() && t[p] == ',') { ++p; continue; } if (p < t.size() && t[p] == '}') { ++p; return true; } return fail("Komma oder }"); } }
		if (c == '[') { v.k = JVal::Arr; ++p; gap(); if (p < t.size() && t[p] == ']') { ++p; return true; } for (;;) { v.a.emplace_back(); if (!value(v.a.back(), deep + 1)) return false; gap(); if (p < t.size() && t[p] == ',') { ++p; continue; } if (p < t.size() && t[p] == ']') { ++p; return true; } return fail("Komma oder ]"); } }
		if (c == '"') { v.k = JVal::Str; return text(v.s); }
		for (const char* w : {"true", "false", "null"}) if (t.compare(p, std::string(w).size(), w) == 0) { p += std::string(w).size(); v.k = *w == 'n' ? JVal::Null : JVal::Bool; v.b = *w == 't'; return true; }
		const size_t from = p; if (t[p] == '-') ++p; const size_t d = p; while (p < t.size() && (t[p] >= '0' && t[p] <= '9')) ++p; if (p == d) return fail("Wert"); if (t[d] == '0' && p > d + 1) return fail("fuehrende Null"); if (p < t.size() && t[p] == '.') { ++p; const size_t e = p; while (p < t.size() && t[p] >= '0' && t[p] <= '9') ++p; if (p == e) return fail("Nachkommastelle"); } v.k = JVal::Num; v.n = std::strtod(t.substr(from, p - from).c_str(), nullptr); return true;
	}
	bool all(JVal& v) { if (!value(v)) return false; gap(); return p == t.size() || fail("Rest nach dem Ende"); }
};
