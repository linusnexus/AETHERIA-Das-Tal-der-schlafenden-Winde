#pragma once
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
namespace aether { struct Game; }
const aether::Game& protoGame(); // einmal je Programm gebaute Welt ohne Spieler; Tests kopieren sie, statt neu zu bauen
struct Case { const char* name; void (*fn)(); };
inline std::vector<Case>& cases() { static std::vector<Case> c; return c; }
inline std::vector<void (*)()>& warm() { static std::vector<void (*)()> w; return w; } // einmal vor dem Aufteilen in Prozesse
inline int& fails() { static int f = 0; return f; }
struct Reg { Reg(const char* n, void (*f)()) { cases().push_back({n, f}); } };
#define TEST(id, text) static void id(); static Reg reg_##id(text, id); static void id()
#define CHECK(c, ...) do { if (!(c)) { ++fails(); printf("  FEHLER %s:%d  %s  ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); printf("\n"); } } while (0)
#if defined(__SANITIZE_ADDRESS__)
static constexpr double kSlow = 6; // Pruef-Build mit Speicherwaechter: Zeitgrenzen gelten nur im normalen Build
#else
static constexpr double kSlow = 1;
#endif
