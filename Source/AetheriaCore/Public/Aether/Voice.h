// Stimmen der Hueter: aus Stoffen, einer Kehle und einem Merkzeichen entstehen zwoelf Klaenge. Kennung <hueter>.<klang>, Gruppe <hueter>, Stufe 2 (gerechnet, wenn ihn jemand braucht).
#pragma once
#include "Aether/Math.h"
#include <string>
#include <vector>

namespace aether {

enum class Throat : uint8_t { None /* der Stoff selbst spricht */, Giant, Beast, Man, Woman, Choir, Squeak, Frog, Wolf, Horse, Stag, Whale, Bird, Crow, Moth, Pipes, Bell, Snake, Hollow /* Stimme in leerer Ruestung */, Whisper };

// Stoffe und Kehle 0..1, size 1 Mensch .. 3 Berg, pitch Grundton der Stimme in Hz
struct VoiceKit {
	float size = 1, rough = .3f, breath = .3f, metal = 0, stone = 0, wood = 0, wet = 0, glass = 0, fire = 0; float pitch = 100; uint32_t seed = 0;
	float ice = 0, sand = 0, leaf = 0, cloth = 0, gear = 0, spark = 0, bone = 0, wind = 0; Throat throat = Throat::None;
	float pace = 1;   // unter 1 flink, ueber 1 traege: Dauer aller Klaenge
	float light = 0;  // 0 tritt schwer auf, 1 schwebt oder fliegt: Schritt wird Fluegelschlag oder Luft
	float room = .16f; // eigener Nachhall
};
// schritt  Auftritt oder Fluegelschlag            holt    Ausholen, wird lauter und reisst ab, danach trifft es
// hieb     die Waffe oder das Glied in der Luft    wucht   Einschlag: Anschlag, Koerper, Nachklang
// stimme   Laut zum Angriff                        schmerz getroffen
// ruf      Wechsel des Abschnitts, grosse Drohung  laedt   sammelt Kraft fuer etwas Grosses, steigt bis zum Ende
// bricht   die Haltung ist gebrochen               stirbt  Ende und Erloesung
// atem     Schleife: seine Naehe                   wach    Auftritt
constexpr int kVoiceParts = 12;
AETHERIACORE_API const char* const* voiceParts();                                   // die zwoelf Namen in dieser Reihenfolge
AETHERIACORE_API void wardenVoice(const std::string& id, const VoiceKit& k);        // traegt die zwoelf Klaenge ein, vor dem ersten SoundBank; was es unter der Kennung schon gibt, bleibt
struct VoiceEntry { std::string id; VoiceKit kit; };
AETHERIACORE_API const std::vector<VoiceEntry>& voiceBook();                        // alle 37 Hueter in der Reihenfolge des Plans

} // namespace aether
