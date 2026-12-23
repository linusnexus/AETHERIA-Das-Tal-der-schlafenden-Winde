#include "AetherSubsystem.h"
#include "AetherController.h"
#include "AetherConvert.h"
#include "AetherProbe.h"
#include "Async/Async.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "IPAddress.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SocketSubsystem.h"

static FString SaveFile(const std::string& Name) { return (FAetherProbe::Active() ? FAetherProbe::Folder() : FPaths::ProjectSavedDir() / TEXT("Aetheria")) / (AetherUE::Str(Name) + TEXT(".txt")); }

static bool ReadSave(const std::string& Name, std::string& Out)
{
	TArray<uint8> Bytes; if (!FPaths::FileExists(SaveFile(Name)) || !FFileHelper::LoadFileToArray(Bytes, *SaveFile(Name))) { return false; }
	Out.assign(reinterpret_cast<const char*>(Bytes.GetData()), size_t(Bytes.Num())); return true;
}

static bool WriteSave(const std::string& Name, const std::string& Text)
{
	// erst daneben schreiben, dann tauschen: ein Absturz mittendrin kostet nie den alten Stand
	const FString File = SaveFile(Name), Next = File + TEXT(".neu"); TArray<uint8> Bytes; Bytes.Append(reinterpret_cast<const uint8*>(Text.data()), int32(Text.size()));
	return FFileHelper::SaveArrayToFile(Bytes, *Next) && IFileManager::Get().Move(*File, *Next, true, true);
}

void UAetherSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Session = MakeUnique<aether::Session>(); Session->files.read = &ReadSave; Session->files.write = &WriteSave;
	Sound = MakeShared<FAetherAudio, ESPMode::ThreadSafe>();
	aether::Session* S = Session.Get();
#if WITH_EDITOR
	Work = Async(EAsyncExecution::Thread, [S] { S->start(true, &AetherUE::SharedWorld()); aether::growBeasts(); });
#else
	Work = Async(EAsyncExecution::Thread, [S] { S->start(true); aether::growBeasts(); });
#endif
	SoundWork = Async(EAsyncExecution::Thread, [Keep = Sound] { Keep->Bank.build(3); });
	if (GEngine)
	{
		NetHandle = GEngine->OnNetworkFailure().AddUObject(this, &UAetherSubsystem::OnNetworkFailure);
		TravelHandle = GEngine->OnTravelFailure().AddUObject(this, &UAetherSubsystem::OnTravelFailure);
	}
}

void UAetherSubsystem::Deinitialize()
{
	if (GEngine) { GEngine->OnNetworkFailure().Remove(NetHandle); GEngine->OnTravelFailure().Remove(TravelHandle); }
	if (Work.IsValid()) { Work.Wait(); } if (SoundWork.IsValid()) { SoundWork.Wait(); }
	if (Session.IsValid() && bReady)
	{
		Session->net.send = nullptr; if (!Session->title && Session->net.role != aether::Net::Guest) { Session->save("auto"); }
		Session->saveOptions();
	}
	Session.Reset(); Sound.Reset(); Meshes.Reset(); Super::Deinitialize();
}

bool UAetherSubsystem::Ready()
{
	if (bReady || !Work.IsValid() || !Work.IsReady()) { return bReady; }
	bReady = true;
	Session->net.send = [this](int Peer, const std::string& Bytes, bool bReliable)
	{
		TArray<uint8> Data; Data.Append(reinterpret_cast<const uint8*>(Bytes.data()), int32(Bytes.size()));
		if (Session->net.role == aether::Net::Host)
		{
			const TWeakObjectPtr<AAetherController>* Found = Guests.Find(Peer); AAetherController* C = Found ? Found->Get() : nullptr; if (!C) { return; }
			if (bReliable) { C->ClientSafe(Data); } else { C->ClientFast(Data); }
		}
		else if (AAetherController* C = LocalController.Get())
		{
			if (C->GetNetMode() != NM_Client) { return; }
			if (bReliable) { C->ServerSafe(Data); } else { C->ServerFast(Data); }
		}
	};
	return true;
}

