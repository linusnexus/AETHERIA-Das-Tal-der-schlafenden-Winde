// Spielstand als Text: Pruefsumme, Zeilenleser und gelesener Inhalt. Nur fuer Save.cpp und SaveCard.cpp.
#pragma once
#include "Aether/Game.h"
#include <cstdlib>
#include <map>

namespace aether {

// Leser fuer eine Zeile. Ein Stand kann aus fremder Hand kommen: jede Zahl muss endlich sein und in ihr Ziel passen.
struct SaveLine {
	const std::string& l; size_t i = 0; bool ok = true;
	std::string word() { while (i < l.size() && l[i] == ' ') ++i; const size_t a = i; while (i < l.size() && l[i] != ' ') ++i; if (i == a || i - a > 200) ok = false; return l.substr(a, i - a); }
	double n(double top = 1e15) { const std::string w = word(); if (!ok) return 0; char* e = nullptr; const double v = std::strtod(w.c_str(), &e); if (e == w.c_str() || *e || !(std::fabs(v) <= top)) { ok = false; return 0; } return v; }
	float f() { return float(n()); }
	int i32() { return int(n(2e9)); }
	V3 v() { const float x = float(n(1e6)), y = float(n(1e6)), z = float(n(1e6)); return {x, y, z}; }
};

struct SaveText { // alles aus der Datei, noch nichts davon im Spiel
	struct PB { std::string n; V3 p; float yaw; int act; bool arr, seat; }; struct PP { std::string id, name; V3 p; float yaw; int sel; float st; };
	Facts nf; std::vector<Annex> na; std::vector<Furn> nm; std::vector<Root> nr; std::vector<StoneUp> ns; std::vector<Moths> nl; std::vector<Ice> ni; std::vector<Wet> nw; std::vector<Echo> ne; std::map<std::string, std::pair<float, float>> nd; std::vector<PB> nb; std::vector<PP> np; std::vector<std::string> later; std::map<std::string, ModLines> nz;
	double c[11] = {}; float g[7] = {0, 1, 6, -1, 1e3f, 1e3f, 1e3f}; Water wa; BandState nb2; ParcelState npk; bool hc = false;
	bool read(const std::string& s); // Inhalt ohne Pruefsumme; false: unlesbar
	bool modules(Module& m) const;   // die Zeilen der Regelmodule; false: unlesbar oder aus einer neueren Fassung
};
uint32_t saveSum(const std::string& s, size_t n);
bool openSave(const std::string& s, SaveText& t, std::string* err); // Kopf, Pruefsumme und ganzer Inhalt; err nennt den Grund in einem Satz

} // namespace aether
