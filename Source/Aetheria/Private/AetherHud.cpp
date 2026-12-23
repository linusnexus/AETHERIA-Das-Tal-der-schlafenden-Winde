#include "AetherHud.h"
#include "AetherController.h"
#include "AetherConvert.h"
#include "AetherMaterials.h"
#include "AetherSubsystem.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"
#include "RenderUtils.h"

// Der Kern denkt in Anzeigefarben, die Canvas in linearen
static FLinearColor Shown(const aether::Col& C) { return FLinearColor(FMath::Pow(FMath::Max(C.r, 0.f), 2.2f), FMath::Pow(FMath::Max(C.g, 0.f), 2.2f), FMath::Pow(FMath::Max(C.b, 0.f), 2.2f), C.a); }

void AAetherHud::Line(const FString& Text, double X, double Y, double Size, const FLinearColor& Color, bool bBold)
{
	TObjectPtr<UFont>& Face = bBold ? Bold : Medium;
	if (!Face)
	{
		// Die Canvas zeichnet nur Schriften, hinter denen ein UFont steht (FCanvasTextItem::HasValidText); ohne faellt der Text lautlos weg
		Face = NewObject<UFont>(this, NAME_None, RF_Transient); Face->FontCacheType = EFontCacheType::Runtime;
		Face->GetMutableInternalCompositeFont().DefaultTypeface.AppendFont(TEXT("Default"), FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / (bBold ? TEXT("Fonts/AlegreyaSans-ExtraBold.ttf") : TEXT("Fonts/AlegreyaSans-Medium.ttf"))), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}
	const FSlateFontInfo Font(Face.Get(), float(Size * 72.0 / 96.0)); // Slate misst in Punkt bei 96 dpi
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Font, Color); Item.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(Item);
}

void AAetherHud::Loading(const FString& Text)
{
	Waited += GetWorld() ? float(GetWorld()->GetDeltaSeconds()) : 0.f; const double S = Canvas->SizeY / 1080.0;
	FCanvasTileItem Back(FVector2D::ZeroVector, FVector2D(Canvas->SizeX, Canvas->SizeY), FLinearColor(.003f, .004f, .006f, 1.f)); Back.BlendMode = SE_BLEND_Opaque; Canvas->DrawItem(Back);
	const FString Dots = FString::ChrN(int32(Waited * 2.f) % 4, TEXT('.')); const float Wide = aether::Ui::width(AetherUE::Utf8(Text), float(44 * S), true);
	Line(Text + Dots, (Canvas->SizeX - double(Wide)) * .5, Canvas->SizeY * .5 - 30 * S, 44 * S, Shown(aether::srgb(aether::ink::Linen)), true);
}

void AAetherHud::DrawHUD()
{
	Super::DrawHUD(); if (!Canvas) { return; }
	const AAetherController* C = Cast<AAetherController>(GetOwningPlayerController()); UAetherSubsystem* S = C ? C->Sub() : nullptr;
	if (!S || !S->Ready()) { Loading(TEXT("Das Tal erwacht")); return; }
	if (!C->StageStands()) { Loading(TEXT("Die Häuser werden gezimmert")); return; }

	const aether::Ui& Ui = S->Game().hud.ui; TArray<FCanvasUVTri> Tris;
	for (const aether::UiCmd& Cmd : Ui.cmd)
	{
		if (Cmd.count > 0)
		{
			Tris.Reset(Cmd.count / 3);
			for (int32 K = Cmd.first; K + 2 < Cmd.first + Cmd.count; K += 3)
			{
				const aether::UiVert &V0 = Ui.v[size_t(K)], &V1 = Ui.v[size_t(K + 1)], &V2 = Ui.v[size_t(K + 2)]; FCanvasUVTri& T = Tris.AddDefaulted_GetRef();
				T.V0_Pos = FVector2D(V0.x, V0.y); T.V1_Pos = FVector2D(V1.x, V1.y); T.V2_Pos = FVector2D(V2.x, V2.y); T.V0_Color = Shown(V0.c); T.V1_Color = Shown(V1.c); T.V2_Color = Shown(V2.c);
			}
			FCanvasTriangleItem Item(Tris, GWhiteTexture); Item.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(Item);
		}
		else if (!Cmd.text.empty())
		{
			const float Wide = Cmd.align == 0 ? 0.f : aether::Ui::width(Cmd.text, Cmd.size, Cmd.bold) * (Cmd.align == 1 ? .5f : 1.f);
			Line(AetherUE::Str(Cmd.text), Cmd.x - Wide, Cmd.y, Cmd.size, Shown(Cmd.c), Cmd.bold);
		}
	}
	if (!AetherUE::MaterialsReady()) { Line(TEXT("Materialien fehlen noch. Öffne das Projekt einmal im Unreal Editor; er baut sie beim Start."), 24, Canvas->SizeY - 40, 22, FLinearColor(1.f, .55f, .2f), false); }
}
