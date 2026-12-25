// Der echte Kern mit den Ausgaengen aus Web/stand_aus.h und Web/ui_aus.h, ohne Bild und Klang: Probe fuer Web/speicher.js (kern.mjs) und fuer die Menueseiten (rundgang.mjs)
#include "../../Web/stand_aus.h"
#include "../../Web/ui_aus.h"
using namespace aether;
static Session S; static std::map<std::string, std::string> T;
extern "C" {
EMSCRIPTEN_KEEPALIVE int probeStart() { S.files.read = [](const std::string& n, std::string& t) { const auto i = T.find(n); if (i == T.end()) return false; t = i->second; return true; }; S.files.write = [](const std::string& n, const std::string& t) { T[n] = t; EM_ASM({ Module.sichern && Module.sichern(UTF8ToString($0), UTF8ToString($1)); }, n.c_str(), t.c_str()); return true; }; S.start(false); stand::quelle(S, T); ui::quelle(S); return 1; }
EMSCRIPTEN_KEEPALIVE void probeDatei(const char* n, const char* t) { T[n] = t; }
EMSCRIPTEN_KEEPALIVE void probeSchritt(float sek) { const InputState in; for (float t = 0; t < sek; t += 1 / 30.f) S.frame(1 / 30.f, in, 1280, 720); }
}
