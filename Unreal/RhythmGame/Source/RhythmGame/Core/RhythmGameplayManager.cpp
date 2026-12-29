#include "Core/RhythmGameplayManager.h"
#include "Audio/RhythmAudioSubsystem.h"
#include "Chart/RhythmChartSubsystem.h"
#include "Data/RhythmSaveGame.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

URhythmGameplayManager::URhythmGameplayManager()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	CurrentSlotMask.Init(true, 6);
}

void URhythmGameplayManager::StartSession(const FRhythmSongMeta& SongMeta, const FRhythmChart& Chart)
{
	StopSession();

	ActiveSong = SongMeta;
	CurrentChart = Chart;
	PerfectCount = 0;
	MissCount = 0;
	bIsPaused = false;
	bFinishedBroadcasted = false;
	bIsHoldingNote = false;
	bWarningActive = false;
	CurrentWarningText.Reset();

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	if (!Audio)
	{
		return;
	}

	FString LoadErr;
	bool bLoadedExternal = false;
	if (SongMeta.bAudioFileExists && !SongMeta.AudioFilePath.IsEmpty())
	{
		bLoadedExternal = Audio->LoadMusicFromFile(SongMeta.AudioFilePath, LoadErr);
	}

	if (!bLoadedExternal)
	{
		// Seamless synthesized funk demo fallback so Level 1 plays immediately
		const double DemoDur = FMath::Max(60.0, SongMeta.DurationSec);
		Audio->LoadDemoSynthTrack(Chart.Bpm, DemoDur);
	}

	SongEndTargetSec = Audio->GetMusicDurationSec();
	LastPhraseEndSec = 0.0;
	for (const FRhythmPhrase& P : CurrentChart.Phrases)
	{
		const double EndBeat = (P.Type == ERhythmPhraseType::Hold) ? P.GetHoldReleaseBeat() : P.GetHitBeat();
		LastPhraseEndSec = FMath::Max(LastPhraseEndSec, CurrentChart.BeatToSeconds(EndBeat));
	}

	bIsRunning = true;
	if (CurrentChart.Phrases.Num() > 0)
	{
		AdvanceToNextPhrase(0);
	}
	else
	{
		ActivePhraseIdx = INDEX_NONE;
		CurrentSlotMask.Init(true, 6);
		OnSlotMasksUpdated.Broadcast(CurrentSlotMask, false);
	}

	Audio->PlayMusic(this);
	OnHoldProgressChanged.Broadcast(false, 0.0f);
	OnWarningBannerChanged.Broadcast(TEXT(""), false);
}

void URhythmGameplayManager::StopSession()
{
	bIsRunning = false;
	bIsPaused = false;
	bIsHoldingNote = false;
	ActivePhraseIdx = INDEX_NONE;
	LastTriggeredStep = -1;

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URhythmAudioSubsystem* Audio = GI->GetSubsystem<URhythmAudioSubsystem>())
		{
			Audio->StopMusic();
		}
	}
}

void URhythmGameplayManager::SetPaused(bool bPause)
{
	if (!bIsRunning)
	{
		return;
	}
	bIsPaused = bPause;
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URhythmAudioSubsystem* Audio = GI->GetSubsystem<URhythmAudioSubsystem>())
		{
			if (bPause)
			{
				Audio->PauseMusic();
			}
			else
			{
				Audio->ResumeMusic();
			}
		}
	}
}

double URhythmGameplayManager::GetVisualTimeSec() const
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	const double SongTime = Audio ? Audio->GetMusicTimeSec() : 0.0;
	const double VisualOffsetSec = (ChartSub && ChartSub->GetOrLoadSaveGame())
		? (static_cast<double>(ChartSub->GetOrLoadSaveGame()->VisualOffsetMs) / 1000.0)
		: 0.0;
	return SongTime - VisualOffsetSec;
}

double URhythmGameplayManager::GetJudgeTimeSec() const
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr;
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	const double SongTime = Audio ? Audio->GetMusicTimeSec() : 0.0;
	const double InputOffsetSec = (ChartSub && ChartSub->GetOrLoadSaveGame())
		? (static_cast<double>(ChartSub->GetOrLoadSaveGame()->InputOffsetMs) / 1000.0)
		: 0.0;
	return SongTime - InputOffsetSec;
}

