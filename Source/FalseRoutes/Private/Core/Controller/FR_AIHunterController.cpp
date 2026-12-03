


#include "Core/Controller/FR_AIHunterController.h"

#include "Core/Character/FR_CharacterRunner.h"
#include "Core/GameMode/FR_LevelGameMode.h"
#include "Core/GameState/FR_GameState.h"

#include "Core/Character/FR_CharacterHunter.h"
#include "World/Actor/FR_PatrolPoint.h"

#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"
#include "World/Actor/FR_HiddenActor.h"
#include "NavigationSystem.h"
#include "Perception/AISense.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Hearing.h"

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

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));

	HearingConfig->HearingRange = 1800.f;

	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

	AI_Perception->ConfigureSense(*SightConfig);
	AI_Perception->ConfigureSense(*HearingConfig);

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
	GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
	GetWorldTimerManager().ClearTimer(HidingSpotInspectTimerHandle);
	ClearNoiseInvestigation();

	Super::EndPlay(EndPlayReason);
}

void AFR_AIHunterController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	Super::OnMoveCompleted(RequestID, Result);

	if (CurrentAIState == EFR_HunterAIState::Patrol)
	{
		if (Result.IsSuccess())
		{
			StartPatrolWait();
		}
		else
		{
			UE_LOG(LogTemp,Warning,TEXT("Patrol movement failed or was interrupted."));
		}
		return;
	}

	if (CurrentAIState == EFR_HunterAIState::InspectHidingSpot)
	{
		// Игнорируем завершение старого Chase/Patrol/Search-движения.
		if (!bInspectMoveRequestActive || RequestID != InspectMoveRequestID)
		{
			UE_LOG(LogTemp,Verbose,TEXT("Ignored unrelated movement completion during inspection."));
			return;
		}

		bInspectMoveRequestActive = false;

		if (Result.IsSuccess())
		{
			bHidingSpotReached = true;
			StartHidingSpotInspectWait();
		}
		else
		{
			bHidingSpotReached = false;
			UE_LOG(LogTemp,Warning,TEXT("Inspection movement failed."));
			FinishHidingSpotInspection();
		}
	}

	if (CurrentAIState == EFR_HunterAIState::InvestigateNoise)
	{
		if (!bNoiseMoveRequestActive || RequestID != NoiseMoveRequestID) return;

		bNoiseMoveRequestActive = false;

		if (Result.IsSuccess())
		{
			StartNoiseInvestigationWait();
		}
		else
		{
			FinishNoiseInvestigation();
		}
	}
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

	if (AFR_CharacterHunter* Hunter = Cast<AFR_CharacterHunter>(InPawn))
	{
		CurrentPatrolPoint = Hunter->GetInitialPatrolPoint();
	}
	else
	{
		CurrentPatrolPoint = nullptr;
	}

	GetWorldTimerManager().ClearTimer(SearchTimerHandle);
	GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
	GetWorldTimerManager().ClearTimer(HidingSpotInspectTimerHandle);

	EnterPatrol();

	GetWorldTimerManager().SetTimer(AIUpdateTimerHandle,this,&AFR_AIHunterController::UpdateAI,AIUpdateInterval,true,0.f);
}

void AFR_AIHunterController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Actor || !IsMatchActive()) return;
	const FAISenseID SightSenseID = UAISense::GetSenseID(UAISense_Sight::StaticClass());
	const FAISenseID HearingSenseID = UAISense::GetSenseID(UAISense_Hearing::StaticClass());

	if (Stimulus.Type == SightSenseID)
	{
		HandleSightStimulus(Actor, Stimulus);
		return;
	}

	if (Stimulus.Type == HearingSenseID)
	{
		HandleHearingStimulus(Actor, Stimulus);
	}
}

void AFR_AIHunterController::HandleSightStimulus(AActor* Actor, FAIStimulus Stimulus)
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

	// Сохраняем прежнее состояние до сброса видимости.
	const bool bWasRunnerVisible = bCanSeeRunner;
	const bool bWasChasing = CurrentAIState == EFR_HunterAIState::Chase;

	bCanSeeRunner = false;

	AFR_HiddenActor* HiddenSpot = Cast<AFR_HiddenActor>(Runner->GetHiddenActor());
	const bool bSawRunnerEnterHiding = bWasRunnerVisible && bWasChasing &&Runner->IsRunnerHidden() && HiddenSpot != nullptr;

	if (bSawRunnerEnterHiding)
	{
		SuspectedHidingSpot = HiddenSpot;
		LastKnownLocation = HiddenSpot->GetInspectionLocation();
		bHasLastKnownLocation = true;

		EnterInspectHidingSpot();
		return;
	}

	if (CurrentAIState == EFR_HunterAIState::Chase)
	{
		EnterSearch();
	}
}


