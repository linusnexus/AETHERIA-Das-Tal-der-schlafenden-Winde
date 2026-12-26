// Ausgaenge des Kerns fuer die Oberflaeche im Browser (Web/ui/ui.js). Genau einmal einbinden (Web/spiel.cpp) und nach dem Anlegen der Sitzung ui::quelle(session) rufen.
// Alle Zeiger gelten bis zum naechsten Aufruf desselben Ausgangs. Im Browser: UTF8ToString(core._uiBild()) usw., Texte herein mit ccall(…, ['string']).
#pragma once
#include "Aether/HudData.h"
#include "Aether/Session.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#elif !defined(EMSCRIPTEN_KEEPALIVE)
#define EMSCRIPTEN_KEEPALIVE
#endif

namespace ui { inline aether::Session* S = nullptr; inline void quelle(aether::Session& s) { S = &s; } }

extern "C" {
EMSCRIPTEN_KEEPALIVE const char* uiFest() { return ui::S ? aether::uiFest(*ui::S).c_str() : "{}"; }
EMSCRIPTEN_KEEPALIVE const char* uiBild() { return ui::S ? aether::uiBild(*ui::S).c_str() : ""; }
EMSCRIPTEN_KEEPALIVE const char* uiSeite(const char* name) { return ui::S && name ? aether::uiSeite(*ui::S, name).c_str() : "null"; }
EMSCRIPTEN_KEEPALIVE int uiAuftrag(const char* t) { return ui::S && t ? aether::uiAuftrag(*ui::S, t) : 0; }
EMSCRIPTEN_KEEPALIVE int uiBefehl(const char* name, const char* wert) { return ui::S && name ? aether::uiBefehl(*ui::S, name, wert ? wert : "") : 0; }
}
