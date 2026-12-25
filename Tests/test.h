#pragma once
#include <chrono>
#include <cstdio>
#include <ctime>
#include <functional>
#include <string>
#include <vector>
namespace aether { struct Game; }
const aether::Game& protoGame(); // einmal je Programm gebaute Welt ohne Spieler; Tests kopieren sie, statt neu zu bauen
extern const char *const kSrcDir, *const kDocsDir, *const kSavesDir, *const kRootDir; // Ordner des Projekts, siehe paths.cpp
struct Case { const char* name; void (*fn)(); };
inline std::vector<Case>& cases() { static std::vector<Case> c; return c; }
inline std::vector<void (*)()>& warm() { static std::vector<void (*)()> w; return w; } // einmal vor dem Aufteilen in Prozesse
inline int& fails() { static int f = 0; return f; }
struct Reg { Reg(const char* n, void (*f)()) { cases().push_back({n, f}); } };
#define TEST(id, text) static void id(); static Reg reg_##id(text, id); static void id()
#define CHECK(c, ...) do { if (!(c)) { ++fails(); printf("  FEHLER %s:%d  %s  ", __FILE__, __LINE__, #c); printf("" __VA_ARGS__); printf("\n"); } } while (0)
// Rechenzeit dieses Threads in s: Zeitgrenzen haengen so nicht davon ab, was auf dem Rechner sonst noch laeuft
inline double cpuSeconds() {
#if defined(CLOCK_THREAD_CPUTIME_ID) && !defined(_WIN32)
	timespec t{}; if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t) == 0) return double(t.tv_sec) + double(t.tv_nsec) * 1e-9;
#endif
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
#if defined(__SANITIZE_ADDRESS__)
static constexpr double kSlow = 10; // Pruef-Build mit Speicherwaechter: Zeitgrenzen gelten nur im normalen Build
#else
static constexpr double kSlow = 1;
#endif