void URhythmGameplayManager::AdvanceToNextPhrase(int32 NewIndex)
{
	ActivePhraseIdx = NewIndex;
	LastTriggeredStep = -1;
	bActivePhraseResolved = false;
	bIsHoldingNote = false;
	AppliedDynamicChanges.Reset();

	if (CurrentChart.Phrases.IsValidIndex(ActivePhraseIdx))
	{
		const FRhythmPhrase& Phrase = CurrentChart.Phrases[ActivePhraseIdx];
		CurrentSlotMask.Init(true, 6);
		for (int32 i = 0; i < FMath::Min(6, Phrase.SlotMask.Num()); ++i)
		{
			CurrentSlotMask[i] = Phrase.SlotMask[i];
		}
		OnSlotMasksUpdated.Broadcast(CurrentSlotMask, Phrase.Type == ERhythmPhraseType::Hold);
	}
	else
	{
		ActivePhraseIdx = INDEX_NONE;
		CurrentSlotMask.Init(true, 6);
		OnSlotMasksUpdated.Broadcast(CurrentSlotMask, false);
		OnWarningBannerChanged.Broadcast(TEXT(""), false);
	}
}

void URhythmGameplayManager::ResolveActivePhrase(ERhythmJudgeResult Result, bool bWasHold)
{
	if (bActivePhraseResolved)
	{
		return;
	}
	bActivePhraseResolved = true;
	bIsHoldingNote = false;

	if (Result == ERhythmJudgeResult::Perfect)
	{
		++PerfectCount;
	}
	else
	{
		++MissCount;
	}

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URhythmAudioSubsystem* Audio = GI->GetSubsystem<URhythmAudioSubsystem>())
		{
			if (Result == ERhythmJudgeResult::Perfect)
			{
				Audio->PlaySfx(this, bWasHold ? ERhythmSfxType::HoldComplete : ERhythmSfxType::HitPerfect);
			}
			else
			{
				Audio->PlaySfx(this, ERhythmSfxType::HitMiss);
			}
		}
	}

	OnHoldProgressChanged.Broadcast(false, 0.0f);
	OnJudgeResult.Broadcast(Result, bWasHold);

	// Advance immediately to next phrase if one exists
	const int32 NextIdx = ActivePhraseIdx + 1;
	if (CurrentChart.Phrases.IsValidIndex(NextIdx))
	{
		AdvanceToNextPhrase(NextIdx);
	}
	else
	{
		ActivePhraseIdx = INDEX_NONE;
		OnWarningBannerChanged.Broadcast(TEXT(""), false);
	}
}

void URhythmGameplayManager::HandleHitPressed()
{
	if (!bIsRunning || bIsPaused || !CurrentChart.Phrases.IsValidIndex(ActivePhraseIdx) || bActivePhraseResolved)
	{
		return;
	}

	const FRhythmPhrase& Phrase = CurrentChart.Phrases[ActivePhraseIdx];
	const double JudgeTime = GetJudgeTimeSec();
	const double HitTime = CurrentChart.BeatToSeconds(Phrase.GetHitBeat());
	const double WindowSec = FMath::Max(0.04, CurrentChart.PerfectWindowMs / 1000.0);
	const double AbsDelta = FMath::Abs(JudgeTime - HitTime);

	// Ignore presses far outside the hit neighborhood (> 220ms) so idle tapping doesn't unfairly break upcoming phrases
	if (AbsDelta > 0.22)
	{
		return;
	}

	if (AbsDelta <= WindowSec)
	{
		if (Phrase.Type == ERhythmPhraseType::Hold && Phrase.HoldBeats > 0.0)
		{
			bIsHoldingNote = true;
			if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
			{
				if (URhythmAudioSubsystem* Audio = GI->GetSubsystem<URhythmAudioSubsystem>())
				{
					Audio->PlaySfx(this, ERhythmSfxType::HoldStart);
				}
			}
			OnHoldProgressChanged.Broadcast(true, 0.0f);
		}
		else
		{
			ResolveActivePhrase(ERhythmJudgeResult::Perfect, false);
		}
	}
	else
	{
		ResolveActivePhrase(ERhythmJudgeResult::Miss, Phrase.Type == ERhythmPhraseType::Hold);
	}
}

