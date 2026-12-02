


#include "Core/Controller/FR_AIHunterController.h"

#include "Core/Character/FR_CharacterRunner.h"
#include "Core/GameMode/FR_LevelGameMode.h"
#include "Core/GameState/FR_GameState.h"

#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"

#include "Navigation/PathFollowingComponent.h"

#include "TimerManager.h"


AFR_AIHunterController::AFR_AIHunterController()
{
	AI_Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AI_Perception"));
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));

	SightConfig->SightRadius = 1400.f;
	SightConfig->LoseSightRadius = 1550.f;
	SightConfig->PeripheralVisionAngleDegrees = 100.f;

	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	AI_Perception->ConfigureSense(*SightConfig);
	AI_Perception->SetDominantSense(SightConfig->GetSenseImplementation());
	SetPerceptionComponent(*AI_Perception);
}

void AFR_AIHunterController::BeginPlay()
{
	Super::BeginPlay();

	if (AI_Perception)
	{
		AI_Perception->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &AFR_AIHunterController::OnTargetPerceptionUpdated);
	}
}

void AFR_AIHunterController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AI_Perception)
	{
		AI_Perception->OnTargetPerceptionUpdated.RemoveDynamic(this, &AFR_AIHunterController::OnTargetPerceptionUpdated);
	}

	GetWorldTimerManager().ClearTimer(AIUpdateTimerHandle);
	GetWorldTimerManager().ClearTimer(SearchTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void AFR_AIHunterController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	CurrentRunner = nullptr;
	LastKnownLocation = FVector::ZeroVector;
	LastChaseRequestTargetLocation = FVector::ZeroVector;

	bCanSeeRunner = false;
	bHasLastKnownLocation = false;
	bHasChaseMoveRequest = false;

	SetAIState(EFR_HunterAIState::Patrol);
	GetWorldTimerManager().ClearTimer(SearchTimerHandle);
	GetWorldTimerManager().SetTimer(AIUpdateTimerHandle,this,&AFR_AIHunterController::UpdateAI,AIUpdateInterval,true,0.f);
}

void AFR_AIHunterController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!IsMatchActive()) return;

	AFR_CharacterRunner* Runner = Cast<AFR_CharacterRunner>(Actor);

	if (!Runner) return;

	const bool bSuccessfullySensed = Stimulus.WasSuccessfullySensed();
	const bool bVisibleRunner = bSuccessfullySensed && !Runner->IsRunnerHidden();

	if (bVisibleRunner)
	{
		CurrentRunner = Runner;
		bCanSeeRunner = true;
		bHasLastKnownLocation = true;
		LastKnownLocation = Runner->GetActorLocation();

		EnterChase();
		return;
	}

	// Потеря стимула другого беглеца не должна сбрасывать текущую цель.
	if (CurrentRunner.Get() != Runner) return;

	bCanSeeRunner = false;

	if (CurrentAIState == EFR_HunterAIState::Chase)
	{
		EnterSearch();
	}
}

void AFR_AIHunterController::UpdateAI()
{
	if (!IsMatchActive())
	{
		if (CurrentAIState != EFR_HunterAIState::Inactive)
		{
			StopMovement();
			SetAIState(EFR_HunterAIState::Inactive);
		}
		return;
	}

	switch (CurrentAIState)
	{
	case EFR_HunterAIState::Chase:
	{
		UpdateChase();
		break;
	}

	case EFR_HunterAIState::Search:
	{
		UpdateSearch();
		break;
	}

	case EFR_HunterAIState::Patrol:
	case EFR_HunterAIState::InspectHidingSpot:
	case EFR_HunterAIState::Inactive:
	default:
	{
		break;
	}
	}
}

void AFR_AIHunterController::EnterChase()
{
	if (!CurrentRunner.IsValid())
	{
		EnterPatrol();
		return;
	}

	GetWorldTimerManager().ClearTimer(SearchTimerHandle);

	if (CurrentAIState != EFR_HunterAIState::Chase)
	{
		bHasChaseMoveRequest = false;
		SetAIState(EFR_HunterAIState::Chase);
	}
}

