#include "Core/RhythmGameMode.h"
#include "Core/RhythmPlayerController.h"
#include "Core/RhythmGameplayManager.h"
#include "Core/RhythmCalibrationManager.h"
#include "Chart/RhythmChartRecorder.h"
#include "Chart/RhythmChartSubsystem.h"
#include "UI/RhythmSongSelectWidget.h"
#include "UI/RhythmCalibrationWidget.h"
#include "UI/RhythmGameplayHUDWidget.h"
#include "UI/RhythmResultWidget.h"
#include "UI/RhythmRecorderWidget.h"
#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

ARhythmGameMode::ARhythmGameMode()
{
	PlayerControllerClass = ARhythmPlayerController::StaticClass();
	DefaultPawnClass = nullptr;

	GameplayManager = CreateDefaultSubobject<URhythmGameplayManager>(TEXT("GameplayManager"));
	CalibrationManager = CreateDefaultSubobject<URhythmCalibrationManager>(TEXT("CalibrationManager"));
	ChartRecorder = CreateDefaultSubobject<URhythmChartRecorder>(TEXT("ChartRecorder"));
}

void ARhythmGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (GameplayManager)
	{
		GameplayManager->OnSongFinished.AddDynamic(this, &ARhythmGameMode::HandleSongFinished);
	}

	ShowSongSelect();
}

void ARhythmGameMode::ClearActiveWidget()
{
	if (ActiveWidget && IsValid(ActiveWidget))
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}
}

UUserWidget* ARhythmGameMode::SwitchToWidget(TSubclassOf<UUserWidget> WidgetClass, const TCHAR* FallbackAssetPath)
{
	ClearActiveWidget();

	UClass* ResolvedClass = WidgetClass.Get();
	if (!ResolvedClass && FallbackAssetPath)
	{
		ResolvedClass = LoadClass<UUserWidget>(nullptr, FallbackAssetPath);
	}

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!ResolvedClass || !PC)
	{
		return nullptr;
	}

	ActiveWidget = CreateWidget<UUserWidget>(PC, ResolvedClass);
	if (ActiveWidget)
	{
		ActiveWidget->AddToViewport(0);
	}
	return ActiveWidget;
}

void ARhythmGameMode::ShowSongSelect()
{
	if (GameplayManager)    GameplayManager->StopSession();
	if (CalibrationManager) CalibrationManager->StopCalibration();
	if (ChartRecorder)      ChartRecorder->StopRecording();

	CurrentState = ERhythmScreenState::SongSelect;
	UUserWidget* Widget = SwitchToWidget(SongSelectWidgetClass, TEXT("/Game/UI/WBP_SongSelect.WBP_SongSelect_C"));
	if (URhythmSongSelectWidget* SelectWidget = Cast<URhythmSongSelectWidget>(Widget))
	{
		SelectWidget->RefreshUI();
	}
}

void ARhythmGameMode::OpenCalibration()
{
	if (GameplayManager) GameplayManager->StopSession();
	if (ChartRecorder)   ChartRecorder->StopRecording();

	CurrentState = ERhythmScreenState::Calibration;
	UUserWidget* Widget = SwitchToWidget(CalibrationWidgetClass, TEXT("/Game/UI/WBP_Calibration.WBP_Calibration_C"));
	if (URhythmCalibrationWidget* CalibWidget = Cast<URhythmCalibrationWidget>(Widget))
	{
		CalibWidget->BindToCalibrationManager(CalibrationManager);
	}
	if (CalibrationManager)
	{
		CalibrationManager->StartCalibration();
	}
}

