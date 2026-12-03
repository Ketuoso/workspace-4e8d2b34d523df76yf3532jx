

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FR_NoiseEmitterComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class FALSEROUTES_API UFR_NoiseEmitterComponent : public UActorComponent
{
	GENERATED_BODY()

public:	

	UFR_NoiseEmitterComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Noise") void EmitNoise(float Radius, FName NoiseTag);
	UFUNCTION(BlueprintCallable, Category = "Noise") void StartLoopingNoise(float Radius,float Interval,FName NoiseTag);
	UFUNCTION(BlueprintCallable, Category = "Noise") void StopLoopingNoise();

protected:

	virtual void BeginPlay() override;

private:

	void EmitLoopingNoise();

	float LoopRadius = 0.f;
	FName LoopNoiseTag = NAME_None;

	FTimerHandle LoopNoiseTimerHandle;
		
};
