#include "Audio/RhythmAudioDecoder.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if PLATFORM_WINDOWS
#pragma warning(push)
#pragma warning(disable: 4244 4267 4456 4457 4458 4701 4706 4996)
#endif

#define DR_MP3_IMPLEMENTATION
#include "ThirdParty/dr_mp3.h"

#define DR_WAV_IMPLEMENTATION
#include "ThirdParty/dr_wav.h"

#if PLATFORM_WINDOWS
#pragma warning(pop)
#endif

namespace
{
	FORCEINLINE int16 FloatToInt16Clamped(float Sample)
	{
		const float Clamped = FMath::Clamp(Sample, -0.98f, 0.98f);
		return static_cast<int16>(Clamped * 32767.0f);
	}

	FORCEINLINE float MidiToFreq(int32 MidiNote)
	{
		return 440.0f * FMath::Pow(2.0f, (static_cast<float>(MidiNote) - 69.0f) / 12.0f);
	}
}

bool FRhythmAudioDecoder::DecodeAudioFile(const FString& FilePath, FRhythmDecodedPCM& OutPCM, FString& OutError)
{
	OutPCM = FRhythmDecodedPCM();
	if (!FPaths::FileExists(FilePath))
	{
		OutError = FString::Printf(TEXT("Audio file not found: %s"), *FilePath);
		return false;
	}

	TArray<uint8> FileBytes;
	if (!FFileHelper::LoadFileToArray(FileBytes, *FilePath) || FileBytes.Num() == 0)
	{
		OutError = FString::Printf(TEXT("Failed to read audio file bytes: %s"), *FilePath);
		return false;
	}

	const FString Ext = FPaths::GetExtension(FilePath).ToLower();
	if (Ext == TEXT("mp3"))
	{
		drmp3_config Config;
		drmp3_uint64 TotalFrames = 0;
		drmp3_int16* Decoded = drmp3_open_memory_and_read_pcm_frames_s16(
			FileBytes.GetData(),
			static_cast<size_t>(FileBytes.Num()),
			&Config,
			&TotalFrames,
			nullptr);

		if (!Decoded || TotalFrames == 0 || Config.channels == 0 || Config.sampleRate == 0)
		{
			if (Decoded)
			{
				drmp3_free(Decoded, nullptr);
			}
			OutError = FString::Printf(TEXT("dr_mp3 failed to decode: %s"), *FilePath);
			return false;
		}

		const int64 TotalSamples = static_cast<int64>(TotalFrames) * static_cast<int64>(Config.channels);
		OutPCM.Samples.SetNumUninitialized(static_cast<int32>(TotalSamples));
		FMemory::Memcpy(OutPCM.Samples.GetData(), Decoded, static_cast<SIZE_T>(TotalSamples) * sizeof(int16));
		drmp3_free(Decoded, nullptr);

		OutPCM.SampleRate = static_cast<int32>(Config.sampleRate);
		OutPCM.NumChannels = static_cast<int32>(Config.channels);
		OutPCM.DurationSec = static_cast<double>(TotalFrames) / static_cast<double>(OutPCM.SampleRate);
		return true;
	}
	else if (Ext == TEXT("wav"))
	{
		unsigned int Channels = 0;
		unsigned int SampleRate = 0;
		drwav_uint64 TotalFrames = 0;
		drwav_int16* Decoded = drwav_open_memory_and_read_pcm_frames_s16(
			FileBytes.GetData(),
			static_cast<size_t>(FileBytes.Num()),
			&Channels,
			&SampleRate,
			&TotalFrames,
			nullptr);

		if (!Decoded || TotalFrames == 0 || Channels == 0 || SampleRate == 0)
		{
			if (Decoded)
			{
				drwav_free(Decoded, nullptr);
			}
			OutError = FString::Printf(TEXT("dr_wav failed to decode: %s"), *FilePath);
			return false;
		}

		const int64 TotalSamples = static_cast<int64>(TotalFrames) * static_cast<int64>(Channels);
		OutPCM.Samples.SetNumUninitialized(static_cast<int32>(TotalSamples));
		FMemory::Memcpy(OutPCM.Samples.GetData(), Decoded, static_cast<SIZE_T>(TotalSamples) * sizeof(int16));
		drwav_free(Decoded, nullptr);

		OutPCM.SampleRate = static_cast<int32>(SampleRate);
		OutPCM.NumChannels = static_cast<int32>(Channels);
		OutPCM.DurationSec = static_cast<double>(TotalFrames) / static_cast<double>(OutPCM.SampleRate);
		return true;
	}

	OutError = FString::Printf(TEXT("Unsupported audio extension '.%s' (use .mp3 or .wav)"), *Ext);
	return false;
}

