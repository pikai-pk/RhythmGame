#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/RhythmTypes.h"
#include "RhythmResultWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS(Abstract)
class RHYTHMGAME_API URhythmResultWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Rhythm|UI")
	void SetResultSummary(const FRhythmResultSummary& Summary);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_RankBadge;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_BannerStatus;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SongInfo;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PerfectCount;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_MissCount;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Restart;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Exit;

private:
	UFUNCTION() void OnRestartClicked();
	UFUNCTION() void OnExitClicked();
};
