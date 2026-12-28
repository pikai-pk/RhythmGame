#include "Chart/RhythmChartRecorder.h"
#include "Audio/RhythmAudioSubsystem.h"
#include "Chart/RhythmChartSubsystem.h"
#include "Data/RhythmSaveGame.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

URhythmChartRecorder::URhythmChartRecorder()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URhythmChartRecorder::StartRecording(const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty)
{
	StopRecording();

	ActiveSong = SongMeta;
	WorkingChart = FRhythmChart();
	WorkingChart.SongId = SongMeta.SongId;
	WorkingChart.Difficulty = Difficulty;
	WorkingChart.Bpm = SongMeta.Bpm;
	WorkingChart.Stars = (Difficulty == ERhythmDifficulty::Hard) ? SongMeta.HardStars : SongMeta.EasyStars;
	WorkingChart.PerfectWindowMs = (Difficulty == ERhythmDifficulty::Hard) ? 75.0 : 95.0;

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;

	if (ChartSub)
	{
		FString IgnoredErr;
		FRhythmChart Existing;
		if (ChartSub->LoadChart(SongMeta, Difficulty, Existing, IgnoredErr))
		{
			WorkingChart.Bpm = Existing.Bpm;
			WorkingChart.FirstBeatOffsetSec = Existing.FirstBeatOffsetSec;
			WorkingChart.BpmChanges = Existing.BpmChanges;
		}
	}

	if (Audio)
	{
		FString Err;
		if (!SongMeta.bAudioFileExists || !Audio->LoadMusicFromFile(SongMeta.AudioFilePath, Err))
		{
			Audio->LoadDemoSynthTrack(WorkingChart.Bpm, FMath::Max(60.0, SongMeta.DurationSec));
		}
		Audio->PlayMusic(this);
	}

	bIsRecording = true;
	bPressActive = false;
	LastMetronomeBeat = -1;
	LastActionMessage = TEXT("录制中：短按空格=普通七拍，按住空格=长按松手");
}

void URhythmChartRecorder::StopRecording()
{
	bIsRecording = false;
	bPressActive = false;
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URhythmAudioSubsystem* Audio = GI->GetSubsystem<URhythmAudioSubsystem>())
		{
			Audio->StopMusic();
		}
	}
}

void URhythmChartRecorder::HandleRecordPressed()
{
	if (!bIsRecording)
	{
		return;
	}
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	if (!Audio)
	{
		return;
	}

	const double InputOffsetSec = (ChartSub && ChartSub->GetOrLoadSaveGame())
		? (static_cast<double>(ChartSub->GetOrLoadSaveGame()->InputOffsetMs) / 1000.0)
		: 0.0;
	PressStartSongSec = FMath::Max(0.0, Audio->GetMusicTimeSec() - InputOffsetSec);
	bPressActive = true;
	Audio->PlaySfx(this, ERhythmSfxType::HitPerfect);
}

void URhythmChartRecorder::HandleRecordReleased()
{
	if (!bIsRecording || !bPressActive)
	{
		return;
	}
	bPressActive = false;

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	if (!Audio)
	{
		return;
	}

	const double InputOffsetSec = (ChartSub && ChartSub->GetOrLoadSaveGame())
		? (static_cast<double>(ChartSub->GetOrLoadSaveGame()->InputOffsetMs) / 1000.0)
		: 0.0;
	const double ReleaseSec = FMath::Max(PressStartSongSec, Audio->GetMusicTimeSec() - InputOffsetSec);
	const double HoldDurationSec = ReleaseSec - PressStartSongSec;

	static const double Speeds[4] = { 0.5, 1.0, 2.0, 4.0 };
	const double SpeedMult = Speeds[FMath::Clamp(SpeedPresetIdx, 0, 3)];

	// Quantize hit beat to nearest 1/4 beat grid
	const double RawHitBeat = WorkingChart.SecondsToBeat(PressStartSongSec);
	const double QuantizedHitBeat = FMath::RoundToDouble(RawHitBeat * 4.0) / 4.0;
	const double ComputedStartBeat = FMath::Max(0.0, QuantizedHitBeat - (6.0 / SpeedMult));

	FRhythmPhrase NewPhrase;
	NewPhrase.Id = WorkingChart.Phrases.Num() + 1;
	NewPhrase.StartBeat = ComputedStartBeat;
	NewPhrase.SpeedMult = SpeedMult;
	NewPhrase.SlotMask = GetMaskArrayForPreset(MaskPresetIdx);

	if (HoldDurationSec >= 0.25)
	{
		const double RawReleaseBeat = WorkingChart.SecondsToBeat(ReleaseSec);
		const double RawSteps = (RawReleaseBeat - QuantizedHitBeat) * SpeedMult;
		const double QuantizedHoldSteps = FMath::Max(1.0, FMath::RoundToDouble(RawSteps * 2.0) / 2.0);
		NewPhrase.Type = ERhythmPhraseType::Hold;
		NewPhrase.HoldBeats = QuantizedHoldSteps;
		NewPhrase.WarningText = TEXT("! 长按! 进度条充满就松手!");
		NewPhrase.WarningLeadBeats = 2.0;
		LastActionMessage = FString::Printf(TEXT("已记录长按 #%d (Beat %.2f, Hold %.1f步, %.1fx)"), NewPhrase.Id, QuantizedHitBeat, QuantizedHoldSteps, SpeedMult);
	}
	else
	{
		NewPhrase.Type = ERhythmPhraseType::Tap;
		NewPhrase.HoldBeats = 0.0;
		if (WorkingChart.Phrases.Num() > 0 && WorkingChart.Phrases.Last().SpeedMult < SpeedMult)
		{
			NewPhrase.WarningText = TEXT("! 即将加速");
			NewPhrase.WarningLeadBeats = 3.0;
		}
		LastActionMessage = FString::Printf(TEXT("已记录七拍 #%d (落点 Beat %.2f, %.1fx)"), NewPhrase.Id, QuantizedHitBeat, SpeedMult);
	}

	WorkingChart.Phrases.Add(NewPhrase);
}

