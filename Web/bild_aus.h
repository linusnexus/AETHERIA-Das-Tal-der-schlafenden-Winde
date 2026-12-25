// Ausgaenge des Kerns fuer den Zeichner im Browser: Gegenstueck zu ausKern in Web/bild/quelle.js. Genau einmal einbinden (Web/spiel.cpp) und nach dem Anlegen bild::quelle(frame, stage) rufen.
// Alle Zeiger gelten bis zum naechsten Frame::build beziehungsweise bis zum naechsten bildNetz.
#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "Aether/Frame.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

namespace bild {
inline const aether::Frame* F = nullptr; inline const aether::Stage* S = nullptr;
inline void quelle(const aether::Frame& f, const aether::Stage& s) { F = &f; S = &s; }
inline uint32_t Neu = 0; // zaehlt neue Sitzungen (Laden, Titel): ihre Netzstaende beginnen wieder bei null, im Browser muss trotzdem alles neu geladen werden
enum Art { Skin, Prop, Geo };
struct Netz { uint32_t v, nv, i, ni, teil, nt; float upTo; uint32_t knochen, id, skin, schritt; }; // Zeiger als Zahl, in dieser Reihenfolge liest quelle.js
}

extern "C" {
EMSCRIPTEN_KEEPALIVE const char* bildAufbau() { return aether::frameLayout().c_str(); }
EMSCRIPTEN_KEEPALIVE const float* bildKopf() { return reinterpret_cast<const float*>(&bild::F->head); }
EMSCRIPTEN_KEEPALIVE const uint32_t* bildListen() { // je Liste Zeiger, Anzahl, Schrittweite
	constexpr size_t N = size_t(aether::FrameList::Count); static uint32_t t[N * 3];
	for (size_t k = 0; k < N; ++k) { const auto& l = bild::F->list[k]; t[k * 3] = uint32_t(reinterpret_cast<uintptr_t>(l.p)); t[k * 3 + 1] = l.n; t[k * 3 + 2] = l.stride; }
	return t;
}
EMSCRIPTEN_KEEPALIVE uint32_t bildPlaetze(int art) { return uint32_t(art == bild::Skin ? bild::S->skins.size() : art == bild::Prop ? bild::S->propMeshes.size() : bild::F->geos.size()); }
EMSCRIPTEN_KEEPALIVE uint32_t bildNetzstand(int art, uint32_t k) { // 0: gibt es nicht
	if (k >= bildPlaetze(art)) return 0;
	if (art == bild::Skin) return bild::S->skins[k].m ? bild::S->skins[k].rev + 1 + bild::Neu * 1000000u : 0;
	if (art == bild::Prop) return bild::S->propMeshes[k].m ? bild::S->propMeshes[k].rev + 1 + bild::Neu * 1000000u : 0;
	return bild::F->geos[k].g ? bild::F->geos[k].rev + 1 + bild::Neu * 1000000u : 0;
}
EMSCRIPTEN_KEEPALIVE const uint32_t* bildNetz(int art, uint32_t k, uint32_t stufe) { // flaches Netz einer Stufe, 0 wenn es sie nicht gibt
	static aether::FlatMesh m; static aether::FluxMesh x; static bild::Netz n; if (!bildNetzstand(art, k)) return nullptr;
	auto fill = [](const auto& o, float upTo, size_t bones, const std::string& id, const std::string& skin) {
		auto at = [](const void* p) { return uint32_t(reinterpret_cast<uintptr_t>(p)); };
		n = {at(o.v.data()), uint32_t(o.v.size()), at(o.i.data()), uint32_t(o.i.size()), at(o.part.data()), uint32_t(o.part.size()), upTo, uint32_t(bones), at(id.c_str()), at(skin.c_str()), uint32_t(sizeof o.v[0])};
		return reinterpret_cast<const uint32_t*>(&n);
	};
	static const std::string none;
	if (art == bild::Geo) { if (stufe) return nullptr; const auto& g = bild::F->geos[k]; aether::flat(*g.g, x); return fill(x, 1e6f, 0, g.id, none); }
	if (art == bild::Skin) { const auto& s = *bild::S->skins[k].m; if (stufe >= s.lod.size()) return nullptr; aether::flat(s, stufe, m); return fill(m, m.upTo, s.bones.size(), s.id, s.skin); }
	const auto& p = *bild::S->propMeshes[k].m; if (stufe >= p.lod.size()) return nullptr; aether::flat(p, stufe, m); return fill(m, m.upTo, 0, p.id, p.skin);
}
}
