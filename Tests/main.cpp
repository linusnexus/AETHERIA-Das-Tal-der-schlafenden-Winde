#include "Aether/Game.h"
#include "test.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
#include <map>
#include <sys/wait.h>
#include <unistd.h>
#endif
// aether_tests                      alle Tests nacheinander
// aether_tests text ...             nur Tests, deren Name einen der Texte enthaelt
// aether_tests --teil I/N ...       nur jeder N-te Test, I von 1 bis N (steht zuvorderst)
// aether_tests --parallel N [text]  Welt einmal bauen, dann jeden Test in einem eigenen Prozess, N zugleich (nicht unter Windows)
const aether::Game& protoGame() { static const std::unique_ptr<aether::Game> g = [] { auto q = std::make_unique<aether::Game>(); q->init(false); return q; }(); return *g; }
static bool runOne(const Case& c) {
	const int f0 = fails(); const auto t = std::chrono::steady_clock::now(); c.fn(); const bool ok = fails() == f0;
	printf("%s %s (%.2f s)\n", ok ? "[ok]    " : "[FEHLER]", c.name, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count()); fflush(stdout); return ok;
}
int main(int argc, char** argv) {
#ifdef __EMSCRIPTEN__
	const char* range = nullptr;
	if (argc > 2 && !strcmp(argv[1], "--gruppe")) { range = argv[2]; argv += 2; argc -= 2; }
#endif
	int part = 1, parts = 1; if (argc > 2 && !strcmp(argv[1], "--teil")) { if (sscanf(argv[2], "%d/%d", &part, &parts) != 2 || part < 1 || part > parts) { printf("--teil erwartet I/N\n"); return 2; } argv += 2; argc -= 2; }
	[[maybe_unused]] int par = 0; int a = 1; if (argc > 2 && !strcmp(argv[1], "--parallel")) { par = std::max(1, atoi(argv[2])); a = 3; }
	std::vector<const Case*> todo; for (const Case& c : cases()) { bool in = a >= argc; for (int k = a; k < argc; ++k) in |= strstr(c.name, argv[k]) != nullptr; if (in) todo.push_back(&c); }
	if (parts > 1) { std::vector<const Case*> own; for (size_t i = 0; i < todo.size(); ++i) if (int(i % size_t(parts)) == part - 1) own.push_back(todo[i]); todo = own; }
#ifdef __EMSCRIPTEN__
	// Node kann keinen Prozess mit fork abspalten. Kleine Gruppen trennen die Weltkopien.
	if (range && !strcmp(range, "anzahl")) { printf("%zu\n", todo.size()); return todo.empty(); }
	if (range) {
		size_t begin, end;
		if (sscanf(range, "%zu-%zu", &begin, &end) != 2 || begin >= end || end > todo.size()) return 2;
		todo = std::vector<const Case*>(todo.begin() + begin, todo.begin() + end);
	}
#endif
	int ok = 0;
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
	if (par) {
		std::reverse(todo.begin(), todo.end()); /* die langen Tests stehen hinten: zuerst starten */ protoGame(); for (void (*w)() : warm()) w(); fflush(stdout); std::map<pid_t, std::pair<const Case*, FILE*>> run; size_t next = 0;
		while (next < todo.size() || !run.empty()) {
			if (next < todo.size() && int(run.size()) < par) { FILE* f = tmpfile(); const pid_t p = fork(); if (p == 0) { dup2(fileno(f), 1); dup2(fileno(f), 2); alarm(kSlow > 1 ? 1500 : 900); /* Wanduhr, nur gegen Haenger; unter Last braucht der Huetertest 480 s. */ /* der Speicherwaechter braucht das Mehrfache */ const bool good = runOne(*todo[next]); fflush(stdout); _exit(good ? 0 : 1); } run[p] = {todo[next++], f}; continue; }
			int st = 0; const pid_t p = wait(&st); const auto it = run.find(p); if (it == run.end()) continue; FILE* f = it->second.second; rewind(f); char b[4096]; for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) fwrite(b, 1, n, stdout); fclose(f);
			if (WIFEXITED(st) && WEXITSTATUS(st) == 0) ++ok; else if (!WIFEXITED(st) || WEXITSTATUS(st) > 1) printf("[FEHLER] %s abgebrochen (Status %d)\n", it->second.first->name, st); fflush(stdout); run.erase(it);
		}
	} else
#endif
	{ if (todo.size() > 1) protoGame(); /* wie oben: erst die Welt, sonst fehlen dem ersten Test die Doerfer und Laeden */ for (const Case* c : todo) ok += runOne(*c); }
	printf("%d ok, %d fehlerhaft, %d erwartet\n", ok, int(todo.size()) - ok, int(todo.size())); return todo.empty() || ok != int(todo.size()) ? 1 : 0;
}
