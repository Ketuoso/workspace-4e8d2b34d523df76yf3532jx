

#pragma once

#include "CoreMinimal.h"
#include "Core/Character/FR_CharacterBase.h"
#include "FR_CharacterRunner.generated.h"


class AFR_HiddenActor;
class UAIPerceptionStimuliSourceComponent;
class UFR_NoiseEmitterComponent;
/**
 * 
 */
UCLASS()
class FALSEROUTES_API AFR_CharacterRunner : public AFR_CharacterBase
{
	GENERATED_BODY()
	

public:

	AFR_CharacterRunner();

	virtual bool CanFollowCursor() const override;
	virtual bool IsPerceivableByOthers() const override;

	bool IsRunnerHidden() const { return bHidden; }
	AActor* GetHiddenActor() { return CurrentHiddenSpot; }

	void EnterHiding(AFR_HiddenActor* HiddenSpot, FVector HidePointLocation);
	void ExitHiding(FVector ExitPointLocation);

protected:

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, Category = "Noise") TObjectPtr<UFR_NoiseEmitterComponent> NoiseEmitter;
	UPROPERTY(EditDefaultsOnly, Category = "Noise") float SprintNoiseRadius = 1800.f;
	UPROPERTY(EditDefaultsOnly, Category = "Noise") float SprintNoiseInterval = 0.45f;

	UPROPERTY(VisibleAnywhere, Category = "AI|Perception") TObjectPtr<UAIPerceptionStimuliSourceComponent> PerceptionStimuliSource;

private:

	AActor* CurrentHiddenSpot;
	bool bHidden = false;
	bool bSprintNoiseActive = false;
};
