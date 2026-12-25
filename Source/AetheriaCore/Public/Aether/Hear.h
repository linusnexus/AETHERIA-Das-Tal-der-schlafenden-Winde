// Gehoer: macht aus Show::cues und Show::loops je Bild flache Listen, aus denen der Browser nur noch Knoten baut.
// Ort, Entfernung, Waende, Raum, Vorrang und Absenken rechnet allein der Kern; der Mischer fuer Unreal (Synth.h) benutzt dieselben Formeln.
#pragma once
#include "Aether/Show.h"
#include <map>

namespace aether {

enum class Bus : uint8_t { Sound, Music, Voice, Ui, Count };  // Regler klang, musik, stimmen, oberflaeche
AETHERIACORE_API Bus busOf(const std::string& id);            // ton.* Musik, ui.* Oberflaeche, <wesen>.stimme .ruf .schmerz ... Stimmen

// room: Hallanteil, size: Nachhall 0 Kammer .. 1 Halle, muffle: Waende um das Ohr, time: Musikuhr; duck: Musik weicht einem Schlag, talk: jemand spricht mit dir
struct EarState {
	V3 p; Quat q; float master = 1, music = 1, sound = 1, room = 0, size = .5f, muffle = 0; double time = 0; float voice = 1, ui = 1, duck = 0, talk = 0, under = 0;
	AETHERIACORE_API float gain(Bus b) const;                  // Regler samt Absenken
	AETHERIACORE_API float musicCut() const;                   // Tiefpass der Musik: unter Wasser dumpf
};
AETHERIACORE_API EarState earOf(const Show& s, const Options& o); // Ohr am Kameraort: Hall in Grotte und Raum, Daempfung hinter Waenden und unter Wasser

// Was von einer Quelle am Ohr ankommt. vol ohne Regler; at: Richtung im Ohrraum (x vorn, y rechts, z oben) mal Entfernung; send: Hallanteil gegen vol; itd: Laufzeit zwischen den Ohren
struct Heard { float vol = 0, pan = 0, cut = 18000, send = 0, itd = 0, dst = 0; V3 at{1, 0, 0}; };
AETHERIACORE_API Heard hearAt(V3 p, float vol, float ref, bool flat, Bus bus, float muffle, const EarState& e);
AETHERIACORE_API float cueMuffle(const Cue& c, const EarState& e); // Daempfung eines einmaligen Klangs, wenn ihn Show::hark nicht schon bestimmt hat
AETHERIACORE_API float wallsBetween(const Game& g, V3 ear, V3 src, float skin = 1.1f); // 0 freie Bahn, .3 um die Kante, .75 duenne Wand, 1 tief im Fels; skin: so nah an der Quelle zaehlt nichts mehr

// ------------------------------------------------------------------ Listen fuer den Browser
enum HearFlag : uint32_t { kHearFlat = 1 /* ohne Ort */, kHearNear = 2 /* nah: Ortung am Kopf lohnt sich */, kHearLoop = 4, kHearPlan = 8 /* geplant: at ist genau einzuhalten */ };
// key ist je Stimme einmalig. Neu in der Liste: beginnen. Weiter in der Liste: nachfuehren. Verschwunden: ausblenden.
// at: Sekunden ab HearHead::now bis zum Einsatz (<= 0 sofort), bei Schleifen die Stelle, an der sie einsetzt. id: Nummer in soundIds(), p: Ohrraum
struct CueOut { uint32_t key = 0; uint16_t id = 0, variant = 0; V3 p; float vol = 0, pitch = 1, at = 0, cut = 18000, send = 0, pan = 0; uint32_t bus = 0, flags = 0; };
struct LoopOut : CueOut {};
static_assert(sizeof(CueOut) == 52 && sizeof(LoopOut) == 52);
struct HearHead {
	double now = 0;                                              // Musikuhr des Kerns
	float gain[size_t(Bus::Count)] = {0, 0, 0, 0};               // Buspegel: Regler samt Absenken
	float room = 0, size = 0, muffle = 0, under = 0, duck = 0, talk = 0, musicCut = 18000, load = 0; // load: Lautheit aller Stimmen, fuer die Anzeige
	uint32_t cues = 0, loops = 0, lost = 0, rank = 0;            // Laengen der Listen, lost: verdraengt oder verworfen, rank: steigt mit jeder neuen Reihenfolge
};

constexpr int kHearVoices = 64;                                  // klingende Stimmen zugleich; die leiseste weicht, Musik ist geschuetzt
enum class HearRank : uint8_t { Now, First, Here, Common, Later }; // wann ein Klang gebraucht wird: jetzt, immer, an diesem Ort, im Tal, erst beim Naeherkommen
struct SoundPlace { std::string pre; V3 at; float reach = 120; HearRank away = HearRank::Later; }; // Klaenge mit dieser Vorsilbe gehoeren an einen Ort; away: ihr Rang fern davon
AETHERIACORE_API std::vector<SoundPlace>& soundPlaces();         // Hueter und Gebiete tragen sich hier ein; ohne Eintrag zieht der erste Klang einer Familie die uebrigen nach
AETHERIACORE_API std::string soundFamily(const std::string& id); // Teil vor dem letzten Punkt: nyxar, waffe.hammer

struct AETHERIACORE_API Hearing {
	HearHead head; std::vector<CueOut> cues; std::vector<LoopOut> loops; std::vector<uint8_t> rank; // rank: HearRank je Kennung
	void listen(const Show& s);                                  // nach jedem Show::tick: Einsaetze dieses Schritts aufnehmen
	void add(const std::vector<Cue>& cues, double now, const EarState& e = {}); // dasselbe fuer Klaenge, die nicht aus der Darstellung kommen (Oberflaeche)
	void build(const Show& s, const Options& o, bool still = false); // einmal je Bild; still: Menue haelt das Spiel an, die Welt tritt zurueck
	void ended(uint32_t key);                                    // Rueckmeldung des Klangs: ausgeklungen oder nicht zu haben
	void reset();                                                // anderer Spielstand: alles verstummt
private:
	struct Live { uint32_t key = 0; uint16_t id = 0, variant = 0; V3 p; float vol = 1, pitch = 1, muf = 0, ref = 4, heard = 0; double at = 0, born = 0; bool flat = false; Bus bus = Bus::Sound; };
	struct Slot { std::string name; uint32_t key = 0; uint16_t id = 0; float ref = 4, was = 0; Bus bus = Bus::Sound; };
	std::vector<Live> live; std::array<Slot, kLoopSlots> slot; std::map<std::string, uint16_t> index; std::vector<float> refs; std::vector<double> asked; std::map<std::string, double> family; uint32_t next = 1, lost = 0; double rankT = -1e9; V3 rankP; float stillK = 0;
	int find(const std::string& id); void order(const Show& s, bool force);
};
AETHERIACORE_API const std::string& hearLayout();                // JSON: Felder von Kopf und Listen mit Stelle, Art, Zahl; dazu alle Klaenge mit Fassungen und Schleifen

} // namespace aether
