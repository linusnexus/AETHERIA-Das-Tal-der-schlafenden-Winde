#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AetherBake.generated.h"

// Fuer den Editor (Content/Python/init_unreal.py): speichert die feste Welt als StaticMesh-Assets. Das Spiel laeuft auch
// ohne sie; gebacken haben die Netze Distanzfelder, die Lumen fuer indirektes Licht nutzt, und der Start geht schneller.
UCLASS()
class AETHERIA_API UAetherBake : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Baut fehlende Netze unter /Game/Aetheria/World und liefert die Namen aller gebrauchten. Speichern uebernimmt der Aufrufer. */
	UFUNCTION(BlueprintCallable, Category = "Aetheria") static TArray<FString> BakeWorld();
	/** Wie viele Netze fehlen noch? Baut nichts ausser der Welt im Speicher. */
	UFUNCTION(BlueprintCallable, Category = "Aetheria") static int32 MissingMeshes();
};
