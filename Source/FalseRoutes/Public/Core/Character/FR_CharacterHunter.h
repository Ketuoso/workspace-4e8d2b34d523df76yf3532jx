

#pragma once

#include "CoreMinimal.h"
#include "Core/Character/FR_CharacterBase.h"
#include "FR_CharacterHunter.generated.h"

class AFR_PatrolPoint;

/**
 * 
 */
UCLASS()
class FALSEROUTES_API AFR_CharacterHunter : public AFR_CharacterBase
{
	GENERATED_BODY()
	
public:

	AFR_CharacterHunter();
	AFR_PatrolPoint* GetInitialPatrolPoint() {return InitialPatrolPoint; }

protected:

	UPROPERTY(EditInstanceOnly, Category = "AI|Patrol") TObjectPtr<AFR_PatrolPoint> InitialPatrolPoint = nullptr;
};