FRhythmDecodedPCM FRhythmAudioDecoder::GenerateCalibrationLoopPCM(double Bpm, int32 NumBeats, int32 SampleRate)
{
	FRhythmDecodedPCM Out;
	Out.SampleRate = SampleRate;
	Out.NumChannels = 2;

	const double BeatSec = 60.0 / FMath::Max(30.0, Bpm);
	const double TotalSec = BeatSec * static_cast<double>(FMath::Max(1, NumBeats));
	const int32 TotalFrames = FMath::RoundToInt(TotalSec * SampleRate);
	Out.DurationSec = static_cast<double>(TotalFrames) / static_cast<double>(SampleRate);
	Out.Samples.SetNumZeroed(TotalFrames * 2);

	for (int32 Beat = 0; Beat < NumBeats; ++Beat)
	{
		const int32 StartFrame = FMath::RoundToInt(Beat * BeatSec * SampleRate);
		const bool bIsBeat7 = (Beat == 6);
		const bool bIsRestBeat = (Beat == 7);
		if (bIsRestBeat)
		{
			continue;
		}

		const float Freq = bIsBeat7 ? 1320.0f : (Beat == 5 ? 980.0f : 760.0f);
		const int32 ClickFrames = FMath::Min(static_cast<int32>(SampleRate * 0.085f), TotalFrames - StartFrame);
		for (int32 i = 0; i < ClickFrames; ++i)
		{
			const float t = static_cast<float>(i) / static_cast<float>(SampleRate);
			const float Env = FMath::Exp(-t * 48.0f);
			const float Tone = FMath::Sin(2.0f * PI * Freq * t) * 0.65f
				+ FMath::Sin(2.0f * PI * Freq * 2.0f * t) * 0.25f;
			const int16 Val = FloatToInt16Clamped(Tone * Env * (bIsBeat7 ? 0.85f : 0.65f));
			const int32 Idx = (StartFrame + i) * 2;
			Out.Samples[Idx] = Val;
			Out.Samples[Idx + 1] = Val;
		}
	}

	return Out;
}

