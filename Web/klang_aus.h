// Ausgaenge des Kerns fuer den Klang im Browser: Gegenstueck zu ausKern in Web/klang/klang.js. Genau einmal einbinden (Web/spiel.cpp).
// Nach jedem Show::tick klang::schritt(show), je Bild einmal klangBild aus JavaScript. Zeiger gelten bis zum naechsten klangBild.
#pragma once
#include "Aether/Hear.h"
#include "Aether/Options.h"
#include "Aether/Synth.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

namespace klang {
inline aether::Hearing H; inline aether::Show* S = nullptr; inline aether::Options* O = nullptr; inline std::vector<aether::Cue> extra;
inline void quelle(aether::Show& s, aether::Options& o) { S = &s; O = &o; H.reset(); } // beim Anlegen und nach dem Laden eines Spielstands
inline void schritt(const aether::Show& s) { H.listen(s); }
}

extern "C" {
EMSCRIPTEN_KEEPALIVE const char* klangAufbau() { return aether::hearLayout().c_str(); }
EMSCRIPTEN_KEEPALIVE const uint32_t* klangBild(int still) { // Zeiger auf Kopf, Einsaetze, Schleifen, Reihenfolge. still: das Spiel haelt an, die Welt tritt zurueck
	klang::H.add(klang::extra, klang::S->now); klang::extra.clear(); klang::H.build(*klang::S, *klang::O, still != 0);
	auto at = [](const void* p) { return uint32_t(reinterpret_cast<uintptr_t>(p)); }; static uint32_t t[4]; t[0] = at(&klang::H.head); t[1] = at(klang::H.cues.data()); t[2] = at(klang::H.loops.data()); t[3] = at(klang::H.rank.data()); return t;
}
EMSCRIPTEN_KEEPALIVE void klangEnde(uint32_t key) { klang::H.ended(key); }
EMSCRIPTEN_KEEPALIVE void klangSpiel(const char* id, float laut, float hoehe) { klang::extra.push_back({id, {}, laut, hoehe, true}); } // aus der Oberflaeche, ohne Ort
EMSCRIPTEN_KEEPALIVE void klangRegler(const char* name, float wert) { // laut musik klang stimmen oberflaeche, 0..1
	for (const auto& q : aether::Options::sliders()) if (std::string(q.key) == name) klang::O->*(q.v) = aether::clampf(wert, q.lo, q.hi);
}
}
