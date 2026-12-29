#include "UI/RhythmGameplayHUDWidget.h"
#include "Core/RhythmGameplayManager.h"
#include "Core/RhythmGameMode.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FLinearColor HudSlotColors[7] = {
		FLinearColor(1.00f, 0.23f, 0.60f, 1.0f), // 1 Magenta
		FLinearColor(0.23f, 0.51f, 1.00f, 1.0f), // 2 Blue
		FLinearColor(0.13f, 0.90f, 1.00f, 1.0f), // 3 Cyan
		FLinearColor(0.20f, 0.96f, 0.48f, 1.0f), // 4 Green
		FLinearColor(1.00f, 0.89f, 0.21f, 1.0f), // 5 Yellow
		FLinearColor(1.00f, 0.55f, 0.14f, 1.0f), // 6 Orange
		FLinearColor(1.00f, 0.90f, 0.45f, 1.0f)  // 7 Rhythm Gold
	};
}

void URhythmGameplayHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CachedSlotMasks.Init(true, 6);

	if (Btn_ArcadeHit)
	{
		Btn_ArcadeHit->OnPressed.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::OnArcadeButtonPressed);
		Btn_ArcadeHit->OnReleased.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::OnArcadeButtonReleased);
	}
	if (Btn_BackToSelect)
	{
		Btn_BackToSelect->OnClicked.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::OnBackClicked);
	}
	if (Txt_JudgePopup)
	{
		Txt_JudgePopup->SetRenderOpacity(0.0f);
	}
	if (Txt_WarningBanner)
	{
		Txt_WarningBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Img_HoldRing)
	{
		HoldRingMID = Img_HoldRing->GetDynamicMaterial();
		Img_HoldRing->SetVisibility(ESlateVisibility::Collapsed);
	}
	PreviewHoldRingMIDs.Init(nullptr, 6);
	for (int32 i = 0; i < 6; ++i)
	{
		PreviewRingAge[i] = -1.0f;
		if (UImage* RingImg = GetPreviewHoldRingImage(i))
		{
			PreviewHoldRingMIDs[i] = RingImg->GetDynamicMaterial();
			RingImg->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (Img_NeonBG)
	{
		NeonBgMID = Img_NeonBG->GetDynamicMaterial();
	}
	for (int32 i = 0; i < 7; ++i)
	{
		if (UImage* Beam = GetBeamImage(i))
		{
			Beam->SetRenderOpacity(0.0f);
		}
	}
}

void URhythmGameplayHUDWidget::BindToGameplayManager(URhythmGameplayManager* InManager, const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty)
{
	if (Txt_SongHeader)
	{
		Txt_SongHeader->SetText(FText::FromString(FString::Printf(TEXT("%s  [%s]"),
			*SongMeta.Title,
			Difficulty == ERhythmDifficulty::Hard ? TEXT("困难") : TEXT("简单"))));
	}

	if (!InManager)
	{
		return;
	}

	InManager->OnBeatStep.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::HandleBeatStep);
	InManager->OnSlotMasksUpdated.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::HandleSlotMasksUpdated);
	InManager->OnJudgeResult.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::HandleJudgeResult);
	InManager->OnWarningBannerChanged.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::HandleWarningBanner);
	InManager->OnHoldProgressChanged.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::HandleHoldProgress);
	InManager->OnHudTick.AddUniqueDynamic(this, &URhythmGameplayHUDWidget::HandleHudTick);
}

UBorder* URhythmGameplayHUDWidget::GetSlotBorder(int32 Index) const
{
	switch (Index)
	{
	case 0: return Slot_1;
	case 1: return Slot_2;
	case 2: return Slot_3;
	case 3: return Slot_4;
	case 4: return Slot_5;
	case 5: return Slot_6;
	case 6: return Slot_7;
	default: return nullptr;
	}
}

UTextBlock* URhythmGameplayHUDWidget::GetSlotLabel(int32 Index) const
{
	switch (Index)
	{
	case 0: return SlotLabel_1;
	case 1: return SlotLabel_2;
	case 2: return SlotLabel_3;
	case 3: return SlotLabel_4;
	case 4: return SlotLabel_5;
	case 5: return SlotLabel_6;
	default: return nullptr;
	}
}