FRhythmDecodedPCM FRhythmAudioDecoder::GenerateDemoFunkTrackPCM(double Bpm, double DurationSec, int32 SampleRate)
{
	FRhythmDecodedPCM Out;
	Out.SampleRate = SampleRate;
	Out.NumChannels = 2;

	const double BeatSec = 60.0 / FMath::Max(40.0, Bpm);
	const int32 TotalFrames = FMath::RoundToInt(DurationSec * SampleRate);
	Out.DurationSec = static_cast<double>(TotalFrames) / static_cast<double>(SampleRate);
	Out.Samples.SetNumZeroed(TotalFrames * 2);

	// Groovy 4-bar chord progression (Fm9 -> Bb13 -> EbMaj9 -> C7#9)
	const int32 BassNotes[16] = { 41, 41, 44, 46, 46, 46, 48, 46, 39, 39, 43, 46, 48, 48, 46, 44 };
	const int32 ChordRoots[4] = { 53, 58, 51, 48 };
	const int32 MelodySteps[16] = { 65, 68, 70, 72, 75, 72, 70, 68, 67, 70, 72, 75, 77, 75, 72, 70 };

	uint32 NoiseSeed = 0x13579BDFu;
	auto NextNoise = [&NoiseSeed]() -> float
	{
		NoiseSeed = NoiseSeed * 1664525u + 1013904223u;
		return (static_cast<float>((NoiseSeed >> 8) & 0xFFFF) / 32768.0f) - 1.0f;
	};

	for (int32 Frame = 0; Frame < TotalFrames; ++Frame)
	{
		const double TimeSec = static_cast<double>(Frame) / static_cast<double>(SampleRate);
		const double BeatPos = TimeSec / BeatSec;
		const int32 BeatIdx = static_cast<int32>(FMath::FloorToDouble(BeatPos));
		const double BeatFrac = BeatPos - static_cast<double>(BeatIdx);
		const double BeatTime = BeatFrac * BeatSec;

		const int32 BarIdx = BeatIdx / 4;
		const int32 BeatInBar = BeatIdx % 4;
		const int32 EighthIdx = static_cast<int32>(FMath::FloorToDouble(BeatPos * 2.0));
		const double EighthTime = (BeatPos * 2.0 - static_cast<double>(EighthIdx)) * (BeatSec * 0.5);

		float MixL = 0.0f;
		float MixR = 0.0f;

		// Section intensity envelope
		const bool bIntro = (BeatIdx < 8);
		const bool bHighEnergy = (BeatIdx >= 72 && BeatIdx < 120);
		const bool bChorus = (BeatIdx >= 40 && BeatIdx < 72) || (BeatIdx >= 120);

		// 1. Punchy Four-on-the-floor Kick on every beat (after 4-beat intro)
		if (BeatIdx >= 4)
		{
			const float KickEnv = FMath::Exp(-static_cast<float>(BeatTime) * 18.0f);
			const float KickPitch = 52.0f + 125.0f * FMath::Exp(-static_cast<float>(BeatTime) * 42.0f);
			const float Kick = FMath::Sin(2.0f * PI * KickPitch * static_cast<float>(BeatTime)) * KickEnv * 0.42f;
			MixL += Kick;
			MixR += Kick;
		}

		// 2. Crisp Funk Snare / Clap on beats 1 and 3 (0-based)
		if (!bIntro && (BeatInBar == 1 || BeatInBar == 3))
		{
			const float SnareEnv = FMath::Exp(-static_cast<float>(BeatTime) * 24.0f);
			const float SnareBody = FMath::Sin(2.0f * PI * 195.0f * static_cast<float>(BeatTime)) * 0.25f;
			const float SnareNoise = NextNoise() * 0.30f;
			const float Snare = (SnareBody + SnareNoise) * SnareEnv * 0.45f;
			MixL += Snare;
			MixR += Snare;
		}

		// 3. Funky Offbeat Hi-Hat
		if (BeatIdx >= 4)
		{
			const float HatEnv = FMath::Exp(-static_cast<float>(EighthTime) * (bHighEnergy ? 65.0f : 80.0f));
			const float HatGain = (EighthIdx % 2 == 1) ? 0.14f : 0.07f;
			const float Hat = NextNoise() * HatEnv * HatGain;
			MixL += Hat * 0.9f;
			MixR += Hat * 1.1f;
		}

		// 4. Bouncy Funk Synth Bass
		{
			const float BassFreq = MidiToFreq(BassNotes[BeatIdx % 16]);
			const float BassEnv = FMath::Exp(-static_cast<float>(BeatTime) * 7.5f);
			const float Phase = 2.0f * PI * BassFreq * static_cast<float>(TimeSec);
			const float Bass = (FMath::Sin(Phase) * 0.7f + FMath::Sin(Phase * 2.0f) * 0.22f) * BassEnv * 0.28f;
			MixL += Bass;
			MixR += Bass;
		}

		// 5. Electric Piano / Neon Pad Chords
		{
			const int32 Root = ChordRoots[BarIdx % 4];
			const float F0 = MidiToFreq(Root);
			const float F1 = MidiToFreq(Root + 3);
			const float F2 = MidiToFreq(Root + 7);
			const float F3 = MidiToFreq(Root + 10);
			const float ChordEnv = bChorus ? 0.11f : 0.075f;
			const float Pulse = 0.65f + 0.35f * FMath::Exp(-static_cast<float>(BeatTime) * 6.0f);
			const float PadL = (FMath::Sin(2.0f * PI * F0 * TimeSec) + FMath::Sin(2.0f * PI * F1 * TimeSec)
				+ FMath::Sin(2.0f * PI * F2 * TimeSec) * 0.8f) * ChordEnv * Pulse;
			const float PadR = (FMath::Sin(2.0f * PI * F0 * TimeSec) + FMath::Sin(2.0f * PI * F2 * TimeSec)
				+ FMath::Sin(2.0f * PI * F3 * TimeSec) * 0.8f) * ChordEnv * Pulse;
			MixL += PadL;
			MixR += PadR;
		}

		// 6. Bright Lead Synth in Chorus & High-Energy Bridge
		if (bChorus || bHighEnergy)
		{
			const float LeadFreq = MidiToFreq(MelodySteps[(EighthIdx / (bHighEnergy ? 1 : 2)) % 16] + (bHighEnergy ? 12 : 0));
			const float LeadEnv = FMath::Exp(-static_cast<float>(EighthTime) * (bHighEnergy ? 10.0f : 5.0f));
			const float Lead = (FMath::Sin(2.0f * PI * LeadFreq * TimeSec) * 0.65f
				+ FMath::Sin(2.0f * PI * LeadFreq * 2.0f * TimeSec) * 0.2f) * LeadEnv * 0.14f;
			MixL += Lead * 1.05f;
			MixR += Lead * 0.95f;
		}

		// Fade out last 2 seconds cleanly
		float MasterEnv = 1.0f;
		if (TimeSec > DurationSec - 2.0)
		{
			MasterEnv = static_cast<float>(FMath::Clamp((DurationSec - TimeSec) / 2.0, 0.0, 1.0));
		}

		Out.Samples[Frame * 2] = FloatToInt16Clamped(MixL * MasterEnv);
		Out.Samples[Frame * 2 + 1] = FloatToInt16Clamped(MixR * MasterEnv);
	}

	return Out;
}

