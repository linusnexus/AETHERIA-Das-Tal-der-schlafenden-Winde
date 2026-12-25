// Eine Zeile des Spielstands schreiben und lesen. Fuer Save.cpp und alle Module mit eigenen Zeilen.
#pragma once
#include "Aether/Math.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace aether {
inline std::string lineNum(double v) { char b[40]; std::snprintf(b, sizeof b, "%.9g", v); return b; }
inline std::string lineEsc(std::string s) { for (char& c : s) if (c == ' ' || c == '\n' || c == '\r') c = '_'; return s.empty() ? "_" : s; } // Leerzeichen trennen, darum nie in Namen
struct LineOut { std::string& o; LineOut& s(const std::string& t) { o += t; return *this; } LineOut& n(double v) { o += ' '; o += lineNum(v); return *this; } LineOut& v(V3 p) { return n(p.x).n(p.y).n(p.z); } void e() { o += '\n'; } };
// prueft auf gueltige endliche Zahlen; nach dem Lesen ok fragen
struct LineIn { const std::string& l; size_t i = 0; bool ok = true; std::string word() { while (i < l.size() && l[i] == ' ') ++i; const size_t a = i; while (i < l.size() && l[i] != ' ') ++i; if (i == a) ok = false; return l.substr(a, i - a); } double n() { const std::string w = word(); if (!ok) return 0; char* e = nullptr; const double v = std::strtod(w.c_str(), &e); if (e == w.c_str() || *e || !std::isfinite(v)) { ok = false; return 0; } return v; } float f() { return float(n()); } V3 v() { const float x = f(), y = f(), z = f(); return {x, y, z}; }
	int whole(int lo, int hi) { const double v = n(); if (v < lo || v > hi) { ok = false; return lo; } return int(v); } bool more() const { size_t k = i; while (k < l.size() && l[k] == ' ') ++k; return k < l.size(); } };
struct Gear; void gearOut(LineOut& w, const Gear& q); bool gearIn(LineIn& r, Gear& q); // Items.cpp: ein Stueck, das letzte Feld der Zeile
} // namespace aether