void AFR_AIHunterController::HandleHearingStimulus(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Stimulus.WasSuccessfullySensed()) return;

	// Hunter не реагирует на собственный шум.
	if (Actor && Actor == GetPawn()) return;

	// Зрительная погоня и осмотр укрытия имеют приоритет.
	if (CurrentAIState == EFR_HunterAIState::Chase || CurrentAIState == EFR_HunterAIState::InspectHidingSpot || CurrentAIState == EFR_HunterAIState::Inactive) return;

	UWorld* World = GetWorld();
	if (!World) return;

	UE_LOG(LogTemp,Display,TEXT("Hearing stimulus: Actor=%s | Tag=%s | Location=%s"),*GetNameSafe(Actor),*Stimulus.Tag.ToString(),*Stimulus.StimulusLocation.ToString());

	if (CurrentAIState == EFR_HunterAIState::InvestigateNoise)
	{
		// Во время осмотра места шума новые события игнорируем.
		if (GetWorldTimerManager().IsTimerActive(NoiseInvestigationTimerHandle)) return;
		const bool bSameNoiseArea =FVector::DistSquared2D(InvestigatedNoiseLocation,Stimulus.StimulusLocation) <= FMath::Square(NoiseRepathDistance);

		if (bSameNoiseArea) return;

		const double CurrentTime = World->GetTimeSeconds();
		const bool bRepathTooSoon = CurrentTime - LastNoiseInvestigationTime < NoiseRepathInterval;

		if (bRepathTooSoon) return;
	}

	EnterNoiseInvestigation(Stimulus.StimulusLocation);
}

void AFR_AIHunterController::UpdateAI()
{
	if (!IsMatchActive())
	{
		if (CurrentAIState != EFR_HunterAIState::Inactive)
		{
			GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
			GetWorldTimerManager().ClearTimer(HidingSpotInspectTimerHandle);
			StopMovement();
			SetAIState(EFR_HunterAIState::Inactive);
		}
		return;
	}

	switch (CurrentAIState)
	{
	case EFR_HunterAIState::Patrol:
	{
		UpdatePatrol();
		break;
	}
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

	case EFR_HunterAIState::InspectHidingSpot:
	{
		UpdateInspectHidingSpot();
		break;
	}
	case EFR_HunterAIState::InvestigateNoise:
	{
		UpdateNoiseInvestigation();
		break;
	}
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
	GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
	ClearNoiseInvestigation();
	ClearHidingSpotInspection();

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
	GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
	ClearNoiseInvestigation();
	ClearHidingSpotInspection();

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
	GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
	ClearNoiseInvestigation();
	ClearHidingSpotInspection();

	StopMovement();

	CurrentRunner = nullptr;
	bCanSeeRunner = false;
	bHasLastKnownLocation = false;
	bHasChaseMoveRequest = false;

	SetAIState(EFR_HunterAIState::Patrol);
	MoveToCurrentPatrolPoint();
}

void AFR_AIHunterController::UpdatePatrol()
{
	AFR_PatrolPoint* PatrolPoint = CurrentPatrolPoint.Get();
	APawn* HunterPawn = GetPawn();

	if (!PatrolPoint || !HunterPawn) return;
	if (GetWorldTimerManager().IsTimerActive(PatrolWaitTimerHandle)) return;
	if (GetMoveStatus() != EPathFollowingStatus::Idle) return;

	MoveToCurrentPatrolPoint();
}

void AFR_AIHunterController::MoveToCurrentPatrolPoint()
{
	if (CurrentAIState != EFR_HunterAIState::Patrol) return;

	AFR_PatrolPoint* PatrolPoint = CurrentPatrolPoint.Get();

	if (!PatrolPoint)
	{
		UE_LOG(LogTemp,Warning,TEXT("Hunter has no patrol point. Patrol is idle."));
		return;
	}

	const EPathFollowingRequestResult::Type MoveResult = MoveToActor(PatrolPoint, PatrolAcceptanceRadius);

	if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		StartPatrolWait();
		return;
	}

	if (MoveResult == EPathFollowingRequestResult::Failed)
	{
		UE_LOG(LogTemp,Warning,TEXT("Failed to move to patrol point: %s"),*PatrolPoint->GetName());
	}
}