FRhythmDecodedPCM FRhythmAudioDecoder::GenerateSfxPCM(ERhythmSfxType SfxType, int32 SampleRate)
{
	FRhythmDecodedPCM Out;
	Out.SampleRate = SampleRate;
	Out.NumChannels = 1;

	float Duration = 0.12f;
	switch (SfxType)
	{
	case ERhythmSfxType::BeatTick:       Duration = 0.075f; break;
	case ERhythmSfxType::BeatTickAccent: Duration = 0.09f;  break;
	case ERhythmSfxType::HitPerfect:     Duration = 0.22f;  break;
	case ERhythmSfxType::HitMiss:        Duration = 0.18f;  break;
	case ERhythmSfxType::HoldStart:      Duration = 0.14f;  break;
	case ERhythmSfxType::HoldComplete:   Duration = 0.28f;  break;
	case ERhythmSfxType::CountdownTick:  Duration = 0.12f;  break;
	case ERhythmSfxType::UiClick:        Duration = 0.06f;  break;
	}

	const int32 TotalFrames = FMath::RoundToInt(Duration * SampleRate);
	Out.DurationSec = Duration;
	Out.Samples.SetNumZeroed(TotalFrames);

	uint32 Seed = 0xCAFEBABEu;
	auto Noise = [&Seed]() -> float
	{
		Seed = Seed * 1664525u + 1013904223u;
		return (static_cast<float>((Seed >> 8) & 0xFFFF) / 32768.0f) - 1.0f;
	};

	for (int32 i = 0; i < TotalFrames; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(SampleRate);
		float Sample = 0.0f;

		switch (SfxType)
		{
		case ERhythmSfxType::BeatTick:
		{
			const float Env = FMath::Exp(-t * 58.0f);
			Sample = (FMath::Sin(2.0f * PI * 820.0f * t) * 0.7f + FMath::Sin(2.0f * PI * 1640.0f * t) * 0.25f) * Env * 0.72f;
			break;
		}
		case ERhythmSfxType::BeatTickAccent:
		{
			const float Env = FMath::Exp(-t * 50.0f);
			Sample = (FMath::Sin(2.0f * PI * 1046.5f * t) * 0.75f + FMath::Sin(2.0f * PI * 2093.0f * t) * 0.25f) * Env * 0.80f;
			break;
		}
		case ERhythmSfxType::HitPerfect:
		{
			const float Env = FMath::Exp(-t * 16.0f);
			const float Transient = FMath::Exp(-t * 95.0f) * Noise() * 0.25f;
			// Sparkling major-fifth arcade chime (C6 + G6)
			Sample = (FMath::Sin(2.0f * PI * 1046.5f * t) * 0.45f
				+ FMath::Sin(2.0f * PI * 1567.98f * t) * 0.40f
				+ FMath::Sin(2.0f * PI * 2093.0f * t) * 0.20f) * Env + Transient;
			Sample *= 0.85f;
			break;
		}
		case ERhythmSfxType::HitMiss:
		{
			const float Env = FMath::Exp(-t * 20.0f);
			const float Pitch = 180.0f - 70.0f * (t / Duration);
			Sample = (FMath::Sin(2.0f * PI * Pitch * t) * 0.6f + Noise() * 0.2f) * Env * 0.65f;
			break;
		}
		case ERhythmSfxType::HoldStart:
		{
			const float Env = FMath::Exp(-t * 24.0f);
			Sample = (FMath::Sin(2.0f * PI * 659.25f * t) * 0.55f + FMath::Sin(2.0f * PI * 1318.5f * t) * 0.35f) * Env * 0.75f;
			break;
		}
		case ERhythmSfxType::HoldComplete:
		{
			const float Env = FMath::Exp(-t * 12.0f);
			const float Pitch = 880.0f + 880.0f * FMath::Min(1.0f, t * 8.0f);
			Sample = (FMath::Sin(2.0f * PI * Pitch * t) * 0.5f + FMath::Sin(2.0f * PI * 1760.0f * t) * 0.35f) * Env * 0.85f;
			break;
		}
		case ERhythmSfxType::CountdownTick:
		{
			const float Env = FMath::Exp(-t * 32.0f);
			Sample = FMath::Sin(2.0f * PI * 1174.66f * t) * Env * 0.75f;
			break;
		}
		case ERhythmSfxType::UiClick:
		{
			const float Env = FMath::Exp(-t * 85.0f);
			Sample = FMath::Sin(2.0f * PI * 1200.0f * t) * Env * 0.55f;
			break;
		}
		}

		Out.Samples[i] = FloatToInt16Clamped(Sample);
	}

	return Out;
}
