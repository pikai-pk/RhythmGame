#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Data/RhythmTypes.h"
#include "RhythmSaveGame.generated.h"

UCLASS()
class RHYTHMGAME_API URhythmSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static inline const FString SlotName = TEXT("RhythmGameProfile");
	static constexpr int32 UserIndex = 0;

	// Step 1 calibration: shifts visual flash earlier (-) or later (+) in ms
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calibration")
	float VisualOffsetMs = 0.0f;

	// Step 2 calibration: compensates measured input latency in ms
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calibration")
	float InputOffsetMs = 0.0f;

	// Independent BGM volume (0.0 .. 1.0)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	float MusicVolume = 0.85f;

	// Independent rhythm cue / hit SFX volume (0.0 .. 1.0)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	float SfxVolume = 0.90f;

	// Best rank & score per songId
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	TMap<FString, FRhythmSongRecord> SongRecords;
};
