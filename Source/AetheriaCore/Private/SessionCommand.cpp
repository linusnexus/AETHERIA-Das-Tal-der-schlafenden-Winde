// Naht zu einer Oberflaeche ausserhalb des Kerns (HTML im Browser): Befehle hinein, Zustand als JSON heraus.
// Befehle sind alles, was keine Spielregel ist. Textform, damit HTML, Tests und Werkzeuge denselben Weg gehen. Handlungen im Spiel gehen als Order (give).
#include "Aether/Session.h"
#include <cstdlib>

namespace aether {
namespace {
struct PageName { const char* key; Page page; };
const PageName kPages[] = {{"", Page::None}, {"titel", Page::Title}, {"menue", Page::Menu}, {"tagebuch", Page::Journal}, {"einstellungen", Page::Options}, {"steuerung", Page::Keys}, {"sichern", Page::Save}, {"laden", Page::Load}, {"koop", Page::Coop}, {"muster", Page::Pattern}};
static_assert(std::size(kPages) == size_t(Page::Count));
std::vector<std::string> words(const std::string& t) { std::vector<std::string> w; size_t p = 0; while (p < t.size()) { const size_t q = std::min(t.find(' ', p), t.size()); if (q > p) w.push_back(t.substr(p, q - p)); p = q + 1; } return w; }
bool number(const std::string& t, float& v) { char* e = nullptr; v = std::strtof(t.c_str(), &e); return e != t.c_str() && *e == 0 && std::isfinite(v); }
struct Lines { // schreibt fortlaufend; Komma setzt sich selbst
	std::string s; bool first = true;
	void key(const char* k) { if (!first) s += ','; first = false; if (k) { s += '"'; s += k; s += "\":"; } }
	void open(const char* k, char c) { key(k); s += c; first = true; } void close(char c) { s += c; first = false; }
	void str(const char* k, const std::string& v) { key(k); s += '"'; for (char q : v) { if (q == '"' || q == '\\') { s += '\\'; s += q; } else if (q == '\n') s += "\\n"; else if (uint8_t(q) < 32) s += ' '; else s += q; } s += '"'; }
	void num(const char* k, double v) { key(k); char b[32]; std::snprintf(b, sizeof b, "%.4g", std::isfinite(v) ? v : 0.0); s += b; } void yes(const char* k, bool v) { key(k); s += v ? "true" : "false"; }
};
} // namespace

const char* pageKey(Page p) { return kPages[size_t(p) < size_t(Page::Count) ? size_t(p) : 0].key; }
bool pageOf(const std::string& key, Page& p) { for (const PageName& q : kPages) if (key == q.key) { p = q.page; return true; } return false; }

// Falsch: Befehl oder Wert unbekannt, nichts hat sich geaendert
bool Session::command(const std::string& name, const std::string& v) {
	const std::vector<std::string> w = words(v); auto ask = [&](HostReq::K k, const std::string& t = {}) { hud.req.push_back({k, t}); return true; }; auto slotOk = [&] { for (const char* k : kSlots) if (v == k) return true; return false; };
	if (name == "seite") { Page p; if (!pageOf(v, p) || (p == Page::Title) != title) return false; if (p == Page::None) { if (title) return false; while (hud.modal()) hud.close(); } else if (p != hud.page) hud.open(p); return true; }
	if (name == "zurueck") { if (!hud.modal() || hud.page == Page::Title) return false; hud.close(); return true; }
	if (name == "neu") return ask(HostReq::New); if (name == "titel") return title ? false : ask(HostReq::ToTitle); if (name == "ende") return ask(HostReq::Quit);
	if (name == "laden") return slotOk() && ask(HostReq::Load, v); if (name == "sichern") return !title && slotOk() && v != kSlots[0] && ask(HostReq::Save, v);
	if (name == "gastgeber") return ask(HostReq::Host); if (name == "verlassen") return ask(HostReq::Leave); if (name == "beitreten") { if (v.empty() || v.size() > 64) return false; hud.address = v; return ask(HostReq::Join, v); }
	if (name == "regler") { float x; if (w.size() != 2 || !number(w[1], x)) return false; for (const Options::Slider& q : Options::sliders()) if (w[0] == q.key) { o.*q.v = clampf(x, q.lo, q.hi); return ask(HostReq::Options); } return false; }
	if (name == "schalter") { if (w.size() != 2 || (w[1] != "0" && w[1] != "1")) return false; for (const Options::Toggle& q : Options::toggles()) if (w[0] == q.key) { o.*q.v = w[1] == "1"; return ask(HostReq::Options); } return false; }
	if (name == "taste") { if (w.size() < 2 || w.size() > 3 || w[1].size() != 1 || w[1][0] < '0' || w[1][0] > '2') return false; for (const Binding& b : o.keys) if (w[0] == b.key) { if (w.size() == 2 && w[1] == "0") return false; const std::string other = o.rebind(b.id, w[1][0] - '0', w.size() == 3 ? w[2] : std::string()); if (!other.empty()) hud.toast("Getauscht mit: " + other); return ask(HostReq::Options); } return false; }
	if (name == "tasten") { o.resetKeys(); return ask(HostReq::Options); } if (name == "belegen") { hud.capture = v == "1"; return true; }
	if (name == "name") { o.name = firstLetters(v, 24); return ask(HostReq::Options); }
	if (name == "aussen") { uint32_t bits = 0; for (const std::string& k : w) { Page p; if (k == "spiel") bits |= 1; else if (pageOf(k, p) && p != Page::None) bits |= 1u << int(p); else return false; } hud.outside = bits; return true; }
	if (name == "bauen") { if (title || hud.modal()) return false; hud.build = v == "1"; return true; }
	return false;
}

bool Session::give(const std::string& t) { Order q; if (title || !readOrder(t, q)) return false; apply(q); return true; }

std::string Session::uiFixed() const {
	Lines j; j.open(nullptr, '{');
	j.open("seiten", '['); for (const PageName& p : kPages) if (*p.key) j.str(nullptr, p.key); j.close(']');
	j.open("tasten", '['); for (const Binding& b : o.keys) { j.open(nullptr, '{'); j.str("id", b.key); j.str("name", b.name); j.str("a", b.a); j.str("b", b.b); j.str("pad", b.pad); j.str("zeigt", Options::keyLabel(b.a.empty() ? b.b : b.a)); j.str("zeigtPad", Options::keyLabel(b.pad)); j.num("wann", b.when); j.close('}'); } j.close(']');
	j.open("regler", '['); for (const Options::Slider& q : Options::sliders()) { j.open(nullptr, '{'); j.str("id", q.key); j.str("name", q.name); j.num("wert", double(o.*q.v)); j.num("von", double(q.lo)); j.num("bis", double(q.hi)); j.num("schritt", double(q.step)); j.close('}'); } j.close(']');
	j.open("schalter", '['); for (const Options::Toggle& q : Options::toggles()) { j.open(nullptr, '{'); j.str("id", q.key); j.str("name", q.name); j.yes("wert", o.*q.v); j.close('}'); } j.close(']');
	j.open("plaetze", '['); for (const SaveInfo& q : hud.saves) { j.open(nullptr, '{'); j.str("id", q.slot); j.str("name", q.name); j.str("text", q.text); j.yes("belegt", q.used); j.yes("ganz", q.ok); j.close('}'); } j.close(']');
	j.close('}'); return j.s;
}
std::string Session::uiFrame() const {
	Lines j; j.open(nullptr, '{'); const Player& P = g.players[size_t(local)]; const int lv = g.mod.rpg.level(g, local);
	j.str("seite", pageKey(hud.page)); j.yes("titel", title); j.num("schwarz", double(fade)); j.yes("bau", hud.build); j.num("zeilen", hud.lines()); j.str("handlung", hud.useId); j.yes("halten", hud.useHold); j.str("geraet", touch ? "finger" : pad ? "pad" : "tasten"); j.yes("text", hud.wantsText());
	j.num("licht", double(P.fight.light)); j.num("lichter", double(g.maxLight())); j.num("ausdauer", double(P.m.stamina)); j.num("glanz", double(P.fight.glow)); j.yes("waffe", g.armed(local)); j.num("stufe", lv); j.num("kraft", int(P.cast.sel)); j.str("kraftName", powerDef(P.cast.sel).name); j.num("stunde", double(g.hour));
	if (LockView v; lockView(g, P.lock, v)) { j.open("ziel", '{'); j.str("name", v.name); j.num("leben", double(v.hp)); j.num("stufe", v.level); j.yes("hueter", v.boss); j.yes("offen", v.bare); j.close('}'); }
	j.close('}'); return j.s;
}
} // namespace aether
