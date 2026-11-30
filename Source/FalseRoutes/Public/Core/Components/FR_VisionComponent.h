

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FR_VisionComponent.generated.h"

class AFR_CharacterBase;

/**
 * Клиентское восприятие персонажей:
 * решает, какие чужие персонажи видны владельцу
 * (конус + ближний круг + прямая видимость по ECC_FOG).
 * Работает только у локально управляемого персонажа.
 */

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class FALSEROUTES_API UFR_VisionComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UFR_VisionComponent();

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	void UpdatePerceivedActors();
	bool IsTargetInVision(const AFR_CharacterBase* Target) const;
	bool HasLineOfSightTo(AFR_CharacterBase* Target) const;

	UPROPERTY(EditDefaultsOnly, Category = "Vision") float PerceptionUpdateInterval = 0.1f;

	FTimerHandle PerceptionTimer;
};