void AFR_AIHunterController::StartPatrolWait()
{
	if (CurrentAIState != EFR_HunterAIState::Patrol) return;

	AFR_PatrolPoint* PatrolPoint = CurrentPatrolPoint.Get();
	if (!PatrolPoint) return;

	if (GetWorldTimerManager().IsTimerActive(PatrolWaitTimerHandle)) return;
	const float WaitDuration = FMath::Max(0.f,PatrolPoint->GetWaitDuration());

	if (WaitDuration <= KINDA_SMALL_NUMBER)
	{
		FinishPatrolWait();
		return;
	}
	GetWorldTimerManager().SetTimer(PatrolWaitTimerHandle,this,&AFR_AIHunterController::FinishPatrolWait,WaitDuration,false);
}

void AFR_AIHunterController::FinishPatrolWait()
{
	if (CurrentAIState != EFR_HunterAIState::Patrol) return;
	AdvancePatrolPoint();
}

void AFR_AIHunterController::AdvancePatrolPoint()
{
	AFR_PatrolPoint* CompletedPoint = CurrentPatrolPoint.Get();
	if (!CompletedPoint) return;

	CurrentPatrolPoint = CompletedPoint->GetNextPatrolPoint();

	if (!CurrentPatrolPoint.IsValid())
	{
		UE_LOG(LogTemp,Display,TEXT("Hunter patrol route finished."));
		return;
	}

	MoveToCurrentPatrolPoint();
}

void AFR_AIHunterController::EnterInspectHidingSpot()
{
	AFR_CharacterRunner* Runner = CurrentRunner.Get();
	AFR_HiddenActor* HiddenSpot = SuspectedHidingSpot.Get();

	if (!IsValid(Runner) || !IsValid(HiddenSpot) || !Runner->IsRunnerHidden() || Runner->GetHiddenActor() != HiddenSpot)
	{
		EnterSearch();
		return;
	}

	UWorld* World = GetWorld();
	if (!World) return;

	GetWorldTimerManager().ClearTimer(SearchTimerHandle);
	GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
	GetWorldTimerManager().ClearTimer(HidingSpotInspectTimerHandle);

	ClearNoiseInvestigation();

	bCanSeeRunner = false;
	bHasChaseMoveRequest = false;
	bHidingSpotReached = false;

	const FVector InspectionLocation = HiddenSpot->GetInspectionLocation();
	UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);

	if (!NavigationSystem)
	{
		UE_LOG(LogTemp,Warning,TEXT("Cannot inspect hiding spot: NavigationSystem is missing."));
		LastKnownLocation = InspectionLocation;
		bHasLastKnownLocation = true;
		EnterSearch();
		return;
	}

	FNavLocation ProjectedInspectionLocation;
	const bool bProjected =NavigationSystem->ProjectPointToNavigation(InspectionLocation,ProjectedInspectionLocation,FVector(300.f, 300.f, 500.f));

	UE_LOG(LogTemp,Display,TEXT("Inspect spot: %s | Original=%s | Projected=%s | Success=%d"),*HiddenSpot->GetName(),*InspectionLocation.ToString(),*ProjectedInspectionLocation.Location.ToString(),bProjected ? 1 : 0);
	if (!bProjected)
	{
		UE_LOG(LogTemp,Warning,TEXT("Inspection point is too far from NavMesh: %s"),*HiddenSpot->GetName());
		LastKnownLocation = InspectionLocation;
		bHasLastKnownLocation = true;
		EnterSearch();
		return;
	}

	LastKnownLocation = ProjectedInspectionLocation.Location;
	bHasLastKnownLocation = true;

	SetAIState(EFR_HunterAIState::InspectHidingSpot);

	bInspectMoveRequestActive = false;

	const EPathFollowingRequestResult::Type MoveResult = MoveToLocation(LastKnownLocation, HidingSpotAcceptanceRadius);

	UE_LOG(LogTemp,Display,TEXT("Inspect MoveToLocation result: %d | Destination=%s"),static_cast<int32>(MoveResult),*LastKnownLocation.ToString());

	if (MoveResult == EPathFollowingRequestResult::RequestSuccessful)
	{
		InspectMoveRequestID = GetCurrentMoveRequestID();
		bInspectMoveRequestActive = true;
		return;
	}

	if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		bHidingSpotReached = true;
		StartHidingSpotInspectWait();
		return;
	}

	if (MoveResult == EPathFollowingRequestResult::Failed)
	{
		UE_LOG(LogTemp,Warning,TEXT("Failed to start hiding spot inspection."));
		FinishHidingSpotInspection();
	}
}

