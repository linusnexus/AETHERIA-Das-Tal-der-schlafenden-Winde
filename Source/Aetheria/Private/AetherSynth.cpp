#include "AetherSynth.h"
#include "AetherSubsystem.h"

UAetherSynth::UAetherSynth(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) { bAllowSpatialization = false; bAutoActivate = false; }
bool UAetherSynth::Init(int32& SampleRate) { NumChannels = 2; Rate = FMath::Max(SampleRate, 8000); return true; }
int32 UAetherSynth::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	if (Sound.IsValid()) { Sound->Mix.render(OutAudio, NumSamples / 2, Rate); } else { FMemory::Memzero(OutAudio, size_t(NumSamples) * sizeof(float)); }
	return NumSamples;
}