void UAetherSubsystem::Frame(AAetherController& Local, float Dt, const aether::InputState& In, float Width, float Height)
{
	LocalController = &Local;
	const ENetMode Mode = Local.GetNetMode(); if (Mode == NM_Standalone) { bLeaving = false; }
	if (Mode == NM_Client && !bJoined && !bLeaving) { bJoined = true; Session->net.join(*Session); }
	Session->frame(Dt, In, Width, Height); Requests(Local);
}

void UAetherSubsystem::Requests(AAetherController& Local)
{
	std::vector<aether::HostReq> Todo; Todo.swap(Session->sys); UWorld* World = GetWorld(); if (!World) { return; }
	bool bTravels = false; for (const aether::HostReq& Q : Todo) { bTravels |= Q.k == aether::HostReq::Join; }
	for (const aether::HostReq& Q : Todo)
	{
		switch (Q.k)
		{
		case aether::HostReq::Host:
			if (GetGameInstance()->EnableListenServer(true, 7777))
			{
				Session->net.host(*Session); bool bAll = false;
				if (ISocketSubsystem* Net = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)) { Session->hud.net.address = AetherUE::Utf8(Net->GetLocalHostAddr(*GLog, bAll)->ToString(false)); }
			}
			else { Session->hud.net.status = "Das Tal liess sich nicht öffnen. Ist Anschluss 7777 schon belegt?"; }
			break;
		case aether::HostReq::Join: bJoined = bLeaving = false; Local.ClientTravel(AetherUE::Str(Q.s), TRAVEL_Absolute); break;
		case aether::HostReq::Leave: // die leere Karte neu laden beendet Verbindung und Anschluss; die Sitzung selbst bleibt
			bJoined = false; Guests.Reset(); if (!bTravels && World->GetNetMode() != NM_Standalone) { bLeaving = true; UGameplayStatics::OpenLevel(World, FName(TEXT("/Engine/Maps/Entry"))); return; } break;
		case aether::HostReq::Quit: UKismetSystemLibrary::QuitGame(World, &Local, EQuitPreference::Quit, false); break;
		default: break;
		}
	}
}

void UAetherSubsystem::FromGuest(AAetherController& From, const TArray<uint8>& Bytes)
{
	if (!bReady || Session->net.role != aether::Net::Host || Bytes.Num() > int32(aether::kNetReliable)) { return; }
	if (From.Peer == 0) { From.Peer = NextPeer++; Guests.Add(From.Peer, &From); }
	Session->net.receive(*Session, From.Peer, std::string(reinterpret_cast<const char*>(Bytes.GetData()), size_t(Bytes.Num())));
}
void UAetherSubsystem::FromHost(const TArray<uint8>& Bytes)
{
	if (bReady && Session->net.role == aether::Net::Guest) { Session->net.receive(*Session, 0, std::string(reinterpret_cast<const char*>(Bytes.GetData()), size_t(Bytes.Num()))); }
}
void UAetherSubsystem::GuestGone(int32 Peer) { if (Guests.Remove(Peer) > 0 && bReady && Session->net.role == aether::Net::Host) { Session->net.dropped(*Session, Peer); } }

void UAetherSubsystem::LostHost(const char* Why)
{
	if (!bReady) { return; }
	if (Session->net.role == aether::Net::Guest) { bLeaving = true; Session->net.dropped(*Session, 0); }
	else if (Session->hud.net.busy) { Session->hud.net.busy = false; Session->hud.net.status = Why; }
}
void UAetherSubsystem::OnNetworkFailure(UWorld* World, UNetDriver*, ENetworkFailure::Type, const FString& Text)
{
	if (World && World->GetGameInstance() != GetGameInstance()) { return; } // mehrere Spieler in einem Editor
	UE_LOG(LogTemp, Warning, TEXT("AETHERIA Netz: %s"), *Text); LostHost("Unter dieser Adresse antwortet kein offenes Tal.");
}
void UAetherSubsystem::OnTravelFailure(UWorld* World, ETravelFailure::Type, const FString& Text)
{
	if (World && World->GetGameInstance() != GetGameInstance()) { return; }
	UE_LOG(LogTemp, Warning, TEXT("AETHERIA Reise: %s"), *Text); LostHost("Diese Adresse ist nicht erreichbar.");
}
