// Zweite Haelfte der Geschichte: Freischaltung der Hueter, Akte
#include "spiel.h"
#include "Aether/Saga.h"
#include <set>

static void beat(Facts& f, const char* id) { f.set(std::string("boss.") + id + ".besiegt", 1); }

// ------------------------------------------------------------------ Freischaltung nach Plan
TEST(saga_gates, "Saga: Hüter öffnen in der Reihenfolge des Plans, und jedes geschlossene Tor nennt in einem Satz, was fehlt") {
	const auto& W = wardenInfos(); CHECK(int(W.size()) == kWardens, "%d", int(W.size())); std::set<std::string> ids, names; for (const WardenInfo& w : W) { ids.insert(w.id); names.insert(w.name); } CHECK(ids.size() == W.size() && names.size() == W.size());
	Facts f; for (const WardenInfo& w : W) { const char* why = wardenWhy(f, w.id); CHECK(!wardenOpen(f, w.id) && why && *why, "%s", w.id); }
	auto open = [&](std::initializer_list<const char*> l) { std::set<std::string> want(l.begin(), l.end()), got; for (const WardenInfo& w : W) if (wardenOpen(f, w.id) && !wardenWon(f, w.id)) got.insert(w.id); std::string g; for (const auto& s : got) g += s + " "; CHECK(got == want, "offen: %s", g.c_str()); };
	open({}); f.set("glocke.1", 1); open({"mahlgast", "ormund"}); beat(f, "mahlgast"); open({"saeumer", "eldorn", "ormund"}); beat(f, "eldorn"); open({"saeumer", "velune", "ormund"}); beat(f, "saeumer"); open({"velune", "heimweh", "ormund"});
	beat(f, "ormund"); open({"velune", "heimweh", "glimmrachen"}); beat(f, "heimweh"); open({"velune", "glimmrachen", "thalassa"}); f.set("glocke.2", 1); open({"velune", "glimmrachen", "thalassa", "halmar", "hortulan"}); beat(f, "halmar"); beat(f, "hortulan"); open({"velune", "glimmrachen", "thalassa", "strohkoenig"});
	f.set("glocke.3", 1); open({"velune", "glimmrachen", "thalassa", "strohkoenig", "unk", "hecke"}); beat(f, "thalassa"); beat(f, "strohkoenig"); CHECK(!wardenOpen(f, "ysra")); beat(f, "hecke"); open({"velune", "glimmrachen", "unk", "ysra"});
	for (const char* w : {"velune", "glimmrachen", "unk", "ysra"}) beat(f, w); open({}); f.set("umbrael.offen", 1); f.set("garten.blueht", 1); open({"nyxar", "aurelion"}); f.set("nyxar.besiegt", 1); f.set("aurelion.befreit", 1); open({}); CHECK(sagaAct(f) == 0);
	f.set("faden.ende", 2); CHECK(sagaAct(f) == 1); open({"trommler", "siebenschnur", "reif", "frostine"}); beat(f, "trommler"); beat(f, "siebenschnur"); open({"skerrin", "reif", "frostine"}); beat(f, "reif"); beat(f, "frostine"); open({"skerrin", "firnvater"}); beat(f, "skerrin"); CHECK(sagaAct(f) == 1); beat(f, "firnvater"); CHECK(sagaAct(f) == 2);
	open({"schlacke", "aschenbraut", "zeigerstich", "sandmann"}); beat(f, "schlacke"); beat(f, "aschenbraut"); beat(f, "zeigerstich"); beat(f, "sandmann"); open({"vharok", "orun"}); beat(f, "vharok"); beat(f, "orun"); CHECK(sagaAct(f) == 3); open({"kaelis", "kantor"});
	beat(f, "kaelis"); open({"kantor", "astrolab"}); beat(f, "kantor"); open({"astrolab", "prismahydra", "koenig"}); beat(f, "koenig"); CHECK(sagaAct(f) == 4); open({"astrolab", "prismahydra", "silber"}); beat(f, "silber"); beat(f, "doppel"); CHECK(sagaAct(f) == 5); open({"astrolab", "prismahydra", "eclipse"});
	beat(f, "eclipse"); beat(f, "astrolab"); CHECK(!wardenOpen(f, "riss")); printf("  %s\n", wardenWhy(f, "riss")); beat(f, "prismahydra"); open({"riss"}); beat(f, "riss"); CHECK(sagaAct(f) == 6 && wardensWon(f) == kWardens && wardensWon(f, "nebel") == 4);
	CHECK(!wardenOpen(f, "niemand") && wardenWhy(f, "niemand"));
}
TEST(saga_why, "Saga: die Gründe nennen genau, was noch fehlt") {
	Facts f; auto has = [&](const char* id, const char* t) { const char* w = wardenWhy(f, id); CHECK(w && std::string(w).find(t) != std::string::npos, "%s: %s", id, w ? w : "offen"); }; auto hasnt = [&](const char* id, const char* t) { const char* w = wardenWhy(f, id); CHECK(w && std::string(w).find(t) == std::string::npos, "%s: %s", id, w ? w : "offen"); };
	has("heimweh", "zwei Hüter im Nebelwald"); beat(f, "eldorn"); has("heimweh", "noch ein Hüter im Nebelwald"); has("thalassa", "Ormund und Heimweh"); beat(f, "ormund"); has("thalassa", "muss Heimweh"); hasnt("thalassa", "Ormund"); has("ysra", "Thalassa, der Strohkönig und ein Hüter im Dornenwald"); beat(f, "unk"); hasnt("ysra", "Dornenwald Ruhe");
	has("riss", "weitere Ruhe finden"); for (const WardenInfo& w : wardenInfos()) if (std::string(w.id) != "riss" && std::string(w.id) != "halmar" && std::string(w.id) != "unk") beat(f, w.id); has("riss", "Erst muss Halmar Ruhe finden"); const char* a = wardenWhy(f, "riss"); const std::string keep = a; (void)wardenWhy(f, "halmar"); CHECK(keep == a, "Zeiger bleibt gueltig");
	for (const WardenInfo& w : wardenInfos()) { Facts e; const std::string s = wardenWhy(e, w.id); int dots = 0; for (char c : s) dots += c == '.'; CHECK(dots == 1 && s.back() == '.' && s.size() < 260 && s.find("ß") == std::string::npos, "%s", s.c_str()); }
}
