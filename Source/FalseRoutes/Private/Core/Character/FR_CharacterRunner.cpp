


#include "Core/Character/FR_CharacterRunner.h"
#include "Core/GameState/FR_GameState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "World/Actor/FR_HiddenActor.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Core/Character/FR_CharacterHunter.h"
#include "Core/Components/FR_NoiseEmitterComponent.h"
#include "Perception/AISense_Hearing.h"

#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"

AFR_CharacterRunner::AFR_CharacterRunner()
{
	PerceptionStimuliSource =CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("PerceptionStimuliSource"));
	PerceptionStimuliSource->bAutoRegister = true;
	PerceptionStimuliSource->RegisterForSense(UAISense_Sight::StaticClass());

	PerceptionStimuliSource->RegisterForSense(UAISense_Hearing::StaticClass());
	NoiseEmitter = CreateDefaultSubobject<UFR_NoiseEmitterComponent>(TEXT("NoiseEmitter"));
}

bool AFR_CharacterRunner::CanFollowCursor() const
{
	return Super::CanFollowCursor();
}

bool AFR_CharacterRunner::IsPerceivableByOthers() const
{
	return !bHidden;
}

void AFR_CharacterRunner::EnterHiding(AFR_HiddenActor* HiddenSpot, FVector HidePointLocation)
{
	if (!HiddenSpot || bHidden) return;
	
	UWorld* World = GetWorld();
	if (!World) return;

	AFR_GameState* FRGameState = World->GetGameState<AFR_GameState>();
	if (!FRGameState) return;

	const EFR_MatchPhase CurrentPhase = FRGameState->GetMatchPhase();

	const bool bMatchActive = CurrentPhase == EFR_MatchPhase::Playing || CurrentPhase == EFR_MatchPhase::EscapeAvailable;

	if (!bMatchActive) return;

	bHidden = true;
	bSprintNoiseActive = false;

	if (NoiseEmitter)
	{
		NoiseEmitter->StopLoopingNoise();
	}

	CurrentHiddenSpot = HiddenSpot;

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SetActorLocation(HidePointLocation);
	SetActorRotation(HiddenSpot->GetForwardRotation());

	SetMovementState(EFR_MovementState::Walking);
	GetMesh()->SetVisibility(false);

	if (PerceptionStimuliSource)
	{
		PerceptionStimuliSource->UnregisterFromSense(UAISense_Sight::StaticClass());
	}
}

void AFR_CharacterRunner::ExitHiding(FVector ExitPointLocation)
{
	if (!bHidden) return;

	UWorld* World = GetWorld();
	if (!World) return;


	AFR_GameState* FRGameState = World->GetGameState<AFR_GameState>();
	if (!FRGameState) return;

	const EFR_MatchPhase CurrentPhase = FRGameState->GetMatchPhase();
	const bool bMatchActive = CurrentPhase == EFR_MatchPhase::Playing ||CurrentPhase == EFR_MatchPhase::EscapeAvailable;
	if (!bMatchActive) return;

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);
	TArray<AActor*> OutActors;

	const bool bExitBlocked = UKismetSystemLibrary::SphereOverlapActors(this,ExitPointLocation,50.f,ObjectTypes,nullptr,ActorsToIgnore,OutActors);

	if (bExitBlocked) return;

	bHidden = false;
	SetActorLocation(ExitPointLocation);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(EMovementMode::MOVE_Walking);
	GetMesh()->SetVisibility(true);

	CurrentHiddenSpot = nullptr;

	if (PerceptionStimuliSource)
	{
		PerceptionStimuliSource->RegisterForSense(UAISense_Sight::StaticClass());
	}
}

void AFR_CharacterRunner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// В сетевой игре событие должен создавать только сервер.
	if (!HasAuthority() || !NoiseEmitter) return;

	const bool bIsSprinting = GetMovementState() == EFR_MovementState::Sprinting;
	const bool bIsMoving = GetVelocity().Size2D() > 25.f;
	const bool bShouldEmitNoise = bIsSprinting && bIsMoving && !IsRunnerHidden();

	if (bShouldEmitNoise)
	{
		if (!bSprintNoiseActive)
		{
			bSprintNoiseActive = true;
			NoiseEmitter->StartLoopingNoise(SprintNoiseRadius,SprintNoiseInterval,FName(TEXT("Runner.Footstep")));
		}
		return;
	}

	if (bSprintNoiseActive)
	{
		bSprintNoiseActive = false;
		NoiseEmitter->StopLoopingNoise();
	}
}
