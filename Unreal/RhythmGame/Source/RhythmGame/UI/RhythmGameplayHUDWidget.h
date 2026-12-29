#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/RhythmTypes.h"
#include "RhythmGameplayHUDWidget.generated.h"

class URhythmGameplayManager;
class UBorder;
class UButton;
class UImage;
class UProgressBar;
class UTextBlock;
class UMaterialInstanceDynamic;

UCLASS(Abstract)
class RHYTHMGAME_API URhythmGameplayHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void BindToGameplayManager(URhythmGameplayManager* InManager, const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty);
	void SetArcadeButtonPressedVisual(bool bPressed);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage>       Img_NeonBG;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Bar_RankProgress;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock>   Txt_Timer;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock>   Txt_SongHeader;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock>   Txt_WarningBanner;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock>   Txt_JudgePopup;

	// 7 Vinyl Disc Nodes
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder>    Slot_1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder>    Slot_2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder>    Slot_3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder>    Slot_4;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder>    Slot_5;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder>    Slot_6;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder>    Slot_7;

	// X mask labels inside Slots 1..6
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SlotLabel_1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SlotLabel_2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SlotLabel_3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SlotLabel_4;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SlotLabel_5;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SlotLabel_6;

	// Vertical light beam overlays for Slots 1..7
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Beam_1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Beam_2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Beam_3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Beam_4;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Beam_5;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Beam_6;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Beam_7;

	// Clockwise Cyan Radial Hold Progress Rings for Slots 1..6 (preview) and Slot 7 (active hold)
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> HoldRing_1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> HoldRing_2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> HoldRing_3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> HoldRing_4;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> HoldRing_5;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> HoldRing_6;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Img_HoldRing;

	// Big Orange Arcade Button (bottom-right) + Back button
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_ArcadeHit;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_BackToSelect;

private:
	UFUNCTION() void HandleBeatStep(int32 SlotIndex, bool bIsHoldPhrase, float StepDurationSec);
	UFUNCTION() void HandleSlotMasksUpdated(const TArray<bool>& SlotMasks, bool bIsHoldPhrase);
	UFUNCTION() void HandleJudgeResult(ERhythmJudgeResult Result, bool bWasHold);
	UFUNCTION() void HandleWarningBanner(const FString& WarningText, bool bIsHoldWarning);
	UFUNCTION() void HandleHoldProgress(bool bIsHolding, float NormalizedProgress);
	UFUNCTION() void HandleHudTick(float RankProgressRatio, double RemainingSec, float BeatPulse);

	UFUNCTION() void OnArcadeButtonPressed();
	UFUNCTION() void OnArcadeButtonReleased();
	UFUNCTION() void OnBackClicked();

	UBorder* GetSlotBorder(int32 Index) const;
	UTextBlock* GetSlotLabel(int32 Index) const;
	UImage* GetBeamImage(int32 Index) const;
	UImage* GetPreviewHoldRingImage(int32 Index) const;

	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> HoldRingMID;
	UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> PreviewHoldRingMIDs;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> NeonBgMID;

	TArray<bool> CachedSlotMasks;
	bool bCurrentPhraseIsHold = false;
	bool bActiveSlot7Holding = false;
	float SlotFlash[7] = { 0, 0, 0, 0, 0, 0, 0 };
	float PreviewRingAge[6] = { -1, -1, -1, -1, -1, -1 };
	float PreviewRingDuration[6] = { 0.4f, 0.4f, 0.4f, 0.4f, 0.4f, 0.4f };
	float JudgePopupAlpha = 0.0f;
	float BgPulseParam = 0.0f;
};
