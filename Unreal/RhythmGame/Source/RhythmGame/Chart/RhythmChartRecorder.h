#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/RhythmTypes.h"
#include "RhythmChartRecorder.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnRecorderStatusUpdated, double, SongTimeSec, double, CurrentBeat, int32, RecordedCount, const FString&, StatusText);

UCLASS(ClassGroup=(Rhythm), meta=(BlueprintSpawnableComponent))
class RHYTHMGAME_API URhythmChartRecorder : public UActorComponent
{
	GENERATED_BODY()

public:
	URhythmChartRecorder();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void StartRecording(const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void StopRecording();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void HandleRecordPressed();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void HandleRecordReleased();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void CycleSpeedPreset();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void CycleMaskPreset();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void ToggleMetronome();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void AdjustFirstBeatOffsetMs(float DeltaMs);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void UndoLastPhrase();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	void ClearAllPhrases();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Recorder")
	bool SaveRecordedChart(FString& OutSavedPath);

	UFUNCTION(BlueprintPure, Category = "Rhythm|Recorder")
	bool IsRecording() const { return bIsRecording; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Recorder")
	FString GetPresetSummary() const;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Recorder")
	FOnRecorderStatusUpdated OnStatusUpdated;

private:
	TArray<bool> GetMaskArrayForPreset(int32 PresetIdx) const;

	FRhythmSongMeta ActiveSong;
	FRhythmChart WorkingChart;
	bool bIsRecording = false;
	bool bMetronomeEnabled = true;
	int32 LastMetronomeBeat = -1;

	double PressStartSongSec = 0.0;
	bool bPressActive = false;

	int32 SpeedPresetIdx = 1; // 0=0.5x, 1=1.0x, 2=2.0x, 3=4.0x
	int32 MaskPresetIdx = 0;  // 0=Full, 1=Single-X, 2=Alternate-X, 3=Blind-3
	FString LastActionMessage;
};