UImage* URhythmGameplayHUDWidget::GetBeamImage(int32 Index) const
{
	switch (Index)
	{
	case 0: return Beam_1;
	case 1: return Beam_2;
	case 2: return Beam_3;
	case 3: return Beam_4;
	case 4: return Beam_5;
	case 5: return Beam_6;
	case 6: return Beam_7;
	default: return nullptr;
	}
}

UImage* URhythmGameplayHUDWidget::GetPreviewHoldRingImage(int32 Index) const
{
	switch (Index)
	{
	case 0: return HoldRing_1;
	case 1: return HoldRing_2;
	case 2: return HoldRing_3;
	case 3: return HoldRing_4;
	case 4: return HoldRing_5;
	case 5: return HoldRing_6;
	default: return nullptr;
	}
}

void URhythmGameplayHUDWidget::HandleBeatStep(int32 SlotIndex, bool bIsHoldPhrase, float StepDurationSec)
{
	bCurrentPhraseIsHold = bIsHoldPhrase;
	if (SlotIndex >= 0 && SlotIndex < 7)
	{
		SlotFlash[SlotIndex] = 1.0f;
	}

	// On Hold phrases, every active cue slot (1..6) sweeps a clockwise cyan ring just like the reference game
	if (bIsHoldPhrase && SlotIndex >= 0 && SlotIndex < 6)
	{
		PreviewRingAge[SlotIndex] = 0.0f;
		PreviewRingDuration[SlotIndex] = FMath::Clamp(StepDurationSec, 0.14f, 0.90f);
		if (UImage* RingImg = GetPreviewHoldRingImage(SlotIndex))
		{
			RingImg->SetVisibility(ESlateVisibility::HitTestInvisible);
			RingImg->SetRenderOpacity(1.0f);
			if (!PreviewHoldRingMIDs.IsValidIndex(SlotIndex) || !PreviewHoldRingMIDs[SlotIndex])
			{
				PreviewHoldRingMIDs.SetNumZeroed(6);
				PreviewHoldRingMIDs[SlotIndex] = RingImg->GetDynamicMaterial();
			}
			if (PreviewHoldRingMIDs[SlotIndex])
			{
				PreviewHoldRingMIDs[SlotIndex]->SetScalarParameterValue(TEXT("Progress"), 0.05f);
			}
		}
	}
}

void URhythmGameplayHUDWidget::HandleSlotMasksUpdated(const TArray<bool>& SlotMasks, bool bIsHoldPhrase)
{
	CachedSlotMasks = SlotMasks;
	bCurrentPhraseIsHold = bIsHoldPhrase;
	bActiveSlot7Holding = false;

	for (int32 i = 0; i < 6; ++i)
	{
		const bool bVisible = CachedSlotMasks.IsValidIndex(i) ? CachedSlotMasks[i] : true;
		if (UTextBlock* Lbl = GetSlotLabel(i))
		{
			Lbl->SetText(FText::FromString(bVisible ? FString::FromInt(i + 1) : TEXT("×")));
			Lbl->SetColorAndOpacity(FSlateColor(bVisible ? FLinearColor::White : FLinearColor(0.55f, 0.55f, 0.62f, 1.0f)));
		}

		// Reset preview hold rings on phrase transition; show faint cyan guide ring on active slots for Hold phrases
		PreviewRingAge[i] = -1.0f;
		if (UImage* RingImg = GetPreviewHoldRingImage(i))
		{
			if (bIsHoldPhrase && bVisible)
			{
				RingImg->SetVisibility(ESlateVisibility::HitTestInvisible);
				RingImg->SetRenderOpacity(0.32f);
				if (PreviewHoldRingMIDs.IsValidIndex(i) && PreviewHoldRingMIDs[i])
				{
					PreviewHoldRingMIDs[i]->SetScalarParameterValue(TEXT("Progress"), 0.0f);
				}
			}
			else
			{
				RingImg->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}

	// Show faint cyan target guide ring on Slot 7 throughout a Hold phrase so player anticipates holding
	if (Img_HoldRing)
	{
		if (bIsHoldPhrase)
		{
			Img_HoldRing->SetVisibility(ESlateVisibility::HitTestInvisible);
			Img_HoldRing->SetRenderOpacity(0.45f);
			if (!HoldRingMID)
			{
				HoldRingMID = Img_HoldRing->GetDynamicMaterial();
			}
			if (HoldRingMID)
			{
				HoldRingMID->SetScalarParameterValue(TEXT("Progress"), 0.0f);
			}
		}
		else
		{
			Img_HoldRing->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void URhythmGameplayHUDWidget::HandleJudgeResult(ERhythmJudgeResult Result, bool bWasHold)
{
	JudgePopupAlpha = 1.0f;
	SlotFlash[6] = 1.0f;

	if (Txt_JudgePopup)
	{
		if (Result == ERhythmJudgeResult::Perfect)
		{
			Txt_JudgePopup->SetText(FText::FromString(bWasHold ? TEXT("Perfect ♪♫") : TEXT("Perfect ♪")));
			Txt_JudgePopup->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.86f, 0.22f, 1.0f)));
		}
		else
		{
			Txt_JudgePopup->SetText(FText::FromString(TEXT("Miss")));
			Txt_JudgePopup->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.28f, 0.35f, 1.0f)));
		}
		Txt_JudgePopup->SetRenderOpacity(1.0f);
	}
}

