#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "AetherSynth.generated.h"

struct FAetherAudio;

// Gibt die fertige Stereomischung des Kerns aus (Raumklang, Hall und Verdeckung sind darin schon enthalten).
UCLASS()
class AETHERIA_API UAetherSynth : public USynthComponent
{
	GENERATED_BODY()
public:
	UAetherSynth(const FObjectInitializer& ObjectInitializer);
	void Use(const TSharedPtr<FAetherAudio, ESPMode::ThreadSafe>& In) { Sound = In; } // vor Start aufrufen
protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;
private:
	TSharedPtr<FAetherAudio, ESPMode::ThreadSafe> Sound; int32 Rate = 48000;
};
