// Regeln des Baukastens: Auswahl, Regler, Farben, Kleider, Wuerfel, Rueckgaengig. Alles kommt als Text von der Seite und wird hier geprueft.
#include "Aether/HeroStudio.h"
#include "Aether/Hair.h"
#include "Aether/Layout.h"
#include "Aether/Show.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace aether {
using namespace layout;
namespace {
constexpr size_t kUndoMax = 60; constexpr float kDrag = .8f; // wer denselben Regler weiterzieht, macht nur einen Schritt
bool num(const std::string& t, float& v) { char* e = nullptr; v = std::strtof(t.c_str(), &e); return !t.empty() && t.size() < 24 && e == t.c_str() + t.size() && std::isfinite(v); }
bool idx(const std::string& t, int n, int& v) { float f; if (!num(t, f) || f != std::floor(f) || f < 0 || f >= float(n)) return false; v = int(f); return true; }
bool color(const std::string& t, Col& c) { if (t.size() != 7 || t[0] != '#' || t.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) return false; c = hex(uint32_t(std::strtoul(t.c_str() + 1, nullptr, 16))); return true; }
bool partOf(const std::string& t, HeroPart& p) { static const char* k[] = {"volk", "koerper", "gesicht", "haar", "farbe", "kleidung", "name"}; for (size_t i = 0; i < std::size(k); ++i) if (t == k[i]) { p = HeroPart(i); return true; } return false; }
uint64_t stampOf(const HeroDraft& d) { uint64_t h = d.look.key() ^ uint64_t(packStart(d.start)) << 40; for (char c : d.name) h = (h ^ uint8_t(c)) * 1099511628211ull; return h; }
} // namespace

const StudioLightDef& studioLight(StudioLight l) { static const StudioLightDef d[] = {{"morgen", "Morgen", 9.2f /* vorher steht der Huegel im Osten vor der Sonne */}, {"mittag", "Mittag", 12.4f}, {"nacht", "Laternenlicht", 21.6f}}; return d[size_t(l) % size_t(StudioLight::Count)]; }
V3 HeroStudio::spot() { return kMill + V3{-1.25f, -4.98f, kMillF2 - .015f}; }
float HeroStudio::facing() { return -.10f; } // den Balkon entlang nach Osten, die Morgensonne im Gesicht

void HeroStudio::open(bool fromOld, const HeroDraft& d, uint32_t seed) {
	*this = {}; on = true; old = fromOld; dice = seed | 1u; now = d; clampHero(now.look); clampStart(now.start); step = old ? Step::Bau : Step::Wahl; if (!old) { const HeroDef& h = heroDefs()[0]; now = {h.look, h.start, h.name}; clampHero(now.look); } base = now; toPart(HeroPart::Volk); closeS = close; tallS = heroTall(now.look.body); ++rev;
}
void HeroStudio::toPart(HeroPart p) { part = p; close = p == HeroPart::Gesicht ? 1.f : p == HeroPart::Haar ? .9f : 0.f; if (close > .5f) turn = std::remainder(turn, kTau) * .35f; }
void HeroStudio::keep(const std::string& key) { if (!key.empty() && key == dragKey && dragT < kDrag) { dragT = 0; return; } dragKey = key; dragT = 0; undo.push_back(now); if (undo.size() > kUndoMax) undo.erase(undo.begin()); redo.clear(); }

