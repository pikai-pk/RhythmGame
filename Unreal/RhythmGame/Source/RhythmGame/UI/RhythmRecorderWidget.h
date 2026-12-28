#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/RhythmTypes.h"
#include "RhythmRecorderWidget.generated.h"

class URhythmChartRecorder;
class UButton;
class UTextBlock;

UCLASS(Abstract)
class RHYTHMGAME_API URhythmRecorderWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void BindToRecorder(URhythmChartRecorder* InRecorder, const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Header;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_LiveStats;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PresetSummary;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_StatusLog;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_SpeedPreset;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_MaskPreset;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_ToggleMetro;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_OffsetMinus;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_OffsetPlus;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Undo;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Clear;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_SaveJson;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Exit;

private:
	UFUNCTION() void HandleStatusUpdated(double SongTimeSec, double CurrentBeat, int32 RecordedCount, const FString& StatusText);
	UFUNCTION() void OnSpeedClicked();
	UFUNCTION() void OnMaskClicked();
	UFUNCTION() void OnMetroClicked();
	UFUNCTION() void OnOffsetMinusClicked();
	UFUNCTION() void OnOffsetPlusClicked();
	UFUNCTION() void OnUndoClicked();
	UFUNCTION() void OnClearClicked();
	UFUNCTION() void OnSaveClicked();
	UFUNCTION() void OnExitClicked();

	UPROPERTY(Transient)
	TWeakObjectPtr<URhythmChartRecorder> Recorder;
};
