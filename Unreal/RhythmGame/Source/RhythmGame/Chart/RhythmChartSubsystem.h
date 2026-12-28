#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/RhythmTypes.h"
#include "RhythmChartSubsystem.generated.h"

class URhythmSaveGame;
class UTexture2D;

UCLASS()
class RHYTHMGAME_API URhythmChartSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Chart")
	FString GetCustomSongsRootDir() const;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Chart")
	void RefreshSongList();

	UFUNCTION(BlueprintPure, Category = "Rhythm|Chart")
	const TArray<FRhythmSongMeta>& GetSongList() const { return Songs; }

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Chart")
	bool LoadChart(const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty, FRhythmChart& OutChart, FString& OutError) const;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Chart")
	bool SaveChartToJson(const FString& FilePath, const FRhythmChart& Chart, FString& OutError) const;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Chart")
	UTexture2D* LoadCoverTexture(const FString& CoverFilePath);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Save")
	URhythmSaveGame* GetOrLoadSaveGame();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Save")
	void SaveProfile();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Save")
	void RecordResult(const FRhythmResultSummary& Summary);

	UFUNCTION(BlueprintPure, Category = "Rhythm|Save")
	ERhythmRank GetBestRank(const FString& SongId, ERhythmDifficulty Difficulty) const;

private:
	void EnsureStarterLevelExists() const;
	bool ParseMetaFile(const FString& SongFolder, FRhythmSongMeta& OutMeta) const;

	UPROPERTY(Transient)
	TArray<FRhythmSongMeta> Songs;

	UPROPERTY(Transient)
	TObjectPtr<URhythmSaveGame> CachedSaveGame;

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UTexture2D>> CoverCache;
};
