// JSON ohne Umwege: Kommas setzt der Schreiber, Texte sind geschuetzt, und keine Zahl ist je NaN.
#pragma once
#include <cmath>
#include <cstdio>
#include <string>

namespace aether {
struct Json {
	std::string s; bool first = true;
	Json& key(const char* k) { comma(); s += '"'; s += k; s += "\":"; first = true; return *this; }
	Json& open(char c) { comma(); s += c; first = true; return *this; }
	Json& close(char c) { s += c; first = false; return *this; }
	Json& text(const std::string& t) {
		comma(); s += '"'; for (const char q : t) { const auto u = static_cast<unsigned char>(q); if (q == '"' || q == '\\') { s += '\\'; s += q; } else if (u < 32) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", u); s += b; } else s += q; } s += '"'; return *this;
	}
	Json& num(double v, int digits = 0) { // hoechstens digits Stellen, ohne Nullen am Ende
		comma(); char b[40]; if (!std::isfinite(v)) v = 0; std::snprintf(b, sizeof b, "%.*f", digits, v); std::string t = b; if (digits > 0) { while (t.back() == '0') t.pop_back(); if (t.back() == '.') t.pop_back(); } s += t == "-0" ? "0" : t; return *this;
	}
	Json& yes(bool v) { comma(); s += v ? "true" : "false"; return *this; }
	Json& put(const char* k, const std::string& t) { return key(k).text(t); }
	Json& put(const char* k, const char* t) { return key(k).text(t); }
	Json& put(const char* k, double v, int digits = 0) { return key(k).num(v, digits); }
	Json& put(const char* k, int v) { return key(k).num(v); }
	Json& put(const char* k, uint32_t v) { return key(k).num(v); }
	Json& put(const char* k, bool v) { return key(k).yes(v); }
	Json& raw(const std::string& t) { comma(); s += t; return *this; } // schon fertiges JSON
	template <class L, class F> Json& list(const char* k, const L& l, F&& each) { key(k).open('['); for (const auto& e : l) each(e); return close(']'); }
private:
	void comma() { if (!first) s += ','; first = false; }
};
} // namespace aether
