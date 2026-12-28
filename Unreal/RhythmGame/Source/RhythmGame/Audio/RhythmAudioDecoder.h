#pragma once

#include "CoreMinimal.h"
#include "Data/RhythmTypes.h"

struct FRhythmDecodedPCM
{
	TArray<int16> Samples;
	int32 SampleRate = 48000;
	int32 NumChannels = 2;
	double DurationSec = 0.0;

	int64 GetTotalFrames() const
	{
		return NumChannels > 0 ? (Samples.Num() / NumChannels) : 0;
	}

	bool IsValid() const
	{
		return Samples.Num() > 0 && SampleRate > 0 && NumChannels > 0;
	}
};

class RHYTHMGAME_API FRhythmAudioDecoder
{
public:
	static bool DecodeAudioFile(const FString& FilePath, FRhythmDecodedPCM& OutPCM, FString& OutError);

	// Procedural 120 BPM clean calibration click loop (8 beats loopable)
	static FRhythmDecodedPCM GenerateCalibrationLoopPCM(double Bpm = 120.0, int32 NumBeats = 8, int32 SampleRate = 48000);

	// Procedural groovy funk/pop synth demo track so Level 1 is immediately playable even before copying an external MP3
	static FRhythmDecodedPCM GenerateDemoFunkTrackPCM(double Bpm = 124.0, double DurationSec = 78.0, int32 SampleRate = 48000);

	// Crisp synthesized zero-latency one-shot SFX
	static FRhythmDecodedPCM GenerateSfxPCM(ERhythmSfxType SfxType, int32 SampleRate = 48000);
};
