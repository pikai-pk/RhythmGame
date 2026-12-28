#include "UI/RhythmCalibrationWidget.h"
#include "Core/RhythmCalibrationManager.h"
#include "Core/RhythmGameMode.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor CalibSlotColors[7] = {
		FLinearColor(1.00f, 0.23f, 0.60f, 1.0f), // Magenta
		FLinearColor(0.23f, 0.51f, 1.00f, 1.0f), // Blue
		FLinearColor(0.13f, 0.90f, 1.00f, 1.0f), // Cyan
		FLinearColor(0.20f, 0.96f, 0.48f, 1.0f), // Green
		FLinearColor(1.00f, 0.89f, 0.21f, 1.0f), // Yellow
		FLinearColor(1.00f, 0.55f, 0.14f, 1.0f), // Orange
		FLinearColor(1.00f, 0.92f, 0.55f, 1.0f)  // Gold Slot 7 Rhythm
	};
}

void URhythmCalibrationWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_OffsetMinus) { Btn_OffsetMinus->OnClicked.AddUniqueDynamic(this, &URhythmCalibrationWidget::OnMinusClicked); }
	if (Btn_OffsetPlus)  { Btn_OffsetPlus->OnClicked.AddUniqueDynamic(this, &URhythmCalibrationWidget::OnPlusClicked); }
	if (Btn_NextStep)    { Btn_NextStep->OnClicked.AddUniqueDynamic(this, &URhythmCalibrationWidget::OnNextStepClicked); }
	if (Btn_TapBeat)     { Btn_TapBeat->OnClicked.AddUniqueDynamic(this, &URhythmCalibrationWidget::OnTapBeatClicked); }
	if (Btn_Reset)       { Btn_Reset->OnClicked.AddUniqueDynamic(this, &URhythmCalibrationWidget::OnResetClicked); }
	if (Btn_ConfirmDone) { Btn_ConfirmDone->OnClicked.AddUniqueDynamic(this, &URhythmCalibrationWidget::OnConfirmDoneClicked); }
	if (Btn_Cancel)      { Btn_Cancel->OnClicked.AddUniqueDynamic(this, &URhythmCalibrationWidget::OnCancelClicked); }
}

void URhythmCalibrationWidget::BindToCalibrationManager(URhythmCalibrationManager* InManager)
{
	CalibrationManager = InManager;
	if (InManager)
	{
		InManager->OnBeatFlash.AddUniqueDynamic(this, &URhythmCalibrationWidget::HandleBeatFlash);
		InManager->OnStateChanged.AddUniqueDynamic(this, &URhythmCalibrationWidget::HandleStateChanged);
		InManager->OnStep2Completed.AddUniqueDynamic(this, &URhythmCalibrationWidget::HandleStep2Completed);
	}
}

UBorder* URhythmCalibrationWidget::GetSlotBorder(int32 Index) const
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

void URhythmCalibrationWidget::HandleBeatFlash(int32 SlotIndex)
{
	if (SlotIndex >= 0 && SlotIndex < 7)
	{
		SlotFlashAlpha[SlotIndex] = 1.0f;
	}
}

void URhythmCalibrationWidget::HandleStateChanged(int32 StepNumber, float VisualOffsetMs, int32 MeasuredTapCount)
{
	if (Txt_VisualOffsetMs)
	{
		Txt_VisualOffsetMs->SetText(FText::FromString(FString::Printf(TEXT("%+.0f 毫秒"), VisualOffsetMs)));
		Txt_VisualOffsetMs->SetVisibility(StepNumber == 1 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (Txt_Prompt)
	{
		if (StepNumber == 1)
		{
			Txt_Prompt->SetText(FText::FromString(TEXT("步骤 1/2：请调整碟片闪烁的时机，使其和音乐同步后，再点击「下一步」")));
		}
		else if (StepNumber == 2)
		{
			Txt_Prompt->SetText(FText::FromString(TEXT("步骤 2/2：校准设备延迟，在闪烁提示到达最后一个碟片时按「空格」或点击「打击键」")));
		}
		else
		{
			Txt_Prompt->SetText(FText::FromString(TEXT("校准完成！点击「完成」保存当前延迟设置")));
		}
	}

	if (Txt_TapProgress)
	{
		FString Checks;
		for (int32 i = 0; i < 5; ++i)
		{
			Checks += (i < MeasuredTapCount) ? TEXT("  ✓  ") : TEXT("  ○  ");
		}
		Txt_TapProgress->SetText(FText::FromString(Checks));
		Txt_TapProgress->SetVisibility(StepNumber >= 2 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (Btn_OffsetMinus) Btn_OffsetMinus->SetVisibility(StepNumber == 1 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Btn_OffsetPlus)  Btn_OffsetPlus->SetVisibility(StepNumber == 1 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Btn_NextStep)    Btn_NextStep->SetVisibility(StepNumber == 1 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Btn_TapBeat)     Btn_TapBeat->SetVisibility(StepNumber == 2 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Btn_ConfirmDone) Btn_ConfirmDone->SetVisibility(StepNumber == 3 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Txt_ResultBanner && StepNumber < 3)
	{
		Txt_ResultBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void URhythmCalibrationWidget::HandleStep2Completed(float MeasuredInputOffsetMs)
{
	if (Txt_ResultBanner)
	{
		Txt_ResultBanner->SetText(FText::FromString(FString::Printf(TEXT("校准完成，延迟：%+.0f ms"), MeasuredInputOffsetMs)));
		Txt_ResultBanner->SetVisibility(ESlateVisibility::Visible);
	}
}

void URhythmCalibrationWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	for (int32 i = 0; i < 7; ++i)
	{
		SlotFlashAlpha[i] = FMath::Max(0.0f, SlotFlashAlpha[i] - InDeltaTime * 3.8f);
		if (UBorder* Border = GetSlotBorder(i))
		{
			const FLinearColor Base = CalibSlotColors[i] * 0.28f;
			const FLinearColor Flash = FMath::Lerp(Base, CalibSlotColors[i] * 1.4f, SlotFlashAlpha[i]);
			Border->SetBrushColor(FLinearColor(Flash.R, Flash.G, Flash.B, 1.0f));
			const float Scale = 1.0f + 0.18f * SlotFlashAlpha[i];
			Border->SetRenderScale(FVector2D(Scale, Scale));
		}
	}
}

void URhythmCalibrationWidget::OnMinusClicked()
{
	if (CalibrationManager.IsValid()) CalibrationManager->AdjustVisualOffsetMs(-5.0f);
}

void URhythmCalibrationWidget::OnPlusClicked()
{
	if (CalibrationManager.IsValid()) CalibrationManager->AdjustVisualOffsetMs(5.0f);
}

void URhythmCalibrationWidget::OnNextStepClicked()
{
	if (CalibrationManager.IsValid()) CalibrationManager->ProceedToStep2();
}

void URhythmCalibrationWidget::OnTapBeatClicked()
{
	if (CalibrationManager.IsValid()) CalibrationManager->HandleCalibrationTap();
}

void URhythmCalibrationWidget::OnResetClicked()
{
	if (CalibrationManager.IsValid()) CalibrationManager->ResetToZero();
}

void URhythmCalibrationWidget::OnConfirmDoneClicked()
{
	if (CalibrationManager.IsValid()) CalibrationManager->ConfirmAndSave();
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->ShowSongSelect();
	}
}

void URhythmCalibrationWidget::OnCancelClicked()
{
	if (CalibrationManager.IsValid()) CalibrationManager->StopCalibration();
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->ShowSongSelect();
	}
}
