

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "FR_AIHunterController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;
class AFR_CharacterRunner;
class AFR_PatrolPoint;
class AFR_HiddenActor;

struct FAIStimulus;

UENUM()
enum class EFR_HunterAIState : uint8
{
	Patrol,
	Chase,
	Search,
	InspectHidingSpot,
	InvestigateNoise,
	Inactive
};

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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnMoveCompleted(FAIRequestID RequestID,const FPathFollowingResult& Result) override;
	virtual void OnPossess(APawn* InPawn) override;

private:


	UFUNCTION() void OnTargetPerceptionUpdated(AActor* Actor,FAIStimulus Stimulus);

	void HandleSightStimulus(AActor* Actor, FAIStimulus Stimulus);
	void HandleHearingStimulus(AActor* Actor,FAIStimulus Stimulus);

	void UpdateAI();
	void EnterChase();
	void UpdateChase();

	void EnterSearch();
	void UpdateSearch();
	void FinishSearch();

	void EnterPatrol();
	void UpdatePatrol();
	void MoveToCurrentPatrolPoint();
	void StartPatrolWait();
	void FinishPatrolWait();
	void AdvancePatrolPoint();

	void EnterInspectHidingSpot();
	void UpdateInspectHidingSpot();
	void StartHidingSpotInspectWait();
	void FinishHidingSpotInspection();

	bool TryCaptureHiddenRunner();
	bool CaptureCurrentRunner();

	void ClearHidingSpotInspection();

	void EnterNoiseInvestigation(FVector NoiseLocation);
	void UpdateNoiseInvestigation();
	void StartNoiseInvestigationWait();
	void FinishNoiseInvestigation();
	void ClearNoiseInvestigation();

	bool TryCaptureRunner();
	bool IsMatchActive() const;

	void SetAIState(EFR_HunterAIState NewState);

	UPROPERTY(VisibleAnywhere, Category = "AI|Perception") TObjectPtr<UAIPerceptionComponent> AI_Perception;
	UPROPERTY() TObjectPtr<UAISenseConfig_Sight> SightConfig;
	UPROPERTY() TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	UPROPERTY(EditDefaultsOnly, Category = "AI|Update", meta = (ClampMin = "0.05")) float AIUpdateInterval = 0.2f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|Chase") float CaptureDistance = 120.f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|Chase") float ChaseAcceptanceRadius = 80.f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|Chase") float ChaseRepathDistance = 80.f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|Search") float SearchAcceptanceRadius = 80.f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|Search") float SearchDuration = 2.f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|Patrol") float PatrolAcceptanceRadius = 80.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "AI|HidingSpot") float HidingSpotAcceptanceRadius = 80.f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|HidingSpot") float HidingSpotInspectDuration = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "AI|Noise") float NoiseAcceptanceRadius = 100.f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|Noise") float NoiseInvestigationDuration = 2.f;
	UPROPERTY(EditDefaultsOnly, Category = "AI|Noise") float NoiseRepathDistance = 500.f;
	UPROPERTY(EditDefaultsOnly,Category = "AI|Noise",meta = (ClampMin = "0.0")) float NoiseRepathInterval = 1.f;

	double LastNoiseInvestigationTime = -1000.0;

	FVector InvestigatedNoiseLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, Category = "AI|Debug") EFR_HunterAIState CurrentAIState = EFR_HunterAIState::Patrol;

	TWeakObjectPtr<AFR_CharacterRunner> CurrentRunner = nullptr;
	TWeakObjectPtr<AFR_PatrolPoint> CurrentPatrolPoint = nullptr;
	TWeakObjectPtr<AFR_HiddenActor> SuspectedHidingSpot = nullptr;

	FVector LastKnownLocation = FVector::ZeroVector;
	FVector LastChaseRequestTargetLocation = FVector::ZeroVector;

	bool bCanSeeRunner = false;
	bool bHasLastKnownLocation = false;
	bool bHasChaseMoveRequest = false;
	bool bHidingSpotReached = false;

	FAIRequestID InspectMoveRequestID;
	FAIRequestID NoiseMoveRequestID;

	bool bNoiseMoveRequestActive = false;
	bool bInspectMoveRequestActive = false;

	FTimerHandle AIUpdateTimerHandle;
	FTimerHandle SearchTimerHandle;
	FTimerHandle PatrolWaitTimerHandle;
	FTimerHandle HidingSpotInspectTimerHandle;
	FTimerHandle NoiseInvestigationTimerHandle;
};
