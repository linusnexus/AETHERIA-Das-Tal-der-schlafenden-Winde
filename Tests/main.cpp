#include "test.h"
#include <chrono>
#include <cstring>
int main(int argc, char** argv) { // Filter: Teilstring des Namens
	int run = 0; for (const Case& c : cases()) { if (argc > 1 && !strstr(c.name, argv[1])) continue; const int f0 = fails(); const auto t = std::chrono::steady_clock::now(); c.fn(); ++run; printf("%s %s (%.2f s)\n", fails() == f0 ? "[ok]    " : "[FEHLER]", c.name, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count()); fflush(stdout); }
	printf("%d Tests, %d Fehler\n", run, fails()); return fails() || !run ? 1 : 0; }
