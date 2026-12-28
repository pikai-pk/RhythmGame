#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/RhythmTypes.h"
#include "RhythmAudioSubsystem.generated.h"

class URhythmProceduralWave;
class USoundWaveProcedural;
class UAudioComponent;

UCLASS()
class RHYTHMGAME_API URhythmAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	bool LoadMusicFromFile(const FString& FilePath, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void LoadDemoSynthTrack(double Bpm = 124.0, double DurationSec = 78.0);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void LoadCalibrationLoop(double Bpm = 120.0);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void PlayMusic(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void PauseMusic();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void ResumeMusic();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void StopMusic();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void SeekMusic(double TargetSeconds);

	UFUNCTION(BlueprintPure, Category = "Rhythm|Audio")
	double GetMusicTimeSec() const;

	UFUNCTION(BlueprintPure, Category = "Rhythm|Audio")
	double GetMusicDurationSec() const;

	UFUNCTION(BlueprintPure, Category = "Rhythm|Audio")
	bool IsMusicPlaying() const;

	UFUNCTION(BlueprintPure, Category = "Rhythm|Audio")
	bool HasMusicFinished() const;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void PlaySfx(UObject* WorldContextObject, ERhythmSfxType SfxType);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void SetMusicVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Audio")
	void SetSfxVolume(float Volume);

	UFUNCTION(BlueprintPure, Category = "Rhythm|Audio")
	float GetMusicVolume() const { return MusicVolume; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Audio")
	float GetSfxVolume() const { return SfxVolume; }

private:
	void BuildSynthesizedSfxBank();

	UPROPERTY(Transient)
	TObjectPtr<URhythmProceduralWave> ActiveMusicWave;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveAudioComp;

	UPROPERTY(Transient)
	TMap<ERhythmSfxType, TObjectPtr<USoundWaveProcedural>> SfxBank;

	float MusicVolume = 0.85f;
	float SfxVolume = 0.90f;
};
