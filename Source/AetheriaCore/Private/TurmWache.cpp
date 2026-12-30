// Wendla, die Waechterin des Turms: sie fuehrt das Buch der Steiger, haelt das Feuer und redet mit, wer hinaufwill. Ihr Tag haengt nur an der Uhr
#include "Aether/Figure.h"
#include "Aether/Folk.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"
#include "Aether/Turm.h"

namespace aether {
std::vector<Spot> turmWacheTag(); // TurmAussen.cpp
void turmWache(Game& g) { Npc n; n.name = "Wendla"; n.height = 1.02f; n.style = uint8_t(kTurmWache); n.w.agile = true; n.home = "windturm"; n.day = turmWacheTag(); g.npcs.push_back(std::move(n)); g.npcPlace(g.npcs.back()); }
Look turmWacheLook() { Look l; l.seed = 9021; l.h = 1.02f; l.style = HairStyle::Braids; l.hair = hex(0xb9b2a4); l.skin = hex(0xb07a56); l.coat = hex(0x3f5a66); l.lining = hex(0xb59a5c); l.shirt = hex(0xe2d8c0); l.pants = hex(0x4a4640); l.boots = hex(0x4a3628); l.trim = hex(0xb08a48); l.cape = true; l.bag = false; l.scarfOn = true; l.scarf = hex(0xd8cbab); l.iris = 3; l.brow = 1; return l; }
HeroLook turmWacheHero() { using S = Shape8; // gross, hager, wach: zwanzig Jahre Treppen und Wind
	HeroLook l = heroDice(90211u, 3, -1.f); for (const auto& q : {std::pair{S::Alter, .55f}, {S::Muskeln, .40f}, {S::Gewicht, -.20f}, {S::Groesse, .30f}, {S::Schultern, .28f}, {S::Gesicht, .25f}, {S::Wangenknochen, .50f}, {S::Wangen, -.28f}, {S::NaseLaenge, .30f}, {S::NaseHoecker, .35f}, {S::AugenForm, -.15f}, {S::AugenWinkel, -.12f}, {S::KinnVor, .15f}, {S::MundBreite, .18f}, {S::Mundwinkel, .18f}}) l.body[q.first] = q.second;
	l.body.skin = hex(0xb07a56); l.body.lip = hex(0x8f5546); l.hair = "reihen"; l.hairC.root = hex(0x6e6a64); l.hairC.tip = hex(0xcfc8ba); l.hairC.streak = hex(0xf2eee4, .35f); l.hairC.grey = .5f; l.beard = "ohne"; clampHero(l); return l;
}
bool turmWacheTalk(Facts& f, const std::string& npc, float hour, std::vector<DialogLine>& d) {
	if (npc != "Wendla") return false; const auto sag = [&](const char* t) { d.push_back({npc, t}); }; const auto erst = [&](const char* k) { const std::string q = std::string("gesagt.wendla.") + k; if (f.has(q)) return false; f.set(q, 1); return true; };
	int best = 0; for (const auto& kv : f.v) if (kv.first.size() > 7 && kv.first.rfind("p.", 0) == 0 && kv.first.compare(kv.first.size() - 5, 5, ".turm") == 0) best = std::max(best, int(kv.second));
	if (erst("gruss")) { sag("Tür zu, es zieht. Ach was, hier zieht es immer. Ich bin Wendla, ich führe das Buch."); sag("Hundert Stockwerke. Der alte Aufgang ist dort hinten eingestürzt, darum trägt dich der Wind. Stell dich in die Mitte auf das Gitter, dann geht es hinauf."); sag("Gehen kannst du jederzeit. Und wer einen Zehner geschafft hat, darf beim nächsten Mal dort anfangen. Das stellst du an der Windrose ein."); return true; }
	struct W { int ab; const char *k, *t; }; static const W w[] = {{100, "s100", "Hundert. Ich habe die Seite leer gelassen, zwanzig Jahre lang. Setz dich. Du schreibst sie selbst."}, {90, "s90", "Neunzig! Ab dort steht im Buch nichts mehr, nur ein Tintenfleck. Ruh dich aus, bevor du weitergehst. Wirklich."}, {60, "s60", "Über sechzig. Früher haben sie dort oben gewohnt. Wenn du etwas siehst, das noch Namen trägt, sag ihn mir."}, {30, "s30", "Dreissig hinter dir. Ich habe dir eine Zeile mit Rand gegeben, das bekommt nicht jeder."}, {10, "s10", "Der erste Zehner! Die Belohnung hängt am Stoffgestell oder liegt in deiner Tasche. Verlieren kannst du sie nicht mehr."}, {1, "s1", "Du warst oben und bist wieder da. So herum gefällt es mir am besten."}};
	for (const W& q : w) if (best >= q.ab && erst(q.k)) { sag(q.t); return true; }
	static const char* const nacht[] = {"Nachts hört man ihn atmen. Erst habe ich gezählt, inzwischen schlafe ich dabei ein.", "Setz dich ans Feuer. Hinauf geht es auch morgen noch."};
	static const char* const tag[] = {"Die Bahnen an der Wand haben die früheren Steiger gelassen. Je Zehner ein Strich. Zähl nach, wo die meisten aufgehört haben.", "Der Wächter eines Zehners kennt nur drei, vier Kniffe. Aber die kennt er gut. Schau ihm zuerst zu.", "Wenn oben eine Regel angesagt ist, lies sie zweimal. Ich habe Leute mit angesengten Ohren zurückbekommen.", "Der Ständer? Alles liegen gelassen. Klettern macht ehrlich, was das Gepäck angeht.", "Steigt ihr zu zweit, wird es oben enger, aber es kommt auch jemand, der einen aufhebt.", "Im Dunkeln halten die Lichter nur, wenn jemand sie bewacht. Drei Schalen, zwei Hände. Rechne selbst.", "Fünfzig Schritte unter der Spitze hängt noch ein Klangrohr aus der ersten Zeit. Bei Nordwind stimmt es die ganze Halle um."};
	const bool n = hour > 21.5f || hour < 5.5f; const std::string k = n ? "gesagt.wendla.nacht" : "gesagt.wendla.tag"; const int i = int(f.get(k)), m = n ? int(std::size(nacht)) : int(std::size(tag)); f.set(k, float((i + 1) % m)); sag(n ? nacht[i % m] : tag[i % m]); return true;
}
} // namespace aether
