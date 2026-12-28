#include "Audio/RhythmProceduralWave.h"
#include "HAL/PlatformTime.h"

URhythmProceduralWave::URhythmProceduralWave(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bLooping = false;
	bProcedural = true;
	bCanProcessAsync = true;
	VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	Duration = INDEFINITELY_LOOPING_DURATION;
}

void URhythmProceduralWave::InitializePCM(const FRhythmDecodedPCM& InPCM, bool bInLooping)
{
	FScopeLock Lock(&BufferLock);

	PCMData = InPCM.Samples;
	CachedSampleRate = FMath::Max(8000, InPCM.SampleRate);
	CachedNumChannels = FMath::Clamp(InPCM.NumChannels, 1, 2);
	TotalFrames = PCMData.Num() / CachedNumChannels;
	TotalDurationSec = (CachedSampleRate > 0) ? (static_cast<double>(TotalFrames) / static_cast<double>(CachedSampleRate)) : 0.0;

	SetSampleRate(CachedSampleRate);
	NumChannels = CachedNumChannels;
	Duration = INDEFINITELY_LOOPING_DURATION;

	bLooping.Store(bInLooping);
	ReadFrameCursor.Store(0);
	ReportedPlayedFrames.Store(0);
	LastAudioCallbackTimeSec.Store(FPlatformTime::Seconds());
	bReachedEnd.Store(false);
	bPaused.Store(true);
}

void URhythmProceduralWave::ResetPlayback()
{
	ReadFrameCursor.Store(0);
	ReportedPlayedFrames.Store(0);
	LastAudioCallbackTimeSec.Store(FPlatformTime::Seconds());
	bReachedEnd.Store(false);
}

void URhythmProceduralWave::SetPausedState(bool bInPaused)
{
	bPaused.Store(bInPaused);
	LastAudioCallbackTimeSec.Store(FPlatformTime::Seconds());
}

void URhythmProceduralWave::SeekToSeconds(double TargetSeconds)
{
	const double ClampedSec = FMath::Clamp(TargetSeconds, 0.0, TotalDurationSec);
	const int64 TargetFrame = static_cast<int64>(ClampedSec * static_cast<double>(CachedSampleRate));
	ReadFrameCursor.Store(TargetFrame);
	ReportedPlayedFrames.Store(TargetFrame);
	LastAudioCallbackTimeSec.Store(FPlatformTime::Seconds());
	bReachedEnd.Store(TargetFrame >= TotalFrames && !bLooping.Load());
}

void URhythmProceduralWave::SetGain(float InGain)
{
	Gain.Store(FMath::Clamp(InGain, 0.0f, 1.5f));
}

double URhythmProceduralWave::GetAccuratePlaybackTimeSec() const
{
	if (CachedSampleRate <= 0)
	{
		return 0.0;
	}

	const int64 Frames = ReportedPlayedFrames.Load();
	const double BaseTime = static_cast<double>(Frames) / static_cast<double>(CachedSampleRate);

	if (bPaused.Load() || bReachedEnd.Load())
	{
		return FMath::Clamp(BaseTime, 0.0, TotalDurationSec);
	}

	const double DeltaSinceCallback = FPlatformTime::Seconds() - LastAudioCallbackTimeSec.Load();
	// Clamp intra-buffer interpolation to ~45ms to avoid runaway drift if audio stalls
	const double Interp = FMath::Clamp(DeltaSinceCallback, 0.0, 0.045);

	if (bLooping.Load() && TotalDurationSec > 0.0)
	{
		return FMath::Fmod(BaseTime + Interp, TotalDurationSec);
	}
	return FMath::Clamp(BaseTime + Interp, 0.0, TotalDurationSec);
}

Audio::EAudioMixerStreamDataFormat::Type URhythmProceduralWave::GetGeneratedPCMDataFormat() const
{
	return Audio::EAudioMixerStreamDataFormat::Int16;
}

int32 URhythmProceduralWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	OutAudio.Reset();
	OutAudio.AddZeroed(NumSamples * sizeof(int16));

	if (bPaused.Load() || TotalFrames <= 0)
	{
		return NumSamples;
	}

	FScopeLock Lock(&BufferLock);
	if (PCMData.Num() == 0 || CachedNumChannels <= 0)
	{
		return NumSamples;
	}

	const int32 NumFramesRequested = NumSamples / CachedNumChannels;
	int16* DestPtr = reinterpret_cast<int16*>(OutAudio.GetData());
	const float CurrentGain = Gain.Load();

	int64 Cursor = ReadFrameCursor.Load();
	int32 FramesWritten = 0;

	while (FramesWritten < NumFramesRequested)
	{
		if (Cursor >= TotalFrames)
		{
			if (bLooping.Load())
			{
				Cursor = 0;
			}
			else
			{
				bReachedEnd.Store(true);
				break;
			}
		}

		const int64 FramesRemaining = TotalFrames - Cursor;
		const int32 ChunkFrames = static_cast<int32>(FMath::Min<int64>(FramesRemaining, NumFramesRequested - FramesWritten));
		const int32 ChunkSamples = ChunkFrames * CachedNumChannels;
		const int16* SrcPtr = PCMData.GetData() + (Cursor * CachedNumChannels);

		if (FMath::IsNearlyEqual(CurrentGain, 1.0f))
		{
			FMemory::Memcpy(DestPtr + (FramesWritten * CachedNumChannels), SrcPtr, static_cast<SIZE_T>(ChunkSamples) * sizeof(int16));
		}
		else
		{
			int16* WritePtr = DestPtr + (FramesWritten * CachedNumChannels);
			for (int32 s = 0; s < ChunkSamples; ++s)
			{
				WritePtr[s] = static_cast<int16>(FMath::Clamp(static_cast<float>(SrcPtr[s]) * CurrentGain, -32767.0f, 32767.0f));
			}
		}

		Cursor += ChunkFrames;
		FramesWritten += ChunkFrames;
	}

	ReadFrameCursor.Store(Cursor);
	ReportedPlayedFrames.Store(Cursor);
	LastAudioCallbackTimeSec.Store(FPlatformTime::Seconds());

	return NumSamples;
}
