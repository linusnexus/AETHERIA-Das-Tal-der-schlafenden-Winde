#include "atlas.h"
int main(int argc, char** argv) { if (argc < 2) return 2; aether::World w; w.build(false); FILE* f = fopen(argv[1], "wb"); if (!f) return 1; const std::string t = atlas(w); fwrite(t.data(), 1, t.size(), f); return fclose(f) ? 1 : 0; }
