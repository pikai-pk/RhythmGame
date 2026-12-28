#include "UI/RhythmSongSelectWidget.h"
#include "Audio/RhythmAudioSubsystem.h"
#include "Chart/RhythmChartSubsystem.h"
#include "Core/RhythmGameMode.h"
#include "Data/RhythmSaveGame.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

void URhythmSongSelectWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_PrevSong)     { Btn_PrevSong->OnClicked.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnPrevSongClicked); }
	if (Btn_NextSong)     { Btn_NextSong->OnClicked.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnNextSongClicked); }
	if (Btn_Easy)         { Btn_Easy->OnClicked.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnEasyClicked); }
	if (Btn_Hard)         { Btn_Hard->OnClicked.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnHardClicked); }
	if (Btn_Start)        { Btn_Start->OnClicked.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnStartClicked); }
	if (Btn_Calibrate)    { Btn_Calibrate->OnClicked.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnCalibrateClicked); }
	if (Btn_RecordChart)  { Btn_RecordChart->OnClicked.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnRecordChartClicked); }
	if (Btn_RefreshSongs) { Btn_RefreshSongs->OnClicked.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnRefreshSongsClicked); }

	if (Slider_MusicVol)  { Slider_MusicVol->OnValueChanged.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnMusicVolumeChanged); }
	if (Slider_SfxVol)    { Slider_SfxVol->OnValueChanged.AddUniqueDynamic(this, &URhythmSongSelectWidget::OnSfxVolumeChanged); }

	RefreshUI();
}

void URhythmSongSelectWidget::RefreshUI()
{
	UGameInstance* GI = GetGameInstance();
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	if (!ChartSub)
	{
		return;
	}

	ChartSub->RefreshSongList();
	if (URhythmSaveGame* Save = ChartSub->GetOrLoadSaveGame())
	{
		if (Slider_MusicVol) Slider_MusicVol->SetValue(Save->MusicVolume);
		if (Slider_SfxVol)   Slider_SfxVol->SetValue(Save->SfxVolume);
		if (Txt_MusicVolValue) Txt_MusicVolValue->SetText(FText::FromString(FString::Printf(TEXT("音乐音量 %d%%"), FMath::RoundToInt(Save->MusicVolume * 100.0f))));
		if (Txt_SfxVolValue)   Txt_SfxVolValue->SetText(FText::FromString(FString::Printf(TEXT("节拍音效 %d%%"), FMath::RoundToInt(Save->SfxVolume * 100.0f))));
		if (Txt_CalibrationSummary)
		{
			Txt_CalibrationSummary->SetText(FText::FromString(FString::Printf(
				TEXT("当前校准  音画: %+.0fms  |  输入延迟: %+.0fms"),
				Save->VisualOffsetMs, Save->InputOffsetMs)));
		}
	}

	UpdateSelectedSongDisplay();
}

void URhythmSongSelectWidget::UpdateSelectedSongDisplay()
{
	UGameInstance* GI = GetGameInstance();
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	if (!ChartSub)
	{
		return;
	}

	const TArray<FRhythmSongMeta>& Songs = ChartSub->GetSongList();
	if (Songs.Num() == 0)
	{
		if (Txt_SongTitle) Txt_SongTitle->SetText(FText::FromString(TEXT("未发现歌曲（请放入 CustomSongs 目录）")));
		return;
	}

	SelectedIndex = ((SelectedIndex % Songs.Num()) + Songs.Num()) % Songs.Num();
	const FRhythmSongMeta& Meta = Songs[SelectedIndex];

	if (Txt_SongIndex)
	{
		Txt_SongIndex->SetText(FText::FromString(FString::Printf(TEXT("TRACK %02d / %02d"), SelectedIndex + 1, Songs.Num())));
	}
	if (Txt_SongTitle)
	{
		Txt_SongTitle->SetText(FText::FromString(Meta.Title));
	}
	if (Txt_SongMeta)
	{
		const int32 Mins = FMath::FloorToInt(Meta.DurationSec / 60.0);
		const int32 Secs = FMath::FloorToInt(FMath::Fmod(Meta.DurationSec, 60.0));
		Txt_SongMeta->SetText(FText::FromString(FString::Printf(TEXT("TIME %02d:%02d.00   |   BPM %.0f   |   %s"),
			Mins, Secs, Meta.Bpm, *Meta.Artist)));
	}
	if (Txt_Difficulty)
	{
		Txt_Difficulty->SetText(FText::FromString(SelectedDifficulty == ERhythmDifficulty::Hard ? TEXT("FORM: 困难 (HARD)") : TEXT("FORM: 简单 (EASY)")));
	}
	if (Txt_Stars)
	{
		const int32 Stars = FMath::Clamp(SelectedDifficulty == ERhythmDifficulty::Hard ? Meta.HardStars : Meta.EasyStars, 1, 5);
		FString StarStr;
		for (int32 i = 0; i < 5; ++i)
		{
			StarStr += (i < Stars) ? TEXT("★") : TEXT("☆");
		}
		Txt_Stars->SetText(FText::FromString(StarStr));
	}
	if (Txt_BestRank)
	{
		const ERhythmRank Best = ChartSub->GetBestRank(Meta.SongId, SelectedDifficulty);
		Txt_BestRank->SetText(FText::FromString(FString::Printf(TEXT("最高评价: %s"), *RhythmRankToString(Best))));
	}
	if (Txt_AudioStatus)
	{
		Txt_AudioStatus->SetText(FText::FromString(Meta.bAudioFileExists
			? FString::Printf(TEXT("音频已就绪: %s"), *FPaths::GetCleanFilename(Meta.AudioFilePath))
			: TEXT("使用内置 Funk 合成演示音轨（放入 audio.mp3 自动切换）")));
	}
	if (Img_CoverArt)
	{
		if (UTexture2D* CoverTex = ChartSub->LoadCoverTexture(Meta.CoverFilePath))
		{
			Img_CoverArt->SetBrushFromTexture(CoverTex);
		}
	}
}