void URhythmChartRecorder::CycleSpeedPreset()
{
	SpeedPresetIdx = (SpeedPresetIdx + 1) % 4;
	LastActionMessage = FString::Printf(TEXT("切换拍速：%s"), *GetPresetSummary());
}

void URhythmChartRecorder::CycleMaskPreset()
{
	MaskPresetIdx = (MaskPresetIdx + 1) % 4;
	LastActionMessage = FString::Printf(TEXT("切换空拍模板：%s"), *GetPresetSummary());
}

void URhythmChartRecorder::ToggleMetronome()
{
	bMetronomeEnabled = !bMetronomeEnabled;
	LastActionMessage = bMetronomeEnabled ? TEXT("节拍器：开") : TEXT("节拍器：关");
}

void URhythmChartRecorder::AdjustFirstBeatOffsetMs(float DeltaMs)
{
	WorkingChart.FirstBeatOffsetSec += static_cast<double>(DeltaMs) / 1000.0;
	LastActionMessage = FString::Printf(TEXT("首拍偏移已调整：%.0f ms"), WorkingChart.FirstBeatOffsetSec * 1000.0);
}

void URhythmChartRecorder::UndoLastPhrase()
{
	if (WorkingChart.Phrases.Num() > 0)
	{
		WorkingChart.Phrases.Pop();
		LastActionMessage = FString::Printf(TEXT("已撤回上一拍，当前共 %d 组"), WorkingChart.Phrases.Num());
	}
}

void URhythmChartRecorder::ClearAllPhrases()
{
	WorkingChart.Phrases.Reset();
	LastActionMessage = TEXT("已清空当前录制谱面");
}

bool URhythmChartRecorder::SaveRecordedChart(FString& OutSavedPath)
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	if (!ChartSub)
	{
		return false;
	}

	WorkingChart.Phrases.Sort([](const FRhythmPhrase& A, const FRhythmPhrase& B)
	{
		return A.StartBeat < B.StartBeat;
	});
	for (int32 i = 0; i < WorkingChart.Phrases.Num(); ++i)
	{
		WorkingChart.Phrases[i].Id = i + 1;
	}

	OutSavedPath = (WorkingChart.Difficulty == ERhythmDifficulty::Hard)
		? ActiveSong.HardChartPath
		: ActiveSong.EasyChartPath;

	FString Err;
	const bool bOk = ChartSub->SaveChartToJson(OutSavedPath, WorkingChart, Err);
	if (bOk)
	{
		ChartSub->RefreshSongList();
		LastActionMessage = FString::Printf(TEXT("已导出 %d 组七拍到 %s"), WorkingChart.Phrases.Num(), *FPaths::GetCleanFilename(OutSavedPath));
	}
	else
	{
		LastActionMessage = FString::Printf(TEXT("保存失败：%s"), *Err);
	}
	return bOk;
}

FString URhythmChartRecorder::GetPresetSummary() const
{
	static const TCHAR* SpeedNames[4] = { TEXT("0.5x慢"), TEXT("1.0x常"), TEXT("2.0x快"), TEXT("4.0x极速") };
	static const TCHAR* MaskNames[4] = { TEXT("全亮"), TEXT("单格X"), TEXT("交替X"), TEXT("后三盲打X") };
	return FString::Printf(TEXT("拍速:%s | 掩码:%s | 节拍器:%s | 偏移:%.0fms"),
		SpeedNames[FMath::Clamp(SpeedPresetIdx, 0, 3)],
		MaskNames[FMath::Clamp(MaskPresetIdx, 0, 3)],
		bMetronomeEnabled ? TEXT("开") : TEXT("关"),
		WorkingChart.FirstBeatOffsetSec * 1000.0);
}

TArray<bool> URhythmChartRecorder::GetMaskArrayForPreset(int32 PresetIdx) const
{
	switch (PresetIdx)
	{
	case 1:  return { true, true, false, true, true, true };
	case 2:  return { true, false, true, false, true, false };
	case 3:  return { true, true, true, false, false, false };
	default: return { true, true, true, true, true, true };
	}
}

void URhythmChartRecorder::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bIsRecording)
	{
		return;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	if (!Audio)
	{
		return;
	}

	const double SongTime = Audio->GetMusicTimeSec();
	const double CurBeat = WorkingChart.SecondsToBeat(SongTime);
	const int32 BeatInt = FMath::FloorToInt(CurBeat);

	if (bMetronomeEnabled && BeatInt >= 0 && BeatInt != LastMetronomeBeat)
	{
		LastMetronomeBeat = BeatInt;
		Audio->PlaySfx(this, (BeatInt % 4 == 0) ? ERhythmSfxType::BeatTickAccent : ERhythmSfxType::BeatTick);
	}

	OnStatusUpdated.Broadcast(SongTime, FMath::Max(0.0, CurBeat), WorkingChart.Phrases.Num(), LastActionMessage);
}
