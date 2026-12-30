#include "Aether/Market.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/Layout.h"
#include "Aether/Region.h"
#include "Zeile.h"
#include <algorithm>
#include <cstring>
#include <set>

namespace aether {
using namespace layout;
// ------------------------------------------------------------------ Wer handelt wo
struct Town { const char *id, *shop, *smith; int lo, hi; const char* sells[2]; const char* wants[3]; std::vector<Dish> menu; };
static const std::vector<Town>& towns() {
	static const std::vector<Town> t = {
		{"laerchenfall", "Mira", "Aurel", 1, 10, {"flachs", "lichtsplitter"}, {"vorrat", "krug", "segeltuch"}, {{"Miras Kohlsuppe", "Steht seit dem Morgen auf dem Herd und wird mit jeder Stunde besser.", Boon::Life, .08f}, {"Fladenbrot mit Honig", "Noch warm. Der Honig läuft schneller, als du isst.", Boon::Wind, .15f}}},
		{"dreistegen", "Veit", "Kilian", 2, 12, {"gemuese", "garn"}, {"bretter", "ziegel", "krug"}, {{"Bertas Käseschnitte", "Aussen knusprig, innen kaum zu bändigen.", Boon::Life, .08f}, {"Kräutertee von Rosa", "Neun Kräuter. Beim neunten lächelt sie nur.", Boon::Luck, .06f}}},
		{"valdoria", "Ragna", "Corvin", 3, 14, {"nachteisen", "ziegel"}, {"seil", "segel", "gemuese"}, {{"Geräucherter Saibling", "Gestern noch im See. Er hat sich gewehrt, sagt Ragna.", Boon::Might, .06f}, {"Rösti aus der Steinpfanne", "Schwer genug, um dich bei Wind am Boden zu halten.", Boon::Guard, .05f}}},
		{"heimholz", "", "", 6, 16, {"bretter", "schattenseide"}, {"segeltuch", "seil", "gemuese"}, {{"Pilzragout mit Klössen", "Die Pilze hat Liv gesammelt. Alle, die sie kennt.", Boon::Life, .10f}, {"Heisser Beerensaft", "Färbt die Zunge blau und die Finger gleich mit.", Boon::Wind, .18f}, {"Forelle im Moosmantel", "Das Moos isst man nicht mit. Meistens.", Boon::Might, .07f}}},
		{"siebenwimpel", "", "", 30, 40, {"seil", "lichtsplitter"}, {"segeltuch", "gemuese", "garn"}, {{"Gerstensuppe für einen mehr", "Ladina schöpft einen Teller zu viel. Du kommst genau richtig.", Boon::Life, .12f}, {"Capuns nach Art des Hauses", "In Mangold gewickelt und mit roter Schnur gebunden. Die Schnur bitte zurückgeben.", Boon::Might, .09f}, {"Bergkristallzucker", "Er klirrt im Tee und stimmt leise mit, wenn man rührt.", Boon::Crit, .11f}}},
		{"winterruh", "", "", 36, 46, {"vorrat", "bretter"}, {"garn", "krug", "gemuese"}, {{"Eintopf vom letzten Scheit", "Köchelt seit gestern. Solveig sagt nicht, für wen er gedacht war.", Boon::Life, .13f}, {"Eisfisch aus dem zweiten Loch", "Einar behauptet, er fische nur im ersten. Der Fisch weiss es besser.", Boon::Guard, .08f}, {"Heisse Milch mit Tannenhonig", "Man schweigt beim Trinken, und das ist hier das grösste Lob.", Boon::Wind, .22f}}},
		{"aschbrunn", "", "", 44, 54, {"krug", "nachteisen"}, {"gemuese", "vorrat", "segeltuch"}, {{"Glutkartoffeln mit Kräutersalz", "In der warmen Asche gegart. Hedda klopft sie dreimal ab, das vierte Mal ist deines.", Boon::Life, .13f}, {"Schmelzerbrot", "Aussen schwarz, innen weich. Wie Brenna, sagt Tobis, aber nie laut.", Boon::Might, .10f}, {"Becher aus der warmen Zisterne", "Minze, Honig und Wasser, das nie ganz kalt wird.", Boon::Wind, .22f}}},
		{"stundenbrunn", "", "", 50, 62, {"garn", "krug"}, {"vorrat", "seil", "gemuese"}, {{"Linsen, eine Sanduhr lang", "Samira dreht die Uhr um. Wenn der Sand unten ist, sind die Linsen gut.", Boon::Life, .14f}, {"Datteln von Jales Palme", "Die Palme wurde gefragt. Sie hat bis zum Mittag überlegt und dann genickt.", Boon::Lore, .11f}, {"Minztee der fünften Stunde", "Die Stunde gibt es nicht, den Tee schon. Er macht erstaunlich wach.", Boon::Luck, .09f}}},
		{"ebbe", "", "", 10, 20, {"seil", "segeltuch"}, {"bretter", "gemuese", "vorrat"}, {{"Muschelsud mit Seegras", "Geske schöpft, bevor du bestellt hast. Der Sand sinkt von selbst nach unten.", Boon::Life, .11f}, {"Stockfisch vom Gestell", "Drei Wochen im Wind getrocknet. Man kaut lange und kommt weit.", Boon::Might, .08f}, {"Salzkrustenbrot", "Brars Salz, Geskes Ofen. Die Kruste knackt wie dünnes Eis.", Boon::Guard, .06f}}},
		{"windhalm", "", "", 14, 24, {"vorrat", "segeltuch"}, {"bretter", "krug", "seil"}, {{"Hafersuppe mit etwas darin", "Gesine sagt nicht, was. Es ist gut, und es ist viel davon.", Boon::Life, .11f}, {"Fladen vom warmen Mühlstein", "Anselm legt ihn auf den Läufer, wenn das Rad steht. Schmeckt nach Wind.", Boon::Wind, .20f}, {"Käse im Heu gereift", "Marek hat ihn vergessen. Dann hat er ihn wiedergefunden, und seither vergisst er jeden.", Boon::Guard, .07f}}},
		{"rosenried", "", "", 20, 30, {"garn", "vorrat"}, {"krug", "bretter", "seil"}, {{"Hagebuttensuppe mit Mandelbrot", "Ambros hat die Kerne einzeln herausgeholt. Fast alle.", Boon::Life, .12f}, {"Honigbraten vom siebten Dorn", "Klebt an den Fingern und am Löffel und ein wenig am Gemüt.", Boon::Might, .09f}, {"Kandierte Rosenblätter", "Süss, bis der Dorn kommt. Der Dorn ist aus Ingwer.", Boon::Luck, .08f}}},
		{"nocthollow", "Vesna", "Morwen", 28, 36, {"schattenseide", "nachteisen"}, {"vorrat", "lichtsplitter", "krug"}, {{"Blauer Pilz in Butter", "Er leuchtet noch, wenn er unten ist.", Boon::Might, .07f}, {"Suppe ohne Licht", "Rurik verrät nicht, was darin ist. Sie schmeckt trotzdem.", Boon::Sparks, .15f}}},
		{"seraphina", "Lucan", "Isaura", 30, 38, {"garn", "lichtsplitter"}, {"vorrat", "segeltuch", "gemuese"}, {{"Brot der Gärtner", "Aus Korn, das über den Wolken reift.", Boon::Lore, .10f}, {"Kandierte Blüten", "Sie knistern auf der Zunge wie ein kleines Gewitter.", Boon::Crit, .12f}}}};
	return t;
}
static const Town* town(const std::string& id) { for (const Town& t : towns()) if (id == t.id) return &t; return nullptr; }
const std::vector<Dish>& dishes(const std::string& v) { static const std::vector<Dish> house = {{"Eintopf des Hauses", "Was der Tag hergab, und der Tag war grosszügig.", Boon::Life, .08f}, {"Frisches Brot", "Man riecht es schon auf der Strasse.", Boon::Wind, .15f}}; const Town* t = town(v); return t ? t->menu : house; }
static std::string of(const std::string& n) { return n.empty() ? "" : n + (n.back() == 's' || n.back() == 'x' || n.back() == 'z' ? "’" : "s"); }

const std::vector<TradePost>& tradePosts() {
	static std::vector<TradePost> all; if (!all.empty() || !villagesPlaced()) return all; std::vector<TradePost> o; const Town& home = *town("laerchenfall");
	const auto put = [&](Trade k, const std::string& village, const std::string& keeper, V3 p, int lo, int hi, const char* what) { o.push_back({std::string(k == Trade::Shop ? "laden." : k == Trade::Smith ? "schmied." : "rast.") + village, k, village, of(keeper) + (keeper.empty() ? "" : " ") + what, keeper, p, lo, hi}); };
	put(Trade::Shop, home.id, home.shop, kStall + V3{0, 0, 1.f}, home.lo, home.hi, "Marktstand"); put(Trade::Smith, home.id, home.smith, kCarp + V3{-3.1f, -.35f, .95f}, home.lo, home.hi, "Werkbank");
	for (size_t v = 0; v < villages().size(); ++v) {
		const VillageDef& V = villages()[v]; if (V.far) { const int h = hamletOf(v); const HamletPlan& P = hamletPlan(size_t(h)); int lo = 1, hi = kMaxLevel; if (const LandSite* s = landSite(hamlets()[size_t(h)].site)) { lo = regions()[size_t(s->land)].lo; hi = regions()[size_t(s->land)].hi; } if (const Town* t = town(V.id)) { lo = t->lo; hi = t->hi; } for (const HamletTrade& t : P.trades) put(t.kind, V.id, t.keeper >= 0 ? folkDefs()[size_t(t.keeper)].name : "", t.p, lo, hi, t.kind == Trade::Shop ? "Laden" : t.kind == Trade::Smith ? "Werkstatt" : "Rasthaus"); continue; }
		if (const Town* t = town(V.id)) for (size_t j = 0; j < V.posts.size(); ++j) { const Post k = V.posts[j].kind; if (k == Post::Stall) put(Trade::Shop, V.id, t->shop, villagePost(v, j).at({0, 0, 1.f}), t->lo, t->hi, "Marktstand"); if (k == Post::Bench2) put(Trade::Smith, V.id, t->smith, villagePost(v, j).at({0, 0, 1.f}), t->lo, t->hi, "Werkbank"); }
	}
	all = std::move(o); return all;
}
int tradePost(const std::string& id) { const auto& T = tradePosts(); for (size_t i = 0; i < T.size(); ++i) if (T[i].id == id) return int(i); return -1; }
static const TradePost* post(int i) { const auto& T = tradePosts(); return i >= 0 && i < int(T.size()) ? &T[size_t(i)] : nullptr; }

// ------------------------------------------------------------------ Preise
// Ein gewoehnlicher Gegner bringt 4 * growth(Stufe) Funken: ein solides Stueck kostet rund fuenfzehn, ein kostbares hundert, ein sagenhaftes dreihundert Gegner seiner Stufe.
double gearWorth(const Gear& q) { static const double k[] = {26, 60, 140, 400, 1200, 3600}; return std::floor(k[std::min<size_t>(size_t(q.rar), 5)] * double(growth(float(q.level))) * (q.fits(GearSlot::CharmA) ? 1.15 : 1) * (relicOf(q.def) ? 1.5 : 1) * (1 + .3 * q.plus)); }
static double factWorth(const std::string& id) { static const struct { const char* id; double k; } w[] = {{"flachs", 3}, {"bretter", 3}, {"ton", 3}, {"garn", 7}, {"ziegel", 8}, {"krug", 9}, {"gemuese", 10}, {"lichtsplitter", 14}, {"segeltuch", 16}, {"seil", 18}, {"vorrat", 26}, {"schattenseide", 30}, {"nachteisen", 34}, {"segel", 55}}; for (const auto& q : w) if (id == q.id) return q.k; return 20; }
static double townScale(const TradePost& t) { return double(growth(1 + float(t.lo - 1) * .5f)); }  // Doerfer weiter draussen handeln teurer, in beide Richtungen
static uint32_t seedOf(const std::string& s, uint32_t h = 2166136261u) { for (char c : s) h = (h ^ uint8_t(c)) * 16777619u; return h ? h : 1; }
static int storeSize(const std::string& id) { return id == "flachs" || id == "garn" ? 1 : id == "segeltuch" || id == "seil" ? 2 : id == "segel" ? 3 : 0; }

const Till* Market::till(const std::string& who, const std::string& p, int day) const { for (const Till& t : tills) if (t.day == day && t.post == p && t.who == who) return &t; return nullptr; }
Till& Market::open(Game& g, int pl, int i) {
	const std::string& who = g.players[size_t(pl)].id; const TradePost& T = *post(i); const int day = int(g.day); if (const Till* t = till(who, T.id, day)) return const_cast<Till&>(*t);
	tills.erase(std::remove_if(tills.begin(), tills.end(), [&](const Till& t) { return t.who == who && t.post == T.id; }), tills.end()); Till t; t.who = who; t.post = T.id; t.day = day; t.level = std::clamp(g.mod.rpg.level(g, pl), T.lo, T.hi); tills.push_back(std::move(t)); return tills.back();
}
static int took(const Till* t, const std::string& k) { if (!t) return 0; const auto it = t->n.find(k); return it == t->n.end() ? 0 : it->second; }
static double mealPrice(const Game& g, int pl) { return std::floor(12 * double(growth(float(std::max(1, g.mod.rpg.level(g, pl)))))); }

std::vector<Offer> Market::wares(const Game& g, int pl, int i) const {
	std::vector<Offer> o; const TradePost* T = post(i); if (!T || T->kind != Trade::Shop || pl < 0 || pl >= int(g.players.size()) || g.mod.rpg.level(g, pl) <= 0) return o;
	const std::string& who = g.players[size_t(pl)].id; const int day = int(g.day); const Till* t = till(who, T->id, day); const int L = t ? t->level : std::clamp(g.mod.rpg.level(g, pl), T->lo, T->hi);
<<<<<<< HEAD
	const int ruf = rufStufe(g.f, std::max(0, brettNo(T->village))); /* wer im Dorf einen Namen hat, sieht die besseren Stuecke und zahlt weniger */ Bag b; b.dice = Rng{seedOf(who, seedOf(T->id) + uint32_t(day) * 7919u + uint32_t(L) * 104729u)}; static const int sort[6] = {0, 0, 1, 1, 2, -1}; std::set<std::string> seen; // zwei Waffen, zwei Teile Ruestung, ein Talisman, ein Fund
	for (int k = 0; k < 6; ++k) { Gear q; for (int n = 0; n < 80; ++n) { q = b.roll({k == 5 ? Source::Chest : Source::Work, "", L, k == 5 ? 4 + (ruf >= 2) : 1, {}, -1}, (k == 5 ? .5f : .1f) + .08f * float(ruf)); const int c = q.weapon() ? 0 : q.fits(GearSlot::CharmA) ? 2 : 1; if ((k == 5 || c == sort[k]) && !seen.count(q.def)) break; } seen.insert(q.def); Offer w; w.id = q.def; w.name = q.name(); w.find = k == 5; w.price = std::floor(gearWorth(q) * (k == 5 ? 1.2 : 1)); w.left = t && (t->sold >> k & 1) ? 0 : 1; w.gear = std::move(q); o.push_back(std::move(w)); }
=======
	Bag b; b.dice = Rng{seedOf(who, seedOf(T->id) + uint32_t(day) * 7919u + uint32_t(L) * 104729u)}; static const int sort[6] = {0, 0, 1, 1, 2, -1}; std::set<std::string> seen; // zwei Waffen, zwei Teile Ruestung, ein Talisman, ein Fund
	for (int k = 0; k < 6; ++k) { Gear q; for (int n = 0; n < 80; ++n) { q = b.roll({k == 5 ? Source::Chest : Source::Work, "", L, k == 5 ? 4 : 1, {}, -1}, k == 5 ? .5f : .1f); const int c = q.weapon() ? 0 : q.fits(GearSlot::CharmA) ? 2 : 1; if ((k == 5 || c == sort[k]) && !seen.count(q.def)) break; } seen.insert(q.def); Offer w; w.id = q.def; w.name = q.name(); w.find = k == 5; w.price = std::floor(gearWorth(q) * (k == 5 ? 1.2 : 1)); w.left = t && (t->sold >> k & 1) ? 0 : 1; w.gear = std::move(q); o.push_back(std::move(w)); }
	for (const std::string& at : {"laden." + T->village, "freund." + T->village}) if (const char* def = namedAt(at); def && !o.empty() && (at[0] == 'l' || g.f.has(at))) { Offer w; const int k = int(o.size()) - 1; w.gear = b.named(def, L); w.id = def; w.name = w.gear.name(); w.find = true; w.price = gearWorth(w.gear); w.left = t && (t->sold >> k & 1) ? 0 : 1; o.back() = std::move(w); } // benannte Waffe des Hauses: haengt immer da, auf dem sechsten Platz
>>>>>>> w/waffen5
	const auto mat = [&](int level, int n) { const std::string id = matFor(level); Offer w; w.kind = Goods::Mat; w.id = id; w.name = matName(id); w.left = std::max(0, n - took(t, id)); w.price = std::floor(36 * double(growth(float(level)))); o.push_back(std::move(w)); }; mat(L, 5); if (std::strcmp(matFor(L), matFor(std::max(1, L - 12)))) mat(L - 12, 5);
	if (const Town* c = town(T->village)) for (const char* id : c->sells) { Offer w; w.kind = Goods::Fact; w.id = id; w.name = itemName(id); w.left = std::max(0, 6 - took(t, id)); w.price = std::ceil(factWorth(id) * townScale(*T)); o.push_back(std::move(w)); }
	if (tradePost("rast." + T->village) < 0) { const auto& D = dishes(T->village); for (size_t k = 0; k < D.size(); ++k) { Offer w; w.kind = Goods::Meal; w.id = std::to_string(k); w.name = D[k].name; w.price = mealPrice(g, pl); o.push_back(std::move(w)); } } // ohne Rasthaus gibt es das Essen am Stand
	if (const float r = rufRabatt(g.f, T->village); r > 0) for (Offer& w : o) if (w.kind != Goods::Meal) w.price = std::max(1.0, std::floor(w.price * (1 - double(r)))); return o;
}
std::vector<Wish> Market::wishes(const Game& g, int pl, int i) const {
	std::vector<Wish> o; const TradePost* T = post(i); const Town* c = T ? town(T->village) : nullptr; if (!c || T->kind != Trade::Shop || pl < 0 || pl >= int(g.players.size())) return o; const int day = int(g.day); const uint32_t dear = (seedOf(T->id) + uint32_t(day) * 2654435761u) >> 9; int k = 0;
	for (const char* id : c->wants) { Wish w; w.id = id; w.name = itemName(id); w.have = int(g.f.get(id)); w.dear = int(dear % 3) == k++; int out = 0; for (const Till& t : tills) if (t.day == day && t.post == T->id) out += took(&t, id); /* das Dorf fuellt sein Lager nur einmal, gleich wer bringt */ w.left = std::max(0, 12 - out); w.price = std::floor(factWorth(id) * townScale(*T) * (w.dear ? .9 : .6)); o.push_back(std::move(w)); } return o;
}
std::vector<const Back*> Market::back(const Game& g, int pl) const { std::vector<const Back*> o; if (pl >= 0 && pl < int(g.players.size())) for (size_t i = backs.size(); i-- > 0;) if (backs[i].who == g.players[size_t(pl)].id) o.push_back(&backs[i]); return o; }

// ------------------------------------------------------------------ Werkbank
Rework Market::raise(const Game& g, int pl, int i, const Gear& q) const {
	Rework r; const TradePost* T = post(i); const int L = std::max(1, g.mod.rpg.level(g, pl)), top = T ? std::min(L, T->hi) : L; r.level = top; if (q.level >= top) { r.why = q.level >= L ? "Das Stück ist schon auf der Höhe deiner Stufe." : "Mehr gibt diese Werkbank nicht her. Weiter draussen arbeiten sie mit besserem Metall."; return r; }
	const int d = top - q.level; r.funken = std::floor(10 * double(growth(float(top))) * d * (1 + .3 * int(q.rar))); r.mat = matFor(top); r.n = 1 + d / 4; return r;
}
Rework Market::tune(const Gear& q) const { Rework r; r.level = q.level; if (q.perks.empty()) { r.why = "Ein schlichtes Stück hat keine Eigenschaften."; return r; } r.funken = std::floor(45 * double(growth(float(q.level))) * (1 + .25 * int(q.rar))); r.mat = matFor(q.level); r.n = 1; return r; }
Rework Market::inlay(const Gear& q) const { Rework r; r.level = q.level; if (!q.weapon()) { r.why = "Nur Waffen tragen ein Element."; return r; } r.funken = std::floor(80 * double(growth(float(q.level)))); r.mat = matFor(q.level); r.n = 3; return r; }

// ------------------------------------------------------------------ Rasthaus
double Market::meal(const Game& g, int pl) const { return mealPrice(g, pl); }
double Market::bed(const Game& g, int pl) const { return std::floor(6 * double(growth(float(std::max(1, g.mod.rpg.level(g, pl)))))); }
void Market::tonic(Tonic t) { tonics.erase(std::remove_if(tonics.begin(), tonics.end(), [&](const Tonic& q) { return q.who == t.who && q.slot == t.slot; }), tonics.end()); tonics.push_back(std::move(t)); }
float Market::boon(const Game& g, int pl, Boon b) const { if (tonics.empty() || pl < 0 || pl >= int(g.players.size())) return 0; float k = 0; for (const Tonic& t : tonics) if (t.b == b && t.left > 0 && t.who == g.players[size_t(pl)].id) k += t.k; return k; }
std::vector<Rumour> Market::rumours(const Game& g, int i) const { // was man in der Stube so hoert: Hueter der Gegend, die noch keiner besiegt hat
	std::vector<Rumour> open, shut; const TradePost* T = post(i); if (!T) return open; const auto& W = wardenDefs();
	for (int k = 0; k < int(W.size()); ++k) { const WardenDef& d = W[size_t(k)]; const bool old = !std::strcmp(d.id, "nyxar") || !std::strcmp(d.id, "aurelion"); if (d.level < T->lo - 3 || d.level > T->hi + 4 || wardenBeaten(g.f, d.id) || (!old && (!wardenKit(k) || !wardenSpot(g, k).ok))) continue; const char* why = wardenWhy(g.f, k); if (why) shut.push_back({k, std::string(d.name) + ". " + why, false}); else open.push_back({k, std::string(d.name) + ", Stufe " + std::to_string(d.level) + ". Zuletzt gesehen: " + d.place + ".", true}); }
	for (Rumour& r : shut) if (open.size() < 3) open.push_back(std::move(r)); if (open.size() > 3) open.resize(3); return open;
}

// ------------------------------------------------------------------ Begruessung
std::string Market::hello(const Game& g, int i) const {
	const TradePost* T = post(i); if (!T) return {}; const int n = T->keeper.empty() ? -1 : g.npcIndex(T->keeper); if (n < 0 || dist(g.npcs[size_t(n)].m.p, T->p) > 9 || g.npcs[size_t(n)].act == Act::Sleep) return T->kind == Trade::Rest ? "Der Schlüssel hängt am Haken. Leg die Funken in die Schale." : T->kind == Trade::Smith ? "Die Werkbank ist frei. Wer sie benutzt, legt die Funken in die Schale." : "Gerade ist niemand da. Nimm, was du brauchst, und leg die Funken in die Schale.";
	struct H { const char* id; const char* t[3]; }; static const H all[] = {
		{"laden.laerchenfall", {"Such dir etwas aus. Was heute nicht dabei ist, kommt vielleicht morgen mit dem Säumer.", "Frische Ware! Also, frisch ausgepackt. Alt darf sie trotzdem sein.", "Fass ruhig alles an. Nur den Käse nicht, der ist für mich."}}, {"schmied.laerchenfall", {"Leg es hin. Ich sage dir, was es noch werden kann.", "Gutes Metall verzeiht viel. Schlechtes merkt sich jeden Hieb.", "Nicht reden, halten. So. Jetzt darfst du wieder reden."}},
		{"laden.siebenwimpel", {"Such ruhig. Der Laden ist nur eine halbe Drachenlänge breit, da geht nichts verloren.", "Schnur habe ich in vierzig Stärken. Für alles andere habe ich Schnur zum Festbinden.", "Bis zum Abendwind sind es noch zwei Drachenlängen. Du hast also Zeit."}}, {"schmied.siebenwimpel", {"Halt sie mir ans Ohr. Nein, die Klinge. So. Ein halber Ton zu stumpf.", "Hast du meine Linsen gesehen? Ach, auf der Stirn. Gut, dann zeig her.", "Bring Material, dann schleife ich, bis es singt."}},
		{"rast.siebenwimpel", {"Setz dich, es ist schon gedeckt. Es ist immer einer mehr gedeckt.", "Oben ziehen die Wimpel, hier drin zieht nichts. Was darf es sein?", "Du bist also der Gast, mit dem ich gerechnet habe. Hunger?"}},
		{"laden.winterruh", {"Es reicht noch bis zum Tauwetter. Fast. Nimm trotzdem, was du brauchst.", "Ich habe heute zweimal gezählt. Beim zweiten Mal war es weniger, das war ich selbst.", "Handschuhe an die Schnur, dann reden wir über den Preis."}}, {"schmied.winterruh", {"Klopf an die Kufe. Wenn sie antwortet, ist sie gut. Bei Klingen ist es genauso.", "Leg es ans Feuer. Kaltes Eisen lügt.", "Bring Material mit. Hier oben wächst nur Eis, und das schmiedet sich schlecht."}},
		{"rast.winterruh", {"Schnee von den Stiefeln, Tür zu, ans Feuer. In dieser Reihenfolge.", "Ein Scheit liegt immer noch auf. Setz dich, solange es brennt.", "Sprich leise, wenn du hinausgehst. Drinnen darfst du so laut sein, wie du willst."}},
		{"laden.aschbrunn", {"Ich wiege es zweimal. Du zahlst das kleinere Gewicht.", "Einmal abstauben, dann siehst du die Farbe. Unter der Asche ist alles neu.", "Tücher gegen den Russ liegen vorn. Die braucht hier jeder, du auch."}}, {"schmied.aschbrunn", {"Lass es einmal auf den Stein fallen. Ich höre, ob es lügt.", "Die Hütte ist heiss, das Eisen ist willig. Was soll daraus werden?", "Bring Material. Glut habe ich genug, die kommt hier von unten."}},
		{"rast.aschbrunn", {"Der Becher ist sauber. Zweimal gewaschen. Setz dich.", "Das Wasser ist warm, die Betten auch. Das macht hier der Boden.", "Klopf den Umhang draussen aus, dann bist du mir der liebste Gast."}},
		{"laden.stundenbrunn", {"Der Preis gilt, bis der Sand unten ist. Danach gilt ein anderer. Meistens ein besserer.", "Diese Uhr geht nicht. Dafür geht sie auch nie falsch.", "Schau in Ruhe. Zeit ist das Einzige, was ich nicht verkaufe."}}, {"schmied.stundenbrunn", {"Leg es hin und sei still. Ich will hören, wo es stockt.", "Ein Zahn zu viel, ein Zahn zu wenig. Daran liegt es fast immer.", "Bring Material mit. Feder, Rad und Klinge, es ist alles dasselbe Handwerk."}},
		{"rast.stundenbrunn", {"Willkommen. Ich drehe dir eine Uhr um, und was du tust, bis sie leer ist, geht mich nichts an.", "Schatten, Tee und ein Bett. Mehr hat noch keine Karawane gebraucht.", "Setz dich. Die Hitze geht vorbei, das hat sie bisher jeden Tag getan."}},
		{"laden.dreistegen", {"Drei Stege, ein Stand. Mehr braucht es nicht.", "Mehl ist aus. Alles andere liegt da.", "Handeln? Gern. Verlieren tust aber du."}}, {"schmied.dreistegen", {"Holz, Metall, Leder. Was schwimmt, kann ich flicken. Was sinkt, auch.", "Halt mal das Seil. Danke. Womit kann ich helfen?", "Ich habe schon Schlimmeres wieder hinbekommen. Glaube ich."}},
		{"laden.valdoria", {"Fisch rechts, alles andere links. Bitte nicht vermischen.", "Der See hat heute etwas hergegeben, das kein Fisch ist. Schau selbst.", "Greif zu, solange die Möwen schlafen."}}, {"schmied.valdoria", {"Stein oder Stahl, am Ende geht es um die Kante.", "Vorsicht, Splitter. Zeig her, was du hast.", "Ein guter Schlag am richtigen Ort. Das gilt für den Meissel und für dich."}},
		{"laden.seraphina", {"Ich habe die Preise dreimal nachgerechnet. Sie bleiben schön.", "Nimm dir Zeit. Hier oben läuft sie langsamer.", "Dieses Stück lag unter einem besonders guten Stern."}}, {"schmied.seraphina", {"Nichts anfassen, alles ist noch warm. Dich bediene ich trotzdem.", "Glas denkt mit. Metall muss man überreden.", "Halt es gegen die Sonne. Siehst du? Da fehlt noch etwas Licht."}},
		{"laden.nocthollow", {"Bleib im Licht der Laterne, dann siehst du auch, was du kaufst.", "Manches hier leuchtet, manches flüstert. Das Flüstern gibt es gratis dazu.", "Du bist heute der erste Eintrag. Kasimir wird sich freuen."}}, {"schmied.nocthollow", {"Halt es ruhig. Ich höre, wo es klemmt.", "Ein Schliff zu viel, und es singt. Ein Schliff zu wenig, und es schweigt.", "Kristall lügt nicht. Leg es hin."}},
		{"laden.heimholz", {"Ich habe es gewogen. Zweimal. Der Preis stimmt.", "Schöne Tasche hast du. Und so viel Platz darin.", "Nebelware, Waldware, Neuware. Bei der dritten übertreibe ich."}}, {"schmied.heimholz", {"Klopf einmal daran. Hörst du? Da steckt noch mehr drin.", "Leg es auf die Bank. Holz, Horn, Metall, mir ist alles recht.", "Das hat schon jemand geliebt. Man sieht es am Griff."}},
		{"rast.heimholz", {"Komm herein und zieh die Stiefel aus. Ich zähle sie abends.", "Der Kessel ist heiss, die Betten sind trocken. Was brauchst du zuerst?", "Setz dich ans Feuer. Der Nebel wartet draussen auf dich, der geht nicht weg."}},
		{"laden.ebbe", {"Alles vom Meer gebracht, nichts davon bestellt. Schau dich um.", "Das Stück dort kam mit der Frühtide. Der Preis auch.", "Fass ruhig an. Was das Meer überstanden hat, übersteht auch dich."}}, {"schmied.ebbe", {"Leg es auf den Amboss. Ich sage dir, ob das Eisen es wert ist.", "Salz hat daran genagt. Das kriege ich hin, und danach nagt es kürzer.", "Bring Material mit. Aus nichts schmiede ich höchstens einen Rat."}},
		{"rast.ebbe", {"Tür zu und setz dich. Der Sud ist heiss, die Kojen sind trocken.", "Eine halbe Tide für den Becher, eine ganze für das Bett. Was darf es sein?", "Du kommst vom Watt, das sehe ich an den Stiefeln. Erst essen, dann erzählen."}},
		{"laden.windhalm", {"Halt die Tür, sonst nimmt der Wind mit, was du bezahlen wolltest.", "Korn, Saat, Tuch. Alles, was hier hält, ist schwer oder festgebunden.", "Hör zu, wie es rieselt. Das ist gute Ware, die redet hell."}}, {"schmied.windhalm", {"Leg sie hin. Ich höre erst zu, dann schlage ich.", "Gedengelt, nicht geschliffen. Du wirst den Unterschied merken, dein Gegner kaum.", "Bring Material, und bring es, solange die Kohle glüht."}},
		{"rast.windhalm", {"Tür zu, Mantel fest, Löffel in die Hand. Willkommen.", "Vier Nischen, ein Feuer, kein Durchzug. Fast kein Durchzug.", "Setz dich, bevor dich der Wind setzt. Hafersuppe?"}},
		{"laden.rosenried", {"Riech ruhig daran. Was gut riecht, ist gut, und was besser riecht, ist teurer.", "Rosenwasser, Waben, Garn. Den Sack mit dem Loch bekommst du billiger.", "Handschuhe schon dabei? Dann können wir über den Rest reden."}}, {"schmied.rosenried", {"Zeig her. Nicht an der Schneide halten. An der Schneide halten andere.", "Dornen haben daran genagt. Das kenne ich, das ist mein Lieblingsschaden.", "Bring Material, dann schneidet es bald, bevor du es merkst."}},
		{"rast.rosenried", {"Bleib am siebten Dorn hängen und trink etwas. So will es der Brauch.", "Vier Betten oben, alle ohne Dornen. Ich habe nachgesehen.", "Du hast noch Blätter im Haar. Steht dir. Suppe?"}}};
	for (const H& h : all) if (T->id == h.id) return h.t[size_t(int(g.day) % 3)]; return T->kind == Trade::Rest ? "Willkommen. Das Feuer brennt, und oben ist ein Bett frei." : T->kind == Trade::Smith ? "Zeig her. Mal sehen, was sich machen lässt." : "Schau dich um. Heute ist einiges hereingekommen.";
}

// ------------------------------------------------------------------ Haken
int Market::at(const Game& g, int pl, Trade kind) const { if (pl < 0 || pl >= int(g.players.size())) return -1; const V3 p = g.players[size_t(pl)].m.p + V3{0, 0, 1}; int best = -1; float bd = kTradeReach; const auto& T = tradePosts(); for (size_t i = 0; i < T.size(); ++i) if (const float d = dist(T[i].p, p); T[i].kind == kind && d < bd) { bd = d; best = int(i); } return best; }
void Market::tick(Game&, float dt) { for (size_t i = 0; i < tonics.size();) { tonics[i].left -= dt; if (tonics[i].left <= 0) tonics.erase(tonics.begin() + std::ptrdiff_t(i)); else ++i; } }
void Market::interacts(const Game& g, int pl, const ModAdd& add) const {
	const V3 p = g.players[size_t(pl)].m.p; for (const TradePost& t : tradePosts()) { if (dist(p, t.p) > 5) continue; const int n = t.keeper.empty() ? -1 : g.npcIndex(t.keeper); const bool in = n >= 0 && dist(g.npcs[size_t(n)].m.p, t.p) < 9 && g.npcs[size_t(n)].act != Act::Sleep;
		add("handel." + t.id, t.kind == Trade::Shop ? (in ? "Bei " + t.keeper + " einkaufen" : "Einkaufen") : t.kind == Trade::Smith ? (in ? "Mit " + t.keeper + " an der Werkbank arbeiten" : "Werkbank benutzen") : in ? "Bei " + t.keeper + " einkehren" : "Einkehren", t.p, 2.3f, false, .25f, nullptr); }
}
bool Market::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (id.rfind("handel.", 0) != 0) return false; const int i = tradePost(id.substr(7)); ok = i >= 0; if (!ok) return true; if (g.authority) { if (g.mod.rpg.level(g, pl) <= 0) g.mod.rpg.settle(g, pl); open(g, pl, i); } g.emit(EvKind::Pattern, pl, at, id); return true; // die Seite oeffnet, wer dort steht
}
bool Market::order(Game& g, int pl, const std::string& what, int n, V3, float) {
	if (!g.authority || pl < 0 || pl >= int(g.players.size())) return false; const V3 here = g.players[size_t(pl)].m.p; const std::string who = g.players[size_t(pl)].id; const auto say = [&](const std::string& s) { g.emit(EvKind::Toast, pl, here, s); return false; }; if (!g.mod.tasche.pack(g, pl) || !g.mod.rpg.stats(g, pl)) return false; Pack& p = g.mod.tasche.grant(g, pl);
	const auto done = [&](const char* fx, float k = 1) { g.emit(EvKind::Effect, -1, here + V3{0, 0, 1}, fx, std::to_string(pl), k); if (const int i = at(g, pl, Trade::Shop); i >= 0 && (what == "kauf" || what == "verkauf" || what.rfind("abgeben.", 0) == 0)) g.errandBuy(pl, tradePosts()[size_t(i)].id, here); return true; };
	const auto serve = [&](int k, const std::string& village) { const auto& D = dishes(village); if (k < 0 || k >= int(D.size())) return false; if (!g.mod.rpg.pay(g, pl, mealPrice(g, pl))) return say("Dafür fehlen dir Funken."); const Dish& d = D[size_t(k)]; tonic({who, d.name, 0, d.b, d.k, kMealTime}); return done("handel.essen", float(int(d.b))); };
	if (what == "kauf") {
		const int i = at(g, pl, Trade::Shop); if (i < 0) return say("Dafür musst du am Ladentisch stehen."); Till& t = open(g, pl, i); const std::vector<Offer> W = wares(g, pl, i); if (n < 0 || n >= int(W.size())) return false; const Offer& w = W[size_t(n)]; if (w.left <= 0) return say("Das ist für heute ausverkauft."); if (w.kind == Goods::Meal) return serve(std::atoi(w.id.c_str()), post(i)->village);
		if (w.kind == Goods::Gear && int(p.all.size()) >= kBagRoom) return say("Deine Tasche ist voll."); if (w.kind == Goods::Fact && storeSize(w.id) && storeUsed(g.f) + storeSize(w.id) > storeCap(g.f)) return say("Das Lager in Lärchenfall ist voll."); if (!g.mod.rpg.pay(g, pl, w.price)) return say("Dafür fehlen dir Funken.");
		if (w.kind == Goods::Gear) { t.sold |= 1u << n; g.mod.tasche.put(g, pl, w.gear); } else { ++t.n[w.id]; if (w.kind == Goods::Mat) ++p.mats[w.id]; else g.f.add(w.id, 1); } return done("handel.kauf", w.kind == Goods::Gear ? float(int(w.gear.rar)) : 0);
	}
	if (what == "verkauf") {
		if (at(g, pl, Trade::Shop) < 0) return say("Dafür musst du am Ladentisch stehen."); const Gear* q = p.find(n); if (!q) return false; if (q->keep) return say("Dieses Stück ist gesperrt."); if (p.worn(n) >= 0) return say("Dieses Stück trägst du gerade."); const double pays = gearPays(*q); backs.push_back({who, *q, pays}); int mine = 0; for (size_t i = backs.size(); i-- > 0;) if (backs[i].who == who && ++mine > kBackRoom) backs.erase(backs.begin() + std::ptrdiff_t(i));
		p.all.erase(p.all.begin() + (q - p.all.data())); g.mod.rpg.credit(g, pl, pays); return done("handel.verkauf");
	}
	if (what == "zurueck") { if (at(g, pl, Trade::Shop) < 0) return say("Dafür musst du am Ladentisch stehen."); if (int(p.all.size()) >= kBagRoom) return say("Deine Tasche ist voll."); int k = 0; for (size_t i = backs.size(); i-- > 0;) if (backs[i].who == who && k++ == n) { if (!g.mod.rpg.pay(g, pl, backs[i].price)) return say("Dafür fehlen dir Funken."); g.mod.tasche.put(g, pl, backs[i].gear); backs.erase(backs.begin() + std::ptrdiff_t(i)); return done("handel.kauf"); } return false; }
	if (what.rfind("abgeben.", 0) == 0) {
		const int i = at(g, pl, Trade::Shop); if (i < 0) return say("Dafür musst du am Ladentisch stehen."); for (const Wish& w : wishes(g, pl, i)) if (what.substr(8) == w.id) { const int k = std::min({n, w.have, w.left}); if (k <= 0) return say(w.left <= 0 ? "Davon haben sie für heute genug." : "Davon hat Lärchenfall gerade nichts übrig."); open(g, pl, i).n[w.id] += k; g.f.add(w.id, float(-k)); std::vector<int> all; for (int q = 0; q < int(g.players.size()); ++q) if (g.players[size_t(q)].used && g.mod.rpg.stats(g, q)) all.push_back(q); for (int q : all) g.mod.rpg.credit(g, q, std::floor(w.price * k / double(all.size()))); /* die Waren gehoeren allen, der Erloes auch */ return done("handel.verkauf"); } return false;
	}
	const bool lift = what == "aufwerten", tun = what.rfind("stimmen.", 0) == 0, inl = what.rfind("fassen.", 0) == 0;
	if (lift || tun || inl) {
		const int i = at(g, pl, Trade::Smith); if (i < 0) return say("Dafür brauchst du eine Werkbank."); Gear* q = p.find(n); if (!q) return false; static const char* const el[] = {"ohne", "licht", "glut", "frost", "sturm", "dorn", "flut"}; const int e = inl ? int(std::find_if(el, el + 7, [&](const char* s) { return what.substr(7) == s; }) - el) : 0, k = tun ? std::atoi(what.c_str() + 8) : 0; if (inl && (e < 1 || e > 6)) return false; if (inl && int(q->elem) == e) return say("Dieses Element trägt die Waffe schon."); if (tun && (k < 0 || k >= int(q->perks.size()))) return false;
		const Rework r = lift ? raise(g, pl, i, *q) : tun ? tune(*q) : inlay(*q); if (r.why) return say(r.why); const auto it = p.mats.find(r.mat); if (r.n > 0 && (it == p.mats.end() || it->second < r.n)) return say(std::string("Dafür fehlt dir ") + matName(r.mat) + "."); if (!g.mod.rpg.pay(g, pl, r.funken)) return say("Dafür fehlen dir Funken."); p.mats[r.mat] -= r.n;
		if (lift) q->level = r.level; else if (inl) q->elem = Elem(e); else { Rng& D = g.mod.tasche.dice; std::vector<int> free; for (int b = 0; b < kBoons; ++b) { bool used = false; for (size_t j = 0; j < q->perks.size(); ++j) used |= int(j) != k && int(q->perks[j].b) == b; if (!used) free.push_back(b); } const int b = free[size_t(D.next() >> 8) % free.size()]; q->perks[size_t(k)] = {Boon(b), std::round(D.range(.5f, 1) * 100) / 100}; }
		return done("handel.werk", float(int(q->rar)));
	}
	if (what == "nacht") {
		if (at(g, pl, Trade::Rest) < 0) return say("Dafür brauchst du ein Rasthaus."); if (n != 7 && n != 19) return false; if (!g.mod.hueter.fights.empty() || g.nyx.fighting() || g.aur.fighting()) return say("Jetzt schläft niemand. Irgendwo wird gerade gekämpft."); if (!g.mod.rpg.pay(g, pl, bed(g, pl))) return say("Dafür fehlen dir Funken.");
		g.skipTo(n == 7 ? 6.6f : 19.f); g.refresh(); Player& P = g.players[size_t(pl)]; P.m.stamina = P.m.breath = 1; if (P.fight.down <= 0) P.fight.light = std::max(P.fight.light, g.maxLight()); tonic({who, "Ausgeruht", 1, Boon::Lore, kRestLore, kMealTime}); g.emit(EvKind::Toast, -1, here, n == 7 ? "Ein neuer Morgen. Du hast gut geschlafen." : "Es wird Abend. Die Laternen brennen schon."); return done("handel.nacht");
	}
	if (what == "essen") { const int i = at(g, pl, Trade::Rest); return i < 0 ? say("Dafür brauchst du ein Rasthaus.") : serve(n, post(i)->village); }
	return false;
}