void ARhythmGameMode::StartSong(const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty)
{
	if (CalibrationManager) CalibrationManager->StopCalibration();
	if (ChartRecorder)      ChartRecorder->StopRecording();

	LastPlayedSong = SongMeta;
	LastPlayedDifficulty = Difficulty;

	UGameInstance* GI = GetGameInstance();
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	if (!ChartSub)
	{
		return;
	}

	FRhythmChart Chart;
	FString Err;
	ChartSub->LoadChart(SongMeta, Difficulty, Chart, Err);

	CurrentState = ERhythmScreenState::Playing;
	UUserWidget* Widget = SwitchToWidget(GameplayHUDWidgetClass, TEXT("/Game/UI/WBP_GameplayHUD.WBP_GameplayHUD_C"));
	if (URhythmGameplayHUDWidget* HudWidget = Cast<URhythmGameplayHUDWidget>(Widget))
	{
		HudWidget->BindToGameplayManager(GameplayManager, SongMeta, Difficulty);
	}

	if (GameplayManager)
	{
		GameplayManager->StartSession(SongMeta, Chart);
	}
}

void ARhythmGameMode::RestartCurrentSong()
{
	StartSong(LastPlayedSong, LastPlayedDifficulty);
}

void ARhythmGameMode::StartChartRecording(const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty)
{
	if (GameplayManager)    GameplayManager->StopSession();
	if (CalibrationManager) CalibrationManager->StopCalibration();

	LastPlayedSong = SongMeta;
	LastPlayedDifficulty = Difficulty;

	CurrentState = ERhythmScreenState::Recording;
	UUserWidget* Widget = SwitchToWidget(RecorderWidgetClass, TEXT("/Game/UI/WBP_ChartRecorderHUD.WBP_ChartRecorderHUD_C"));
	if (URhythmRecorderWidget* RecWidget = Cast<URhythmRecorderWidget>(Widget))
	{
		RecWidget->BindToRecorder(ChartRecorder, SongMeta, Difficulty);
	}

	if (ChartRecorder)
	{
		ChartRecorder->StartRecording(SongMeta, Difficulty);
	}
}

void ARhythmGameMode::HandleSongFinished(const FRhythmResultSummary& Summary)
{
	CurrentState = ERhythmScreenState::Result;
	UUserWidget* Widget = SwitchToWidget(ResultWidgetClass, TEXT("/Game/UI/WBP_ResultScreen.WBP_ResultScreen_C"));
	if (URhythmResultWidget* ResultWidget = Cast<URhythmResultWidget>(Widget))
	{
		ResultWidget->SetResultSummary(Summary);
	}
}

void ARhythmGameMode::NotifyRhythmInputPressed()
{
	switch (CurrentState)
	{
	case ERhythmScreenState::Playing:
		if (URhythmGameplayHUDWidget* Hud = Cast<URhythmGameplayHUDWidget>(ActiveWidget))
		{
			Hud->SetArcadeButtonPressedVisual(true);
		}
		if (GameplayManager)
		{
			GameplayManager->HandleHitPressed();
		}
		break;
	case ERhythmScreenState::Calibration:
		if (CalibrationManager)
		{
			CalibrationManager->HandleCalibrationTap();
		}
		break;
	case ERhythmScreenState::Recording:
		if (ChartRecorder)
		{
			ChartRecorder->HandleRecordPressed();
		}
		break;
	default:
		break;
	}
}

void ARhythmGameMode::NotifyRhythmInputReleased()
{
	switch (CurrentState)
	{
	case ERhythmScreenState::Playing:
		if (URhythmGameplayHUDWidget* Hud = Cast<URhythmGameplayHUDWidget>(ActiveWidget))
		{
			Hud->SetArcadeButtonPressedVisual(false);
		}
		if (GameplayManager)
		{
			GameplayManager->HandleHitReleased();
		}
		break;
	case ERhythmScreenState::Recording:
		if (ChartRecorder)
		{
			ChartRecorder->HandleRecordReleased();
		}
		break;
	default:
		break;
	}
}

void ARhythmGameMode::NotifyBackPressed()
{
	if (CurrentState != ERhythmScreenState::SongSelect)
	{
		ShowSongSelect();
	}
}
