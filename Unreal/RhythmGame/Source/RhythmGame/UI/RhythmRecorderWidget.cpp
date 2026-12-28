#include "UI/RhythmRecorderWidget.h"
#include "Chart/RhythmChartRecorder.h"
#include "Core/RhythmGameMode.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

void URhythmRecorderWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_SpeedPreset) { Btn_SpeedPreset->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnSpeedClicked); }
	if (Btn_MaskPreset)  { Btn_MaskPreset->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnMaskClicked); }
	if (Btn_ToggleMetro) { Btn_ToggleMetro->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnMetroClicked); }
	if (Btn_OffsetMinus) { Btn_OffsetMinus->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnOffsetMinusClicked); }
	if (Btn_OffsetPlus)  { Btn_OffsetPlus->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnOffsetPlusClicked); }
	if (Btn_Undo)        { Btn_Undo->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnUndoClicked); }
	if (Btn_Clear)       { Btn_Clear->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnClearClicked); }
	if (Btn_SaveJson)    { Btn_SaveJson->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnSaveClicked); }
	if (Btn_Exit)        { Btn_Exit->OnClicked.AddUniqueDynamic(this, &URhythmRecorderWidget::OnExitClicked); }
}

void URhythmRecorderWidget::BindToRecorder(URhythmChartRecorder* InRecorder, const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty)
{
	Recorder = InRecorder;
	if (Txt_Header)
	{
		Txt_Header->SetText(FText::FromString(FString::Printf(TEXT("踩点录制模式  |  %s [%s]  （短按空格=七拍 / 长按空格=长按松手）"),
			*SongMeta.Title,
			Difficulty == ERhythmDifficulty::Hard ? TEXT("困难") : TEXT("简单"))));
	}
	if (InRecorder)
	{
		InRecorder->OnStatusUpdated.AddUniqueDynamic(this, &URhythmRecorderWidget::HandleStatusUpdated);
		if (Txt_PresetSummary)
		{
			Txt_PresetSummary->SetText(FText::FromString(InRecorder->GetPresetSummary()));
		}
	}
}

void URhythmRecorderWidget::HandleStatusUpdated(double SongTimeSec, double CurrentBeat, int32 RecordedCount, const FString& StatusText)
{
	if (Txt_LiveStats)
	{
		Txt_LiveStats->SetText(FText::FromString(FString::Printf(TEXT("时间: %.2fs   |   当前拍: %.2f   |   已录制: %d 组"),
			SongTimeSec, CurrentBeat, RecordedCount)));
	}
	if (Txt_PresetSummary && Recorder.IsValid())
	{
		Txt_PresetSummary->SetText(FText::FromString(Recorder->GetPresetSummary()));
	}
	if (Txt_StatusLog)
	{
		Txt_StatusLog->SetText(FText::FromString(StatusText));
	}
}

void URhythmRecorderWidget::OnSpeedClicked()       { if (Recorder.IsValid()) Recorder->CycleSpeedPreset(); }
void URhythmRecorderWidget::OnMaskClicked()        { if (Recorder.IsValid()) Recorder->CycleMaskPreset(); }
void URhythmRecorderWidget::OnMetroClicked()       { if (Recorder.IsValid()) Recorder->ToggleMetronome(); }
void URhythmRecorderWidget::OnOffsetMinusClicked() { if (Recorder.IsValid()) Recorder->AdjustFirstBeatOffsetMs(-10.0f); }
void URhythmRecorderWidget::OnOffsetPlusClicked()  { if (Recorder.IsValid()) Recorder->AdjustFirstBeatOffsetMs(10.0f); }
void URhythmRecorderWidget::OnUndoClicked()        { if (Recorder.IsValid()) Recorder->UndoLastPhrase(); }
void URhythmRecorderWidget::OnClearClicked()       { if (Recorder.IsValid()) Recorder->ClearAllPhrases(); }

void URhythmRecorderWidget::OnSaveClicked()
{
	if (Recorder.IsValid())
	{
		FString SavedPath;
		Recorder->SaveRecordedChart(SavedPath);
	}
}

void URhythmRecorderWidget::OnExitClicked()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->ShowSongSelect();
	}
}