// Ein Wert. Falsch: Schluessel oder Wert gibt es nicht
bool HeroStudio::put(const std::string& key, const std::string& v) {
	HeroLook& l = now.look; BodyLook& b = l.body; float f; int i; Col c; auto unit = [&](float& to) { if (!num(v, f)) return false; to = sat(f); return true; }; auto tint = [&](Col& to, const std::vector<Col>& list) { if (color(v, c)) { to = c; return true; } if (!idx(v, int(list.size()), i)) return false; to = list[size_t(i)]; return true; };
	if (key.rfind("form.", 0) == 0) { for (const ShapeDef& d : shapeDefs()) if (key.compare(5, std::string::npos, d.key) == 0) { if (!num(v, f)) return false; b[d.id] = clampf(f, std::max(-1.f, d.min), std::min(1.f, d.max)); return true; } return false; }
	const VolkDef& V = volkDef(b.folk);
	if (key == "volk") { if (!idx(v, int(Volk::Count), i)) return false; const BodyLook n = volkLook(i, b[Shape8::Geschlecht], b.seed); b.folk = uint8_t(i); b.skin = n.skin; b.lip = n.lip; b.eye = n.eye; b[Shape8::OhrSpitze] = n[Shape8::OhrSpitze]; b.paintC = n.paintC; return true; }
	if (key == "haut") { if (!idx(v, int(V.skin.size()), i)) return false; b.skin = V.skin[size_t(i)]; if (size_t(i) < V.lip.size()) b.lip = V.lip[size_t(i)]; return true; }
	if (key == "lippen") return tint(b.lip, V.lip); if (key == "augen") return tint(b.eye, V.eye); if (key == "farbe.gesicht") return tint(b.paintC, V.paint);
	if (key == "roete") return unit(b.blush); if (key == "sprossen") return unit(b.freckle); if (key == "narbe") return unit(b.scar); if (key == "bemalung") return unit(b.paint);
	if (key == "narbe.art") { if (!idx(v, kScarKinds, i)) return false; b.scarKind = uint8_t(i); if (b.scar < .05f) b.scar = .7f; return true; } if (key == "bemalung.art") { if (!idx(v, kPaintKinds, i)) return false; b.paintKind = uint8_t(i); if (b.paint < .05f) b.paint = .85f; return true; }
	if (key == "haar") { if (hairIndex(hairDefs(), v) < 0) return false; l.hair = v; return true; } if (key == "bart") { if (hairIndex(beardDefs(), v) < 0) return false; l.beard = v; return true; } if (key == "brauen") { if (hairIndex(browDefs(), v) < 0) return false; l.brow = v; return true; }
	if (key == "ton") { for (const HairTone& t : hairTones()) if (v == t.id) { const Col band = l.hairC.band; l.hairC = t.c; l.hairC.band = band; return true; } return false; }
	if (key == "ansatz") { if (!color(v, c)) return false; l.hairC.root = c; return true; } if (key == "spitzen") { if (!color(v, c)) return false; l.hairC.tip = c; return true; } if (key == "straehnen.farbe") { if (!color(v, c)) return false; c.a = l.hairC.streak.a; l.hairC.streak = c; if (c.a < .05f) l.hairC.streak.a = .4f; return true; }
	if (key == "straehnen") return unit(l.hairC.streak.a); if (key == "grau") return unit(l.hairC.grey); if (key == "band") { if (!color(v, c)) return false; l.hairC.band = c; return true; }
	if (key == "familie") { for (const DyeFamily& d : dyeFamilies()) if (v == d.id) { for (size_t k = 0; k < size_t(Dye::Count); ++k) l.dye[k] = d.dye[k]; return true; } return false; }
	{ static const char* k[] = {"stoff", "zweit", "schnur", "leder"}; for (size_t d = 0; d < 4; ++d) if (key == k[d]) { if (!color(v, c)) return false; l.dye[d] = c; return true; } }
	if (key == "motiv") { if (!idx(v, int(Motif::Count) + 1, i)) return false; l.motif = Motif(i); return true; } if (key == "stimme") { if (!idx(v, int(voiceDefs().size()), i)) return false; l.voice = uint8_t(i); return true; } if (key == "stimmlage") { if (!num(v, f)) return false; l.pitch = clampf(f, -1, 1); return true; }
	for (size_t p = 0; p < size_t(Peg::Count); ++p) { const std::string n = pegDef(Peg(p)).id; HeroWear& w = l.wear[p]; if (key == n) { if (v.empty()) { if (!pegDef(Peg(p)).bare) return false; w = {}; return true; } const WearDef* d = wearDef(v); if (!d || pegOf(*d) != Peg(p)) return false; w.id = v; w.cut = 0; return true; } if (key == n + ".farbe") { if (!idx(v, 4, i)) return false; w.mix = uint8_t(i); return true; } if (key == n + ".schnitt") { if (!idx(v, 4, i)) return false; w.cut = uint8_t(i); return true; } }
	if (old) return false; // Waffe und Werte gehoeren zum neuen Spiel
	if (key == "waffe") { for (int a = 0; a < int(Arm::Count); ++a) if (v == armDef(Arm(a)).id) { now.start.arm = Arm(a); return true; } return false; }
	if (key.rfind("wert.", 0) == 0) for (size_t t = 0; t < size_t(Trait::Count); ++t) if (key.compare(5, std::string::npos, traitDef(Trait(t)).id) == 0) { if (!idx(v, kTraitMax + 1, i) || i < kTraitMin) return false; int sum = i; for (size_t q = 0; q < size_t(Trait::Count); ++q) if (q != t) sum += now.start.trait[q]; if (sum > kTraitSum) return false; now.start.trait[t] = uint8_t(i); return true; }
	return false;
}