void URhythmGameplayHUDWidget::HandleWarningBanner(const FString& WarningText, bool bIsHoldWarning)
{
	if (!Txt_WarningBanner)
	{
		return;
	}
	if (WarningText.IsEmpty())
	{
		Txt_WarningBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		Txt_WarningBanner->SetText(FText::FromString(WarningText));
		Txt_WarningBanner->SetColorAndOpacity(FSlateColor(bIsHoldWarning
			? FLinearColor(0.18f, 0.94f, 1.0f, 1.0f)
			: FLinearColor(1.0f, 0.82f, 0.16f, 1.0f)));
		Txt_WarningBanner->SetVisibility(ESlateVisibility::Visible);
	}
}

void URhythmGameplayHUDWidget::HandleHoldProgress(bool bIsHolding, float NormalizedProgress)
{
	bActiveSlot7Holding = bIsHolding;
	if (!Img_HoldRing)
	{
		return;
	}
	if (!bIsHolding)
	{
		if (bCurrentPhraseIsHold)
		{
			Img_HoldRing->SetVisibility(ESlateVisibility::HitTestInvisible);
			Img_HoldRing->SetRenderOpacity(0.45f);
			if (HoldRingMID)
			{
				HoldRingMID->SetScalarParameterValue(TEXT("Progress"), 0.0f);
			}
		}
		else
		{
			Img_HoldRing->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	Img_HoldRing->SetVisibility(ESlateVisibility::HitTestInvisible);
	Img_HoldRing->SetRenderOpacity(1.0f);
	if (!HoldRingMID)
	{
		HoldRingMID = Img_HoldRing->GetDynamicMaterial();
	}
	if (HoldRingMID)
	{
		HoldRingMID->SetScalarParameterValue(TEXT("Progress"), FMath::Clamp(NormalizedProgress, 0.0f, 1.0f));
	}
}

void URhythmGameplayHUDWidget::HandleHudTick(float RankProgressRatio, double RemainingSec, float BeatPulse)
{
	BgPulseParam = BeatPulse;
	if (Bar_RankProgress)
	{
		Bar_RankProgress->SetPercent(FMath::Clamp(RankProgressRatio, 0.0f, 1.0f));
	}
	if (Txt_Timer)
	{
		const int32 Mins = FMath::FloorToInt(RemainingSec / 60.0);
		const int32 Secs = FMath::FloorToInt(FMath::Fmod(RemainingSec, 60.0));
		const int32 Centis = FMath::FloorToInt(FMath::Fmod(RemainingSec, 1.0) * 100.0);
		Txt_Timer->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d.%02d"), Mins, Secs, Centis)));
	}
}

void URhythmGameplayHUDWidget::SetArcadeButtonPressedVisual(bool bPressed)
{
	if (Btn_ArcadeHit)
	{
		const float Scale = bPressed ? 0.90f : 1.0f;
		Btn_ArcadeHit->SetRenderScale(FVector2D(Scale, Scale));
	}
}

void URhythmGameplayHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (NeonBgMID)
	{
		NeonBgMID->SetScalarParameterValue(TEXT("BeatPulse"), BgPulseParam);
	}

	const FLinearColor BeamColor = bCurrentPhraseIsHold
		? FLinearColor(0.18f, 0.92f, 1.0f, 1.0f)
		: FLinearColor(1.0f, 0.85f, 0.32f, 1.0f);

	for (int32 i = 0; i < 7; ++i)
	{
		SlotFlash[i] = FMath::Max(0.0f, SlotFlash[i] - InDeltaTime * 4.5f);
		const bool bMasked = (i < 6) && CachedSlotMasks.IsValidIndex(i) && !CachedSlotMasks[i];

		if (UBorder* Border = GetSlotBorder(i))
		{
			if (bMasked)
			{
				Border->SetBrushColor(FLinearColor(0.11f, 0.11f, 0.15f, 0.95f));
				Border->SetRenderScale(FVector2D(0.95f, 0.95f));
			}
			else
			{
				const FLinearColor BaseColor = HudSlotColors[i] * 0.42f;
				const FLinearColor PeakColor = HudSlotColors[i] * 1.45f;
				const FLinearColor Cur = FMath::Lerp(BaseColor, PeakColor, SlotFlash[i]);
				Border->SetBrushColor(FLinearColor(Cur.R, Cur.G, Cur.B, 1.0f));
				const float Scale = 1.0f + 0.22f * SlotFlash[i];
				Border->SetRenderScale(FVector2D(Scale, Scale));
			}
		}

		if (UImage* Beam = GetBeamImage(i))
		{
			Beam->SetColorAndOpacity(BeamColor);
			Beam->SetRenderOpacity(bMasked ? 0.0f : (SlotFlash[i] * 0.88f));
		}

		// Animate clockwise cyan hold preview rings on Slots 1..6 (0..5)
		if (i < 6 && PreviewRingAge[i] >= 0.0f)
		{
			PreviewRingAge[i] += InDeltaTime;
			const float Dur = FMath::Max(0.12f, PreviewRingDuration[i]);
			const float FillAlpha = FMath::Clamp(PreviewRingAge[i] / Dur, 0.0f, 1.0f);
			const float FadeOutWindow = 0.22f;
			const float FadeAlpha = (PreviewRingAge[i] <= Dur)
				? 1.0f
				: FMath::Clamp(1.0f - (PreviewRingAge[i] - Dur) / FadeOutWindow, 0.0f, 1.0f);

			if (UImage* RingImg = GetPreviewHoldRingImage(i))
			{
				if (PreviewHoldRingMIDs.IsValidIndex(i) && PreviewHoldRingMIDs[i])
				{
					PreviewHoldRingMIDs[i]->SetScalarParameterValue(TEXT("Progress"), FillAlpha);
				}
				if (FadeAlpha <= KINDA_SMALL_NUMBER)
				{
					PreviewRingAge[i] = -1.0f;
					RingImg->SetRenderOpacity(bCurrentPhraseIsHold && !bMasked ? 0.22f : 0.0f);
					if (!bCurrentPhraseIsHold || bMasked)
					{
						RingImg->SetVisibility(ESlateVisibility::Collapsed);
					}
				}
				else
				{
					RingImg->SetRenderOpacity(FadeAlpha);
				}
			}
		}
	}

	if (JudgePopupAlpha > 0.0f)
	{
		JudgePopupAlpha = FMath::Max(0.0f, JudgePopupAlpha - InDeltaTime * 2.2f);
		if (Txt_JudgePopup)
		{
			Txt_JudgePopup->SetRenderOpacity(JudgePopupAlpha);
			const float PopScale = 1.0f + 0.28f * JudgePopupAlpha;
			Txt_JudgePopup->SetRenderScale(FVector2D(PopScale, PopScale));
		}
	}
}

void URhythmGameplayHUDWidget::OnArcadeButtonPressed()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->NotifyRhythmInputPressed();
	}
}

void URhythmGameplayHUDWidget::OnArcadeButtonReleased()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->NotifyRhythmInputReleased();
	}
}

void URhythmGameplayHUDWidget::OnBackClicked()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->ShowSongSelect();
	}
}
