// Naht zu einer Oberflaeche ausserhalb des Kerns (HTML im Browser): Befehle hinein. Zustand als JSON schreibt HudData.cpp.
// Befehle sind alles, was keine Spielregel ist. Textform, damit HTML, Tests und Werkzeuge denselben Weg gehen. Handlungen im Spiel gehen als Order (give).
#include "Aether/Session.h"
#include <cstdlib>

namespace aether {
namespace {
struct PageName { const char* key; Page page; };
const PageName kPages[] = {{"", Page::None}, {"titel", Page::Title}, {"menue", Page::Menu}, {"tagebuch", Page::Journal}, {"einstellungen", Page::Options}, {"steuerung", Page::Keys}, {"sichern", Page::Save}, {"laden", Page::Load}, {"koop", Page::Coop}, {"muster", Page::Pattern}, {"handel", Page::Trade}, {"gespraech", Page::Talk}, {"held", Page::Hero}, {"land", Page::Land}, {"abspann", Page::End}, {"karte", Page::Map}, {"tasche", Page::Bag}, {"werte", Page::Traits}, {"fertigkeiten", Page::Skills}, {"brett", Page::Board}, {"kochen", Page::Kitchen}};
static_assert(std::size(kPages) == size_t(Page::Count));
std::vector<std::string> words(const std::string& t) { std::vector<std::string> w; size_t p = 0; while (p < t.size()) { const size_t q = std::min(t.find(' ', p), t.size()); if (q > p) w.push_back(t.substr(p, q - p)); p = q + 1; } return w; }
bool number(const std::string& t, float& v) { char* e = nullptr; v = std::strtof(t.c_str(), &e); return e != t.c_str() && *e == 0 && std::isfinite(v); }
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
	if (name == "name") { o.name = firstLetters(v, 24); named(); return ask(HostReq::Options); }
	if (name == "aussen") { uint32_t bits = 0; bool plan = false; for (const std::string& k : w) { Page p; if (k == "spiel") bits |= 1; else if (k == "bauen") plan = true; else if (pageOf(k, p) && p != Page::None) bits |= 1u << int(p); else return false; } hud.outside = bits; hud.outBuild = plan; return true; }
	if (name == "bauen.wahl") { const int n = std::atoi(v.c_str()); if (!hud.build || v.empty() || v.size() > 4 || v.find_first_not_of("0123456789") != std::string::npos || n >= kAnnexKinds + int(furnDefs().size())) return false; hud.pick = n; return true; }
	if (name == "bauen") { if (title || hud.modal()) return false; hud.build = v == "1"; return true; }
	return false;
}

bool Session::give(const std::string& t) { Order q; if (title || !readOrder(t, q)) return false; apply(q); return true; }
} // namespace aether