// Zeilen: l Figur Stelle Tag Stufe Stuecke {Ware Zahl} | r Figur Preis Stueck | t Figur Platz Eigenschaft Anteil Rest Name
void Market::save(ModLines& l, bool) const {
	for (const Till& t : tills) { std::string o = "l " + lineEsc(t.who) + ' ' + t.post; LineOut w{o}; w.n(t.day).n(t.level).n(double(t.sold)); for (const auto& [k, n] : t.n) { o += ' ' + k; w.n(n); } l.push_back(std::move(o)); }
	for (const Back& b : backs) { std::string o = "r " + lineEsc(b.who); LineOut w{o}; w.n(b.price); gearOut(w, b.gear); l.push_back(std::move(o)); }
	for (const Tonic& t : tonics) { std::string o = "t " + lineEsc(t.who); LineOut w{o}; w.n(t.slot).n(int(t.b)).n(t.k).n(std::ceil(t.left)); o += ' ' + lineEsc(t.name); l.push_back(std::move(o)); }
}
bool Market::read(const ModLines& l, int) {
	for (const std::string& s : l) { LineIn r{s}; const std::string k = r.word(), who = r.word(); if (!r.ok) return false;
		if (k == "l") { Till t; t.who = who; t.post = r.word(); t.day = r.whole(0, 1 << 30); t.level = r.whole(1, kMaxLevel); t.sold = uint32_t(r.whole(0, 1 << 20)); while (r.ok && r.more()) { const std::string id = r.word(); t.n[id] = r.whole(0, 10000); } if (!r.ok || tills.size() > 400) return false; tills.push_back(std::move(t)); }
		else if (k == "r") { Back b; b.who = who; b.price = r.n(); if (!r.ok || !(b.price >= 0) || !gearIn(r, b.gear) || backs.size() > 200) return false; backs.push_back(std::move(b)); }
		else if (k == "t") { Tonic t; t.who = who; t.slot = r.whole(0, 1); t.b = Boon(r.whole(0, kBoons - 1)); t.k = float(r.n()); t.left = float(r.n()); t.name = r.word(); for (char& c : t.name) if (c == '_') c = ' '; if (!r.ok || !(t.k >= 0 && t.k <= 1) || !(t.left >= 0 && t.left <= kMealTime) || tonics.size() > 100) return false; tonics.push_back(std::move(t)); }
		else return false; } return true;
}
uint64_t Market::sig() const { uint64_t h = 7; const auto add = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; }; for (const Till& t : tills) { add(uint64_t(t.day)); add(t.sold + 1); for (const auto& [k, n] : t.n) add(uint64_t(n) + seedOf(k)); } for (const Back& b : backs) add(uint64_t(b.gear.id) + uint64_t(b.price)); for (const Tonic& t : tonics) add(seedOf(t.name)); return h; }
} // namespace aether
