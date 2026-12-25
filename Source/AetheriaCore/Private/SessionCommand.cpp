// Befehle der Oberflaeche an die Sitzung: alles, was keine Spielregel ist. Textform, damit HTML, Tests und Werkzeuge denselben Weg gehen.
#include "Aether/Session.h"
#include <cstdlib>

namespace aether {
namespace {
struct PageName { const char* key; Page page; };
const PageName kPages[] = {{"", Page::None}, {"titel", Page::Title}, {"menue", Page::Menu}, {"tagebuch", Page::Journal}, {"einstellungen", Page::Options}, {"steuerung", Page::Keys}, {"sichern", Page::Save}, {"laden", Page::Load}, {"koop", Page::Coop}, {"muster", Page::Pattern}, {"karte", Page::Map}, {"tasche", Page::Bag}};
static_assert(std::size(kPages) == size_t(Page::Count));
std::vector<std::string> words(const std::string& t) { std::vector<std::string> w; size_t p = 0; while (p < t.size()) { const size_t q = std::min(t.find(' ', p), t.size()); if (q > p) w.push_back(t.substr(p, q - p)); p = q + 1; } return w; }
bool number(const std::string& t, float& v) { char* e = nullptr; v = std::strtof(t.c_str(), &e); return e != t.c_str() && *e == 0 && std::isfinite(v); }
} // namespace

const char* pageKey(Page p) { return kPages[size_t(p) < size_t(Page::Count) ? size_t(p) : 0].key; }
bool pageOf(const std::string& key, Page& p) { for (const PageName& q : kPages) if (key == q.key) { p = q.page; return true; } return false; }

// Falsch: Befehl oder Wert unbekannt, nichts hat sich geaendert
bool Session::command(const std::string& name, const std::string& v) {
	const std::vector<std::string> w = words(v); auto ask = [&](HostReq::K k, const std::string& t = {}) { hud.req.push_back({k, t}); return true; }; auto slotOk = [&] { for (const char* k : kSlots) if (v == k) return true; return false; };
	if (name == "seite") { Page p; if (!pageOf(v, p) || (p == Page::Title) != title) return false; if (p == Page::None) { if (title) return false; hud.shot.on = false; while (hud.modal()) hud.close(); } else if (p != hud.page) hud.open(p); return true; }
	if (name == "zurueck") { if (!hud.modal() || hud.page == Page::Title) return false; hud.close(); return true; }
	if (name == "neu") return ask(HostReq::New); if (name == "titel") return title ? false : ask(HostReq::ToTitle); if (name == "ende") return ask(HostReq::Quit);
	if (name == "laden") return slotOk() && ask(HostReq::Load, v); if (name == "sichern") return !title && slotOk() && v != kSlots[0] && ask(HostReq::Save, v);
	if (name == "gastgeber") return ask(HostReq::Host); if (name == "verlassen") return ask(HostReq::Leave); if (name == "beitreten") { if (v.empty() || v.size() > 64) return false; hud.address = v; return ask(HostReq::Join, v); }
	if (name == "regler") { float x; if (w.size() != 2 || !number(w[1], x)) return false; for (const Options::Slider& q : Options::sliders()) if (w[0] == q.key) { o.*q.v = clampf(x, q.lo, q.hi); return ask(HostReq::Options); } return false; }
	if (name == "schalter") { if (w.size() != 2 || (w[1] != "0" && w[1] != "1")) return false; for (const Options::Toggle& q : Options::toggles()) if (w[0] == q.key) { o.*q.v = w[1] == "1"; return ask(HostReq::Options); } return false; }
	if (name == "taste") { if (w.size() < 2 || w.size() > 3 || w[1].size() != 1 || w[1][0] < '0' || w[1][0] > '2') return false; for (const Binding& b : o.keys) if (w[0] == b.key) { if (w.size() == 2 && w[1] == "0") return false; const std::string other = o.rebind(b.id, w[1][0] - '0', w.size() == 3 ? w[2] : std::string()); if (!other.empty()) hud.toast("Getauscht mit: " + other); return ask(HostReq::Options); } return false; }
	if (name == "tasten") { o.resetKeys(); return ask(HostReq::Options); } if (name == "belegen") { hud.capture = v == "1"; return true; }
	if (name == "name") { o.name = v.substr(0, 24); return ask(HostReq::Options); }
	if (name == "aussen") { uint32_t bits = 0; for (const std::string& k : w) { Page p; if (k == "spiel") bits |= 1; else if (pageOf(k, p) && p != Page::None) bits |= 1u << int(p); else return false; } hud.outside = bits; return true; }
	if (name == "figur") { FigureShot q; q.on = !w.empty(); for (size_t i = 0; i + 1 < w.size(); i += 2) { float x; if (!number(w[i + 1], x)) return false; if (w[i] == "dreh") q.turn = x; else if (w[i] == "nah") q.zoom = sat(x); else if (w[i] == "seite") q.side = clampf(x, -1, 1); else return false; } hud.shot = q; return true; }
	if (name == "bauen") { if (title || hud.modal()) return false; hud.build = v == "1"; return true; }
	if (name == "bauteil") { float x; if (!hud.build || !number(v, x) || x < 0) return false; hud.pick = int(x); return true; } if (name == "bauwinkel") { float x; if (!hud.build || !number(v, x)) return false; hud.yaw = wrapPi(x); return true; } if (name == "baufarbe") { float x; if (!hud.build || !number(v, x) || x < 0 || x > 64) return false; hud.tint = int(x); return true; }
	return false;
}

} // namespace aether
