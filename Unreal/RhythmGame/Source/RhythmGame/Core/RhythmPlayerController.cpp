#include "Core/RhythmPlayerController.h"
#include "Core/RhythmGameMode.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

ARhythmPlayerController::ARhythmPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void ARhythmPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

void ARhythmPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		FInputKeyBinding& PressBinding = InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ARhythmPlayerController::OnRhythmKeyPressed);
		PressBinding.bConsumeInput = false;

		FInputKeyBinding& ReleaseBinding = InputComponent->BindKey(EKeys::SpaceBar, IE_Released, this, &ARhythmPlayerController::OnRhythmKeyReleased);
		ReleaseBinding.bConsumeInput = false;

		FInputKeyBinding& EscBinding = InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ARhythmPlayerController::OnEscapePressed);
		EscBinding.bConsumeInput = false;
	}
}

void ARhythmPlayerController::OnRhythmKeyPressed()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->NotifyRhythmInputPressed();
	}
}

void ARhythmPlayerController::OnRhythmKeyReleased()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->NotifyRhythmInputReleased();
	}
}

void ARhythmPlayerController::OnEscapePressed()
{
	if (ARhythmGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARhythmGameMode>() : nullptr)
	{
		GM->NotifyBackPressed();
	}
}
