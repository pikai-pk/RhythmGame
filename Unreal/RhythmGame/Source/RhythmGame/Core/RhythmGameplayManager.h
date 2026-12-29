#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/RhythmTypes.h"
#include "RhythmGameplayManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRhythmBeatStep, int32, SlotIndex, bool, bIsHoldPhrase, float, StepDurationSec);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRhythmSlotMasksUpdated, const TArray<bool>&, SlotMasks, bool, bIsHoldPhrase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRhythmJudgeEvent, ERhythmJudgeResult, Result, bool, bWasHold);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRhythmWarningBanner, const FString&, WarningText, bool, bIsHoldWarning);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRhythmHoldProgress, bool, bIsHolding, float, NormalizedProgress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRhythmHudTick, float, RankProgressRatio, double, RemainingSec, float, BeatPulse);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRhythmSongFinished, const FRhythmResultSummary&, Summary);

UCLASS(ClassGroup=(Rhythm), meta=(BlueprintSpawnableComponent))
class RHYTHMGAME_API URhythmGameplayManager : public UActorComponent
{
	GENERATED_BODY()

public:
	URhythmGameplayManager();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Gameplay")
	void StartSession(const FRhythmSongMeta& SongMeta, const FRhythmChart& Chart);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Gameplay")
	void StopSession();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Gameplay")
	void SetPaused(bool bPause);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Gameplay")
	void HandleHitPressed();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Gameplay")
	void HandleHitReleased();

	UFUNCTION(BlueprintPure, Category = "Rhythm|Gameplay")
	bool IsSessionActive() const { return bIsRunning; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Gameplay")
	bool IsPaused() const { return bIsPaused; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Gameplay")
	int32 GetPerfectCount() const { return PerfectCount; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Gameplay")
	int32 GetMissCount() const { return MissCount; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Gameplay")
	int32 GetTotalNotes() const { return CurrentChart.Phrases.Num(); }

	// Visual & 3D-Stage-Ready Delegates
	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Events")
	FOnRhythmBeatStep OnBeatStep;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Events")
	FOnRhythmSlotMasksUpdated OnSlotMasksUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Events")
	FOnRhythmJudgeEvent OnJudgeResult;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Events")
	FOnRhythmWarningBanner OnWarningBannerChanged;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Events")
	FOnRhythmHoldProgress OnHoldProgressChanged;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Events")
	FOnRhythmHudTick OnHudTick;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Events")
	FOnRhythmSongFinished OnSongFinished;

private:
	void AdvanceToNextPhrase(int32 NewIndex);
	void ResolveActivePhrase(ERhythmJudgeResult Result, bool bWasHold);
	void FinishSession();
	double GetVisualTimeSec() const;
	double GetJudgeTimeSec() const;

	FRhythmSongMeta ActiveSong;
	FRhythmChart CurrentChart;

	bool bIsRunning = false;
	bool bIsPaused = false;
	bool bFinishedBroadcasted = false;

	int32 ActivePhraseIdx = INDEX_NONE;
	int32 LastTriggeredStep = -1;
	bool bActivePhraseResolved = false;
	bool bIsHoldingNote = false;
	bool bWarningActive = false;
	FString CurrentWarningText;

	TArray<bool> CurrentSlotMask;
	TSet<int32> AppliedDynamicChanges;

	int32 PerfectCount = 0;
	int32 MissCount = 0;
	double SongEndTargetSec = 0.0;
	double LastPhraseEndSec = 0.0;
};