void URhythmSongSelectWidget::OnPrevSongClicked()
{
	--SelectedIndex;
	UpdateSelectedSongDisplay();
}

void URhythmSongSelectWidget::OnNextSongClicked()
{
	++SelectedIndex;
	UpdateSelectedSongDisplay();
}

void URhythmSongSelectWidget::OnEasyClicked()
{
	SelectedDifficulty = ERhythmDifficulty::Easy;
	UpdateSelectedSongDisplay();
}

void URhythmSongSelectWidget::OnHardClicked()
{
	SelectedDifficulty = ERhythmDifficulty::Hard;
	UpdateSelectedSongDisplay();
}

void URhythmSongSelectWidget::OnStartClicked()
{
	UGameInstance* GI = GetGameInstance();
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr;
	if (!ChartSub || !GM)
	{
		return;
	}
	const TArray<FRhythmSongMeta>& Songs = ChartSub->GetSongList();
	if (Songs.IsValidIndex(SelectedIndex))
	{
		GM->StartSong(Songs[SelectedIndex], SelectedDifficulty);
	}
}

void URhythmSongSelectWidget::OnCalibrateClicked()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->OpenCalibration();
	}
}

void URhythmSongSelectWidget::OnRecordChartClicked()
{
	UGameInstance* GI = GetGameInstance();
	URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr;
	ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr;
	if (!ChartSub || !GM)
	{
		return;
	}
	const TArray<FRhythmSongMeta>& Songs = ChartSub->GetSongList();
	if (Songs.IsValidIndex(SelectedIndex))
	{
		GM->StartChartRecording(Songs[SelectedIndex], SelectedDifficulty);
	}
}

void URhythmSongSelectWidget::OnRefreshSongsClicked()
{
	RefreshUI();
}

void URhythmSongSelectWidget::OnMusicVolumeChanged(float Value)
{
	UGameInstance* GI = GetGameInstance();
	if (URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr)
	{
		Audio->SetMusicVolume(Value);
	}
	if (URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr)
	{
		if (URhythmSaveGame* Save = ChartSub->GetOrLoadSaveGame())
		{
			Save->MusicVolume = Value;
			ChartSub->SaveProfile();
		}
	}
	if (Txt_MusicVolValue)
	{
		Txt_MusicVolValue->SetText(FText::FromString(FString::Printf(TEXT("音乐音量 %d%%"), FMath::RoundToInt(Value * 100.0f))));
	}
}

void URhythmSongSelectWidget::OnSfxVolumeChanged(float Value)
{
	UGameInstance* GI = GetGameInstance();
	if (URhythmAudioSubsystem* Audio = GI ? GI->GetSubsystem<URhythmAudioSubsystem>() : nullptr)
	{
		Audio->SetSfxVolume(Value);
	}
	if (URhythmChartSubsystem* ChartSub = GI ? GI->GetSubsystem<URhythmChartSubsystem>() : nullptr)
	{
		if (URhythmSaveGame* Save = ChartSub->GetOrLoadSaveGame())
		{
			Save->SfxVolume = Value;
			ChartSub->SaveProfile();
		}
	}
	if (Txt_SfxVolValue)
	{
		Txt_SfxVolValue->SetText(FText::FromString(FString::Printf(TEXT("节拍音效 %d%%"), FMath::RoundToInt(Value * 100.0f))));
	}
}
