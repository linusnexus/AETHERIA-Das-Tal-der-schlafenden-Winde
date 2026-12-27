// Ersatz fuer emscripten.h: damit laesst sich Web/spiel.cpp ohne Browser uebersetzen (Tests/tools/ladezeit.cpp). JavaScript faellt weg, EM_JS bleibt eine Ansage, den Rumpf schreibt, wer es braucht.
#pragma once
#define EMSCRIPTEN_KEEPALIVE
#define EM_ASM(...) ((void)0)
#define EM_JS(ret, name, params, ...) ret name params
