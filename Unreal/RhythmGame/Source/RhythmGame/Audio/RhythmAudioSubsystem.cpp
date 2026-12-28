#include "Audio/RhythmAudioSubsystem.h"
#include "Audio/RhythmProceduralWave.h"
#include "Audio/RhythmAudioDecoder.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void URhythmAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	BuildSynthesizedSfxBank();
}

void URhythmAudioSubsystem::Deinitialize()
{
	StopMusic();
	SfxBank.Empty();
	Super::Deinitialize();
}

void URhythmAudioSubsystem::BuildSynthesizedSfxBank()
{
	SfxBank.Empty();

	const ERhythmSfxType AllTypes[] = {
		ERhythmSfxType::BeatTick,
		ERhythmSfxType::BeatTickAccent,
		ERhythmSfxType::HitPerfect,
		ERhythmSfxType::HitMiss,
		ERhythmSfxType::HoldStart,
		ERhythmSfxType::HoldComplete,
		ERhythmSfxType::CountdownTick,
		ERhythmSfxType::UiClick
	};

	for (ERhythmSfxType Type : AllTypes)
	{
		const FRhythmDecodedPCM PCM = FRhythmAudioDecoder::GenerateSfxPCM(Type, 48000);
		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
		Wave->SetSampleRate(PCM.SampleRate);
		Wave->NumChannels = PCM.NumChannels;
		Wave->Duration = static_cast<float>(PCM.DurationSec);
		Wave->SoundGroup = SOUNDGROUP_Effects;
		Wave->bLooping = false;
		Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.Samples.GetData()), PCM.Samples.Num() * sizeof(int16));
		SfxBank.Add(Type, Wave);
	}
}

bool URhythmAudioSubsystem::LoadMusicFromFile(const FString& FilePath, FString& OutError)
{
	StopMusic();

	FRhythmDecodedPCM Decoded;
	if (!FRhythmAudioDecoder::DecodeAudioFile(FilePath, Decoded, OutError))
	{
		return false;
	}

	ActiveMusicWave = NewObject<URhythmProceduralWave>(this);
	ActiveMusicWave->InitializePCM(Decoded, false);
	ActiveMusicWave->SetGain(MusicVolume);
	return true;
}

void URhythmAudioSubsystem::LoadDemoSynthTrack(double Bpm, double DurationSec)
{
	StopMusic();

	const FRhythmDecodedPCM Decoded = FRhythmAudioDecoder::GenerateDemoFunkTrackPCM(Bpm, DurationSec, 48000);
	ActiveMusicWave = NewObject<URhythmProceduralWave>(this);
	ActiveMusicWave->InitializePCM(Decoded, false);
	ActiveMusicWave->SetGain(MusicVolume);
}

void URhythmAudioSubsystem::LoadCalibrationLoop(double Bpm)
{
	StopMusic();

	const FRhythmDecodedPCM Decoded = FRhythmAudioDecoder::GenerateCalibrationLoopPCM(Bpm, 8, 48000);
	ActiveMusicWave = NewObject<URhythmProceduralWave>(this);
	ActiveMusicWave->InitializePCM(Decoded, true);
	ActiveMusicWave->SetGain(MusicVolume);
}

void URhythmAudioSubsystem::PlayMusic(UObject* WorldContextObject)
{
	if (!ActiveMusicWave || !WorldContextObject)
	{
		return;
	}

	if (ActiveAudioComp && IsValid(ActiveAudioComp))
	{
		ActiveAudioComp->Stop();
		ActiveAudioComp->DestroyComponent();
		ActiveAudioComp = nullptr;
	}

	ActiveMusicWave->ResetPlayback();
	ActiveMusicWave->SetGain(MusicVolume);
	ActiveMusicWave->SetPausedState(false);

	ActiveAudioComp = UGameplayStatics::SpawnSound2D(WorldContextObject, ActiveMusicWave, 1.0f, 1.0f, 0.0f, nullptr, false, false);
	if (ActiveAudioComp)
	{
		ActiveAudioComp->bAutoDestroy = false;
		ActiveAudioComp->Play(0.0f);
	}
}

void URhythmAudioSubsystem::PauseMusic()
{
	if (ActiveMusicWave)
	{
		ActiveMusicWave->SetPausedState(true);
	}
}

void URhythmAudioSubsystem::ResumeMusic()
{
	if (ActiveMusicWave)
	{
		ActiveMusicWave->SetPausedState(false);
	}
}

void URhythmAudioSubsystem::StopMusic()
{
	if (ActiveMusicWave)
	{
		ActiveMusicWave->SetPausedState(true);
		ActiveMusicWave->ResetPlayback();
	}
	if (ActiveAudioComp && IsValid(ActiveAudioComp))
	{
		ActiveAudioComp->Stop();
		ActiveAudioComp->DestroyComponent();
		ActiveAudioComp = nullptr;
	}
}

void URhythmAudioSubsystem::SeekMusic(double TargetSeconds)
{
	if (ActiveMusicWave)
	{
		ActiveMusicWave->SeekToSeconds(TargetSeconds);
	}
}

double URhythmAudioSubsystem::GetMusicTimeSec() const
{
	return ActiveMusicWave ? ActiveMusicWave->GetAccuratePlaybackTimeSec() : 0.0;
}

double URhythmAudioSubsystem::GetMusicDurationSec() const
{
	return ActiveMusicWave ? ActiveMusicWave->GetTotalDurationSec() : 0.0;
}

bool URhythmAudioSubsystem::IsMusicPlaying() const
{
	return ActiveMusicWave && !ActiveMusicWave->IsPausedState() && !ActiveMusicWave->HasFinished();
}

bool URhythmAudioSubsystem::HasMusicFinished() const
{
	return ActiveMusicWave ? ActiveMusicWave->HasFinished() : false;
}

void URhythmAudioSubsystem::PlaySfx(UObject* WorldContextObject, ERhythmSfxType SfxType)
{
	if (!WorldContextObject || SfxVolume <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	// Re-synthesize/queue short PCM into a transient procedural wave so rapid overlapping hits never cut each other off
	const FRhythmDecodedPCM PCM = FRhythmAudioDecoder::GenerateSfxPCM(SfxType, 48000);
	USoundWaveProcedural* OneShot = NewObject<USoundWaveProcedural>(GetTransientPackage());
	OneShot->SetSampleRate(PCM.SampleRate);
	OneShot->NumChannels = PCM.NumChannels;
	OneShot->Duration = static_cast<float>(PCM.DurationSec);
	OneShot->SoundGroup = SOUNDGROUP_Effects;
	OneShot->bLooping = false;
	OneShot->QueueAudio(reinterpret_cast<const uint8*>(PCM.Samples.GetData()), PCM.Samples.Num() * sizeof(int16));

	UGameplayStatics::PlaySound2D(WorldContextObject, OneShot, SfxVolume);
}

void URhythmAudioSubsystem::SetMusicVolume(float Volume)
{
	MusicVolume = FMath::Clamp(Volume, 0.0f, 1.0f);
	if (ActiveMusicWave)
	{
		ActiveMusicWave->SetGain(MusicVolume);
	}
}

void URhythmAudioSubsystem::SetSfxVolume(float Volume)
{
	SfxVolume = FMath::Clamp(Volume, 0.0f, 1.0f);
}
