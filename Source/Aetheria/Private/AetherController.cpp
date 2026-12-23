#include "AetherController.h"
#include "AetherConvert.h"
#include "AetherProbe.h"
#include "AetherStage.h"
#include "AetherSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"

void AAetherCamera::UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime)
{
	Super::UpdateViewTarget(OutVT, DeltaTime);
	const AAetherController* C = Cast<AAetherController>(GetOwningPlayerController()); UAetherSubsystem* S = C ? C->Sub() : nullptr; if (!S || !S->Ready()) { return; }
	const aether::CamState& Cam = S->Game().s.cam.out; int32 W = 0, H = 0; C->GetViewportSize(W, H);
	OutVT.POV.Location = AetherUE::Pos(Cam.p); OutVT.POV.Rotation = AetherUE::Rot(Cam.q).Rotator(); OutVT.POV.FOV = aether::viewFov(Cam.fov, float(FMath::Max(W, 1)), float(FMath::Max(H, 1)));
	OutVT.POV.bConstrainAspectRatio = false;
}

AAetherController::AAetherController()
{
	PlayerCameraManagerClass = AAetherCamera::StaticClass(); bShowMouseCursor = false; PrimaryActorTick.bCanEverTick = true;
}

UAetherSubsystem* AAetherController::Sub() const { const UGameInstance* G = GetGameInstance(); return G ? G->GetSubsystem<UAetherSubsystem>() : nullptr; }
bool AAetherController::StageStands() const { return Stage && Stage->Stands(); }

void AAetherController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UAetherSubsystem* S = IsLocalController() ? Sub() : nullptr; if (!S || !S->Ready()) { return; }
	if (!Stage)
	{
		FActorSpawnParameters P; P.Owner = this; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Stage = GetWorld()->SpawnActor<AAetherStage>(AAetherStage::StaticClass(), FTransform::Identity, P); if (!Stage) { return; }
	}
	if (!Stage->Build(*S)) { return; } // Aufbau verteilt sich ueber mehrere Bilder

	// Tasten einsammeln. Die Kennungen (FKey) sind dieselben, die der Kern fuer die Belegung benutzt
	if (Keys.Num() == 0)
	{
		TArray<FKey> All; EKeys::GetAllKeys(All);
		for (const FKey& K : All)
		{
			const bool bAxis = K.IsAxis1D() || K.IsAxis2D() || K.IsAxis3D() || K.IsTouch() || K.IsVirtual();
			if (!bAxis && K != EKeys::AnyKey && !K.ToString().Contains(TEXT("Stick_"))) { Keys.Add(K); } // Stickrichtungen kommen als Achsen
		}
	}
	aether::InputState In; In.lost = !FApp::HasFocus();
	for (const FKey& K : Keys)
	{
		if (WasInputKeyJustPressed(K)) { In.press.push_back(AetherUE::Utf8(K.ToString())); }
		if (WasInputKeyJustReleased(K)) { In.release.push_back(AetherUE::Utf8(K.ToString())); }
	}
	float X = 0, Y = 0; GetInputMouseDelta(X, Y); if (!bCursor) { In.mouse = {X, Y}; }
	GetInputAnalogStickState(EControllerAnalogStick::CAS_LeftStick, X, Y); In.left = {X, Y};
	GetInputAnalogStickState(EControllerAnalogStick::CAS_RightStick, X, Y); In.right = {X, Y};
	if (bCursor && GetMousePosition(X, Y)) { const FVector2D Now(X, Y); In.cursor = {X, Y}; In.cursorMoved = FVector2D::Distance(Now, LastCursor) > .5; LastCursor = Now; }
	In.typed = AetherUE::Utf8(S->TakeTyped());
	if (FAetherProbe::Active()) { if (!Probe) { Probe = MakeShared<FAetherProbe>(); } Probe->Drive(DeltaTime, In, S->Game()); }

	int32 W = 0, H = 0; GetViewportSize(W, H); if (W < 16 || H < 16) { return; }
	S->Frame(*this, DeltaTime, In, float(W), float(H));

	const bool bWant = S->Game().wantsCursor();
	if (!bCursorSet || bWant != bCursor)
	{
		bCursorSet = true; bCursor = bWant; bShowMouseCursor = bWant;
		if (bWant) { FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); SetInputMode(Mode); GetMousePosition(X, Y); LastCursor = FVector2D(X, Y); }
		else { SetInputMode(FInputModeGameOnly()); }
	}
	Stage->Sync(*S);
}

void AAetherController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Peer > 0) { if (UAetherSubsystem* S = Sub()) { S->GuestGone(Peer); } }
	Super::EndPlay(Reason);
}

void AAetherController::ServerSafe_Implementation(const TArray<uint8>& Bytes) { if (UAetherSubsystem* S = Sub()) { S->FromGuest(*this, Bytes); } }
void AAetherController::ServerFast_Implementation(const TArray<uint8>& Bytes) { if (UAetherSubsystem* S = Sub()) { S->FromGuest(*this, Bytes); } }
void AAetherController::ClientSafe_Implementation(const TArray<uint8>& Bytes) { if (UAetherSubsystem* S = Sub()) { S->FromHost(Bytes); } }
void AAetherController::ClientFast_Implementation(const TArray<uint8>& Bytes) { if (UAetherSubsystem* S = Sub()) { S->FromHost(Bytes); } }
