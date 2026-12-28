#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RhythmCalibrationWidget.generated.h"

class URhythmCalibrationManager;
class UButton;
class UTextBlock;
class UBorder;

UCLASS(Abstract)
class RHYTHMGAME_API URhythmCalibrationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void BindToCalibrationManager(URhythmCalibrationManager* InManager);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Prompt;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_VisualOffsetMs;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_TapProgress;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ResultBanner;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Slot_1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Slot_2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Slot_3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Slot_4;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Slot_5;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Slot_6;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Slot_7;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_OffsetMinus;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_OffsetPlus;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_NextStep;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_TapBeat;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Reset;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_ConfirmDone;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Cancel;

private:
	UFUNCTION() void HandleBeatFlash(int32 SlotIndex);
	UFUNCTION() void HandleStateChanged(int32 StepNumber, float VisualOffsetMs, int32 MeasuredTapCount);
	UFUNCTION() void HandleStep2Completed(float MeasuredInputOffsetMs);

	UFUNCTION() void OnMinusClicked();
	UFUNCTION() void OnPlusClicked();
	UFUNCTION() void OnNextStepClicked();
	UFUNCTION() void OnTapBeatClicked();
	UFUNCTION() void OnResetClicked();
	UFUNCTION() void OnConfirmDoneClicked();
	UFUNCTION() void OnCancelClicked();

	UBorder* GetSlotBorder(int32 Index) const;

	UPROPERTY(Transient)
	TWeakObjectPtr<URhythmCalibrationManager> CalibrationManager;

	float SlotFlashAlpha[7] = { 0, 0, 0, 0, 0, 0, 0 };
};