void AFR_AIHunterController::UpdateInspectHidingSpot()
{
	AFR_CharacterRunner* Runner = CurrentRunner.Get();

	if (!IsValid(Runner) ||!SuspectedHidingSpot.IsValid())
	{
		FinishHidingSpotInspection();
		return;
	}

	if (bCanSeeRunner && !Runner->IsRunnerHidden())
	{
		EnterChase();
		return;
	}

	// Если движение уже завершено, но его callback не относится
	// к сохранённому RequestID, не оставляем состояние зависшим.
	const bool bMovementStopped =bInspectMoveRequestActive &&GetMoveStatus() == EPathFollowingStatus::Idle &&!bHidingSpotReached &&!GetWorldTimerManager().IsTimerActive(HidingSpotInspectTimerHandle);

	if (bMovementStopped)
	{
		bInspectMoveRequestActive = false;
		FinishHidingSpotInspection();
	}
}

void AFR_AIHunterController::StartHidingSpotInspectWait()
{
	if (CurrentAIState != EFR_HunterAIState::InspectHidingSpot || !bHidingSpotReached || !SuspectedHidingSpot.IsValid()) return;
	if (GetWorldTimerManager().IsTimerActive(HidingSpotInspectTimerHandle)) return;

	const float InspectDuration = FMath::Max(0.f,HidingSpotInspectDuration);

	if (InspectDuration <= KINDA_SMALL_NUMBER)
	{
		FinishHidingSpotInspection();
		return;
	}
	GetWorldTimerManager().SetTimer(HidingSpotInspectTimerHandle,this,&AFR_AIHunterController::FinishHidingSpotInspection,InspectDuration,false);
}

void AFR_AIHunterController::FinishHidingSpotInspection()
{
	if (CurrentAIState != EFR_HunterAIState::InspectHidingSpot) return;

	GetWorldTimerManager().ClearTimer(HidingSpotInspectTimerHandle);

	// Захват возможен только после успешного подхода к укрытию.
	if (TryCaptureHiddenRunner()) return;
	if (SuspectedHidingSpot.IsValid())
	{
		LastKnownLocation = SuspectedHidingSpot->GetInspectionLocation();
		bHasLastKnownLocation = true;
	}

	ClearHidingSpotInspection();
	bCanSeeRunner = false;
	EnterSearch();
}

bool AFR_AIHunterController::TryCaptureHiddenRunner()
{
	AFR_CharacterRunner* Runner = CurrentRunner.Get();
	AFR_HiddenActor* HiddenSpot = SuspectedHidingSpot.Get();
	APawn* HunterPawn = GetPawn();

	if (!IsValid(Runner) || !IsValid(HiddenSpot) ||
		!HunterPawn || CurrentAIState != EFR_HunterAIState::InspectHidingSpot ||
		!bHidingSpotReached || !Runner->IsRunnerHidden() ||
		Runner->GetHiddenActor() != HiddenSpot || !IsMatchActive())
	{
		return false;
	}

	const float DistanceToInspectionPoint = FVector::Dist2D(HunterPawn->GetActorLocation(),HiddenSpot->GetInspectionLocation());

	// Дополнительная защита от дистанционного захвата.
	const float MaxCaptureDistance = HidingSpotAcceptanceRadius + CaptureDistance;
	if (DistanceToInspectionPoint > MaxCaptureDistance) return false;

	return CaptureCurrentRunner();
}

bool AFR_AIHunterController::CaptureCurrentRunner()
{
	if (!CurrentRunner.IsValid() || !IsMatchActive()) return false;
	
	UWorld* World = GetWorld();
	if (!World) return false;

	AFR_LevelGameMode* FRGameMode = World->GetAuthGameMode<AFR_LevelGameMode>();
	if (!FRGameMode) return false;

	bHasChaseMoveRequest = false;

	GetWorldTimerManager().ClearTimer(SearchTimerHandle);
	GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
	ClearNoiseInvestigation();
	ClearHidingSpotInspection();

	StopMovement();
	SetAIState(EFR_HunterAIState::Inactive);

	FRGameMode->RequestLose();

	return true;
}

