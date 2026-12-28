#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/RhythmTypes.h"
#include "RhythmSongSelectWidget.generated.h"

class UButton;
class UTextBlock;
class USlider;
class UImage;

UCLASS(Abstract)
class RHYTHMGAME_API URhythmSongSelectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Rhythm|UI")
	void RefreshUI();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SongTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SongMeta;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Difficulty;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Stars;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_BestRank;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SongIndex;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_AudioStatus;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_CalibrationSummary;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_MusicVolValue;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SfxVolValue;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage>     Img_CoverArt;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_PrevSong;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_NextSong;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Easy;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Hard;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Start;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Calibrate;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_RecordChart;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_RefreshSongs;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USlider> Slider_MusicVol;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USlider> Slider_SfxVol;

private:
	UFUNCTION() void OnPrevSongClicked();
	UFUNCTION() void OnNextSongClicked();
	UFUNCTION() void OnEasyClicked();
	UFUNCTION() void OnHardClicked();
	UFUNCTION() void OnStartClicked();
	UFUNCTION() void OnCalibrateClicked();
	UFUNCTION() void OnRecordChartClicked();
	UFUNCTION() void OnRefreshSongsClicked();
	UFUNCTION() void OnMusicVolumeChanged(float Value);
	UFUNCTION() void OnSfxVolumeChanged(float Value);

	void UpdateSelectedSongDisplay();

	int32 SelectedIndex = 0;
	ERhythmDifficulty SelectedDifficulty = ERhythmDifficulty::Easy;
};
