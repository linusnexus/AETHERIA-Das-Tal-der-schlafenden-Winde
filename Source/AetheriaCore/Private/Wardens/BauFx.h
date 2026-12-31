// Baukasten, Effekte, innen: wer welche Handschrift traegt (Werk) und die Bausteine, aus denen BauFx.cpp die Zuege zusammensetzt. Je Stamm eine Datei BauFx<Stamm>.cpp und ein Zeichensatz Web/bild/fx/bau<stamm>.glsl
#pragma once
#include "Baukasten.h"

namespace aether::bau {
enum class Stamm : uint8_t { Alt /* noch der alte Satz */, Glut, Asche, Frost, Zeit, Sand, Flut, Dorn, Stroh, Sturm, Glas, Nacht, Naht, Doppel, Knochen, Tinte };
struct Werk { const char* id; Stamm stamm; const char* pack; float art; /* Spielart im Satz, arg[3] */ uint32_t leib; Mote funke; int stoff; float schwer /* faellt */, ton; uint32_t warn /* Farbe der Warnflaechen */; uint8_t muster /* ihr Muster, siehe Web/bild/zeichen.js */; uint32_t rauch, boden /* aufgeworfener Grund */; };
const Werk& werk(const std::string& id);
struct Wer { Aussehen a; const Werk* w; float h; }; // alles, was ein gestaffelter Effekt spaeter noch braucht
// Zeichnungen: in jedem Satz dieselbe Reihenfolge, ab 10 eigene
enum : int { zHieb, zNarbe, zStrahl, zWelle, zBahn, zGeschoss, zAusbruch, zVorzeichen, zSpeichen, zHauch, zEigen };

struct Ton { // Farben und Kuerzel eines Hueters
	const Wer& q; const Aussehen& a; const Werk& w; Col hot, leib, staub, grund; float g; /* Groesse, 1 bei neun Metern */ FxKit& f; int satz; float wes;
	Ton(FxKit& F, const Wer& W); Ton(FxKit&, const Wer&&) = delete;
	Col h(float al = 1) const { return {hot.r, hot.g, hot.b, al}; } Col hell(float al = 1) const { const Col c = mix(hot, Col{1, 1, 1, 1}, .55f); return {c.r, c.g, c.b, al}; } Col l(float al = 1) const { return {leib.r, leib.g, leib.b, al}; }
	Shape& neu(Form F, int look, V3 p, float s0, float s1, float life, float glow = 2) const; Shape& halt(Form F, int look, V3 p, float r, float alter, float al, float glow = 2) const;
	Shape& karte(int look, V3 fuss, float r, float hoch, float life, float glow = 2) const { Shape& s = neu(Form::Card, look, fuss + kUp * (r * hoch), r, r, life, glow); s.arg[0] = hoch; s.ease = 0; return s; } // steht mit der Unterkante auf fuss, r halbe Breite
	Shape& fleck(int look, V3 p, float r, float life, float glow = 2) const { Shape& s = neu(Form::Decal, look, f.onGround(p), r, r, life, glow); s.u = yawDir(f.rng.f() * kTau); return s; } // liegt danach am Boden
	Shape& dorn(V3 fuss, V3 spitze, float dick, float da, Col c, int stoff, Col glueht, float glow, int form = 0) const; // fester Dorn, nur dieses Bild
	Shape& klumpen(V3 p, float r, V3 lage, Col c, int stoff, Col glueht, float glow, int form = 0) const;               // fester Brocken, nur dieses Bild
	Burst funken(float v0, float v1, float cone, float size = .08f, float life = .9f) const; void ton(const char* id, V3 p, float vol = 1, float hoehe = 1) const { f.play(id, p, vol, hoehe * w.ton * (1.12f - .12f * g)); }
	void rauch(V3 p, int n, float r, float hoch, float size, float life, float al = .5f) const; void wucht(V3 p, float g_) const; /* Lichtblitz, Staubring, Druck, Licht auf Gelaende und Spieler */
	bool darf() const { return f.st.born.size() < 900; } // Zierat laesst nach, bevor der Ring voll ist
};
struct Lage { StageCtx& c; const WardenFight& w; const Ton& T; Art art; float ph /* 0 Ausholen, 1 Schlag, 2 Ausklang */, k /* Ladung 0..1 */; double jetzt; float* acc; /* vier eigene Zaehler */ };
// Bausteine je Stamm. nullptr: der gemeinsame
struct Machart {
	void (*ausbruch)(const Ton&, V3 p, float g, float life);              // bricht aus dem Boden
	void (*einschlag)(const Ton&, V3 p, float g);                         // schwerer Treffer, samt Nachwirkung
	void (*saum)(const Ton&, V3 p, V3 hin, float g);                      // was ein Hieb am Rand mitreisst
	void (*geschoss)(const Ton&, V3 p, V3 v, float r, float k, int nr);   // je Bild
	void (*sturz)(const Ton&, V3 grund, float an, float r, int nr);       // je Bild, an 0..1 bis zum Aufschlag
	void (*welle)(const Ton&, V3 grund, float r, float k, float* acc, float dt); // laufender Ring, je Bild
	void (*strahl)(const Ton&, V3 von, V3 nach, float dick, float k, float* acc, float dt);
	void (*ladung)(Lage&, V3 griff, V3 spitze, int nr);                   // je Bild an jeder Waffe waehrend des Ausholens
	void (*mauer)(const Ton&, V3 m, float r0, float r1);                  // alles ausser der Mitte
	void (*aura)(const Ton&, const WardenFight& w, V3 kern, float mass, float zorn, float wach, float* acc, float dt);
	void (*zug)(Lage&);                                                   // je Bild, eigene Einfaelle einzelner Zuege
	bool (*treffer)(const Ton&, const WardenFight& w, Art art, const WHit& h, V3 p, V3 d, int nr, int j); // true: hat alles selbst gezeigt
	void (*wandel)(const Ton&, const WardenFight& w, V3 kern, float t, float* acc, float dt); // je Bild waehrend des Abschnittswechsels
};
const Machart& machartGlut(); const Machart& machartAsche(); const Machart& machartFrost(); const Machart& machartZeit(); const Machart& machartSand(); const Machart& machartFlut(); const Machart& machartDorn(); const Machart& machartStroh(); const Machart& machartSturm(); const Machart& machartGlas(); const Machart& machartNacht(); const Machart& machartNaht(); const Machart& machartDoppel(); const Machart& machartKnochen(); const Machart& machartTinte();
const Machart& machart(Stamm s);
// Knochen des zuletzt gezeichneten Leibs nachstellen, ohne den Koerper zu kennen
void versenke(Stage& st, float tiefe); // der ganze Leib sinkt um tiefe Meter
int waffenknochen(const Stage& st, int hand); /* 0 rechts, 1 links; -1: keiner */ bool waffenlage(const Stage& st, int hand, V3& griff, V3& laengs, V3& querab, V3& hoch);
inline V3 ball(Rng& r) { return {r.range(-1, 1), r.range(-1, 1), r.range(-1, 1)}; } // zufaellige Richtung, ungleich lang
inline V3 quer(V3 d) { return {-d.y, d.x, 0}; }
inline V3 kernOrt(const WardenFight& w) { return w.at({.35f * w.kit().r, 0, w.kit().h * .62f}); }
// Zugaben fuer die Hueter hinter den Portalen (BauFxFern.cpp): was ueber den Vorrat ihres Stamms hinausgeht. Fuer alle anderen geschieht nichts
void fernDauer(const Ton& T, const WardenFight& w, StageCtx& c, V3 kern, float zorn, float wach);
void fernZug(Lage& L);
void fernTrifft(const Ton& T, const WardenFight& w, Art art, const WHit& h, V3 p, V3 d, int treffer, int j);
} // namespace aether::bau