void URhythmGameplayManager::HandleHitReleased()
{
	if (!bIsRunning || bIsPaused || !bIsHoldingNote || !CurrentChart.Phrases.IsValidIndex(ActivePhraseIdx) || bActivePhraseResolved)
	{
		return;
	}

	const FRhythmPhrase& Phrase = CurrentChart.Phrases[ActivePhraseIdx];
	const double JudgeTime = GetJudgeTimeSec();
	const double ReleaseTime = CurrentChart.BeatToSeconds(Phrase.GetHoldReleaseBeat());
	const double ReleaseWindowSec = FMath::Max(0.085, (CurrentChart.PerfectWindowMs * 1.45) / 1000.0);
	const double AbsDelta = FMath::Abs(JudgeTime - ReleaseTime);

	if (AbsDelta <= ReleaseWindowSec)
	{
		ResolveActivePhrase(ERhythmJudgeResult::Perfect, true);
	}
	else
	{
		ResolveActivePhrase(ERhythmJudgeResult::Miss, true);
	}
}

void URhythmGameplayManager::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsRunning || bIsPaused)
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
	const double VisualTime = GetVisualTimeSec();
	const double JudgeTime = GetJudgeTimeSec();

	// Compute background beat pulse (0..1 decaying every quarter beat)
	const double CurBeat = CurrentChart.SecondsToBeat(VisualTime);
	const double BeatFrac = CurBeat - FMath::FloorToDouble(CurBeat);
	const float BeatPulse = (CurBeat >= 0.0) ? FMath::Exp(-static_cast<float>(BeatFrac) * 5.0f) : 0.0f;

	const int32 TotalNotes = FMath::Max(1, CurrentChart.Phrases.Num());
	const float RankProgress = static_cast<float>(PerfectCount) / static_cast<float>(TotalNotes);
	const double RemainingSec = FMath::Max(0.0, SongEndTargetSec - SongTime);
	OnHudTick.Broadcast(RankProgress, RemainingSec, BeatPulse);

	// Process active phrase cues, dynamic masks, warnings, hold ring, and timeout misses
	if (CurrentChart.Phrases.IsValidIndex(ActivePhraseIdx) && !bActivePhraseResolved)
	{
		const FRhythmPhrase& Phrase = CurrentChart.Phrases[ActivePhraseIdx];
		const bool bIsHold = (Phrase.Type == ERhythmPhraseType::Hold && Phrase.HoldBeats > 0.0);

		// 1. Warning banner check
		if (!Phrase.WarningText.IsEmpty())
		{
			const double WarnBeat = Phrase.StartBeat - FMath::Max(0.0, Phrase.WarningLeadBeats);
			const double WarnTime = CurrentChart.BeatToSeconds(WarnBeat);
			if (VisualTime >= WarnTime && CurrentWarningText != Phrase.WarningText)
			{
				CurrentWarningText = Phrase.WarningText;
				bWarningActive = true;
				OnWarningBannerChanged.Broadcast(CurrentWarningText, bIsHold);
			}
		}
		else if (bWarningActive)
		{
			CurrentWarningText.Reset();
			bWarningActive = false;
			OnWarningBannerChanged.Broadcast(TEXT(""), false);
		}

		// 2. Step progression across Slots 1..6 (0..5) and visual cue at Slot 7 (6)
		for (int32 Step = LastTriggeredStep + 1; Step <= 6; ++Step)
		{
			const double StepTime = CurrentChart.BeatToSeconds(Phrase.GetSlotBeat(Step));
			if (VisualTime >= StepTime)
			{
				LastTriggeredStep = Step;

				// Apply any dynamic mask changes triggered at this step
				bool bMaskChanged = false;
				for (int32 ChangeIdx = 0; ChangeIdx < Phrase.DynamicMaskChanges.Num(); ++ChangeIdx)
				{
					if (AppliedDynamicChanges.Contains(ChangeIdx))
					{
						continue;
					}
					const FRhythmDynamicMaskChange& Change = Phrase.DynamicMaskChanges[ChangeIdx];
					if (Change.AtStep <= Step && CurrentSlotMask.IsValidIndex(Change.SlotIndex))
					{
						CurrentSlotMask[Change.SlotIndex] = Change.bVisible;
						AppliedDynamicChanges.Add(ChangeIdx);
						bMaskChanged = true;
					}
				}
				if (bMaskChanged)
				{
					OnSlotMasksUpdated.Broadcast(CurrentSlotMask, bIsHold);
				}

				// Fire audio & visual cue for Slots 0..5 if unmasked
				const double StepDurSec = FMath::Max(0.10, CurrentChart.BeatToSeconds(Phrase.GetSlotBeat(Step + 1)) - StepTime);
				if (Step < 6)
				{
					const bool bVisible = CurrentSlotMask.IsValidIndex(Step) ? CurrentSlotMask[Step] : true;
					if (bVisible)
					{
						if (bIsHold)
						{
							Audio->PlaySfx(this, Step == 5 ? ERhythmSfxType::HoldStart : ERhythmSfxType::BeatTickAccent);
						}
						else
						{
							Audio->PlaySfx(this, Step == 5 ? ERhythmSfxType::BeatTickAccent : ERhythmSfxType::BeatTick);
						}
						OnBeatStep.Broadcast(Step, bIsHold, static_cast<float>(StepDurSec));
					}
				}
				else
				{
					// Step 6 == Slot 7 visual arrival pulse
					OnBeatStep.Broadcast(6, bIsHold, static_cast<float>(StepDurSec));
				}
			}
			else
			{
				break;
			}
		}

		// 3. Hold progress ring & timeout check
		const double HitTime = CurrentChart.BeatToSeconds(Phrase.GetHitBeat());
		const double WindowSec = FMath::Max(0.04, CurrentChart.PerfectWindowMs / 1000.0);

		if (bIsHoldingNote)
		{
			const double ReleaseTime = CurrentChart.BeatToSeconds(Phrase.GetHoldReleaseBeat());
			const double HoldDur = FMath::Max(0.05, ReleaseTime - HitTime);
			const float HoldProgress = static_cast<float>(FMath::Clamp((VisualTime - HitTime) / HoldDur, 0.0, 1.0));
			OnHoldProgressChanged.Broadcast(true, HoldProgress);

			const double ReleaseWindowSec = FMath::Max(0.085, (CurrentChart.PerfectWindowMs * 1.45) / 1000.0);
			if (JudgeTime > ReleaseTime + ReleaseWindowSec)
			{
				ResolveActivePhrase(ERhythmJudgeResult::Miss, true);
			}
		}
		else if (JudgeTime > HitTime + WindowSec)
		{
			ResolveActivePhrase(ERhythmJudgeResult::Miss, bIsHold);
		}
	}

	// Check song completion
	const bool bAllNotesDone = (ActivePhraseIdx == INDEX_NONE);
	if (Audio->HasMusicFinished() || (bAllNotesDone && SongTime > LastPhraseEndSec + 2.5 && SongTime >= SongEndTargetSec - 1.5))
	{
		FinishSession();
	}
}

