#pragma once

#include "CoreMinimal.h"
#include "RhythmTypes.generated.h"

UENUM(BlueprintType)
enum class ERhythmDifficulty : uint8
{
	Easy UMETA(DisplayName = "简单"),
	Hard UMETA(DisplayName = "困难")
};

UENUM(BlueprintType)
enum class ERhythmPhraseType : uint8
{
	Tap  UMETA(DisplayName = "普通七拍"),
	Hold UMETA(DisplayName = "长按松手")
};

UENUM(BlueprintType)
enum class ERhythmJudgeResult : uint8
{
	Perfect UMETA(DisplayName = "优秀"),
	Miss    UMETA(DisplayName = "失误")
};

UENUM(BlueprintType)
enum class ERhythmRank : uint8
{
	None  UMETA(DisplayName = "-"),
	Fail  UMETA(DisplayName = "FAIL"),
	B     UMETA(DisplayName = "B"),
	A     UMETA(DisplayName = "A"),
	S     UMETA(DisplayName = "S"),
	SPlus UMETA(DisplayName = "S+")
};

UENUM(BlueprintType)
enum class ERhythmScreenState : uint8
{
	SongSelect,
	Calibration,
	Playing,
	Paused,
	Recording,
	Result
};

UENUM(BlueprintType)
enum class ERhythmSfxType : uint8
{
	BeatTick,
	BeatTickAccent,
	HitPerfect,
	HitMiss,
	HoldStart,
	HoldComplete,
	CountdownTick,
	UiClick
};

USTRUCT(BlueprintType)
struct FRhythmBpmChange
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double Beat = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double Bpm = 120.0;
};

USTRUCT(BlueprintType)
struct FRhythmDynamicMaskChange
{
	GENERATED_BODY()

	// Which step triggers this change (0..5 corresponds to Slots 1..6)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 AtStep = 0;

	// Which slot (0..5) changes visibility
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SlotIndex = 0;

	// True = colored active disc, False = dark 'X' masked slot
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bVisible = true;
};

USTRUCT(BlueprintType)
struct FRhythmPhrase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Id = 1;

	// Beat index when Slot 1 activates; Slot 7 (Rhythm hit) is StartBeat + 6.0 / SpeedMult
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double StartBeat = 0.0;

	// 0.5 = Slow, 1.0 = Normal, 2.0 = Fast, 4.0 = Very Fast
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double SpeedMult = 1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERhythmPhraseType Type = ERhythmPhraseType::Tap;

	// Number of steps (in current SpeedMult units) to hold after Slot 7 press before release
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double HoldBeats = 0.0;

	// Length 6 array for Slots 1..6: true = visible & audible, false = masked 'X' & muted
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<bool> SlotMask = { true, true, true, true, true, true };

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FRhythmDynamicMaskChange> DynamicMaskChanges;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString WarningText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double WarningLeadBeats = 2.0;

	double GetStepBeatDuration() const
	{
		return 1.0 / FMath::Max(0.125, SpeedMult);
	}

	double GetSlotBeat(int32 SlotIndexZeroBased) const
	{
		return StartBeat + static_cast<double>(SlotIndexZeroBased) * GetStepBeatDuration();
	}

	double GetHitBeat() const
	{
		return GetSlotBeat(6);
	}

	double GetHoldReleaseBeat() const
	{
		return GetHitBeat() + FMath::Max(0.0, HoldBeats) * GetStepBeatDuration();
	}
};

