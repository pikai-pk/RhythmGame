#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Data/RhythmTypes.h"
#include "RhythmGameMode.generated.h"

class URhythmGameplayManager;
class URhythmCalibrationManager;
class URhythmChartRecorder;
class URhythmSongSelectWidget;
class URhythmCalibrationWidget;
class URhythmGameplayHUDWidget;
class URhythmResultWidget;
class URhythmRecorderWidget;
class UUserWidget;

UCLASS()
class RHYTHMGAME_API ARhythmGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARhythmGameMode();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Flow")
	void ShowSongSelect();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Flow")
	void OpenCalibration();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Flow")
	void StartSong(const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Flow")
	void RestartCurrentSong();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Flow")
	void StartChartRecording(const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty);

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Input")
	void NotifyRhythmInputPressed();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Input")
	void NotifyRhythmInputReleased();

	UFUNCTION(BlueprintCallable, Category = "Rhythm|Input")
	void NotifyBackPressed();

	UFUNCTION(BlueprintPure, Category = "Rhythm|Flow")
	ERhythmScreenState GetScreenState() const { return CurrentState; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Components")
	URhythmGameplayManager* GetGameplayManager() const { return GameplayManager; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Components")
	URhythmCalibrationManager* GetCalibrationManager() const { return CalibrationManager; }

	UFUNCTION(BlueprintPure, Category = "Rhythm|Components")
	URhythmChartRecorder* GetChartRecorder() const { return ChartRecorder; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rhythm|UI")
	TSubclassOf<URhythmSongSelectWidget> SongSelectWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rhythm|UI")
	TSubclassOf<URhythmCalibrationWidget> CalibrationWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rhythm|UI")
	TSubclassOf<URhythmGameplayHUDWidget> GameplayHUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rhythm|UI")
	TSubclassOf<URhythmResultWidget> ResultWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rhythm|UI")
	TSubclassOf<URhythmRecorderWidget> RecorderWidgetClass;

private:
	void ClearActiveWidget();
	UUserWidget* SwitchToWidget(TSubclassOf<UUserWidget> WidgetClass, const TCHAR* FallbackAssetPath);

	UFUNCTION()
	void HandleSongFinished(const FRhythmResultSummary& Summary);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rhythm", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<URhythmGameplayManager> GameplayManager;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rhythm", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<URhythmCalibrationManager> CalibrationManager;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rhythm", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<URhythmChartRecorder> ChartRecorder;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ActiveWidget;

	ERhythmScreenState CurrentState = ERhythmScreenState::SongSelect;
	FRhythmSongMeta LastPlayedSong;
	ERhythmDifficulty LastPlayedDifficulty = ERhythmDifficulty::Easy;
};
