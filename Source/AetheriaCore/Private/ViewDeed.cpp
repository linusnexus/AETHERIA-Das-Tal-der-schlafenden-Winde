// Auftraege der Seiten: ein Wort und seine Angaben. Alles kommt aus dem Browser oder aus dem Netz, darum wird jede Zahl und jede Kennung geprueft.
#include "Aether/Game.h"
#include "Aether/ViewBag.h"

namespace aether::view {
static const char* const kDeed[] = {"anlegen", "ablegen", "sperren", "zerlegen", "gesehen", "hand", "wert", "umlernen", "lernen", "taste", "aussehen", "wahl"};
static_assert(sizeof kDeed / sizeof *kDeed == size_t(Deed::Count));
static std::vector<std::string> wordsOf(const std::string& t) { std::vector<std::string> w; std::string c; for (const char q : t) if (q == ' ') { if (!c.empty()) w.push_back(std::move(c)); c.clear(); } else c += q; if (!c.empty()) w.push_back(c); return w; }
static bool number(const std::string& t, uint32_t most, uint32_t& v) { if (t.empty() || t.size() > 10) return false; uint64_t n = 0; for (const char q : t) { if (q < '0' || q > '9') return false; n = n * 10 + uint64_t(q - '0'); } if (n > most) return false; v = uint32_t(n); return true; }
static bool label(const std::string& t) { if (t.empty() || t.size() > 64) return false; for (const char q : t) if (!((q >= 'a' && q <= 'z') || (q >= 'A' && q <= 'Z') || (q >= '0' && q <= '9') || q == '.' || q == '_')) return false; return true; }

bool readDeed(const std::string& text, DeedAsk& a) {
	a = {}; if (text.size() > 11 * size_t(kDeedMany) + 32) return false; const std::vector<std::string> w = wordsOf(text); if (w.empty()) return false; DeedAsk q; for (int i = 0; i < int(Deed::Count); ++i) if (w[0] == kDeed[i]) q.k = Deed(i);
	uint32_t v = 0; const size_t n = w.size() - 1; auto seat = [&](const std::string& t) { if (!number(t, uint32_t(kGears - 1), v)) return false; q.seat = int(v); return true; }; auto id = [&](const std::string& t, bool zero) { if (!number(t, ~0u, v) || (!v && !zero)) return false; if (std::find(q.id.begin(), q.id.end(), v) == q.id.end()) q.id.push_back(v); return true; }; auto name = [&](const std::string& t, bool none) { if (none && t == "-") { q.s.clear(); return true; } q.s = t; return label(t); };
	switch (q.k) {
		case Deed::Wear: if (n != 2 || !id(w[1], false) || !seat(w[2])) return false; break;
		case Deed::Off: if (n != 1 || !seat(w[1])) return false; break;
		case Deed::Lock: if (n != 2 || !id(w[1], false) || !number(w[2], 1, v)) return false; q.n = int(v); break;
		case Deed::Melt: case Deed::Seen: if (n < 1 || n > size_t(kDeedMany)) return false; for (size_t i = 1; i <= n; ++i) if (!id(w[i], q.k == Deed::Seen && n == 1)) return false; break;
		case Deed::Hand: if (n != 1 || !number(w[1], 1, v)) return false; q.n = int(v); break;
		case Deed::Grow: { if (n < 2 || n > 8 || n % 2) return false; for (size_t i = 1; i < n; i += 2) { if (!label(w[i]) || !number(w[i + 1], 300, v) || !v) return false; for (const auto& g : q.grow) if (g.first == w[i]) return false; q.grow.emplace_back(w[i], int(v)); q.n += int(v); } break; }
		case Deed::Respec: if (n) return false; break;
		case Deed::Learn: if (n != 1 || !name(w[1], false)) return false; break;
		case Deed::Key: if (n != 2 || !number(w[1], 3, v) || !name(w[2], true)) return false; q.n = int(v); break;
		case Deed::Look: if (n != 2 || !seat(w[1]) || !name(w[2], true)) return false; break;
		case Deed::Pick: if (n != 2 || !label(w[1]) || !name(w[2], false)) return false; q.group = w[1]; break;
		default: return false;
	}
	a = std::move(q); return true;
}
std::string deedText(const DeedAsk& a) {
	if (a.k >= Deed::Count) return {}; std::string t = kDeed[size_t(a.k)]; auto add = [&](const std::string& q) { t += ' '; t += q.empty() ? "-" : q; };
	switch (a.k) {
		case Deed::Wear: for (uint32_t i : a.id) add(std::to_string(i)); add(std::to_string(a.seat)); break;
		case Deed::Off: add(std::to_string(a.seat)); break; case Deed::Lock: for (uint32_t i : a.id) add(std::to_string(i)); add(std::to_string(a.n)); break;
		case Deed::Melt: case Deed::Seen: for (uint32_t i : a.id) add(std::to_string(i)); break; case Deed::Hand: add(std::to_string(a.n)); break;
		case Deed::Grow: for (const auto& g : a.grow) { add(g.first); add(std::to_string(g.second)); } break; case Deed::Learn: add(a.s); break; case Deed::Key: add(std::to_string(a.n)); add(a.s); break; case Deed::Look: add(std::to_string(a.seat)); add(a.s); break; case Deed::Pick: add(a.group); add(a.s); break; default: break;
	}
	return t;
}
bool deedOrder(const Game& g, int pl, const DeedAsk& a, Order& q, std::string& why) { // heute laesst sich nur die Kraft waehlen; alles Weitere kommt mit Items.h und Rpg.h dazu
	why.clear(); if (a.k != Deed::Pick || a.group != "kraft") { why = "Das geht noch nicht."; return false; }
	uint32_t i = 0; if (!number(a.s, uint32_t(Power::Count) - 1, i)) return false; if (!g.hasPower(pl, Power(i))) { why = std::string("Lernst du hier: ") + powerDef(Power(i)).learn + "."; return false; }
	q = {}; q.k = Ord::Select; q.n = int(i); return true;
}
} // namespace aether::view
