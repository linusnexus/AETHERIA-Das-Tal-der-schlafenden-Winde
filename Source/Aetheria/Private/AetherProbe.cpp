#include "AetherProbe.h"
#include "AetherConvert.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Aether/Session.h"

// Schritte «Sekunde:Was», getrennt durch Strichpunkte: Bild=name, +Taste haelt, -Taste laesst los, Maus=Pixel dreht,
// Ort=x/y/z/Grad versetzt (Meter), Stunde=22 stellt und haelt die Uhr, Regen=1, Merk=schluessel setzt einen Merker (ich.klinge: den der Figur), sonst Taste antippen
static bool Plan(FString& Out) { return FParse::Value(FCommandLine::Get(), TEXT("-AetherProbe="), Out, false) && !Out.IsEmpty(); }

bool FAetherProbe::Active() { FString P; return Plan(P); }
FString FAetherProbe::Folder() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()) / TEXT("Probefahrt"); }

void FAetherProbe::Do(const FString& What, aether::InputState& In, aether::Session& Game)
{
	aether::Game& G = Game.g; FString Name, Value; const bool bPair = What.Split(TEXT("="), &Name, &Value);
	if (bPair && Name == TEXT("Bild")) { FScreenshotRequest::RequestScreenshot(Folder() / (Value + TEXT(".png")), false, false); }
	else if (bPair && Name == TEXT("Maus")) { In.mouse.x += float(FCString::Atof(*Value)); }
	else if (bPair && Name == TEXT("Ort"))
	{
		TArray<FString> N; Value.ParseIntoArray(N, TEXT("/")); aether::Mover& M = G.players[size_t(Game.local)].m; if (N.Num() < 4) { return; }
		G.intro = false; M.teleport({float(FCString::Atof(*N[0])), float(FCString::Atof(*N[1])), float(FCString::Atof(*N[2]))}, float(FCString::Atof(*N[3]) * PI / 180.0)); Game.s.cam.reset(M); Game.s.cam.yaw = M.yaw;
	}
	else if (bPair && Name == TEXT("Stunde")) { G.hour = float(FCString::Atof(*Value)); G.hoursPerSec = 0; }
	else if (bPair && Name == TEXT("Regen")) { const bool bWet = FCString::Atof(*Value) > 0; G.weather = bWet ? aether::Weather::Rain : aether::Weather::Clear; G.weatherT = 600; G.rain = G.wet = bWet ? 1.f : 0.f; }
	else if (bPair && Name == TEXT("Merk")) { std::string Key = AetherUE::Utf8(Value); if (Key.rfind("ich.", 0) == 0) { Key = "p." + G.players[size_t(Game.local)].id + Key.substr(3); } G.f.set(Key, 1); G.rebuild(); }
	else if (What.StartsWith(TEXT("+"))) { In.press.push_back(AetherUE::Utf8(What.RightChop(1))); }
	else if (What.StartsWith(TEXT("-"))) { In.release.push_back(AetherUE::Utf8(What.RightChop(1))); }
	else { const std::string Key = AetherUE::Utf8(What); In.press.push_back(Key); Up.push_back(Key); }
	UE_LOG(LogTemp, Display, TEXT("AETHERIA Probefahrt %.1f s: %s, zuletzt %.1f Bilder je Sekunde, laengstes Bild %.0f ms"), Time, *What, Since > 0 ? Frames / Since : 0.0, Longest * 1000.0);
	Frames = 0; Since = 0; Longest = 0;
}

void FAetherProbe::Drive(double Seconds, aether::InputState& In, aether::Session& Game)
{
	if (!bRead)
	{
		bRead = true; FString Text; TArray<FString> Parts; Plan(Text); Text.ParseIntoArray(Parts, TEXT(";"));
		for (const FString& P : Parts) { FString At, What; if (P.Split(TEXT(":"), &At, &What)) { Steps.Add({FCString::Atof(*At), What}); } }
	}
	In = aether::InputState(); In.release = MoveTemp(Up); Up.clear(); // nur der Plan steuert, auch wenn das Fenster hinten liegt
	Time += Seconds; Since += Seconds; Longest = FMath::Max(Longest, Seconds); ++Frames;
	while (Next < Steps.Num() && Steps[Next].At <= Time) { Do(Steps[Next++].What, In, Game); }
	if (!bDone && Next == Steps.Num() && Time > (Next > 0 ? Steps[Next - 1].At : 0.0) + 3.0) { bDone = true; FPlatformMisc::RequestExit(false); } // das letzte Bild braucht noch einen Augenblick
}