bool HeroStudio::act(const std::string& what, const std::string& v) {
	if (!on || end != End::None) return false; int i; float f;
	if (what == "platz") { float q[4]; size_t at = 0; for (float& x : q) { size_t e = v.find(' ', at); if (e == std::string::npos) e = v.size(); if (at >= v.size() || !num(v.substr(at, e - at), x)) return false; x = sat(x); at = e + 1; } if (q[2] - q[0] < .15f || q[3] - q[1] < .15f) return false; const bool first = lo.x == 0 && hi.x == 1 && lo.y == 0 && hi.y == 1; lo = {q[0], q[1]}; hi = {q[2], q[3]}; if (first) { mid = (lo + hi) * .5f; room = hi - lo; } return true; }
	if (what == "dreh") { if (!num(v, f) || std::fabs(f) > 7) return false; turn += f; return true; } if (what == "naehe") { if (!num(v, f)) return false; close = sat(close + clampf(f, -1, 1)); return true; }
	if (what == "licht") { for (int k = 0; k < int(StudioLight::Count); ++k) if (v == studioLight(StudioLight(k)).id) { light = StudioLight(k); ++rev; return true; } return false; }
	if (what == "titel") { end = End::Title; return true; }
	if (step == Step::Wahl) {
		if (what == "waehle") { if (!idx(v, kHeroes, i)) return false; if (i != pick) { pick = i; came = 0; turn = turnS = 0; } const HeroDef& h = heroDefs()[size_t(i)]; now = {h.look, h.start, h.name}; clampHero(now.look); ++rev; return true; }
		if (what == "nimm" || what == "eigen" || what == "gleich") { if (what == "eigen") { now.look = heroDice(roll()); now.start = {}; now.name = heroName(roll(), now.look.body[Shape8::Geschlecht], now.look.body.folk); came = 0; } base = now; undo.clear(); redo.clear(); ++rev; if (what == "gleich") { end = End::Take; return true; } step = Step::Bau; toPart(HeroPart::Volk); return true; }
		return false;
	}
	if (what == "helden") { if (old) return false; step = Step::Wahl; versus = false; toPart(HeroPart::Volk); const HeroDef& h = heroDefs()[size_t(pick)]; now = {h.look, h.start, h.name}; clampHero(now.look); undo.clear(); redo.clear(); came = 0; ++rev; return true; }
	if (what == "teil") { HeroPart p; if (!partOf(v, p)) return false; if (p != part) toPart(p); ++rev; return true; }
	if (what == "vergleich") { versus = v == "1"; ++rev; return true; }
	if (what == "zurueck" || what == "vor") { auto &a = what == "vor" ? redo : undo, &b = what == "vor" ? undo : redo; if (a.empty()) return false; b.push_back(now); now = a.back(); a.pop_back(); dragKey.clear(); versus = false; ++rev; return true; }
	if (what == "wuerfel") { HeroPart p = HeroPart::Count; if (!v.empty() && !partOf(v, p)) return false; keep({}); versus = false; if (p == HeroPart::Count) { now.look = heroDice(roll()); now.name = heroName(roll(), now.look.body[Shape8::Geschlecht], now.look.body.folk); } else if (p == HeroPart::Name) now.name = heroName(roll(), now.look.body[Shape8::Geschlecht], now.look.body.folk); else dicePart(now.look, p, roll()); ++rev; return true; }
	if (what == "name") { const std::string n = cleanName(v, ""); if (n == now.name) return true; keep("name"); now.name = n; ++rev; return true; }
	if (what == "setz") { const size_t e = v.find('='); if (e == std::string::npos || v.size() > 80) return false; const std::string k = v.substr(0, e); const HeroDraft was = now; if (!put(k, v.substr(e + 1))) { now = was; return false; } clampHero(now.look); const uint64_t a = stampOf(was), b = stampOf(now); versus = false; if (a == b) return true; const HeroDraft neu = now; now = was; keep(k); now = neu; ++rev; return true; }
	if (what == "fertig") { end = End::Take; return true; } if (what == "spaeter") { if (!old) return false; end = End::Later; return true; }
	return false;
}

