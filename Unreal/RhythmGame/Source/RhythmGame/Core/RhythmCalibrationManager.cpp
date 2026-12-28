#include "Core/RhythmCalibrationManager.h"
#include "Audio/RhythmAudioSubsystem.h"
#include "Chart/RhythmChartSubsystem.h"
#include "Data/RhythmSaveGame.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

URhythmCalibrationManager::URhythmCalibrationManager()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URhythmCalibrationManager::StartCalibration()
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;

	if (ChartSub && ChartSub->GetOrLoadSaveGame())
	{
		PendingVisualOffsetMs = ChartSub->GetOrLoadSaveGame()->VisualOffsetMs;
		MeasuredInputOffsetMs = ChartSub->GetOrLoadSaveGame()->InputOffsetMs;
	}

	bIsActive = true;
	CurrentStep = 1;
	LastFlashedSlot = -1;
	RecordedErrorsMs.Reset();
	LastTapLoopTime = -10.0;

	if (Audio)
	{
		Audio->LoadCalibrationLoop(CalibrationBpm);
		Audio->PlayMusic(this);
	}

	OnStateChanged.Broadcast(CurrentStep, PendingVisualOffsetMs, 0);
}

void URhythmCalibrationManager::StopCalibration()
{
	bIsActive = false;
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URhythmAudioSubsystem* Audio = GI->GetSubsystem<URhythmAudioSubsystem>())
		{
			Audio->StopMusic();
		}
	}
}

void URhythmCalibrationManager::AdjustVisualOffsetMs(float DeltaMs)
{
	PendingVisualOffsetMs = FMath::Clamp(FMath::RoundToFloat(PendingVisualOffsetMs + DeltaMs), -250.0f, 250.0f);
	OnStateChanged.Broadcast(CurrentStep, PendingVisualOffsetMs, RecordedErrorsMs.Num());
}

void URhythmCalibrationManager::ProceedToStep2()
{
	CurrentStep = 2;
	RecordedErrorsMs.Reset();
	LastTapLoopTime = -10.0;
	OnStateChanged.Broadcast(CurrentStep, PendingVisualOffsetMs, 0);
}

void URhythmCalibrationManager::BackToStep1()
{
	CurrentStep = 1;
	RecordedErrorsMs.Reset();
	OnStateChanged.Broadcast(CurrentStep, PendingVisualOffsetMs, 0);
}

void URhythmCalibrationManager::ResetToZero()
{
	PendingVisualOffsetMs = 0.0f;
	MeasuredInputOffsetMs = 0.0f;
	RecordedErrorsMs.Reset();
	CurrentStep = 1;
	OnStateChanged.Broadcast(CurrentStep, PendingVisualOffsetMs, 0);
}

void URhythmCalibrationManager::HandleCalibrationTap()
{
	if (!bIsActive || CurrentStep != 2)
	{
		return;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	if (!Audio)
	{
		return;
	}

	const double BeatSec = 60.0 / CalibrationBpm; // 0.5s
	const double LoopDur = BeatSec * LoopBeats;   // 4.0s
	const double SongTime = Audio->GetMusicTimeSec();
	const double TargetBeat7Sec = 6.0 * BeatSec;  // 3.0s

	// Wrap signed error to [-LoopDur/2, +LoopDur/2]
	double ErrorSec = SongTime - TargetBeat7Sec;
	while (ErrorSec > LoopDur * 0.5)  ErrorSec -= LoopDur;
	while (ErrorSec < -LoopDur * 0.5) ErrorSec += LoopDur;

	// Prevent double-counting two taps within the same beat window
	const double NowPlatform = FPlatformTime::Seconds();
	if (NowPlatform - LastTapLoopTime < 0.35)
	{
		return;
	}

	const float ErrorMs = static_cast<float>(ErrorSec * 1000.0);
	if (FMath::Abs(ErrorMs) <= 250.0f)
	{
		LastTapLoopTime = NowPlatform;
		RecordedErrorsMs.Add(ErrorMs);
		Audio->PlaySfx(this, ERhythmSfxType::HitPerfect);
		OnStateChanged.Broadcast(CurrentStep, PendingVisualOffsetMs, RecordedErrorsMs.Num());

		if (RecordedErrorsMs.Num() >= RequiredSamples)
		{
			TArray<float> Sorted = RecordedErrorsMs;
			Sorted.Sort();

			// Trimmed mean (drop highest and lowest outlier)
			float Sum = 0.0f;
			int32 Count = 0;
			for (int32 i = 1; i < Sorted.Num() - 1; ++i)
			{
				Sum += Sorted[i];
				++Count;
			}
			MeasuredInputOffsetMs = FMath::RoundToFloat(Count > 0 ? (Sum / static_cast<float>(Count)) : Sorted[Sorted.Num() / 2]);
			CurrentStep = 3;
			OnStateChanged.Broadcast(CurrentStep, PendingVisualOffsetMs, RequiredSamples);
			OnStep2Completed.Broadcast(MeasuredInputOffsetMs);
		}
	}
	else
	{
		Audio->PlaySfx(this, ERhythmSfxType::HitMiss);
	}
}

void URhythmCalibrationManager::ConfirmAndSave()
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URhythmChartSubsystem* ChartSub = GI->GetSubsystem<URhythmChartSubsystem>())
		{
			if (URhythmSaveGame* Save = ChartSub->GetOrLoadSaveGame())
			{
				Save->VisualOffsetMs = PendingVisualOffsetMs;
				Save->InputOffsetMs = MeasuredInputOffsetMs;
				ChartSub->SaveProfile();
			}
		}
	}
	StopCalibration();
}

void URhythmCalibrationManager::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsActive)
	{
		return;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	if (!Audio)
	{
		return;
	}

	const double BeatSec = 60.0 / CalibrationBpm;
	const double LoopDur = BeatSec * LoopBeats;
	double VisualTime = Audio->GetMusicTimeSec() - (static_cast<double>(PendingVisualOffsetMs) / 1000.0);
	while (VisualTime < 0.0) VisualTime += LoopDur;
	VisualTime = FMath::Fmod(VisualTime, LoopDur);

	const int32 CurrentBeatSlot = FMath::FloorToInt(VisualTime / BeatSec);
	if (CurrentBeatSlot != LastFlashedSlot)
	{
		LastFlashedSlot = CurrentBeatSlot;
		if (CurrentBeatSlot >= 0 && CurrentBeatSlot <= 6)
		{
			OnBeatFlash.Broadcast(CurrentBeatSlot);
		}
	}
}