USTRUCT(BlueprintType)
struct FRhythmChart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Version = TEXT("1.0");

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SongId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERhythmDifficulty Difficulty = ERhythmDifficulty::Easy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Stars = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double Bpm = 124.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double FirstBeatOffsetSec = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double PerfectWindowMs = 85.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FRhythmBpmChange> BpmChanges;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FRhythmPhrase> Phrases;

	double BeatToSeconds(double TargetBeat) const
	{
		const double SafeBaseBpm = FMath::Max(20.0, Bpm);
		if (BpmChanges.Num() == 0)
		{
			return FirstBeatOffsetSec + TargetBeat * (60.0 / SafeBaseBpm);
		}

		double CurrentTime = FirstBeatOffsetSec;
		double CurrentBeat = 0.0;
		double CurrentBpm = SafeBaseBpm;

		for (const FRhythmBpmChange& Change : BpmChanges)
		{
			if (Change.Beat <= CurrentBeat)
			{
				CurrentBpm = FMath::Max(20.0, Change.Bpm);
				continue;
			}
			if (TargetBeat <= Change.Beat)
			{
				return CurrentTime + (TargetBeat - CurrentBeat) * (60.0 / CurrentBpm);
			}
			CurrentTime += (Change.Beat - CurrentBeat) * (60.0 / CurrentBpm);
			CurrentBeat = Change.Beat;
			CurrentBpm = FMath::Max(20.0, Change.Bpm);
		}

		return CurrentTime + (TargetBeat - CurrentBeat) * (60.0 / CurrentBpm);
	}

	double SecondsToBeat(double TargetSec) const
	{
		const double SafeBaseBpm = FMath::Max(20.0, Bpm);
		if (BpmChanges.Num() == 0)
		{
			return (TargetSec - FirstBeatOffsetSec) * (SafeBaseBpm / 60.0);
		}

		double CurrentTime = FirstBeatOffsetSec;
		double CurrentBeat = 0.0;
		double CurrentBpm = SafeBaseBpm;

		for (const FRhythmBpmChange& Change : BpmChanges)
		{
			if (Change.Beat <= CurrentBeat)
			{
				CurrentBpm = FMath::Max(20.0, Change.Bpm);
				continue;
			}
			const double SegmentDuration = (Change.Beat - CurrentBeat) * (60.0 / CurrentBpm);
			if (TargetSec <= CurrentTime + SegmentDuration)
			{
				return CurrentBeat + (TargetSec - CurrentTime) * (CurrentBpm / 60.0);
			}
			CurrentTime += SegmentDuration;
			CurrentBeat = Change.Beat;
			CurrentBpm = FMath::Max(20.0, Change.Bpm);
		}

		return CurrentBeat + (TargetSec - CurrentTime) * (CurrentBpm / 60.0);
	}
};

USTRUCT(BlueprintType)
struct FRhythmSongMeta
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SongId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Artist;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString FolderPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString AudioFilePath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString CoverFilePath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double Bpm = 124.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double DurationSec = 120.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 EasyStars = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 HardStars = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString EasyChartPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString HardChartPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasEasy = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasHard = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bAudioFileExists = false;
};

USTRUCT(BlueprintType)
struct FRhythmSongRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERhythmRank BestEasyRank = ERhythmRank::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERhythmRank BestHardRank = ERhythmRank::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BestEasyPerfect = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BestHardPerfect = 0;
};

USTRUCT(BlueprintType)
struct FRhythmResultSummary
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SongId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SongTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERhythmDifficulty Difficulty = ERhythmDifficulty::Easy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PerfectCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MissCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TotalNotes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Accuracy = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERhythmRank Rank = ERhythmRank::Fail;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bSuccess = false;
};

inline ERhythmRank ComputeRhythmRank(int32 PerfectCount, int32 TotalNotes)
{
	if (TotalNotes <= 0)
	{
		return ERhythmRank::SPlus;
	}
	if (PerfectCount >= TotalNotes)
	{
		return ERhythmRank::SPlus;
	}
	const float Ratio = static_cast<float>(PerfectCount) / static_cast<float>(TotalNotes);
	if (Ratio >= 0.90f)
	{
		return ERhythmRank::S;
	}
	if (Ratio >= 0.75f)
	{
		return ERhythmRank::A;
	}
	if (Ratio >= 0.60f)
	{
		return ERhythmRank::B;
	}
	return ERhythmRank::Fail;
}

inline FString RhythmRankToString(ERhythmRank Rank)
{
	switch (Rank)
	{
	case ERhythmRank::SPlus: return TEXT("S+");
	case ERhythmRank::S:     return TEXT("S");
	case ERhythmRank::A:     return TEXT("A");
	case ERhythmRank::B:     return TEXT("B");
	case ERhythmRank::Fail:  return TEXT("FAIL");
	default:                 return TEXT("-");
	}
}
