// Seite «weiter» und die staendige Anzeige: Stufe mit Erfahrung, Auftrag, Kompass und Ort stehen immer da, und jede verschlossene Tuer sagt, wie sie aufgeht
#include "desk.h"
#include "json_check.h"
#include "Aether/Karte.h"
#include "Aether/Layout.h"
#include "Aether/Region.h"
#include "Aether/Warden.h"
using namespace aether;

static JVal lies(const std::string& t, const char* wo) { JRead r(t); JVal v; CHECK(r.all(v), "%s: %s", wo, r.bad.c_str()); CHECK(t.find("nan") == std::string::npos && t.find("ß") == std::string::npos, "%s", wo); return v; }
static const JVal* zeile(const JVal& v, const std::string& id) { for (const char* g : {"jetzt", "stark", "zu"}) for (const JVal& q : v[g].a) if (q["id"].s == id) return &q; return nullptr; }

TEST(weiter_anzeige, "Wie weiter: Auftrag, Kompass, Stufe mit Erfahrung und der Ort stehen ohne einen Tastendruck im Bild") {
	Desk d; d.play(layout::kSquare + V3{4, 0, 0}, 0, 12); d.step(1); JVal v = lies(uiBild(*d.S), "Dorf"); CHECK(v.has("kompass") && !v["ziel"]["t"].s.empty() && !v["ziel"]["s"].s.empty()); CHECK(v["ich"]["st"].i() == 1 && v["ich"].has("xpd") && v["ich"]["xpn"].i() > 0); CHECK(v["wo"]["d"].s == "Lärchenfall" && !v["wo"]["l"].s.empty(), "%s, %s", v["wo"]["d"].s.c_str(), v["wo"]["l"].s.c_str());
	for (int i = 0; i < 40; ++i) d.step(1); v = lies(uiBild(*d.S), "spaeter"); CHECK(v.has("kompass"), "nach 40 Sekunden weg"); size_t ziel = 0; for (const JVal& q : v["punkte"].a) ziel += q["a"].s == "ziel"; CHECK(ziel == 1, "%zu Zeichen am Ziel", ziel);
	uiBefehl(*d.S, "kompass", ""); d.step(1); CHECK(!lies(uiBild(*d.S), "aus").has("kompass"), "K blendet ihn nicht aus");
	d.f().set("tor.nebel", 1); d.to({-435, 352, d.g().world.ground({-435, 352, 200})}, 0); d.step(1); v = lies(uiBild(*d.S), "Heimholz"); CHECK(v["wo"]["d"].s == "Heimholz" && v["wo"]["l"].s == regions()[size_t(Land::Nebel)].name, "%s, %s", v["wo"]["d"].s.c_str(), v["wo"]["l"].s.c_str());
}
TEST(weiter_seite, "Wie weiter: am Anfang Auftrag, erste Waffe, Stufe und jede verschlossene Gegend mit ihrem Schlüssel, die Marke führt hin") {
	Desk d; d.play(layout::kSquare + V3{4, 0, 0}, 0, 12); d.step(1); JVal v = lies(uiSeite(*d.S, "weiter"), "Anfang"); CHECK(zeile(v, "ziel") && zeile(v, "waffe") && zeile(v, "stufe") && zeile(v, "kunst")); int hueter = 0; for (const JVal& q : v["stark"].a) if (q["id"].s.rfind("h.", 0) == 0) { ++hueter; CHECK(q["st"].i() > 0 && !q["s"].s.empty() && q["stark"].b == (q["st"].i() > 5), "%s", q["t"].s.c_str()); } CHECK(hueter >= 1);
	int zu = 0; for (int r = 0; r < kRegions; ++r) { const JVal* q = zeile(v, std::string("l.") + regions()[size_t(r)].id); CHECK((q != nullptr) == !regionOpen(d.f(), r), "%s", regions()[size_t(r)].name); if (q) { ++zu; CHECK(!(*q)["s"].s.empty() && (*q)["bis"].i() >= (*q)["st"].i(), "%s sagt nicht, wie", regions()[size_t(r)].name); } } CHECK(zu > 3 && v["offen"].i() + zu == int(kRegions), "%d zu", zu);
	const JVal* w = zeile(v, "waffe"); if (!w) return; CHECK(uiAuftrag(*d.S, (*w)["tun"].s)); d.step(1); const MapMark m = mapMark(d.g(), d.S->local); CHECK(m.on && distXY(m.p, bladeRack(0).p) < 1.5f, "Marke liegt falsch"); CHECK(lies(uiBild(*d.S), "Marke").has("marke"));
	d.f().set("p." + d.g().players[size_t(d.S->local)].id + ".klinge", 1); d.step(1); v = lies(uiSeite(*d.S, "weiter"), "mit Klinge"); CHECK(!zeile(v, "waffe") && zeile(v, "stufe"));
}
