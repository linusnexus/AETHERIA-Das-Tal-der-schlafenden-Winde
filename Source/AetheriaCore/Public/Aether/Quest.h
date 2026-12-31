// Fakten und Auftragslogik. Rein datenbasiert: gleiche Regeln fuer Spiel, Koop-Server und Modelltest.
#pragma once
#include "Aether/Math.h"
#include <map>

namespace aether {

// Alle dauerhaften Tatsachen der Welt. Schluessel sind stabile Kennungen.
struct AETHERIACORE_API Facts {
	std::map<std::string, float> v;
	float get(const std::string& k) const { const auto i = v.find(k); return i == v.end() ? 0.f : i->second; }
	bool has(const std::string& k) const { return get(k) > 0; }
	void set(const std::string& k, float x) { if (x == 0.f) v.erase(k); else v[k] = x; }
	void add(const std::string& k, float x) { set(k, get(k) + x); }
	bool operator==(const Facts& o) const { return v == o.v; }
	bool operator<(const Facts& o) const { return v < o.v; }
};

struct ItemDef { const char* id; const char* name; const char* text; };
AETHERIACORE_API const std::vector<ItemDef>& itemDefs();
AETHERIACORE_API const char* itemName(const std::string& id);
constexpr int kPatterns = 4;
AETHERIACORE_API const char* patternName(int i);

// Eine Handlung mit Voraussetzung und Wirkung.
struct QuestAct {
	const char* id;
	bool (*can)(const Facts&);
	const char* (*why)(const Facts&);       // Grund, falls gesperrt (nullptr: Handlung nicht anbieten)
	void (*apply)(Facts&, int arg);
};
AETHERIACORE_API const std::vector<QuestAct>& questActs();
AETHERIACORE_API const QuestAct* questAct(const std::string& id);

struct QuestStep { const char* id; const char* title; const char* text; V3 target; V3 there{}; bool far = false; }; // far: target ist der Rahmen eines Portals, there das Ziel dahinter
AETHERIACORE_API QuestStep questStep(const Facts& f);          // was als Naechstes sinnvoll ist
AETHERIACORE_API QuestStep questStep(const Facts& f, V3 from); // dasselbe fuer jemanden, der gerade bei from steht: wer schon durch das Portal ist, sieht das Ziel dahinter
AETHERIACORE_API bool questComplete(const Facts& f);
AETHERIACORE_API bool gleiterFrei(const Facts& f); // Den Gleiter gibt es erst, wenn Yunas Drachen gestiegen ist; Spielstaende, die schon weiter sind, behalten ihn
AETHERIACORE_API bool loomTurns(const Facts& f);               // Modellannahme: offenes Schuetz bewegt den Webstuhl
AETHERIACORE_API int storeUsed(const Facts& f);
AETHERIACORE_API int storeCap(const Facts& f);

// Ausbaustufen (erster vollstaendiger Zweig: Weberei)
struct UpgradeDef { const char* id; const char* name; const char* text; const char* needs; const char* cost /* "bretter:4,garn:2" */; const char* excl; const char* branch = ""; };
struct BranchDef { const char* id; const char* name; const char* text; }; // Entwicklungszweige; die Ausbauten stehen in derselben Reihenfolge, Eltern vor Kindern
AETHERIACORE_API const std::vector<BranchDef>& upgradeBranches();
AETHERIACORE_API const UpgradeDef* upgradeDef(const std::string& id);
AETHERIACORE_API int branchBuilt(const Facts& f, const std::string& branch); AETHERIACORE_API int branchTotal(const std::string& branch); // was sich in einem Tal zusammen bauen laesst: eine Gabelung zaehlt einfach
AETHERIACORE_API const std::vector<UpgradeDef>& upgradeDefs();
AETHERIACORE_API bool upgradeBarred(const Facts& f, const UpgradeDef& u); // auf der nicht gewaehlten Seite einer Gabelung
AETHERIACORE_API bool upgradeCan(const Facts& f, const UpgradeDef& u, std::string* why);
AETHERIACORE_API bool upgradeBuy(Facts& f, const UpgradeDef& u);
AETHERIACORE_API bool payCost(Facts& f, const std::string& cost, bool dry, std::string* why);

struct DialogLine { std::string who, text; };
AETHERIACORE_API std::vector<DialogLine> talk(Facts& f, const std::string& npc, float hour, float rain, bool loomOn);

} // namespace aether
