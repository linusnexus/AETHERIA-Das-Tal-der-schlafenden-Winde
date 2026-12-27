#include "Aether/HudData.h"
// Zielerfassung, Tasten der Browserfassung, Optionen aelterer Fassungen, Befehle der Oberflaeche
#include "Aether/Larder.h"
#include "Aether/Lock.h"
#include "Aether/Pelt.h"
#include "desk.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace {
const V3 kFeldplatz{46, -13, 0}; // offene Wiese suedlich des Bachwegs
V3 ground(const Game& g, float x, float y) { return {x, y, g.world.terrain.height(x, y)}; }
struct Feld : Desk {
	Feld() { play(ground(g(), kFeldplatz.x, kFeldplatz.y), 0, 22); g().peaceful = false; g().mobs.clear(); g().mobT = 1e6f; f().set("p." + g().players[0].id + ".klinge", 1); f().set("nacht.hinweis", 1); step(20); }
	Mob* put(MobKind k, float d, float a) { const V3 p = m().p + yawDir(S->s.cam.yaw + a) * d; Mob* b = g().spawnMob(k, ground(g(), p.x, p.y)); if (b) { b->st = MobSt::Chase; b->cool = 1e6f; } return b; }
	void freeze() { for (Mob& b : g().mobs) { b.cool = 1e6f; b.v = {}; } }
	Lock& lock() { return g().players[0].lock; }
};
}

