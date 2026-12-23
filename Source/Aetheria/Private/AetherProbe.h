// Probefahrt fuer Testlaeufe: drueckt Tasten nach Zeitplan, macht Bilder und beendet das Spiel. Aufruf in Docs/Unreal.md.
#pragma once
#include "CoreMinimal.h"
#include <string>
#include <vector>

namespace aether { struct InputState; struct Session; }

struct FAetherProbe
{
	static bool Active();        // laeuft das Programm mit -AetherProbe=...?
	static FString Folder();     // eigene Spielstaende und Bilder, damit nie ein echter Stand angefasst wird
	void Drive(double Seconds, aether::InputState& In, aether::Session& Game); // Seconds: Zeit seit dem letzten Bild, erst ab fertiger Buehne

private:
	struct FStep { double At = 0; FString What; };
	TArray<FStep> Steps; int32 Next = 0, Frames = 0; double Time = 0, Longest = 0, Since = 0; bool bRead = false, bDone = false; std::vector<std::string> Up;
	void Do(const FString& What, aether::InputState& In, aether::Session& Game);
};
