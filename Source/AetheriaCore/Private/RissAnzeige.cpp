// Was die Anzeige von einem Riss weiss: Raum, Regeln, Faeden, wohin es geht
#include "Aether/Game.h"
#include "ViewJson.h"
#include "Aether/Riss.h"

namespace aether {
void rissTafel(Json& j, const Game& g, int pl) {
	const Riss& U = g.mod.riss; const RissPlan& P = U.plan(); const RissRaum& R = P.raum[size_t(U.raum)]; j.key("riss").open('{').put("nr", U.raum).put("von", P.schritte()).put("t", rissTeilName(R.teil)).put("st", P.stufe).put("lage", U.frei() ? "frei" : U.kampf ? "lauf" : "leer").put("best", U.best(g, pl)).put("faeden", U.faeden).put("zeit", int(U.t)); if (P.regeln) j.put("r", "riss").put("rn", rissRegelText(P.regeln)); if (U.kampf && R.wellen > 1) j.put("welle", std::min(U.welle, R.wellen)).put("wellen", R.wellen); if (U.kampf && R.auf != RissAuftrag::Waechter) j.put("rest", U.rest); j.close('}');
}
V3 rissZiel(const Game& g, int pl, std::string& wort) {
	const Riss& U = g.mod.riss; const RissPlan& P = U.plan(); const RissRaum& R = P.raum[size_t(U.raum)]; const V3 p = g.players[size_t(pl)].m.p; if (U.frei()) { wort = "Der Riss ist zu. Tiefer liegt der nächste, oder du gehst hinaus."; return R.p + yawDir(R.raus) * 9.f; } if (U.kampf) { wort = R.auf == RissAuftrag::Waechter ? "Besiege, wer den Riss offen hält." : R.auf == RissAuftrag::Gezeichnet ? "Der Grosse und sein Gefolge." : "Räume den Raum. Dann näht sich der nächste Steg."; return R.p; }
	if (R.auf == RissAuftrag::Schatz && rissRaumBei(P, p) == U.raum) { wort = "Eine Truhe. Niemand bewacht sie. Angeblich."; return R.p; } const int hier = rissRaumBei(P, p, 2); if (hier >= 0 && hier < U.raum) { V3 a, b; rissSteg(P, hier + 1, a, b); wort = "Über den Steg in den nächsten Raum."; return distXY(p, a) < 3 ? b : a; } wort = "Geh in die Mitte."; return R.p;
}
} // namespace aether
