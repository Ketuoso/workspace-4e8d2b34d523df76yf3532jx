


#include "World/Actor/FR_ControlPanel.h"
#include "Core/Character/FR_CharacterBase.h"
#include "Core/GameMode/FR_LevelGameMode.h"
#include "Core/Components/FR_ObjectiveSourceComponent.h"
#include "Core/Components/FR_ObjectiveComponent.h"
#include "Core/GameState/FR_GameState.h"
#include "Core/Data/FR_ObjectiveIds.h"


AFR_ControlPanel::AFR_ControlPanel()
{

	PrimaryActorTick.bCanEverTick = false;
	ObjectiveSource = CreateDefaultSubobject<UFR_ObjectiveSourceComponent>(TEXT("ObjectiveSource"));
}

void AFR_ControlPanel::Interact_Implementation(AFR_CharacterBase* Interactor)
{
	const EFR_ControlPanelInteractionAction Action = ResolveInteractionAction(Interactor);

	switch (Action)
	{
	case EFR_ControlPanelInteractionAction::Press:
		PressPanel(Interactor);
		break;

	case EFR_ControlPanelInteractionAction::Repair:
		StartRepair(Interactor);
		break;

	default:
		break;
	}
}

bool AFR_ControlPanel::CanInteract_Implementation(AFR_CharacterBase* Interactor)
{
	return ResolveInteractionAction(Interactor) != EFR_ControlPanelInteractionAction::None;
}


void AFR_ControlPanel::BeginPlay()
{
	Super::BeginPlay();
	
}

EFR_ControlPanelInteractionAction AFR_ControlPanel::ResolveInteractionAction(AFR_CharacterBase* Interactor) const
{
	if (!IsValid(Interactor) ||!Interactor->IsPlayerControlled())
	{
		return EFR_ControlPanelInteractionAction::None;
	}

	if (ControlPanelState == EFR_ControlPanelState::Repairing || ControlPanelState == EFR_ControlPanelState::Repaired)
	{
		return EFR_ControlPanelInteractionAction::None;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return EFR_ControlPanelInteractionAction::None;
	}

	AFR_GameState* FRGameState = World->GetGameState<AFR_GameState>();
	if (!FRGameState || FRGameState->GetMatchPhase() != EFR_MatchPhase::Playing)
	{
		return EFR_ControlPanelInteractionAction::None;
	}

	UFR_ObjectiveComponent* Objectives = FRGameState->GetObjectiveComponent();
	if (!Objectives)
	{
		return EFR_ControlPanelInteractionAction::None;
	}

	if (ControlPanelState ==EFR_ControlPanelState::ReadyForDiagnosis)
	{
		FName PressObjectiveId;
		FName RepairObjectiveId;
		FName DiagnosisObjectiveId;

		// Все три привязки обязательны:
		// нажатие открывает ремонт и сводную диагностику.
		if (!ResolveObjectiveId(FR_ObjectiveIds::ControlPanelPress,PressObjectiveId) ||
			!ResolveObjectiveId(FR_ObjectiveIds::ControlPanelRepair,RepairObjectiveId) ||
			!ResolveObjectiveId(FR_ObjectiveIds::ControlPanelPowerDiagnosis,DiagnosisObjectiveId))
		{
			return EFR_ControlPanelInteractionAction::None;
		}

		FFR_ObjectiveRuntimeState PressState;
		if (!Objectives->GetObjectiveRuntimeState(PressObjectiveId,PressState) || !PressState.bIsDiscovered || PressState.Status == EFR_ObjectiveStatus::Completed)
		{
			return EFR_ControlPanelInteractionAction::None;
		}

		// ControlRoom.Enter должен быть выполнен.
		if (!Objectives->AreObjectiveRequirementsMet(PressObjectiveId))
		{
			return EFR_ControlPanelInteractionAction::None;
		}

		return EFR_ControlPanelInteractionAction::Press;
	}

	if (ControlPanelState == EFR_ControlPanelState::ReadyForRepair)
	{
		FName RepairObjectiveId;
		if (!ResolveObjectiveId(FR_ObjectiveIds::ControlPanelRepair,RepairObjectiveId))
		{
			return EFR_ControlPanelInteractionAction::None;
		}

		FFR_ObjectiveRuntimeState RepairState;
		if (!Objectives->GetObjectiveRuntimeState(RepairObjectiveId,RepairState) ||!RepairState.bIsDiscovered ||RepairState.Status == EFR_ObjectiveStatus::Completed)
		{
			return EFR_ControlPanelInteractionAction::None;
		}

		// Ремонт разрешён только после ControlPanel.Press.
		if (!Objectives->AreObjectiveRequirementsMet(RepairObjectiveId))
		{
			return EFR_ControlPanelInteractionAction::None;
		}

		return EFR_ControlPanelInteractionAction::Repair;
	}

	return EFR_ControlPanelInteractionAction::None;
}

