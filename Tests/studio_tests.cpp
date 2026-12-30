// Baukasten: Befehle, Grenzen, Rueckgaengig, Kamera, Ablauf vom Titel bis ins Spiel, alte Staende genau einmal, Gaeste, Startwaffe und Werte
#include "Aether/HeroStage.h"
#include "Aether/HeroStudio.h"
#include "Aether/HudData.h"
#include "Aether/Layout.h"
#include "Aether/Session.h"
#include "json_check.h"
#include "spiel.h"
#include "test.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
using namespace aether;
namespace {
std::string slurp(const std::string& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
bool body() { if (!bodyReady()) { const std::string b = slurp(std::string(kRootDir) + "/Source/AetheriaCore/Data/koerper.bin"); loadBody(reinterpret_cast<const uint8_t*>(b.data()), b.size()); } return bodyReady(); }
struct Bare { Bare() { heroBare(true); } ~Bare() { heroBare(false); } };
uint64_t keyOf(HeroLook l) { if (wearDefs().empty()) for (HeroWear& w : l.wear) w = {}; return l.key(); } // ohne Kleider im Bau merkt sich ein Stand auch keine
JVal json(const std::string& t) { JVal v; JRead r(t); CHECK(r.all(v), "%s", r.bad.c_str()); return v; }
}

TEST(studio_mass, "Baukasten: niemand wächst durch den Türsturz") {
	CHECK(body()); for (int f = 0; f < int(Volk::Count); ++f) for (float s : {-1.f, 1.f}) { HeroLook l; l.body = volkLook(f, s); l.body[Shape8::Groesse] = 1; l.body[Shape8::Beine] = 1; l.body[Shape8::Hals] = 1; clampHero(l); const float hi = bodyFit(l.body)->height; l.body[Shape8::Groesse] = -1; l.body[Shape8::Beine] = -1; clampHero(l); CHECK(std::fabs(bodyFit(l.body)->height - heroTall(l.body)) < .035f, "%.3f statt %.3f", double(heroTall(l.body)), double(bodyFit(l.body)->height)); CHECK(hi < 2.08f, "%.2f", double(hi)); }
	for (const HeroDef& d : heroDefs()) { HeroLook l = d.look; clampHero(l); const float h = bodyFit(l.body)->height; CHECK(h < 2.06f && h > (l.body.folk == uint8_t(Volk::Zwerge) ? 1.25f : 1.4f), "%s %.2f", d.name, double(h)); }
}

TEST(studio_befehle, "Baukasten: Befehle setzen, begrenzen, nehmen zurück, Unsinn ändert nichts") {
	HeroStudio s; CHECK(!s.act("waehle", "1")); s.open(false, {}, 7); CHECK(s.on && s.step == HeroStudio::Step::Wahl && s.now.name == heroDefs()[0].name); CHECK(s.act("waehle", "3") && s.now.name == heroDefs()[3].name && s.now.start.arm == heroDefs()[3].start.arm); CHECK(!s.act("waehle", "9") && !s.act("waehle", "x") && !s.act("setz", "haut=1") && !s.act("fertig", ""), "in der Wahl gibt es noch nichts zu setzen");
	CHECK(s.act("nimm", "") && s.step == HeroStudio::Step::Bau && !s.canUndo()); const uint64_t a = s.now.look.key(); const float tall0 = s.now.look.body[Shape8::Groesse];
	CHECK(s.act("setz", "haar=locken") && s.now.look.hair == "locken" && s.canUndo()); CHECK(s.act("zurueck", "") && s.now.look.key() == a && s.canRedo() && !s.canUndo()); CHECK(s.act("vor", "") && s.now.look.hair == "locken"); CHECK(!s.act("vor", ""));
	for (int i = 0; i < 20; ++i) { s.act("setz", "form.groesse=" + std::to_string(float(i) * .01f)); s.tick(.05f); } CHECK(s.act("zurueck", "") && s.now.look.hair == "locken" && s.now.look.body[Shape8::Groesse] == tall0, "ein Zug am Regler ist ein Schritt"); CHECK(s.act("zurueck", "") && s.now.look.key() == a);
	const HeroDraft was = s.now; for (const char* q : {"haar=gibtsnicht", "form.unsinn=1", "form.groesse=nan", "form.groesse=", "haut=99", "haut=-1", "haut=1.5", "stoff=#zzzzzz", "stoff=rot", "volk=7", "hemd=krone", "wert.kraft=9", "wert.kraft=0", "waffe=Loeffel", "=", "haar", "motiv=17", "narbe.art=5", "bemalung.art=7"}) CHECK(!s.act("setz", q), "%s", q); CHECK(s.now.look.key() == was.look.key() && packStart(s.now.start) == packStart(was.start)); CHECK(!s.act("teil", "keller") && !s.act("licht", "disco") && !s.act("dreh", "inf") && !s.act("platz", "0 0 .1 1") && !s.act("platz", "0 0 1") && !s.act("tanz", "") && !s.act("spaeter", ""));
	CHECK(s.act("setz", "form.groesse=5") && s.now.look.body[Shape8::Groesse] <= 1 && heroTall(s.now.look.body) <= kHeroTall + .001f); CHECK(s.act("setz", "stoff=#c8402c") && hexOf(s.now.look[Dye::Stoff]) != 0xc8402cu, "Zinnober gehört den Schnüren"); CHECK(s.act("setz", "schnur=#c8402c") && hexOf(s.now.look[Dye::Schnur]) == 0xc8402cu);
	auto sum = [&] { int n = 0; for (uint8_t t : s.now.start.trait) n += t; return n; }; CHECK(sum() == kTraitSum); const std::string k0 = std::string("wert.") + traitDef(Trait::Light).id, k1 = std::string("wert.") + traitDef(Trait::Might).id; CHECK(!s.act("setz", k1 + "=3"), "mehr als zwölf gibt es nicht"); CHECK(s.act("setz", k0 + "=4") && s.act("setz", k1 + "=3") && sum() == kTraitSum);
	CHECK(s.act("name", "  Mara <b> See ") && s.now.name == "Mara b See", "«%s»", s.now.name.c_str()); for (const char* p : {"", "volk", "koerper", "gesicht", "haar", "farbe", "kleidung", "name"}) { CHECK(s.act("wuerfel", p), "%s", p); CHECK(s.canUndo()); HeroLook l = s.now.look; const uint64_t k = l.key(); clampHero(l); CHECK(l.key() == k, "%s ist nicht eingerastet", p); }
	const uint64_t neu = s.now.look.key(); CHECK(s.act("vergleich", "1") && s.shown().look.key() == a && s.now.look.key() == neu); s.act("vergleich", "0"); for (int i = 0; i < 200; ++i) s.act("wuerfel", ""); int n = 0; while (s.act("zurueck", "")) ++n; CHECK(n == 60, "%d Schritte", n);
	CHECK(s.act("helden", "") && s.step == HeroStudio::Step::Wahl && s.act("eigen", "") && s.now.start.held == 0 && !s.now.name.empty()); CHECK(s.act("fertig", "") && s.end == HeroStudio::End::Take && !s.act("zurueck", ""), "danach nimmt er nichts mehr an");
	Rng r(11); static const char* w[] = {"setz", "teil", "wuerfel", "zurueck", "vor", "platz", "dreh", "naehe", "name", "vergleich", "licht", "waehle", "nimm", "eigen", "helden"}; static const char al[] = "abcdefghijklmnopqrstuvwxyz0123456789.=-# \xc3\xff"; HeroStudio q; q.open(false, {}, 1); for (int i = 0; i < 20000; ++i) { std::string v; for (uint32_t k = r.next() % 24; k > 0; --k) v += al[r.next() % (sizeof al - 1)]; q.act(w[r.next() % std::size(w)], v); if (i % 7 == 0) q.tick(.02f); } HeroLook l = q.now.look; const uint64_t k = l.key(); clampHero(l); CHECK(l.key() == k);
}

TEST(studio_kamera, "Baukasten: die Figur steht im freien Teil des Bildes, am Rechner wie am Handy, und die Kamera bleibt über dem Balkon") {
	struct F { float w, h; const char* room; }; for (const F& f : {F{1920, 1080, "0.42 0.04 0.98 0.92"}, F{390, 844, "0.02 0.06 0.98 0.50"}, F{844, 390, "0.5 0.02 0.99 0.98"}, F{3440, 1440, "0.4 0.04 0.98 0.92"}, F{1024, 1366, "0.02 0.05 0.98 0.55"}}) for (int part = 0; part < 2; ++part) for (int hero = 0; hero < kHeroes; ++hero) {
		HeroStudio s; s.open(false, {}, 3); s.act("waehle", std::to_string(hero)); s.act("nimm", ""); s.act("platz", f.room); s.act("teil", part ? "gesicht" : "koerper"); for (int i = 0; i < 240; ++i) s.tick(1 / 60.f); const CamState c = s.view(f.w, f.h); const float tall = heroTall(s.now.look.body), t = std::tan(rad(viewFov(c.fov, f.w, f.h)) * .5f);
		auto at = [&](V3 p) { const V3 d = rot(c.q.inv(), p - c.p); CHECK(d.x > .2f); const float k = .5f / t / d.x; return V2{.5f + d.y * k, .5f - d.z * k * f.w / f.h}; }; const V2 lo = s.lo, hi = s.hi; const V3 o = HeroStudio::spot(); const V2 head = at(o + V3{0, 0, tall}), chin = at(o + V3{0, 0, tall * .87f}), foot = at(o);
		CHECK(head.x > lo.x && head.x < hi.x && head.y > lo.y - .005f && chin.y < hi.y, "%gx%g %s Teil %d: Scheitel %.2f %.2f", double(f.w), double(f.h), heroDefs()[size_t(hero)].name, part, double(head.x), double(head.y)); CHECK(std::fabs(head.x - (lo.x + hi.x) * .5f) < .04f); if (!part) { CHECK(foot.y < hi.y, "Füsse %.2f", double(foot.y)); CHECK((foot.y - head.y) > .72f * std::min(hi.y - lo.y, 1.4f * (hi.x - lo.x) * f.w / f.h), "zu klein: %.2f", double(foot.y - head.y)); } else CHECK(chin.y - head.y > .22f * std::min(hi.y - lo.y, (hi.x - lo.x) * f.w / f.h), "Gesicht zu klein: %.2f", double(chin.y - head.y));
		const V3 q = c.p - layout::kMill; CHECK(q.x < 4.2f && q.y < -4.15f && q.y > -5.82f && q.z > layout::kMillF2 + .25f, "Kamera %.2f %.2f %.2f", double(q.x), double(q.y), double(q.z)); }
}

TEST(studio_seite, "Baukasten: Zustand und Katalog sind gültiges JSON, jeder Schlüssel darin lässt sich setzen") {
	Session s; s.start(false, &fresh()); CHECK(uiSeite(s, "held") == "null"); s.hero.open(false, {}, 5); s.hero.act("nimm", ""); const JVal v = json(uiSeite(s, "held")), k = json(uiSeite(s, "heldkatalog")); CHECK(v["schritt"].s == "bau" && v["teil"].s == "volk" && v["w"]["volk"].i() == 0); CHECK(k["helden"].size() == size_t(kHeroes) && k["voelker"].size() == size_t(Volk::Count) && k["haken"].size() == size_t(Peg::Count) && k["waffen"].size() == size_t(Arm::Count) && k["werte"].size() == size_t(Trait::Count) && k["formen"].size() == shapeDefs().size()); for (const JVal& h : k["helden"].a) CHECK(h["aus"].s.size() > 60 && h["werte"].size() == 4);
	auto css = [](const std::string& t) { return t.size() == 7 && t[0] == '#'; }; int n = 0; for (const auto& q : v["w"].o) { if (q.first == "frei" || q.first == "motiv") continue; std::string t = q.second.k == JVal::Str ? q.second.s : std::to_string(q.second.n); if (q.first == "haut") continue; /* nur aus der Reihe des Volkes */ if (q.second.k == JVal::Num && q.second.n == std::floor(q.second.n)) t = std::to_string(int(q.second.n)); if (t.empty() || (wearDefs().empty() && k["haken"].size() && [&] { for (const JVal& p : k["haken"].a) if (p["id"].s == q.first) return true; return false; }())) continue; /* leerer Haken, oder noch keine Kleider im Bau */ if (q.second.k == JVal::Str && q.second.s[0] == '#') CHECK(css(t), "%s", t.c_str()); CHECK(s.hero.act("setz", q.first + "=" + t), "%s=%s", q.first.c_str(), t.c_str()); ++n; } CHECK(n > 70, "%d", n);
	for (const char* l : {"stoffe", "schnuere", "leder", "haarfarben"}) for (const JVal& c : k[l].a) CHECK(css(c.s), "%s", c.s.c_str()); for (const char* l : {"haare", "baerte", "brauen"}) for (const JVal& h : k[l].a) CHECK(!h["n"].s.empty()); for (const JVal& c : k["stoffe"].a) { CHECK(s.hero.act("setz", "stoff=" + c.s)); CHECK(hexOf(s.hero.now.look[Dye::Stoff]) == uint32_t(std::strtoul(c.s.c_str() + 1, nullptr, 16)), "%s ist nicht tragbar und gehört nicht in die Auswahl", c.s.c_str()); } for (const JVal& c : k["leder"].a) { s.hero.act("setz", "leder=" + c.s); CHECK(hexOf(s.hero.now.look[Dye::Leder]) == uint32_t(std::strtoul(c.s.c_str() + 1, nullptr, 16)), "%s", c.s.c_str()); }
	if (const char* p = std::getenv("HELD_AUS")) { std::ofstream o(p); s.hero.open(false, {}, 5); o << "{\"held\":" << uiSeite(s, "held") << ",\"heldkatalog\":" << uiSeite(s, "heldkatalog") << "}"; }
}

namespace {
struct Desk { // eine Sitzung mit Dateien und der Oberflaeche des Browsers
	std::unique_ptr<Session> S = std::make_unique<Session>(); std::map<std::string, std::string> disk; InputState in; Session& s = *S;
	explicit Desk(bool page = true) { S->files.read = [this](const std::string& n, std::string& t) { const auto i = disk.find(n); if (i == disk.end()) return false; t = i->second; return true; }; S->files.write = [this](const std::string& n, const std::string& t) { disk[n] = t; return true; }; S->start(false, &fresh()); if (page) uiBefehl(s, "aussen", "spiel titel menue laden sichern held"); step(30); }
	void step(int n = 1) { for (int i = 0; i < n; ++i) S->frame(1 / 60.f, in, 1280, 720); } int ui(const char* n, const std::string& w = "") { return uiBefehl(s, n, w); }
	const Player& me() const { return s.g.players[size_t(s.local)]; }
};
}

TEST(studio_ablauf, "Baukasten: neues Spiel führt durch Wahl und Bau in den Vorspann, mit Aussehen, Namen, Waffe und Werten") {
	Bare b; CHECK(body()); Desk d; CHECK(d.ui("neu")); d.step(60); CHECK(d.s.title && d.s.hero.on && d.s.hud.page == Page::Hero, "kein Baukasten"); CHECK(dist(d.s.s.cam.out.p, HeroStudio::spot()) < 6, "Kamera"); JVal v = json(uiSeite(d.s, "held")); CHECK(v["schritt"].s == "wahl");
	CHECK(d.ui("held.waehle", "4") && d.ui("held.nimm") && d.ui("held.setz", "haar=locken") && d.ui("held.name", "Mara See")); d.step(60); const uint64_t k = keyOf(d.s.hero.now.look); CHECK(d.ui("held.fertig")); d.step(3); CHECK(d.s.title, "erst hinter schwarzem Bild"); d.step(20); CHECK(!d.s.title && !d.s.hero.on && d.s.g.intro && d.s.hud.page == Page::None, "Vorspann");
	CHECK(keyOf(heroOf(d.s.g.f, d.s.userId)) == k, "Aussehen"); CHECK(d.s.g.doorWant[size_t(d.s.g.doorIndex("weberei.balkon"))] == 1, "die Balkontür steht zu Beginn offen wie immer"); CHECK(d.me().name == "Mara See" && d.s.o.name == "Mara See", "«%s» «%s»", d.me().name.c_str(), d.s.o.name.c_str()); const Pack* p = d.s.g.mod.tasche.pack(d.s.g, d.s.local); CHECK(p && p->all[0].arm() == heroDefs()[4].start.arm && d.s.g.mod.waffen.arm(d.s.g, d.s.local) == heroDefs()[4].start.arm, "Startwaffe"); for (size_t t = 0; t < size_t(Trait::Count); ++t) CHECK(heroEdge(d.s.g.f, d.s.userId, Trait(t)) == float(heroDefs()[4].start.trait[t]) - 3);
	d.step(500); CHECK(!d.s.g.intro); CHECK(d.s.save("platz1")); d.ui("titel"); d.step(60); CHECK(d.s.title && !d.s.hero.on); CHECK(d.ui("laden", "platz1")); d.step(60); CHECK(!d.s.title && !d.s.hero.on, "ein neuer Stand fragt nicht noch einmal"); CHECK(keyOf(heroOf(d.s.g.f, d.s.userId)) == k); CHECK(d.me().name == "Mara See", "«%s»", d.me().name.c_str());
	Options o; CHECK(o.load(d.s.o.save()) && o.hero == packHero(d.s.hero.now.look) && o.heroStart == packStart(d.s.hero.now.start), "Einstellungen merken sich den Helden");
	d.ui("titel"); d.step(60); d.ui("neu"); d.step(60); CHECK(d.s.hero.on); CHECK(d.ui("held.titel")); d.step(60); CHECK(d.s.title && !d.s.hero.on && d.s.hud.page == Page::Title && std::fabs(d.s.g.hour - 18.4f) < .1f, "zurück zum Titel"); d.ui("neu"); d.step(60); CHECK(d.s.hero.on && d.ui("seite", "titel")); d.step(5); CHECK(!d.s.hero.on && d.s.title && std::fabs(d.s.g.hour - 18.4f) < .1f, "Seite zu heisst zurück");
}

TEST(studio_rueckfall, "Baukasten: ohne Seite, Körper oder Kleider beginnt und lädt das Spiel wie bisher") {
	{ Bare b; CHECK(body()); Desk d(false); d.ui("neu"); d.step(60); CHECK(!d.s.title && !d.s.hero.on && d.s.g.intro && !heroKnown(d.s.g.f, d.s.userId)); }
	if (wearDefs().empty()) { Desk d; d.ui("neu"); d.step(60); CHECK(!d.s.title && !d.s.hero.on && d.s.g.intro); const Pack* p = d.s.g.mod.tasche.pack(d.s.g, d.s.local); CHECK(p && p->all[0].def == "arm.sword"); }
}

TEST(studio_alt, "Baukasten: alte Stände fragen genau einmal, behalten alles und sonst nichts Neues") {
	Bare b; CHECK(body()); int n = 0; for (const auto& e : std::filesystem::directory_iterator(std::string(kRootDir) + "/Tests/saves")) if (e.path().extension() == ".txt") {
		std::string t = slurp(e.path().string()), id; { std::istringstream in(t); std::string q; while (std::getline(in, q)) if (q.rfind("p ", 0) == 0) { id = q.substr(2, q.find(' ', 2) - 2); break; } } if (n++ > 1 && !std::getenv("ALLE")) continue; const std::string first = t; Desk d; d.s.userId = id; d.disk["platz2"] = t; CHECK(d.ui("laden", "platz2")); d.step(60); CHECK(d.s.hero.on && d.s.hero.old && d.s.hero.step == HeroStudio::Step::Bau && d.s.title, "%s", e.path().filename().c_str()); CHECK(d.disk["platz2"] == first, "vorher wird nichts geschrieben");
		CHECK(!d.ui("held.setz", "waffe=bow") && !d.ui("held.helden")); const bool later = n == 2; if (!later) { d.ui("held.setz", "haar=zopf"); d.ui("held.name", "Zoe"); } CHECK(d.ui(later ? "held.spaeter" : "held.fertig")); d.step(60); CHECK(!d.s.title && !d.s.hero.on && !d.s.g.intro && heroKnown(d.s.g.f, id), "%s", e.path().filename().c_str()); if (!later) CHECK(heroOf(d.s.g.f, id).hair == "zopf" && d.me().name == "Zoe");
		Game g = fresh(); CHECK(g.load(first)); for (const auto& q : g.f.v) CHECK(d.s.g.f.has(q.first) || q.second == 0, "%s fehlt", q.first.c_str()); CHECK(d.s.g.day == g.day && d.s.g.furn.size() == g.furn.size() && d.s.g.annexes.size() == g.annexes.size()); for (size_t k = 0; k < size_t(Trait::Count); ++k) CHECK(heroEdge(d.s.g.f, id, Trait(k)) == 0, "alte Figuren kämpfen wie bisher");
		d.ui("titel"); d.step(60); CHECK(d.ui("laden", "platz2")); d.step(60); CHECK(!d.s.title && !d.s.hero.on, "%s fragt ein zweites Mal", e.path().filename().c_str()); }
	CHECK(n >= 5, "%d", n);
}

TEST(studio_werte, "Baukasten: Startwerte wirken sanft, Mitte ist wie bisher; Aussehen von Gästen wird geprüft") {
	Game& g = fresh(); const int pl = 0; const std::string id = g.players[0].id; g.mod.rpg.settle(g, pl); Bite b; b.level = 5; const float deal = g.mod.rpg.deal(g, pl, 5), take = g.mod.rpg.take(g, pl, b); HeroStart s; heroKeep(g.f, id, heroDefs()[0].look, s); CHECK(g.mod.rpg.deal(g, pl, 5) == deal && g.mod.rpg.take(g, pl, b) == take); s.trait[size_t(Trait::Might)] = 6; s.trait[size_t(Trait::Light)] = 1; s.trait[size_t(Trait::Luck)] = 2; heroKeep(g.f, id, heroDefs()[0].look, s); CHECK(std::fabs(g.mod.rpg.deal(g, pl, 5) / deal - 1.09f) < .001f && std::fabs(g.mod.rpg.take(g, pl, b) / take - 1 / .94f) < .001f);
	Game& h = fresh(); const int gast = h.addPlayer("gast.x", "Gast"); h.players[size_t(gast)].used = true; HeroStart q{4, Arm::Staff, {2, 4, 3, 3}}; const HeroLook l = heroDefs()[3].look; HeroLook c = l; clampHero(c); Order o; o.k = Ord::Mod; o.s = "held.bild." + packHero(l); o.n = packStart(q); Order w; CHECK(readOrder(packOrder(o), w) && h.order(gast, w), "Auftrag"); CHECK(keyOf(heroOf(h.f, "gast.x")) == keyOf(c)); CHECK(!heroKnown(h.f, id)); CHECK(h.mod.waffen.arm(h, gast) == Arm::Staff && heroEdge(h.f, "gast.x", Trait::Light) == 1);
	q.arm = Arm::Bow; w.n = packStart(q); w.s = "held.bild." + packHero(heroDefs()[1].look); CHECK(h.order(gast, w) && h.mod.waffen.arm(h, gast) == Arm::Staff && heroOf(h.f, "gast.x").hair == heroDefs()[1].look.hair, "die Waffe wählt man nur einmal, das Aussehen darf sich ändern"); for (const char* bad : {"held.bild.", "held.bild.!!", "held.bild.AAAA", "held.waffe", "held."}) { w.s = bad; CHECK(!h.order(gast, w), "%s", bad); } w.s = "held.bild." + packHero(l); w.n = -1; CHECK(!h.order(gast, w)); h.authority = false; w.n = packStart(q); CHECK(!h.order(gast, w)); h.authority = true;
}

TEST(studio_szene, "Baukasten: neun Helden stehen auf dem Balkon, im Bau nur einer, Regler ziehen hungert den Bau nicht aus") {
	Bare b; CHECK(body()); Desk d; d.s.s.staged = true; d.ui("neu"); d.step(60); d.s.s.staged = true; auto count = [&] { std::set<uint32_t> who; for (const auto& q : d.s.s.stg.bodies) if (q.key >= 0x49000000u && q.key < 0x49001000u) who.insert((q.key - 0x49000000u) / 4); return who.size(); }; d.step(260); CHECK(count() == size_t(kHeroes), "%zu", count()); for (const auto& q : d.s.s.stg.bodies) CHECK(q.key < 0x48000000u || q.key >= 0x49000000u || q.key >= 0x48001000u, "die eigene Figur steht im Bild");
	d.ui("held.nimm"); d.step(60); CHECK(count() == 1, "%zu", count()); std::set<const void*> skins; for (int i = 0; i < 90; ++i) { d.ui("held.setz", "form.gewicht=" + std::to_string(float(i) / 100)); d.step(); for (const auto& q : d.s.s.stg.bodies) if (q.key == 0x49000040u) skins.insert(d.s.s.stg.skins[size_t(q.mesh)].m.get()); CHECK(count() == 1, "beim Ziehen verschwindet niemand"); } CHECK(skins.size() > 8, "nur %zu Zwischenschritte in anderthalb Sekunden", skins.size()); d.ui("held.titel"); d.step(60); CHECK(count() == 0);
}
