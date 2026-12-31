// Karte eines Spielstands fuer das Menue und Fassung zum Weitergeben. Liest nur den Text, die Welt muss dafuer nicht stehen.
#include "Aether/Turm.h"
#include "SaveText.h"
#include "Aether/Region.h"
#include "Regions/Regions.h"
#include "Aether/Fern.h"
#include "Aether/Layout.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include <cstdio>
#include <set>

namespace aether {
using namespace layout;

std::string placeName(V3 p) {
	struct Merkort { V3 p; float r; const char* name; };
	static const Merkort marks[] = {{kMill, 9, "Weberei"}, {kStore, 8, "Lagerhaus"}, {kCarp, 7.5f, "Zimmerei"}, {kHome, 7, "Haus der Botin"}, {kPott, 7.5f, "Töpferei"}, {kBath, 7, "Badehaus"}, {kKeller, 4.5f, "Erdkeller"}, {kLure, 9, "Erlenrain"}, {kPool, 13, "Wasserfallbecken"},
		{kTower + V3{0, 0, 6}, 15, "Erster Glockenturm"}, {kPeakN + V3{0, 0, 5}, 16, "Lärchenturm"}, {kPeakS + V3{0, 0, 5}, 16, "Klangturm"}, {kGrotto, 9, "Quellgrotte"}, {kAdHall, 13, "Säumerstollen"}, {kShaftC, 8, "Säumerstollen"}, {kShaftC + V3{0, 0, 16}, 14, "Treppenschacht"}, {kShaftC + V3{0, 0, 36}, 15, "Treppenschacht"}, {kLake, 27, "Bergsee"}, {kSummit, 45, "Gletscherhorn"},
		{kChasm + V3{0, 0, -30}, 24, "Schlund"}, {kLanding, 14, "Schlund"}, {kBlackLake, 40, "Schwarzer See"}, {kThrone, 46, "Versunkene Krone"}, {kLightTree, 24, "Lichtbaum"}, {kSkyTemple, 20, "Tempel von Elysara"}, {kGarden, 62, "Himmlische Gärten"}, {kSkyWell, 34, "Himmelsquell"}, {kCrown, 60, "Sonnenrad"}};
	if (fernAt(p) == Fern::Riss || (fernAt(p) == Fern::Kein && distXY(p, rissFuss()) < kRissPlatz + 8 && std::fabs(p.z - rissFuss().z) < 20)) return "Der Nahtrahmen"; if (realmAt(p) == Realm::Valley && distXY(p, turmFuss()) < kTurmPlatz + 10) return "Turm der Winde"; if (fernAt(p) != Fern::Kein) { const char* o = fernOrt(p); return o ? o : regionBook(regionAt(p)).def.name; }
	const Realm r = realmAt(p); const char* name = nullptr; float best = 1; const auto near = [&](float d, const char* n) { if (d < best) { best = d; name = n; } };
	for (const VillageDef& v : villages()) if (v.realm == r) near(len(p.xy() - v.c) / (34.f * v.weit), v.name); // zuerst das Dorf, dann der grosse Ort darum
	const bool home = name; for (const Merkort& m : marks) if (!home || m.r < 20) near(dist(p, m.p) / m.r, m.name);
	if (name) return name; best = 60; for (const VillageDef& v : villages()) if (v.realm == r) near(len(p.xy() - v.c), v.name);
	return name ? name : r != Realm::Valley || distXY(p, kSquare) < 80 ? realmName(r) : "Unterwegs im Tal";
}

bool Game::card(const std::string& s, const std::string& me, SaveCard& c, std::string* err) {
	SaveText t; if (!openSave(s, t, err)) return false; const Facts& q = t.nf; const QuestStep st = questStep(q); c = {};
	c.played = t.c[0]; c.day = int(t.c[1]) + 1; c.hour = clampf(float(t.c[2]), 0, 23.999f); c.step = st.id; c.title = st.title; c.homes = int(t.na.size()); c.at = kSquare;
	for (const auto& p : t.np) if (p.id == me) { c.hasMe = true; c.at = p.p; c.name = p.name == "Du" || p.name == "_" ? "" : p.name; for (char& k : c.name) if (k == '_') k = ' '; } else ++c.guests;
	c.realm = realmAt(c.at); c.place = placeName(c.at); { Module m; t.modules(m); c.level = storyLevel(q); for (const Stats& b : m.rpg.all) if (b.who == me) c.level = b.level; } c.blade = !q.has("p." + me + ".klinge") ? 0 : q.has("a.morgenklinge") ? 3 : q.has("a.schliff") ? 2 : 1;
	for (const WardenDef& d : wardenDefs()) c.bosses += wardenBeaten(q, d.id);
	return true;
}
bool Game::summary(const std::string& s, std::string& text) {
	SaveCard c; if (!card(s, {}, c)) return false; char b[48]; std::snprintf(b, sizeof b, "Tag %d, %02d:%02d Uhr. ", c.day, int(c.hour), int(c.hour * 60) % 60); text = b + c.title; return true;
}

std::string Game::claim(const std::string& s, const std::string& me) {
	SaveText t; if (!openSave(s, t, nullptr)) return s; std::string old; for (const auto& p : t.np) { if (p.id == me) return s; if (old.empty() && p.id.rfind("gast.", 0) != 0) old = p.id; } if (old.empty()) return s;
	std::string o; size_t i = 0; const size_t end = s.rfind("\nh ") + 1; const std::string own = "f p." + old + "."; // je Zeile: Figur, ihre Merkmale und jedes ganze Wort in den Zeilen der Module
	while (i < end) {
		size_t e = s.find('\n', i); if (e == std::string::npos || e > end) e = end; std::string l = s.substr(i, e - i); i = e + 1; if (l.empty()) continue;
		if (l.compare(0, own.size(), own) == 0) l = "f p." + me + "." + l.substr(own.size()); else if (l.compare(0, 2, "p ") == 0 || l.compare(0, 2, "z ") == 0) for (size_t k = l.find(' ' + old); k != std::string::npos; k = l.find(' ' + old, k + 1)) if (const size_t z = k + 1 + old.size(); z == l.size() || l[z] == ' ') l.replace(k + 1, old.size(), me);
		o += l + "\n";
	}
	return o + "h " + std::to_string(saveSum(o, o.size())) + "\n";
}

// Ein Gast weist sich beim Gastgeber nur mit seiner Kennung aus. Wer eine Datei weitergibt, darf sie darum nicht mitgeben, auch nicht in Zeilen, die erst spaetere Fassungen kennen.
std::string Game::strip(const std::string& s, const std::string& me) {
	SaveText t; if (!openSave(s, t, nullptr)) return {}; std::set<std::string> others; for (const auto& p : t.np) if (p.id != me) others.insert(p.id);
	std::string o; size_t i = 0; const size_t end = s.rfind("\nh ") + 1;
	while (i < end) {
		size_t e = s.find('\n', i); if (e == std::string::npos || e > end) e = end; const std::string l = s.substr(i, e - i); i = e + 1; bool keep = l.find("gast.") == std::string::npos;
		if (l.rfind("p ", 0) == 0) keep = keep && l.compare(2, me.size() + 1, me + " ") == 0;
		else if (l.rfind("f p.", 0) == 0) keep = keep && l.compare(4, me.size() + 1, me + ".") == 0;
		else for (const std::string& id : others) keep = keep && (" " + l + " ").find(" " + id + " ") == std::string::npos;
		if (keep && !l.empty()) o += l + "\n";
	}
	return o + "h " + std::to_string(saveSum(o, o.size())) + "\n";
}

} // namespace aether
