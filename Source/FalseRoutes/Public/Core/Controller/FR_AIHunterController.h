

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "FR_AIHunterController.generated.h"

class AFR_CharacterRunner;
class AFR_HiddenActor;

struct FAIStimulus;

/**
 * 
 */
UCLASS()
class FALSEROUTES_API AFR_AIHunterController : public AAIController
{
	GENERATED_BODY()
public:

	AFR_AIHunterController();

protected:

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI Settings") TObjectPtr<UAIPerceptionComponent> AI_Perception;

private:

	void CheckPatrol();
	void CheckChase();
	void RefreshRunnerSight();
	void SearchLastKnowArea();
	void CheckCapture();

	UFUNCTION() void OnTargetPerceptionUpdate(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(EditAnywhere, Category = "AI Settings", meta = (ClampMin = "0.1")) float TimerChase = 0.2f;
	UPROPERTY(EditAnywhere, Category = "AI Settings", meta = (ClampMin = "0.1")) float TimerPatrol = 0.2f;

	AFR_CharacterRunner* CurrentRunner = nullptr;
	AFR_HiddenActor* SuspectedHidingSpot = nullptr;
	
	bool bCanSeeRunner = false;
	bool bHasLastKnownLocation = false;
	bool bInvestigatingNoise = false;
	bool bCheckingHigingSpot = false;
	bool bRunnerCaught = false;
	FVector LastKnownLocation = FVector::ZeroVector;

	FTimerHandle TimerChaseHandle;
	FTimerHandle TImerPatrolHandle;

};
