// Verzeichnis des Tals aus den Weltdaten: Docs/Verzeichnis.md wird hieraus erzeugt und im Test verglichen.
#pragma once
#include "Aether/Adit.h"
#include "Aether/World.h"
#include "Aether/Layout.h"
#include <cstdio>
inline std::string atlas(const aether::World& w) {
	using namespace aether; std::string o; char b[512];
	auto add = [&](const char* f, auto... a) { snprintf(b, sizeof b, f, a...); o += b; };
	const int home = w.nav.nearest(layout::kMill + V3{-.9f, -5.f, layout::kMillF2});
	const Nav frei = openNav(w.nav); auto way = [&](const Place& p) { if (p.nav < 0) return -1.f; const std::vector<int> r = (p.gated ? frei : w.nav).route(home, p.nav); if (r.empty() && p.nav != home) return -1.f; float d = 0; for (size_t i = 0; i + 1 < r.size(); ++i) d += dist(w.nav.n[size_t(r[i])].p, w.nav.n[size_t(r[i + 1])].p); return d; };
	auto row = [&](const Place& p, const char* kind) { const float d = way(p); add("| %s | %s | %.0f / %.0f / %.0f | ", p.name.c_str(), kind, double(p.p.x), double(p.p.y), double(p.p.z)); if (d < 0) add("nur kletternd |\n"); else add(p.gated ? "%.0f m, sobald offen |\n" : "%.0f m |\n", double(d)); };
	o += "# Verzeichnis von Lärchenfall\n\nErzeugt mit `Tools/verzeichnis.sh` aus den Weltdaten, nicht von Hand ändern. Der Test «Verzeichnis» vergleicht die Datei mit der Welt, der Test «Begehbarkeit» läuft jeden Ort mit der Spielfigur ab.\n\nOrte in Metern (x / y / Höhe). «Weg» ist die Fussstrecke ab dem Startbalkon der Weberei. «Sobald offen» heisst: Eine Kraft muss den Weg zuerst freilegen, der Test «Säumerstollen» läuft ihn danach ab.\n";
	for (const Place& h : w.places) if (h.kind == PlaceKind::Building) {
		add("\n## %s\n\n| Ort | Art | Lage | Weg |\n| --- | --- | --- | --- |\n", h.name.c_str());
		for (const Place& p : w.places) if (p.building == h.id && &p != &h) row(p, p.kind == PlaceKind::Entrance ? "Eingang" : p.kind == PlaceKind::View ? "Aussicht" : p.kind == PlaceKind::Room ? "Raum" : "Ort");
	}
	o += "\n## Landschaft\n\n| Ort | Art | Lage | Weg |\n| --- | --- | --- | --- |\n";
	for (const Place& p : w.places) if (p.building.empty() && p.kind != PlaceKind::Building) row(p, p.kind == PlaceKind::Peak ? "Gipfel" : p.kind == PlaceKind::Lake ? "See" : p.kind == PlaceKind::Cave ? "Höhle" : p.kind == PlaceKind::View ? "Aussicht" : "Ort");
	add("\n%zu Wegpunkte verbinden diese Orte. Die Gipfel sind über Kletterrouten erreichbar (Test «Gipfel»).\n", w.nav.n.size());
	return o;
}
