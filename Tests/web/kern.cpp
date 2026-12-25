// Der echte Kern mit den Ausgaengen aus Web/stand_aus.h, ohne Bild und Klang: Probe fuer Web/speicher.js (kern.mjs)
#include "../../Web/stand_aus.h"
#include "Aether/HudData.h"
#include "Aether/Session.h"
using namespace aether;
static Session S; static std::map<std::string, std::string> T; static std::string aus;
extern "C" {
EMSCRIPTEN_KEEPALIVE int probeStart() { S.files.read = [](const std::string& n, std::string& t) { const auto i = T.find(n); if (i == T.end()) return false; t = i->second; return true; }; S.files.write = [](const std::string& n, const std::string& t) { T[n] = t; return true; }; S.start(false); stand::quelle(S, T); return 1; }
EMSCRIPTEN_KEEPALIVE int probeBefehl(const char* n, const char* w) { return uiBefehl(S, n, w); }
EMSCRIPTEN_KEEPALIVE const char* probeSeite(const char* n) { return (aus = uiSeite(S, n)).c_str(); }
EMSCRIPTEN_KEEPALIVE void probeSchritt(float sek) { const InputState in; for (float t = 0; t < sek; t += 1 / 30.f) S.frame(1 / 30.f, in, 1280, 720); }
}
