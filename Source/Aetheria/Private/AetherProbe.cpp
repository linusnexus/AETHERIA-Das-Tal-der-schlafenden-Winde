#include "AetherProbe.h"
#include "AetherConvert.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Aether/Session.h"

// Schritte «Sekunde:Was», getrennt durch Strichpunkte: Bild=name, +Taste haelt, -Taste laesst los, Maus=Pixel dreht, sonst Taste antippen
static bool Plan(FString& Out) { return FParse::Value(FCommandLine::Get(), TEXT("-AetherProbe="), Out, false) && !Out.IsEmpty(); }

bool FAetherProbe::Active() { FString P; return Plan(P); }
FString FAetherProbe::Folder() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()) / TEXT("Probefahrt"); }

void FAetherProbe::Do(const FString& What, aether::InputState& In)
{
	FString Name, Value; const bool bPair = What.Split(TEXT("="), &Name, &Value);
	if (bPair && Name == TEXT("Bild")) { FScreenshotRequest::RequestScreenshot(Folder() / (Value + TEXT(".png")), false, false); }
	else if (bPair && Name == TEXT("Maus")) { In.mouse.x += float(FCString::Atof(*Value)); }
	else if (What.StartsWith(TEXT("+"))) { In.press.push_back(AetherUE::Utf8(What.RightChop(1))); }
	else if (What.StartsWith(TEXT("-"))) { In.release.push_back(AetherUE::Utf8(What.RightChop(1))); }
	else { const std::string Key = AetherUE::Utf8(What); In.press.push_back(Key); Up.push_back(Key); }
	UE_LOG(LogTemp, Display, TEXT("AETHERIA Probefahrt %.1f s: %s, zuletzt %.1f Bilder je Sekunde, laengstes Bild %.0f ms"), Time, *What, Since > 0 ? Frames / Since : 0.0, Longest * 1000.0);
	Frames = 0; Since = 0; Longest = 0;
}

void FAetherProbe::Drive(double Seconds, aether::InputState& In)
{
	if (!bRead)
	{
		bRead = true; FString Text; TArray<FString> Parts; Plan(Text); Text.ParseIntoArray(Parts, TEXT(";"));
		for (const FString& P : Parts) { FString At, What; if (P.Split(TEXT(":"), &At, &What)) { Steps.Add({FCString::Atof(*At), What}); } }
	}
	In = aether::InputState(); In.release = MoveTemp(Up); Up.clear(); // nur der Plan steuert, auch wenn das Fenster hinten liegt
	Time += Seconds; Since += Seconds; Longest = FMath::Max(Longest, Seconds); ++Frames;
	while (Next < Steps.Num() && Steps[Next].At <= Time) { Do(Steps[Next++].What, In); }
	if (!bDone && Next == Steps.Num() && Time > (Next > 0 ? Steps[Next - 1].At : 0.0) + 3.0) { bDone = true; FPlatformMisc::RequestExit(false); } // das letzte Bild braucht noch einen Augenblick
}
