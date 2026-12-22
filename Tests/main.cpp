#include "test.h"
#include <chrono>
#include <cstdlib>
#include <cstring>
// aether_tests                 alle Tests
// aether_tests --liste [text]  nur Nummern der passenden Tests ausgeben (fuer den parallelen Lauf)
// aether_tests --nr N          genau ein Test
// aether_tests text            Tests, deren Name den Text enthaelt
int main(int argc, char** argv) {
	const bool list = argc > 1 && !strcmp(argv[1], "--liste"), one = argc > 2 && !strcmp(argv[1], "--nr"); const int nr = one ? atoi(argv[2]) : -1; const char* filter = list ? (argc > 2 ? argv[2] : nullptr) : one ? nullptr : argc > 1 ? argv[1] : nullptr;
	int run = 0; const auto& all = cases();
	for (int i = 0; i < int(all.size()); ++i) {
		const Case& c = all[size_t(i)]; if ((one && i != nr) || (filter && !strstr(c.name, filter))) continue; if (list) { printf("%d\n", i); ++run; continue; }
		const int f0 = fails(); const auto t = std::chrono::steady_clock::now(); c.fn(); ++run; printf("%s %s (%.2f s)\n", fails() == f0 ? "[ok]    " : "[FEHLER]", c.name, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count()); fflush(stdout);
	}
	if (!list) printf("%d Tests, %d Fehler\n", run, fails());
	return fails() || !run ? 1 : 0;
}