void AFR_AIHunterController::ClearHidingSpotInspection()
{
	GetWorldTimerManager().ClearTimer(HidingSpotInspectTimerHandle);
	SuspectedHidingSpot = nullptr;
	bHidingSpotReached = false;
	bInspectMoveRequestActive = false;
}

void AFR_AIHunterController::EnterNoiseInvestigation(FVector NoiseLocation)
{
	UWorld* World = GetWorld();
	if (!World) return;

	UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);

	if (!NavigationSystem) return;
	FNavLocation ProjectedNoiseLocation;

	const bool bProjected = NavigationSystem->ProjectPointToNavigation(NoiseLocation,ProjectedNoiseLocation,FVector(400.f, 400.f, 500.f));

	if (!bProjected)
	{
		UE_LOG(LogTemp,Warning,TEXT("Noise location is too far from NavMesh: %s"),*NoiseLocation.ToString());
		return;
	}

	GetWorldTimerManager().ClearTimer(SearchTimerHandle);
	GetWorldTimerManager().ClearTimer(PatrolWaitTimerHandle);
	ClearNoiseInvestigation();

	InvestigatedNoiseLocation = ProjectedNoiseLocation.Location;
	LastNoiseInvestigationTime = World->GetTimeSeconds();

	SetAIState(EFR_HunterAIState::InvestigateNoise);

	const EPathFollowingRequestResult::Type MoveResult = MoveToLocation(InvestigatedNoiseLocation,NoiseAcceptanceRadius);

	UE_LOG(LogTemp,Display,TEXT("Noise investigation: %s | MoveResult=%d"),*InvestigatedNoiseLocation.ToString(),static_cast<int32>(MoveResult));

	if (MoveResult == EPathFollowingRequestResult::RequestSuccessful)
	{
		NoiseMoveRequestID = GetCurrentMoveRequestID();
		bNoiseMoveRequestActive = true;
		return;
	}

	if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		StartNoiseInvestigationWait();
		return;
	}

	FinishNoiseInvestigation();
}

void AFR_AIHunterController::UpdateNoiseInvestigation()
{
	const bool bMovementStopped =bNoiseMoveRequestActive &&GetMoveStatus() == EPathFollowingStatus::Idle &&!GetWorldTimerManager().IsTimerActive(NoiseInvestigationTimerHandle);
	if (bMovementStopped)
	{
		bNoiseMoveRequestActive = false;
		FinishNoiseInvestigation();
	}
}

void AFR_AIHunterController::StartNoiseInvestigationWait()
{
	if (CurrentAIState != EFR_HunterAIState::InvestigateNoise) return;
	if (GetWorldTimerManager().IsTimerActive(NoiseInvestigationTimerHandle)) return;

	const float WaitDuration = FMath::Max(0.f,NoiseInvestigationDuration);

	if (WaitDuration <= KINDA_SMALL_NUMBER)
	{
		FinishNoiseInvestigation();
		return;
	}

	GetWorldTimerManager().SetTimer(NoiseInvestigationTimerHandle,this,&AFR_AIHunterController::FinishNoiseInvestigation,WaitDuration,false);
}

void AFR_AIHunterController::FinishNoiseInvestigation()
{
	if (CurrentAIState != EFR_HunterAIState::InvestigateNoise) return;
	ClearNoiseInvestigation();
	EnterPatrol();
}

void AFR_AIHunterController::ClearNoiseInvestigation()
{
	GetWorldTimerManager().ClearTimer(NoiseInvestigationTimerHandle);
	bNoiseMoveRequestActive = false;
}

bool AFR_AIHunterController::TryCaptureRunner()
{
	AFR_CharacterRunner* Runner = CurrentRunner.Get();
	APawn* HunterPawn = GetPawn();

	if (!IsValid(Runner) || !HunterPawn || CurrentAIState != EFR_HunterAIState::Chase || !bCanSeeRunner || Runner->IsRunnerHidden() || !IsMatchActive()) return false;

	const float Distance = HunterPawn->GetDistanceTo(Runner);
	if (Distance > CaptureDistance) return false;

	return CaptureCurrentRunner();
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