void HeroStudio::tick(float dt, bool calm) {
	time += dt; dragT += dt; came += dt; const float k = calm ? 1e3f : 1.f; turnS = damp(turnS, turn, 11 * k, dt); closeS = damp(closeS, close, 5.5f * k, dt); tallS = damp(tallS, heroTall(shown().look.body), 6 * k, dt); const V2 m = (lo + hi) * .5f, r = hi - lo; const float a = 1 - std::exp(-7.f * k * dt); mid = mid + (m - mid) * a; room = room + (r - room) * a;
}

CamState HeroStudio::view(float w, float h) const {
	const float aspect = w > 1 && h > 1 ? w / h : 16.f / 9.f, tall = tallS, n = smooth(0, 1, closeS); const bool line = step == Step::Wahl;
	const float zAt = mix(line ? tall * .56f : tall * .5f, tall * .905f, n), high = mix(line ? std::max(tall, 1.7f) * 1.14f : tall * 1.16f, .44f, n), wide = mix(line ? 1.9f : 1.05f, .40f, n); // Hoehe und Breite, die in den freien Teil passen muessen
	const float need = std::max(high / std::max(.15f, room.y), wide / std::max(.15f, room.x) / aspect); // sichtbare Hoehe auf Entfernung der Figur
	const float d = clampf(need / (2 * std::tan(rad(13.f))), .95f, 4.3f), half = need / (2 * d) * aspect / std::max(1.f, aspect * 9 / 16); // lange Brennweite, solange der Balkon reicht. fov gilt wie ueberall fuer die Breite bei 16 zu 9
	const float fov = 2 * std::atan(half) * 180.f / kPi; const V3 f = yawDir(facing()), right = rot(lookQuat(f * -1.f), {0, 1, 0}); // die Kamera schaut der Figur entgegen
	const V3 q = spot() + V3{0, 0, zAt + (mid.y - .5f) * need} - right * ((mid.x - .5f) * need * aspect); V3 eye = q + f * d + V3{0, 0, mix(line ? .62f : .10f, .015f, n)};
	const V3 mill = layout::kMill; eye.y = clampf(eye.y, mill.y - 5.70f, mill.y - 4.30f); eye.z = std::max(eye.z, mill.z + layout::kMillF2 + .32f); // weder durch die Wand noch durch den Boden, dafuer schwenkt sie
	const V3 it = spot() + V3{0, 0, zAt}; const float sx = (mid.x - .5f) * need * aspect / d, sz = (.5f - mid.y) * need / d; CamState c; c.p = eye; c.fov = fov; c.q = lookQuat(norm(it - eye));
	for (int i = 0; i < 6; ++i) { const V3 v = rot(c.q.inv(), it - eye); c.q = lookQuat(norm(rot(c.q, {1, v.y / v.x - sx, v.z / v.x - sz}))); } return c; // die Figur gehoert in die Mitte des freien Teils
}
} // namespace aether
