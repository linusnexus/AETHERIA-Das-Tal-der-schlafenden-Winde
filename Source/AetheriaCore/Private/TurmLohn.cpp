// Lohn des Turms der Winde: was an jedem Zehner wartet. Siehe Aether/Turm.h
#include "Aether/Turm.h"
#include "Aether/Game.h"
#include "Aether/Wear.h"

namespace aether {
const TurmLohn& turmLohn(int z) { static const std::array<TurmLohn, kTurmZehner> v = {{
	{"Wurzelsegel", "Knorrgram gibt dir das Tuch, das in seinen Ästen hing. Dein Gleiter trägt jetzt Blattadern.", "Wurzelgänger", nullptr, 1, 0, Boon::Count, 0},
	{"Umhang der Tiefe", "Weich, schwer, riecht nach Moos. Dazu ein Talisman, den Mutter Moder verschluckt hatte.", "Moderbezwinger", "talisman.leben", 0, 1, Boon::Count, 0},
	{"Der lange Atem", "Etwas vom Takt bleibt in dir. Deine Ausdauer wächst für immer um acht Hundertstel.", "Taktbrecher", "talisman.ausdauer", 0, 0, Boon::Wind, .08f},
	{"Räderwerksegel", "Achsenhungers Räder drehen sich auf deinem Gleiter weiter, wenn die Sonne darauf fällt.", "Radläufer", nullptr, 2, 0, Boon::Count, 0},
	{"Umhang der letzten Blüte", "Welkherz hat ihn für jemanden genäht, der wiederkommt. Funken finden dich leichter, vier Hundertstel mehr, für immer.", "Auf halber Höhe", nullptr, 0, 2, Boon::Sparks, .04f},
	{"Distelsegel", "Die Fäden knistern noch. Dazu ein Speer, der in der Hecke steckte.", "Heckenspringer", "arm.spear", 3, 0, Boon::Count, 0},
	{"Ruhig im Sturm", "Kreisch hat geschrien, du bist stehen geblieben. Dein Licht wächst für immer um drei Hundertstel.", "Bändiger der Böen", "talisman.volltreffer", 0, 0, Boon::Life, .03f},
	{"Donnerumhang", "Er wiegt nichts und bewegt sich vor dem Wind. Dazu ein Hammer aus Orgelmetall.", "Der den Donner hört", "arm.hammer", 0, 3, Boon::Count, 0},
	{"Sternensegel", "Der blinde Stern sieht jetzt durch dein Segel. Das Glück bleibt dir gewogen, vier Hundertstel, für immer.", "Sternträger", nullptr, 4, 0, Boon::Luck, .04f},
	{"Der erste Wind", "Du hast ihm den Atem zurückgegeben. Er trägt dich von jetzt an als Umhang. Dein Schaden wächst für immer um drei Hundertstel, und in deiner Tasche liegt ein Zweihänder, himmelsgewebt.", "Atem des Turms", "arm.great", 0, 4, Boon::Might, .03f}}}; return v[size_t(std::clamp(z, 1, kTurmZehner) - 1)]; }
const TurmStoff& turmSegel(int i) { static const TurmStoff v[kTurmSegel] = {{"Wurzelsegel", hex(0x51663a), hex(0xa9b56a), hex(0xe6d9a0), 0}, {"Räderwerksegel", hex(0x2f3d4c), hex(0xb98f4a), hex(0xe9dcb8), 1}, {"Distelsegel", hex(0x3b2f58), hex(0x9a6fd0), hex(0xe4ecff), 2}, {"Sternensegel", hex(0x182244), hex(0xf0dfa6), hex(0xfff6da), 3}}; return v[size_t(std::clamp(i, 1, kTurmSegel) - 1)]; }
const TurmStoff& turmUmhang(int i) { static const TurmStoff v[kTurmUmhang] = {{"Umhang der Tiefe", hex(0x33422a), hex(0x8f9a5c), hex(0xc8a45c), uint8_t(Motif::Vines)}, {"Umhang der letzten Blüte", hex(0x7a4a58), hex(0xe2c7b0), hex(0xd0a24e), uint8_t(Motif::Stalks)}, {"Donnerumhang", hex(0x26324a), hex(0x86a6cc), hex(0xb9c4d2), uint8_t(Motif::Scales)}, {"Der erste Wind", hex(0xc9d6d8), hex(0x4f8f96), hex(0xe0bd6c), uint8_t(Motif::Waves)}}; return v[size_t(std::clamp(i, 1, kTurmUmhang) - 1)]; }
bool turmHat(const Facts& f, const std::string& id, int z) { return f.has("p." + id + ".turm.z" + std::to_string(z)); }
const char* turmTitel(const Facts& f, const std::string& id) { for (int z = kTurmZehner; z > 0; --z) if (turmHat(f, id, z)) return turmLohn(z).titel; return ""; }
int turmTraegt(const Facts& f, const std::string& id, bool umhang) { const int k = int(f.get("p." + id + (umhang ? ".turm.umhang" : ".turm.segel"))); if (k < 1 || k > (umhang ? kTurmUmhang : kTurmSegel)) return 0; for (int z = 1; z <= kTurmZehner; ++z) if ((umhang ? turmLohn(z).umhang : turmLohn(z).segel) == k) return turmHat(f, id, z) ? k : 0; return 0; } // nur, was man sich geholt hat
} // namespace aether