void AFR_AIHunterController::UpdateChase()
{
	AFR_CharacterRunner* Runner = CurrentRunner.Get();
	APawn* HunterPawn = GetPawn();

	if (!IsValid(Runner) || !HunterPawn)
	{
		EnterPatrol();
		return;
	}

	if (!bCanSeeRunner || Runner->IsRunnerHidden())
	{
		bCanSeeRunner = false;
		EnterSearch();
		return;
	}

	LastKnownLocation = Runner->GetActorLocation();
	bHasLastKnownLocation = true;

	if (TryCaptureRunner()) return;
	const FVector RunnerLocation = Runner->GetActorLocation();

	const bool bTargetMovedEnough =FVector::DistSquared2D(LastChaseRequestTargetLocation,RunnerLocation) >= FMath::Square(ChaseRepathDistance);
	const bool bShouldRequestMove =!bHasChaseMoveRequest ||GetMoveStatus() == EPathFollowingStatus::Idle ||bTargetMovedEnough;

	if (!bShouldRequestMove) return;

	const EPathFollowingRequestResult::Type MoveResult =MoveToActor(Runner,ChaseAcceptanceRadius);

	if (MoveResult == EPathFollowingRequestResult::Failed)
	{
		bHasChaseMoveRequest = false;
		return;
	}

	bHasChaseMoveRequest = true;
	LastChaseRequestTargetLocation = RunnerLocation;
}

void AFR_AIHunterController::EnterSearch()
{
	bHasChaseMoveRequest = false;
	GetWorldTimerManager().ClearTimer(SearchTimerHandle);

	if (!bHasLastKnownLocation)
	{
		EnterPatrol();
		return;
	}

	SetAIState(EFR_HunterAIState::Search);
	MoveToLocation(LastKnownLocation,SearchAcceptanceRadius);
}

void AFR_AIHunterController::UpdateSearch()
{
	AFR_CharacterRunner* Runner = CurrentRunner.Get();

	if (IsValid(Runner) &&bCanSeeRunner &&!Runner->IsRunnerHidden())
	{
		EnterChase();
		return;
	}

	if (GetMoveStatus() != EPathFollowingStatus::Idle) return;
	if (GetWorldTimerManager().IsTimerActive(SearchTimerHandle)) return;

	GetWorldTimerManager().SetTimer(SearchTimerHandle,this,&AFR_AIHunterController::FinishSearch,SearchDuration,false);
}

void AFR_AIHunterController::FinishSearch()
{
	if (CurrentAIState != EFR_HunterAIState::Search) return;
	EnterPatrol();
}

void AFR_AIHunterController::EnterPatrol()
{
	GetWorldTimerManager().ClearTimer(SearchTimerHandle);
	StopMovement();

	CurrentRunner = nullptr;
	bCanSeeRunner = false;
	bHasLastKnownLocation = false;
	bHasChaseMoveRequest = false;

	SetAIState(EFR_HunterAIState::Patrol);
}

bool AFR_AIHunterController::TryCaptureRunner()
{
	AFR_CharacterRunner* Runner = CurrentRunner.Get();
	APawn* HunterPawn = GetPawn();
	if (!IsValid(Runner) ||!HunterPawn ||CurrentAIState != EFR_HunterAIState::Chase ||!bCanSeeRunner ||Runner->IsRunnerHidden() ||!IsMatchActive()) return false;

	const float Distance = HunterPawn->GetDistanceTo(Runner);
	if (Distance > CaptureDistance) return false;
	
	UWorld* World = GetWorld();
	if (!World) return false;

	AFR_LevelGameMode* FRGameMode =World->GetAuthGameMode<AFR_LevelGameMode>();
	if (!FRGameMode) return false;

	bHasChaseMoveRequest = false;

	StopMovement();
	SetAIState(EFR_HunterAIState::Inactive);

	FRGameMode->RequestLose();

	return true;
}

bool AFR_AIHunterController::IsMatchActive() const
{
	UWorld* World = GetWorld();
	if (!World) return false;

	const AFR_GameState* FRGameState = World->GetGameState<AFR_GameState>();
	if (!FRGameState) return false;

	const EFR_MatchPhase CurrentPhase = FRGameState->GetMatchPhase();
	return CurrentPhase == EFR_MatchPhase::Playing || CurrentPhase == EFR_MatchPhase::EscapeAvailable;
}

void AFR_AIHunterController::SetAIState(EFR_HunterAIState NewState)
{
	if (CurrentAIState == NewState) return;
	CurrentAIState = NewState;

	UE_LOG(LogTemp,Display,TEXT("Hunter AI state changed: %d"),static_cast<int32>(CurrentAIState));
}