void URhythmGameplayManager::FinishSession()
{
	if (bFinishedBroadcasted)
	{
		return;
	}
	bFinishedBroadcasted = true;
	bIsRunning = false;

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URhythmAudioSubsystem* Audio = GI->GetSubsystem<URhythmAudioSubsystem>())
		{
			Audio->StopMusic();
		}
	}

	FRhythmResultSummary Summary;
	Summary.SongId = ActiveSong.SongId;
	Summary.SongTitle = ActiveSong.Title;
	Summary.Difficulty = CurrentChart.Difficulty;
	Summary.TotalNotes = CurrentChart.Phrases.Num();
	Summary.PerfectCount = PerfectCount;
	Summary.MissCount = FMath::Max(MissCount, Summary.TotalNotes - PerfectCount);
	Summary.Accuracy = (Summary.TotalNotes > 0)
		? (static_cast<float>(Summary.PerfectCount) / static_cast<float>(Summary.TotalNotes))
		: 1.0f;
	Summary.Rank = ComputeRhythmRank(Summary.PerfectCount, Summary.TotalNotes);
	Summary.bSuccess = (Summary.Rank != ERhythmRank::Fail);

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (URhythmChartSubsystem* ChartSub = GI->GetSubsystem<URhythmChartSubsystem>())
		{
			ChartSub->RecordResult(Summary);
		}
	}

	OnSongFinished.Broadcast(Summary);
}
