#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "Audio/RhythmAudioDecoder.h"
#include "HAL/CriticalSection.h"
#include "RhythmProceduralWave.generated.h"

/**
 * Sample-accurate procedural wave player for zero-drift rhythm timing.
 * Audio render thread pulls PCM frames via OnGeneratePCMAudio and updates atomic frame counters;
 * Game thread reads accurate DSP song time with smooth intra-buffer platform clock interpolation.
 */
UCLASS()
class RHYTHMGAME_API URhythmProceduralWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	URhythmProceduralWave(const FObjectInitializer& ObjectInitializer);

	void InitializePCM(const FRhythmDecodedPCM& InPCM, bool bInLooping = false);
	void ResetPlayback();
	void SetPausedState(bool bInPaused);
	void SeekToSeconds(double TargetSeconds);
	void SetGain(float InGain);

	double GetAccuratePlaybackTimeSec() const;
	double GetTotalDurationSec() const { return TotalDurationSec; }
	bool HasFinished() const { return bReachedEnd.Load(); }
	bool IsPausedState() const { return bPaused.Load(); }

protected:
	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;
	virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override;

private:
	mutable FCriticalSection BufferLock;
	TArray<int16> PCMData;
	int64 TotalFrames = 0;
	int32 CachedSampleRate = 48000;
	int32 CachedNumChannels = 2;
	double TotalDurationSec = 0.0;

	TAtomic<int64> ReadFrameCursor{ 0 };
	TAtomic<int64> ReportedPlayedFrames{ 0 };
	TAtomic<double> LastAudioCallbackTimeSec{ 0.0 };
	TAtomic<bool> bPaused{ true };
	TAtomic<bool> bLooping{ false };
	TAtomic<bool> bReachedEnd{ false };
	TAtomic<float> Gain{ 1.0f };
};
