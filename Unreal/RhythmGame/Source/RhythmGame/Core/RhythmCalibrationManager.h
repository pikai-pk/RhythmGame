#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RhythmCalibrationManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCalibrationBeatFlash, int32, SlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCalibrationStateChanged, int32, StepNumber, float, VisualOffsetMs, int32, MeasuredTapCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCalibrationFinished, float, MeasuredInputOffsetMs);

UCLASS(ClassGroup=(Rhythm), meta=(BlueprintSpawnableComponent))
class RHYTHMGAME_API URhythmCalibrationManager : public UActorComponent
{
	GENERATED_BODY()

public:
	URhythmCalibrationManager();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Calibration")
	void StartCalibration();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Calibration")
	void StopCalibration();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Calibration")
	void AdjustVisualOffsetMs(float DeltaMs);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Calibration")
	void ProceedToStep2();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Calibration")
	void BackToStep1();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Calibration")
	void HandleCalibrationTap();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Calibration")
	void ConfirmAndSave();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Calibration")
	void ResetToZero();

	UFUNCTION(BlueprintPure, Category = "Rhythm|Calibration")
	bool IsCalibrationActive() const { return bIsActive; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Calibration")
	int32 GetCurrentStep() const { return CurrentStep; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Calibration")
	float GetVisualOffsetMs() const { return PendingVisualOffsetMs; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Calibration")
	float GetMeasuredInputOffsetMs() const { return MeasuredInputOffsetMs; }

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Calibration")
	FOnCalibrationBeatFlash OnBeatFlash;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Calibration")
	FOnCalibrationStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Rhythm|Calibration")
	FOnCalibrationFinished OnStep2Completed;

private:
	static constexpr double CalibrationBpm = 120.0;
	static constexpr int32 LoopBeats = 8;
	static constexpr int32 RequiredSamples = 5;

	bool bIsActive = false;
	int32 CurrentStep = 1; // 1 = Visual Sync, 2 = 5-Beat Input Test, 3 = Result Ready
	int32 LastFlashedSlot = -1;

	float PendingVisualOffsetMs = 0.0f;
	float MeasuredInputOffsetMs = 0.0f;
	TArray<float> RecordedErrorsMs;
	double LastTapLoopTime = -10.0;
};
