

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FR_PatrolPoint.generated.h"

UCLASS()
class FALSEROUTES_API AFR_PatrolPoint : public AActor
{
	GENERATED_BODY()
	
public:	

	AFR_PatrolPoint();

	AFR_PatrolPoint* GetNextPatrolPoint() { return NextPatrolPoint; }
	float GetWaitDuration() const { return WaitDuration; }

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Patrol") TObjectPtr<USceneComponent> Root;
	
	UPROPERTY(EditInstanceOnly, Category = "Patrol") TObjectPtr<AFR_PatrolPoint> NextPatrolPoint = nullptr;
	UPROPERTY(EditInstanceOnly,Category = "Patrol",meta = (ClampMin = "0.0")) float WaitDuration = 1.5f;


};
