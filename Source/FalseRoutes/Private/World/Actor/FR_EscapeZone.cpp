


#include "World/Actor/FR_EscapeZone.h"
#include "Components/BoxComponent.h"
#include "Core/Character/FR_CharacterRunner.h"
#include "Core/GameMode/FR_LevelGameMode.h"
#include "Core/GameState/FR_GameState.h"
#include "Core/Components/FR_ObjectiveSourceComponent.h"


AFR_EscapeZone::AFR_EscapeZone()
{

	PrimaryActorTick.bCanEverTick = false;

	EscapeBox = CreateDefaultSubobject<UBoxComponent>(TEXT("EscapeBox"));
	RootComponent = EscapeBox;

	ObjectiveSource = CreateDefaultSubobject<UFR_ObjectiveSourceComponent>(TEXT("ObjectiveSource"));

}


void AFR_EscapeZone::BeginPlay()
{
	Super::BeginPlay();
	
	if (EscapeBox)
	{
		EscapeBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &AFR_EscapeZone::HandleActorBeginOverlap);
	}

}

void AFR_EscapeZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EscapeBox)
	{
		EscapeBox->OnComponentBeginOverlap.RemoveDynamic(this, &AFR_EscapeZone::HandleActorBeginOverlap);
	}

	Super::EndPlay(EndPlayReason);
}

void AFR_EscapeZone::HandleActorBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!TryEscape(OtherActor)) return;
	if(bTriggerOnce) bHasTriggered = true;
}

bool AFR_EscapeZone::TryEscape(AActor* Actor)
{
	AFR_CharacterRunner* Runner = Cast<AFR_CharacterRunner>(Actor);
	
	if (!IsValid(Runner)) return false;
	if (!Runner->IsPlayerControlled()) return false;
	if (bHasTriggered) return false;
	if (!ObjectiveSource) return false;
	if (SourceNodeId.IsNone()) return false;
	
	UWorld* World = GetWorld();
	if (!World) return false;

	AFR_LevelGameMode* GameMode = World->GetAuthGameMode<AFR_LevelGameMode>();
	if (!GameMode) return false;
	
	AFR_GameState* FR_GameState = GetWorld()->GetGameState<AFR_GameState>();

	if (!FR_GameState) return false;
	if (FR_GameState->GetMatchPhase() != EFR_MatchPhase::EscapeAvailable) return false;


	FName RuntimeObjectiveId;
	const bool bHasBinding = ObjectiveSource->FindObjectiveId(SourceNodeId, RuntimeObjectiveId);

	if (!bHasBinding)
	{
		UE_LOG(LogTemp, Verbose, TEXT("Objective trigger has no binding. Actor=%s | Node=%s | SourceSlot=%s"),
			*GetName(),
			*SourceNodeId.ToString(),
			*ObjectiveSource->GetSourceSlot().ToString());
		return false;
	}

	if (!GameMode->TryCompletedObjective(RuntimeObjectiveId, Runner)) return false;

	return true;
}




