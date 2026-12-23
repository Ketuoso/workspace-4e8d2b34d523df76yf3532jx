// Ketuoso Games


#include "Game/Tools/ACD_ShiftControlButton.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Game/Core/ACD_LevelGameMode.h"
#include "Game/Managers/ACD_ShiftManager.h"

AACD_ShiftControlButton::AACD_ShiftControlButton()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ButtonFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ButtonFrameMesh"));
	ButtonFrameMesh->SetupAttachment(SceneRoot);

	ButtonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ButtonMesh"));
	ButtonMesh->SetupAttachment(SceneRoot);
}

void AACD_ShiftControlButton::BeginPlay()
{
	Super::BeginPlay();

	if (ButtonMesh)
	{
		ButtonRestLocation = ButtonMesh->GetRelativeLocation();
	}

	ResolveShiftManager();
}

void AACD_ShiftControlButton::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ReleaseTimer);
	Super::EndPlay(EndPlayReason);
}

bool AACD_ShiftControlButton::CanInteract_Implementation(AACD_PlayerController* Interactor)
{
	const AACD_ShiftManager* Manager = ResolveShiftManager();
	if (!Manager)
	{
		return false;
	}

	const EACD_ShiftState State = Manager->GetShiftState();
	return State == EACD_ShiftState::NotStarted || State == EACD_ShiftState::ReadyToFinish;
}

FText AACD_ShiftControlButton::GetInteractionText_Implementation(AACD_PlayerController* Interactor)
{
	const AACD_ShiftManager* Manager = ResolveShiftManager();
	if (!Manager)
	{
		return FText::GetEmpty();
	}

	switch (Manager->GetShiftState())
	{
	case EACD_ShiftState::NotStarted:
		return NSLOCTEXT("ACD_ShiftButton", "StartShift", "Начать смену");
	case EACD_ShiftState::ReadyToFinish:
		return NSLOCTEXT("ACD_ShiftButton", "FinishShift", "Завершить смену");
	default:
		return FText::GetEmpty();
	}
}

void AACD_ShiftControlButton::Interact_Implementation(AACD_PlayerController* Interactor)
{
	AACD_ShiftManager* Manager = ResolveShiftManager();
	if (!Manager || !CanInteract_Implementation(Interactor))
	{
		return;
	}

	PressButton();

	switch (Manager->GetShiftState())
	{
	case EACD_ShiftState::NotStarted:
		Manager->StartShift();
		break;
	case EACD_ShiftState::ReadyToFinish:
		Manager->FinishShift();
		break;
	default:
		break;
	}
}

AACD_ShiftManager* AACD_ShiftControlButton::ResolveShiftManager()
{
	if (ShiftManager)
	{
		return ShiftManager;
	}

	AACD_LevelGameMode* LevelGameMode = GetWorld() ? Cast<AACD_LevelGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	if (LevelGameMode)
	{
		ShiftManager = LevelGameMode->GetShiftManager();
	}

	return ShiftManager;
}

void AACD_ShiftControlButton::PressButton()
{
	if (!ButtonMesh)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(ReleaseTimer);
	ButtonMesh->SetRelativeLocation(ButtonRestLocation + PressedOffset);
	GetWorldTimerManager().SetTimer(
		ReleaseTimer,
		this,
		&AACD_ShiftControlButton::ReleaseButton,
		FMath::Max(PressDuration, 0.01f),
		false);
}

void AACD_ShiftControlButton::ReleaseButton()
{
	if (ButtonMesh)
	{
		ButtonMesh->SetRelativeLocation(ButtonRestLocation);
	}
}

