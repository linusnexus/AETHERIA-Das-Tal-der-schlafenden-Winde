// Ausgaenge des Kerns fuer Spielstaende (Web/speicher.js, verbinde). Genau einmal einbinden (Web/spiel.cpp) und nach dem Anlegen der Sitzung stand::quelle(session, tabelle) rufen.
// Zeiger gelten bis zum naechsten Aufruf. Die Tabelle ist dieselbe, aus der Session::files liest.
#pragma once
#include "Aether/ViewMenu.h"
#include <map>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#elif !defined(EMSCRIPTEN_KEEPALIVE)
#define EMSCRIPTEN_KEEPALIVE
#endif

namespace stand { inline aether::Session* S = nullptr; inline std::map<std::string, std::string>* T = nullptr; inline std::string text; inline void quelle(aether::Session& s, std::map<std::string, std::string>& t) { S = &s; T = &t; } inline const char* halt(std::string t) { text = std::move(t); return text.c_str(); } inline const std::string& ich() { static const std::string n = "spieler"; return S ? S->userId : n; } }

extern "C" {
EMSCRIPTEN_KEEPALIVE const char* standText() { return stand::halt(stand::S && !stand::S->title ? stand::S->g.save() : std::string()); }           // leer: auf dem Titelbild gibt es nichts zu sichern
EMSCRIPTEN_KEEPALIVE const char* standKarte(const char* t) { return stand::halt(aether::viewCard(t ? t : "", stand::ich())); }                     // prueft den ganzen Stand
EMSCRIPTEN_KEEPALIVE const char* standWeiter(const char* t) { return stand::halt(aether::Game::strip(t ? t : "", stand::ich())); }                 // ohne Mitspielende
EMSCRIPTEN_KEEPALIVE const char* standEigen(const char* t) { return stand::halt(aether::Game::claim(t ? t : "", stand::ich())); }                 // Stand von einem anderen Rechner: die Figur des Gastgebers wird die eigene
EMSCRIPTEN_KEEPALIVE int standLade(const char* t) { // oeffnet einen beliebigen Stand mit Abblende, auch einen Vorgaenger oder eine Datei
	aether::SaveCard c; if (!stand::S || !stand::T || !t || !aether::Game::card(t, stand::ich(), c)) return 0; (*stand::T)["geoeffnet"] = t; stand::S->hud.req.push_back({aether::HostReq::Load, "geoeffnet"}); return 1;
}
}