void AFR_ControlPanel::PressPanel(AFR_CharacterBase* Interactor)
{
	if (ControlPanelState != EFR_ControlPanelState::ReadyForDiagnosis) return;

	UWorld* World = GetWorld();
	if (!World) return;

	AFR_LevelGameMode* GameMode = World->GetAuthGameMode<AFR_LevelGameMode>();
	AFR_GameState* FRGameState = World->GetGameState<AFR_GameState>();

	if (!GameMode || !FRGameState) return;

	UFR_ObjectiveComponent* Objectives = FRGameState->GetObjectiveComponent();
	if (!Objectives) return;

	FName PressObjectiveId;
	FName RepairObjectiveId;
	FName DiagnosisObjectiveId;

	if (!ResolveObjectiveId(FR_ObjectiveIds::ControlPanelPress,PressObjectiveId) ||
		!ResolveObjectiveId(FR_ObjectiveIds::ControlPanelRepair,RepairObjectiveId) ||
		!ResolveObjectiveId(FR_ObjectiveIds::ControlPanelPowerDiagnosis,DiagnosisObjectiveId))
	{
		return;
	}

	if (!GameMode->TryCompletedObjective(PressObjectiveId,Interactor)) return;

	// Если ремонт был выполнен заранее, нажатие обнаруживает,
	// что панель уже исправна.
	ControlPanelState =Objectives->IsObjectiveCompleted(RepairObjectiveId) ? EFR_ControlPanelState::Repaired : EFR_ControlPanelState::ReadyForRepair;

	// Раскрывает сводную диагностику и незавершённый ремонт.
	// Если ремонт выполнен заранее, сводная задача может
	// автоматически завершиться через HandleObjectiveChanged.
	if (!GameMode->RevealObjectiveWithRequirements(DiagnosisObjectiveId))
	{
		UE_LOG(LogTemp,Verbose,TEXT("Panel diagnosis was already revealed or cannot be revealed. Actor=%s"),*GetName());
	}
	UE_LOG(LogTemp,Display,TEXT("Control panel diagnosis started: %s"),*GetName());
}

void AFR_ControlPanel::StartRepair(AFR_CharacterBase* Interactor)
{
	if (ControlPanelState != EFR_ControlPanelState::ReadyForRepair) return;

	ControlPanelState = EFR_ControlPanelState::Repairing;
	RepairInstigator = Interactor;

	if (RepairDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(RepairTimerHandle, this, &AFR_ControlPanel::CompleteRepair, RepairDuration, false);
	}
	else
	{
		CompleteRepair();
	}
}

void AFR_ControlPanel::CompleteRepair()
{
	GetWorldTimerManager().ClearTimer(RepairTimerHandle);

	if (ControlPanelState != EFR_ControlPanelState::Repairing) return;

	UWorld* World = GetWorld();
	if (!World)
	{
		CancelRepair();
		return;
	}

	AFR_LevelGameMode* GameMode = World->GetAuthGameMode<AFR_LevelGameMode>();
	AFR_GameState* FR_GameState = GetWorld()->GetGameState<AFR_GameState>();
	if (!FR_GameState || !GameMode)
	{
		CancelRepair();
		return;
	}


	UFR_ObjectiveComponent* Objectives = FR_GameState->GetObjectiveComponent();
	if (!Objectives)
	{
		CancelRepair();
		return;
	}

	FName RepairObjectiveId;

	if (!ResolveObjectiveId(FR_ObjectiveIds::ControlPanelRepair, RepairObjectiveId))
	{
		CancelRepair();
		return;
	}

	AFR_CharacterBase* SourceActor = RepairInstigator.Get();

	// За одно завершение таймера добавляем ровно один ремонт.
	const bool bAdvanced = GameMode->TryAdvanceObjective(RepairObjectiveId, SourceActor);

	if (!bAdvanced)
	{
		ControlPanelState = EFR_ControlPanelState::ReadyForRepair;
		RepairInstigator = nullptr;
		return;
	}

	const bool bRepairCompleted = Objectives->IsObjectiveCompleted(RepairObjectiveId);

	ControlPanelState = bRepairCompleted ? EFR_ControlPanelState::Repaired : EFR_ControlPanelState::ReadyForRepair;

	RepairInstigator = nullptr;

	if (bRepairCompleted)
	{
		UE_LOG(LogTemp,Display,TEXT("Control panel repaired: %s"),*GetName());
	}

	// Не вызываем TryCompletedObjective для:
	// - ControlPanel.PowerDiagnosis;
	// - Door.PowerDiagnosis;
	// - Door.Open.
	// Сводные задачи завершатся автоматически,
	// а дверь откроется только взаимодействием.
}

void AFR_ControlPanel::CancelRepair()
{
	if (ControlPanelState == EFR_ControlPanelState::Repairing)
	{
		GetWorldTimerManager().ClearTimer(RepairTimerHandle);
		ControlPanelState = EFR_ControlPanelState::ReadyForRepair;
	}
	RepairInstigator = nullptr;
}

bool AFR_ControlPanel::ResolveObjectiveId(FName SourceNodeId, FName& OutObjectiveId) const
{
	OutObjectiveId = NAME_None;

	if (SourceNodeId.IsNone()) return false;

	UWorld* World = GetWorld();
	if (!World) return false;

	const AFR_LevelGameMode* GameMode = World->GetAuthGameMode<AFR_LevelGameMode>();

	if (!GameMode) return false;
	if (GameMode->IsProceduralObjectiveGraphActive())
	{
		// В процедурном режиме отсутствие привязки запрещает действие.
		return ObjectiveSource && ObjectiveSource->FindObjectiveId(SourceNodeId, OutObjectiveId);
	}

	// В фиксированном тестовом графе NodeId совпадает с ObjectiveId.
	OutObjectiveId = SourceNodeId;
	return true;
}


