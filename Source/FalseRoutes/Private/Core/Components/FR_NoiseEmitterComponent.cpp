


#include "Core/Components/FR_NoiseEmitterComponent.h"

#include "Perception/AISense_Hearing.h"
#include "TimerManager.h"

UFR_NoiseEmitterComponent::UFR_NoiseEmitterComponent()
{

	PrimaryComponentTick.bCanEverTick = false;
}

void UFR_NoiseEmitterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopLoopingNoise();
	Super::EndPlay(EndPlayReason);
}

void UFR_NoiseEmitterComponent::EmitNoise(float Radius, FName NoiseTag)
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();

	if (!Owner || !World || Radius <= 0.f) return;
	UAISense_Hearing::ReportNoiseEvent(World,Owner->GetActorLocation(),1.f,Owner,Radius,NoiseTag);
}

void UFR_NoiseEmitterComponent::StartLoopingNoise(float Radius, float Interval, FName NoiseTag)
{
	StopLoopingNoise();

	UWorld* World = GetWorld();
	if (!World || Radius <= 0.f || Interval <= 0.f) return;

	LoopRadius = Radius;
	LoopNoiseTag = NoiseTag;

	// Первый сигнал отправляем сразу.
	EmitNoise(LoopRadius, LoopNoiseTag);
	World->GetTimerManager().SetTimer(LoopNoiseTimerHandle,this,&UFR_NoiseEmitterComponent::EmitLoopingNoise,Interval,true);
}

void UFR_NoiseEmitterComponent::StopLoopingNoise()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LoopNoiseTimerHandle);
	}

	LoopRadius = 0.f;
	LoopNoiseTag = NAME_None;
}



void UFR_NoiseEmitterComponent::BeginPlay()
{
	Super::BeginPlay();

}

void UFR_NoiseEmitterComponent::EmitLoopingNoise()
{
	EmitNoise(LoopRadius, LoopNoiseTag);
}