TEST(ziel_fassen, "Zielerfassung: T fasst, was der Blickmitte am naechsten liegt, haelt es und laesst mit T wieder los") {
	Feld d; const Mob* links = d.put(MobKind::Soot, 8, .5f); const uint16_t a = links ? links->id : 0; const Mob* vorn = d.put(MobKind::Stone, 9, .04f); const uint16_t b = vorn ? vorn->id : 0; CHECK(a && b && a != b, "keine Wesen"); d.freeze(); d.tap("T");
	CHECK(d.lock().on() && d.lock().kind == FoeKind::Mob && d.lock().id == b, "gefasst %d, soll %d", int(d.lock().id), int(b)); LockView v; CHECK(lockView(d.g(), d.lock(), v) && v.h > .5f && v.name[0], "keine Angaben zum Ziel");
	d.step(50); CHECK(d.lock().on(), "nicht gehalten"); d.tap("T"); CHECK(!d.lock().on(), "zweites T laesst nicht los");
}
TEST(ziel_blick, "Zielerfassung: die Kamera fuehrt das Ziel ins Bild und haelt es beim Umkreisen") {
	Feld d; const Mob* b = d.put(MobKind::Stone, 7, .55f); CHECK(b, "kein Wesen"); if (!b) return; const uint16_t id = b->id; d.freeze(); d.tap("T"); CHECK(d.lock().id == id && d.lock().on(), "nicht gefasst"); auto off = [&] { LockView v; if (!lockView(d.g(), d.lock(), v)) return 9.f; return std::fabs(wrapPi(yawOf(flat(v.aim - d.S->s.cam.out.p)) - d.S->s.cam.yaw)); };
	d.step(60); CHECK(off() < .2f, "Ziel %.2f rad neben der Bildmitte", double(off())); d.hold("D"); float worst = 0; const V3 p0 = d.m().p; for (int i = 0; i < 90; ++i) { d.freeze(); d.step(); if (i > 20) worst = std::max(worst, off()); } d.let("D"); CHECK(dist(d.m().p, p0) > 2.f, "umkreist nicht"); CHECK(d.lock().on() && worst < .45f, "verliert das Ziel beim Umkreisen: %.2f rad", double(worst));
}
TEST(ziel_zweikampf, "Kamera: ein Gegner von der Groesse der Figur steht neben ihr im Bild, nie hinter ihrem Ruecken") {
	Feld d; int who = -1; for (size_t i = 0; i < wardenDefs().size(); ++i) if (std::string("doppel") == wardenDefs()[i].id) who = int(i); CHECK(who >= 0 && wardenKit(who)->h < 3, "kein kleiner Hueter"); if (who < 0) return; const V3 q = d.m().p + yawDir(d.S->s.cam.yaw) * 9.f; WardenFight* w = d.g().mod.hueter.start(d.g(), who, 1, ground(d.g(), q.x, q.y), 24); CHECK(w, "kein Kampf"); if (!w) return;
	for (const char* wie : {"frei", "gefasst"}) { if (wie[0] == 'g') { d.tap("T"); CHECK(d.lock().on(), "nicht gefasst"); } for (int i = 0; i < 200; ++i) { for (WardenFight& f : d.g().mod.hueter.fights) { f.st = WSt::Idle; f.rest = 9; f.v = {}; f.p = f.home; } d.step(); }
		const CamState& c = d.S->s.cam.out; const V3 a = d.m().p - c.p, b = d.g().mod.hueter.fights[0].p - c.p; const float weit = std::fabs(wrapPi(yawOf(flat(a)) - yawOf(flat(b)))), breit = .33f / len(flat(a)) + .25f / len(flat(b)); CHECK(weit > breit, "%s: verdeckt, %.3f rad Abstand, noetig %.3f", wie, double(weit), double(breit)); CHECK(std::fabs(wrapPi(yawOf(flat(b)) - d.S->s.cam.yaw)) < .3f, "%s: Gegner nicht im Bild", wie); }
}
TEST(ziel_wechsel, "Zielerfassung: rascher Zug mit der Maus springt zum Nachbarn, faellt das Ziel, uebernimmt der naechste") {
	Feld d; const Mob* a = d.put(MobKind::Stone, 8, 0); const uint16_t ia = a ? a->id : 0; const Mob* b = d.put(MobKind::Stone, 8, .7f); const uint16_t ib = b ? b->id : 0; d.freeze(); d.tap("T"); CHECK(d.lock().id == ia, "falsches Ziel"); d.step(30);
	auto flick = [&](float x) { d.freeze(); d.in.mouse = {x, 0}; d.step(); d.in.mouse = {x, 0}; d.step(); d.step(30); }; flick(-70); const bool links = d.lock().id == ib; if (!links) flick(70); CHECK(d.lock().id == ib, "kein Wechsel (%d)", int(d.lock().id)); flick(links ? 70 : -70); CHECK(d.lock().id == ia, "kein Wechsel zurueck");
	for (size_t i = 0; i < d.g().mobs.size(); ++i) if (d.g().mobs[i].id == ia) { d.g().mobs.erase(d.g().mobs.begin() + long(i)); break; } d.step(3); CHECK(d.lock().on() && d.lock().id == ib, "naechster uebernimmt nicht"); d.g().mobs.clear(); d.step(3); CHECK(!d.lock().on(), "haelt ins Leere");
}
TEST(ziel_grenzen, "Zielerfassung: Kegel 40 Grad, 26 m weit, laesst bei 32 m los") {
	Feld d; d.put(MobKind::Stone, 9, 1.3f); d.freeze(); d.tap("T"); CHECK(!d.lock().on(), "fasst ausserhalb des Kegels"); d.g().mobs.clear(); Mob* b = d.put(MobKind::Stone, 10, 0); if (!b) { CHECK(false, "kein Wesen"); return; } d.freeze(); d.tap("T"); CHECK(d.lock().on(), "fasst nicht");
	const V3 p = d.m().p; auto weg = [&](float r) { Mob& q = d.g().mobs[0]; q.p = p + V3{r, 0, 0}; q.p.z = p.z + 1.5f; q.v = {}; }; weg(29); bool on = lockTick(d.g(), 0, .01f, p + V3{0, 0, 1.6f}, {1, 0, 0}); CHECK(on, "laesst schon bei 29 m los"); weg(35); on = lockTick(d.g(), 0, .01f, p + V3{0, 0, 1.6f}, {1, 0, 0}); CHECK(!on, "haelt noch bei 35 m");
}
TEST(tasten_ein_bild, "Eingabe: Druecken und Loslassen im selben Bild zaehlt trotzdem") {
	Feld d; d.S->g.peaceful = true; d.in.press = {"SpaceBar"}; d.in.release = {"SpaceBar"}; bool up = false; const float z = d.m().p.z; for (int i = 0; i < 12; ++i) { d.step(); up |= d.m().p.z > z + .1f; } CHECK(up, "Sprung verloren"); d.step(60);
	const auto strikes = [&] { return d.g().players[0].fight.cur != Strike::None || d.g().players[0].fight.idle < 1; }; CHECK(!strikes(), "schlaegt schon"); d.in.press = {"LeftMouseButton"}; d.in.release = {"LeftMouseButton"}; bool hit = false; for (int i = 0; i < 20; ++i) { d.step(); hit |= strikes(); } CHECK(hit, "Hieb verloren");
}
TEST(tasten_menueklick, "Eingabe: ein Klick, der ein Menue schliesst, schlaegt danach nicht zu") {
	Feld d; d.tap("Escape"); CHECK(d.hud().modal(), "kein Menue"); d.in.press = {"LeftMouseButton"}; d.step(); d.S->command("seite", ""); d.step(2); d.hud().close(); d.step(12); CHECK(!d.hud().modal(), "Menue noch offen"); CHECK(d.g().players[0].fight.cur == Strike::None && d.g().players[0].fight.charge <= 0, "gehaltene Taste aus dem Menue schlaegt"); d.let("LeftMouseButton");
}
TEST(tasten_finger, "Eingabe: Fingerknoepfe wirken unabhaengig von der Tastenbelegung") {
	Feld d; d.S->o.rebind(Do::Jump, 0, "J"); d.S->o.rebind(Do::Strike, 0, "K"); d.in.touch = true; const float z = d.m().p.z; d.in.press = {"Finger_springen"}; bool up = false; for (int i = 0; i < 12; ++i) { d.step(); up |= d.m().p.z > z + .1f; } d.let("Finger_springen"); CHECK(up, "Sprungknopf wirkt nicht"); d.step(60);
	d.in.press = {"Finger_hieb"}; d.in.release = {"Finger_hieb"}; bool hit = false; for (int i = 0; i < 20; ++i) { d.step(); hit |= d.g().players[0].fight.cur != Strike::None; } CHECK(hit, "Hiebknopf wirkt nicht"); d.step(60); d.put(MobKind::Stone, 7, 0); d.freeze(); d.tap("Finger_ziel"); CHECK(d.lock().on(), "Zielknopf wirkt nicht"); d.tap("Finger_pause"); CHECK(d.hud().modal(), "Menueknopf wirkt nicht");
}
TEST(optionen_alt, "Optionen: eine Datei von frueher behaelt ihre Tasten und bekommt die Zieltaste dazu") {
	Options a; a.rebind(Do::Forward, 0, "Up"); a.rebind(Do::Glide, 0, "T"); std::string t = a.save(); { std::string u; size_t i = 0; while (i < t.size()) { const size_t e = t.find('\n', i); const std::string z = t.substr(i, e - i); if (z.rfind("t ziel", 0) != 0) u += z + "\n"; i = e + 1; } t = u; }
	Options b; CHECK(b.load(t), "laesst sich nicht laden"); CHECK(b.bind(Do::Forward).a == "Up", "Vorwaerts: %s", b.bind(Do::Forward).a.c_str()); CHECK(b.bind(Do::Glide).a == "T", "alte Belegung von T verloren: %s", b.bind(Do::Glide).a.c_str()); const Binding& z = b.bind(Do::Lock); CHECK(z.a != "T", "T doppelt belegt"); CHECK(!z.a.empty() || !z.b.empty() || !z.pad.empty(), "Zielerfassung ohne Taste");
	Options c; CHECK(c.bind(Do::Lock).a == "T" && c.bind(Do::Strike).a == "LeftMouseButton" && c.bind(Do::Heavy).a == "R" && c.bind(Do::Block).a == "RightMouseButton" && c.bind(Do::Swap).a == "X", "Vorgaben"); CHECK(c.bind(Do::Skill1).a == "One" && c.bind(Do::Skill2).a == "Two" && c.bind(Do::Wave).a == "Three", "1 2 3");
	for (const Binding& k : c.keys) for (const std::string* s : {&k.a, &k.b}) CHECK(s->find("Control") == std::string::npos, "%s liegt auf Strg", k.key);
}
TEST(befehle_oberflaeche, "Oberflaeche: Befehle und Angaben fuer eine HTML-Oberflaeche") {
	Feld d; CHECK(d.S->command("seite", "einstellungen") || d.S->command("seite", "optionen"), "Seite oeffnen"); d.step(2); CHECK(d.hud().modal() && d.S->wantsCursor(), "keine Seite"); CHECK(d.S->command("regler", "musik 0.25") && std::fabs(d.S->o.music - .25f) < 1e-3f, "Regler"); d.step(2); CHECK(d.disk.count("optionen") && d.disk["optionen"].find("musik 0.25") != std::string::npos, "nicht gesichert");
	CHECK(!d.S->command("regler", "musik viel") && !d.S->command("regler", "nichts 1") && !d.S->command("unsinn", ""), "nimmt Unsinn an"); CHECK(d.S->command("zurueck", ""), "zurueck"); d.step(2); CHECK(!d.hud().modal(), "Seite noch offen"); CHECK(d.S->command("sichern", "platz2"), "sichern"); d.step(3); CHECK(d.disk.count("platz2") && d.disk["platz2"].rfind("AETHERIA 1", 0) == 0, "kein Spielstand"); CHECK(!d.S->command("sichern", "auto") && !d.S->command("sichern", "../x"), "falscher Platz");
	for (const std::string& t : {uiFest(*d.S), uiBild(*d.S)}) { int depth = 0; bool str = false, bad = t.empty() || t[0] != '{'; for (size_t i = 0; i < t.size(); ++i) { const char c = t[i]; if (str) { if (c == '\\') ++i; else if (c == '"') str = false; else if (static_cast<unsigned char>(c) < 32) bad = true; } else if (c == '"') str = true; else if (c == '{' || c == '[') ++depth; else if (c == '}' || c == ']') bad |= --depth < 0; } CHECK(!bad && !str && depth == 0, "kein JSON: %.80s", t.c_str()); }
}
TEST(anzeige_einmal, "Anzeige draussen: jede Meldung steht genau an einem Ort, im Spiel dort, im Menue hier") {
	Feld d; Hud& h = d.S->hud; auto hat = [](const std::string& t, const char* w) { return t.find(w) != std::string::npos; }; auto malt = [&](const char* w) { for (const UiCmd& c : h.ui.cmd) if (hat(c.text, w)) return true; return false; };
	h.outside = 1; uiBild(*d.S); h.toast("Probe eins."); d.step(2); std::string t = uiBild(*d.S); CHECK(hat(t, "Probe eins."), "die Oberflaeche draussen erfaehrt nichts"); CHECK(!malt("Probe eins."), "der Kern malt mit"); CHECK(!hat(uiBild(*d.S), "Probe eins."), "kommt zweimal");
	d.g().emit(EvKind::Toast, -1, {}, "Probe zwei."); d.step(2); t = uiBild(*d.S); const size_t a = t.find("Probe zwei."); CHECK(a != std::string::npos && t.find("Probe zwei.", a + 1) == std::string::npos, "Ereignis fehlt oder kommt doppelt");
	h.open(Page::Menu); d.step(2); CHECK(!malt("Probe zwei."), "alte Meldung steht im Menue noch einmal"); h.toast("Probe drei."); d.step(2); CHECK(malt("Probe drei."), "im Menue des Kerns fehlt die Meldung");
}
TEST(vorrat_koerper, "Vorrat: jedes Stueck laesst sich einzeln und mehrfach bauen") {
	CHECK(larderParts() >= 10, "nur %d Stuecke", larderParts()); for (int k = 0; k < larderParts(); ++k) { larderPart(k); CHECK(larderName(k)[0], "ohne Namen"); CHECK(larderSkin(k)[0], "%s ohne Haut", larderName(k)); for (int j = 0; j < k; ++j) CHECK(std::string(larderName(j)) != larderName(k), "doppelt: %s", larderName(k)); } larderPart(-1); larderPart(999);
}
TEST(welt_in_teilen, "Welt: in Teilen gebaut ist sie dieselbe wie am Stueck") {
	World a, b; a.build(false); for (int i = 0; i < World::kParts; ++i) b.buildPart(i, false); b.build(false); CHECK(a.col.count() == b.col.count() && a.geos.size() == b.geos.size() && a.chunks.size() == b.chunks.size() && a.lights.size() == b.lights.size() && a.inst.size() == b.inst.size() && a.nav.n.size() == b.nav.n.size(), "verschieden");
	size_t bad = 0; for (size_t i = 0; i < std::min(a.geos.size(), b.geos.size()); ++i) for (size_t m = 0; m < size_t(Mat::Count); ++m) if (a.geos[i].m[m].v.size() != b.geos[i].m[m].v.size() || a.geos[i].m[m].i != b.geos[i].m[m].i) ++bad; CHECK(!bad, "%zu Netze verschieden", bad);
}
TEST(vorrat_haut, "Vorrat: eine gepackte Haut ist nach dem Oeffnen dieselbe, eine geaenderte findet nichts") {
	Anatomy a; a.joint = {{0, 0, .5f}, {.4f, 0, .6f}, {.8f, 0, .7f}}; a.m = {{0, {0, 0, .5f}, {.4f, 0, .6f}, .14f, .12f}, {1, {.4f, 0, .6f}, {.8f, 0, .7f}, .12f, .07f}, {2, {.8f, 0, .7f}, {.95f, 0, .66f}, .08f, .04f}}; a.cell = .02f; a.fine = .012f; a.fineLo = {.6f, -.2f, .5f}; a.fineHi = {1, .2f, .9f}; a.tufts = 400;
	a.paint = [](const PeltSpot& s) { return Col{.3f + .2f * s.n.z, .1f, .02f, 1}; }; a.groom = [](const PeltSpot&) { PeltLook g; g.len = .03f; return g; };
	peltDrop(); peltKeep(true); const Pelt p = growPelt(a); peltKeep(false); const std::string t = peltFile(); peltDrop(); CHECK(p.lod[0].v.size() > 200 && !p.tufts.empty(), "keine Haut gewachsen"); CHECK(peltOpen(reinterpret_cast<const uint8_t*>(t.data()), t.size()) == 1, "Datei laesst sich nicht oeffnen");
	Pelt q; CHECK(peltAsk(a, q), "nicht gefunden"); CHECK(q.lod[0].i == p.lod[0].i && q.lod[1].i == p.lod[1].i && q.lod[2].i == p.lod[2].i && q.lod[0].v.size() == p.lod[0].v.size() && q.tufts.size() == p.tufts.size() && q.joint.size() == 3 && q.m.size() == 3, "anderer Aufbau"); float dp = 0, dn = 0, dc = 0, dw = 0, dt = 0;
	for (size_t i = 0; i < std::min(p.lod[0].v.size(), q.lod[0].v.size()); ++i) { const PeltV &x = p.lod[0].v[i], &y = q.lod[0].v[i]; dp = std::max(dp, dist(x.p, y.p)); dn = std::max(dn, dist(norm(x.n), y.n)); dc = std::max({dc, std::fabs(x.c.r - y.c.r), std::fabs(x.c.g - y.c.g)}); for (int k = 0; k < 4; ++k) dw = std::max(dw, x.b.b[k] == y.b.b[k] || x.b.w[k] < .01f ? std::fabs(x.b.w[k] - y.b.w[k]) : 9.f); } for (size_t i = 0; i < std::min(p.tufts.size(), q.tufts.size()); ++i) dt = std::max({dt, dist(p.tufts[i].p, q.tufts[i].p), std::fabs(p.tufts[i].len - q.tufts[i].len), p.tufts[i].seed == q.tufts[i].seed ? 0.f : 9.f});
	CHECK(dp < 1e-4f && dn < .02f && dc < .01f && dw < .02f && dt < 1e-3f, "Abweichung: Ort %.5f, Normale %.3f, Farbe %.4f, Gewicht %.3f, Haar %.4f", double(dp), double(dn), double(dc), double(dw), double(dt));
	a.m[1].ra += .001f; CHECK(!peltAsk(a, q), "anderer Bau, alte Haut"); a.m[1].ra -= .001f; a.paint = [](const PeltSpot&) { return Col{1, 0, 0, 1}; }; CHECK(!peltAsk(a, q), "andere Farbe, alte Haut"); CHECK(!peltOpen(reinterpret_cast<const uint8_t*>(t.data()), t.size() / 2), "halbe Datei angenommen"); peltDrop();
}
TEST(gespraech_kamera, "Kamera: im Gespraech steht das Gegenueber frei im Bild, nicht hinter dem eigenen Ruecken; die Maus hat Vorrang") {
	Desk d; d.play(ground(d.g(), kFeldplatz.x, kFeldplatz.y)); int gut = 0, alle = 0; std::string schlecht;
	const int yuna = d.g().npcIndex("Yuna"); CHECK(yuna >= 0, "Yuna fehlt"); if (yuna < 0) return;
	for (int n : {yuna, yuna ? 0 : 1, 6}) for (float w : {0.f, 1.7f, -2.2f}) { const std::string wer = d.g().npcs[size_t(n)].name; Npc& N = d.g().npcs[size_t(n)]; const V3 p = ground(d.g(), kFeldplatz.x, kFeldplatz.y); d.to(p, w); const V3 q = p + yawDir(w) * 1.4f; auto halt = [&] { N.m.teleport(ground(d.g(), q.x, q.y), wrapPi(w + kPi)); N.talk = 9; }; halt();
		d.g().emit(EvKind::Dialog, -1, N.m.p, wer, "Hör zu."); for (int i = 0; i < 240; ++i) { halt(); d.step(); } if (!d.hud().lines()) { schlecht += " " + wer + " schweigt"; ++alle; continue; }
		const CamState& c = d.S->s.cam.out; const V3 a = d.m().p - c.p, b = N.m.p - c.p; const float weit = std::fabs(wrapPi(yawOf(flat(a)) - yawOf(flat(b)))), breit = .33f / len(flat(a)) + .25f / len(flat(b)), mitte = std::fabs(wrapPi(yawOf(flat(b)) - d.S->s.cam.yaw)); ++alle; if (weit > breit && mitte < .30f) ++gut; else schlecht += " " + wer + " " + std::to_string(weit) + "/" + std::to_string(breit) + " Mitte " + std::to_string(mitte);
		while (d.hud().lines()) uiBefehl(*d.S, "rede", ""); d.step(5); CHECK(d.hud().partner(d.g(), 0) < 0, "Gespraech zu Ende, Kamera haelt fest"); }
	CHECK(alle >= 3 && gut == alle, "%d von %d frei:%s", gut, alle, schlecht.c_str());
	Npc& N = d.g().npcs[size_t(yuna)]; const V3 q = d.m().p + yawDir(d.m().yaw) * 1.4f; N.m.teleport(ground(d.g(), q.x, q.y), 0); d.g().emit(EvKind::Dialog, -1, N.m.p, "Yuna", "Schau."); d.step(120); const float vor = d.S->s.cam.yaw; for (int i = 0; i < 30; ++i) { d.in.mouse = {20, 0}; d.step(); } CHECK(std::fabs(wrapPi(d.S->s.cam.yaw - vor)) > .8f, "die Maus kommt nicht gegen die Kamera an");
}
TEST(gespraech_runde, "Kamera: in einer Runde bleibt der Blick ruhig, solange die sprechende Person schon frei zu sehen ist") {
	Desk d; const V3 p = ground(d.g(), kFeldplatz.x, kFeldplatz.y); d.play(p); d.to(p, 0); const int a = d.g().npcIndex("Yuna"), b = a ? 0 : 1; const std::string wer[2] = {d.g().npcs[size_t(a)].name, d.g().npcs[size_t(b)].name}; const V3 wo[2] = {p + V3{2.2f, .3f, 0}, p + V3{2.4f, 1.2f, 0}};
	auto halt = [&] { for (int k = 0; k < 2; ++k) { Npc& N = d.g().npcs[size_t(k ? b : a)]; N.m.teleport(ground(d.g(), wo[k].x, wo[k].y), kPi); N.talk = 9; } }; auto satz = [&](int k) { while (d.hud().lines()) uiBefehl(*d.S, "rede", ""); d.g().emit(EvKind::Dialog, -1, wo[k], wer[k], "Hm."); float weg = 0, y = d.S->s.cam.yaw; for (int i = 0; i < 180; ++i) { halt(); d.step(); weg += std::fabs(wrapPi(d.S->s.cam.yaw - y)); y = d.S->s.cam.yaw; } return weg; };
	halt(); satz(0); satz(1); float weg = 0; for (int i = 0; i < 6; ++i) weg += satz(i & 1); CHECK(weg < .6f, "schwenkt in sechs Saetzen %.2f rad hin und her", double(weg));
}
TEST(gespraech_tuer, "Kamera: im Gespraech vor einer Haustuer faehrt sie nicht rueckwaerts ins Haus") {
	Desk d; const Door* t = nullptr; for (const Door& q : d.g().world.doors) if (q.id == "wohnhaus.tuer") t = &q; CHECK(t, "Tuer fehlt"); if (!t) return; const V3 c = t->center; const V3 p = ground(d.g(), c.x, c.y - 1.5f); d.play(p, -kPi * .5f, 11); const int n = d.g().npcIndex("Yuna"); Npc& N = d.g().npcs[size_t(n)];
	const V3 q = ground(d.g(), c.x + .3f, c.y - 3.f); auto halt = [&] { N.m.teleport(q, kPi * .5f); N.talk = 9; }; halt(); d.g().emit(EvKind::Dialog, -1, q, "Yuna", "Komm herein."); float tief = -9; for (int i = 0; i < 240; ++i) { halt(); d.step(); if (i > 90) tief = std::max(tief, d.S->s.cam.out.p.y - c.y); } CHECK(tief < 0, "Kamera %.2f m im Haus", double(tief)); CHECK(!d.S->s.cam.hideLocal, "zu dicht am Kopf");
}
TEST(gespraech_zugewandt, "Gespraech: wer angesprochen wird, dreht sich um, auch bei der Arbeit, im Haus und unterwegs, und die eigene Figur dreht sich mit") {
	Desk d; int alle = 0, haus = 0, geht = 0; std::set<int> tat; const auto zu = [](const Xf& kopf, V3 z) { return std::fabs(wrapPi(yawOf(rot(kopf.q, {1, 0, 0})) - yawOf(z - kopf.p))); };
	for (float h : {6.6f, 8.f, 10.5f, 16.2f, 18.3f}) { d.play(layout::kSquare + V3{0, 0, .3f}, 0, h); d.g().skipTo(h); for (int k = 0; k < 40; ++k) d.step(5);
		for (size_t i = 0; i < d.g().npcs.size(); ++i) { const Npc& N = d.g().npcs[i]; if (!d.g().npcHere(N) || N.act == Act::Sleep || realmAt(N.m.p) != Realm::Valley) continue; if (h != 10.5f && N.folk() >= 0) continue; /* die Doerfer einmal, das Tal zu jeder Stunde */
			bool steht = false; for (int s = 0; s < 6 && !steht; ++s) { const float w = N.m.yaw + kPi + (s % 2 ? 1.f : -1.f) * .8f * float((s + 1) / 2); const V3 v = yawDir(w); if (d.g().world.col.ray(N.m.p + V3{0, 0, 1}, v, 1.5f, true).hit) continue; const RayHit b = d.g().world.col.ray(N.m.p + v * 1.1f + V3{0, 0, 1}, {0, 0, -1}, 1.8f, true); if (!b.hit || b.n.z < .7f) continue; d.to(b.p, w); steht = true; } // hinter ihm, mit dem Ruecken zu ihm
			if (!steht || dist(d.m().p, N.m.p) > 2.2f || !d.m().grounded()) continue; const Act was = N.act; const bool lauf = !N.arrived; if (!d.g().use(0, "reden." + N.name)) continue; for (int k = 0; k < 100; ++k) d.step(); if (d.hud().partner(d.g(), 0) != int(i)) { while (d.hud().lines()) uiBefehl(*d.S, "rede", ""); continue; }
			++alle; haus += d.g().world.shelter(N.m.p + V3{0, 0, 1}) > .5f; geht += lauf; tat.insert(int(was)); const V3 e = d.m().p, p = N.m.p; const float ich = std::fabs(wrapPi(yawOf(p - e) - d.m().yaw)), er = std::fabs(wrapPi(yawOf(e - p) - N.m.yaw)); CHECK(ich < .75f, "%.1f Uhr, %s: die eigene Figur schaut um %.2f vorbei", double(h), N.name.c_str(), double(ich)); if (N.shown() == Act::Talk) CHECK(er < .4f, "%.1f Uhr, %s (Taetigkeit %d%s) dreht den Ruecken zu: %.2f", double(h), N.name.c_str(), int(was), lauf ? ", unterwegs" : "", double(er));
			const float ks = zu(d.S->s.np[i].j.head, e + V3{0, 0, 1.5f}), km = zu(d.S->s.pl[0].j.head, p + V3{0, 0, 1.5f}); CHECK(ks < std::max(.95f, er - 1.8f) /* wer sitzt, blickt nach hinten nur ueber die Schulter */, "%.1f Uhr, %s (Taetigkeit %d) blickt am Spieler vorbei: %.2f", double(h), N.name.c_str(), int(was), double(ks)); CHECK(km < .6f, "%.1f Uhr, %s: die eigene Figur blickt vorbei: %.2f", double(h), N.name.c_str(), double(km));
			while (d.hud().lines()) uiBefehl(*d.S, "rede", ""); d.step(3); } }
	printf("  %d Gespraeche, %d unter Dach, %d unterwegs, %zu Taetigkeiten\n", alle, haus, geht, tat.size()); CHECK(alle > 25 && haus > 6 && geht > 0 && tat.size() > 6, "zu wenig geprueft");
}
