


#include "Core/Controller/FR_AIHunterController.h"
#include "Perception/AIPerceptionComponent.h"
#include "Core/Character/FR_CharacterRunner.h"
#include "Perception/AIPerceptionTypes.h"
#include "Core/GameMode/FR_LevelGameMode.h"
#include "Core/GameState/FR_GameState.h"
#include "World/Actor/FR_HiddenActor.h"


AFR_AIHunterController::AFR_AIHunterController()
{
	AI_Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AI_Perception"));
}

void AFR_AIHunterController::BeginPlay()
{
	Super::BeginPlay();

	AI_Perception->OnTargetPerceptionInfoUpdated.AddUniqueDynamic(this, &AFR_AIHunterController::OnTargetPerceptionUpdate);
}

void AFR_AIHunterController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	//Ранее в Blueprint здесь был Delay 0.3 sec и получаение игрока

	GetWorldTimerManager().SetTimer(TimerChaseHandle, this, &AFR_AIHunterController::CheckChase, TimerChase, true);
	GetWorldTimerManager().SetTimer(TimerChaseHandle, this, &AFR_AIHunterController::CheckPatrol, TimerPatrol, true);

	CheckChase();
}

void AFR_AIHunterController::CheckPatrol()
{
	if (!bCanSeeRunner && bHasLastKnownLocation && !bRunnerCaught && !bInvestigatingNoise && !bCheckingHigingSpot)
	{

		//тут актор должен патрилировать пространство, сейчас он в Blueprint просто выбирает рандомнуб позицию и идет к ней, нужно заменить на какое-то логичное патрулирование.
	}
}

void AFR_AIHunterController::CheckChase()
{
	CheckCapture();
	if (bRunnerCaught || !bCanSeeRunner) return;
	if (!IsValid(CurrentRunner)) return;

	LastKnownLocation = CurrentRunner->GetActorLocation();
	bHasLastKnownLocation = true;

	float Distance; // = GetDistanceTo(CurrentRunner); Нужно получить дистанцию видимого до раннера

	// if(Distance >= 50.f || GetMoveStatus() != EPathFollowingStatus::Idle) Тут должна быть проверка расстояния до раннера и проверка стоит ли сейчас охотник.

	MoveToActor(CurrentRunner,50.f);
}

void AFR_AIHunterController::RefreshRunnerSight()
{
	if (!IsValid(CurrentRunner)) return;
	TArray<AActor*> OutActors;// = AI_Perception->GetCurrentlyPerceivedActors();  не полный код тут, в Blueprint GetCurrentlyPerceivedActors() получал AISence Sight
	if ((OutActors.Contains(CurrentRunner)  || CurrentRunner->IsRunnerHidden()) == bCanSeeRunner) return;
	if (OutActors.Contains(CurrentRunner) || CurrentRunner->IsRunnerHidden())
	{
		bCanSeeRunner = true;
		LastKnownLocation = CurrentRunner->GetActorLocation();
		bHasLastKnownLocation = true;
		bInvestigatingNoise = false;
		bCheckingHigingSpot = false;
		SuspectedHidingSpot = nullptr;

		// Видит раннера и переходит к его преследованию
		CheckChase();

	}
	else
	{
		bCanSeeRunner = false;

		StopMovement();
		
		if () // Ттут было разделение видил ли охотник как игрок спрятался в шкаф
		{
			if (AFR_HiddenActor* HiddenActor = Cast<AFR_HiddenActor>(CurrentRunner->GetHiddenActor()))
			{
				SuspectedHidingSpot = HiddenActor;
			}
			bCheckingHigingSpot = true;
			bHasLastKnownLocation = false;
			// Движение к шкафу и осмотр его
		}
		else
		{
			if (bHasLastKnownLocation)
			{
				// Двжиние в последнию точку где видел игрока
			}
		}
	}
}

void AFR_AIHunterController::SearchLastKnowArea()
{
	// поиск последней точки
}

void AFR_AIHunterController::CheckCapture()
{
	UWorld* World = GetWorld();
	if (!World) return;

	AFR_LevelGameMode* GameMode = World->GetAuthGameMode<AFR_LevelGameMode>();
	if (!GameMode) return;

	AFR_GameState* FR_GameState = GetWorld()->GetGameState<AFR_GameState>();
	if (!FR_GameState) return;

	if (FR_GameState->GetMatchPhase() == EFR_MatchPhase::Won || FR_GameState->GetMatchPhase() == EFR_MatchPhase::Lost ||
		!IsValid(CurrentRunner) || !bCanSeeRunner || CurrentRunner->IsRunnerHidden() || bRunnerCaught) // Если матч закончен победой или поражением или нет текущего раннера или раннер в состоянии спрятан или раннер пойман.
	{
		return;
	}
	
	float Distance; // = GetDistanceTo(CurrentRunner); Нужно получить дистанцию видимого до раннера

	if (Distance >= 120.f) return;

	bRunnerCaught = true;
	StopMovement();
	GameMode->RequestLose();
}

void AFR_AIHunterController::OnTargetPerceptionUpdate(AActor* Actor, FAIStimulus Stimulus)
{
	if (AFR_CharacterRunner* TargetRunner = Cast<AFR_CharacterRunner>(Actor))
	{
		CurrentRunner = TargetRunner;

		RefreshRunnerSight();
	}
}
