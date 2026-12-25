// Schreibt Musterseiten der Tasche als JSON: aether_bag <ordner>. Fuer Tools/tasche.mjs und die Probeseite Web/ui/tasche-probe.html.
#include "../bag_sample.h"
#include <cstdio>
#include <filesystem>
static void put(const std::string& dir, const std::string& name, const std::string& j) { const std::string p = dir + "/" + name + ".json"; if (FILE* f = std::fopen(p.c_str(), "wb")) { std::fwrite(j.data(), 1, j.size(), f); std::fclose(f); std::printf("%s %zu\n", p.c_str(), j.size()); } }
int main(int argc, char** argv) {
	const std::string dir = argc > 1 ? argv[1] : "."; std::filesystem::create_directories(dir);
	for (int n : {0, 12, 160}) { const auto b = sample::bag(n); const std::string s = std::to_string(n); put(dir, "tasche-" + s, bagJson(b)); put(dir, "sammlung-" + s, collectionJson(sample::collection(b))); put(dir, "schnellwahl-" + s, quickJson(sample::quick(b))); }
	put(dir, "werte-0", statsJson(sample::stats(0))); put(dir, "werte-12", statsJson(sample::stats(6))); put(dir, "fertigkeiten-0", skillsJson(sample::skills(0, 0))); put(dir, "fertigkeiten-12", skillsJson(sample::skills(6, 2))); put(dir, "fertigkeiten-160", skillsJson(sample::skills(12, 0)));
}
