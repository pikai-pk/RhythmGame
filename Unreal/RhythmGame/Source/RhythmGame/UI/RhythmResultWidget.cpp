#include "UI/RhythmResultWidget.h"
#include "Core/RhythmGameMode.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

void URhythmResultWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Restart) { Btn_Restart->OnClicked.AddUniqueDynamic(this, &URhythmResultWidget::OnRestartClicked); }
	if (Btn_Exit)    { Btn_Exit->OnClicked.AddUniqueDynamic(this, &URhythmResultWidget::OnExitClicked); }
}

void URhythmResultWidget::SetResultSummary(const FRhythmResultSummary& Summary)
{
	if (Txt_RankBadge)
	{
		Txt_RankBadge->SetText(FText::FromString(RhythmRankToString(Summary.Rank)));
		const FLinearColor RankColor = (Summary.Rank == ERhythmRank::SPlus || Summary.Rank == ERhythmRank::S)
			? FLinearColor(1.0f, 0.84f, 0.20f, 1.0f)
			: (Summary.bSuccess ? FLinearColor(0.25f, 0.92f, 0.65f, 1.0f) : FLinearColor(0.95f, 0.30f, 0.35f, 1.0f));
		Txt_RankBadge->SetColorAndOpacity(FSlateColor(RankColor));
	}
	if (Txt_BannerStatus)
	{
		Txt_BannerStatus->SetText(FText::FromString(Summary.bSuccess ? TEXT("SUCCESS") : TEXT("TRY AGAIN")));
	}
	if (Txt_SongInfo)
	{
		Txt_SongInfo->SetText(FText::FromString(FString::Printf(TEXT("%s  |  %s"),
			*Summary.SongTitle,
			Summary.Difficulty == ERhythmDifficulty::Hard ? TEXT("困难") : TEXT("简单"))));
	}
	if (Txt_PerfectCount)
	{
		Txt_PerfectCount->SetText(FText::FromString(FString::Printf(TEXT("优秀   %d"), Summary.PerfectCount)));
	}
	if (Txt_MissCount)
	{
		Txt_MissCount->SetText(FText::FromString(FString::Printf(TEXT("失误   %d"), Summary.MissCount)));
	}
}

void URhythmResultWidget::OnRestartClicked()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->RestartCurrentSong();
	}
}

void URhythmResultWidget::OnExitClicked()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->ShowSongSelect();
	}
}
