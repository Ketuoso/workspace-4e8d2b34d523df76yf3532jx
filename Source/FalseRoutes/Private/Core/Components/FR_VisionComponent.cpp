


#include "Core/Components/FR_VisionComponent.h"
#include "Core/Character/FR_CharacterBase.h"
#include "FalseRoutes/FalseRoutes.h"
#include "EngineUtils.h"



UFR_VisionComponent::UFR_VisionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

}


void UFR_VisionComponent::BeginPlay()
{
	Super::BeginPlay();

	// Восприятие для отображения — только у живого локального игрока.
	AFR_CharacterBase* OwnerCharacter = Cast<AFR_CharacterBase>(GetOwner());
	if (OwnerCharacter && OwnerCharacter->IsControlledByLocalPlayer())
	{
		GetWorld()->GetTimerManager().SetTimer(PerceptionTimer, this, &UFR_VisionComponent::UpdatePerceivedActors, PerceptionUpdateInterval, true);
	}
}

void UFR_VisionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
		if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PerceptionTimer);
	}

	Super::EndPlay(EndPlayReason);
}

void UFR_VisionComponent::UpdatePerceivedActors()
{
	AFR_CharacterBase* OwnerCharacter = Cast<AFR_CharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerCharacter || !World) return;

	for (TActorIterator<AFR_CharacterBase> It(World); It; ++It)
	{
		AFR_CharacterBase* Target = *It;
		if (!Target || Target == OwnerCharacter) continue;

		// Локальный игрок всегда видит собственного персонажа.
		if (Target->IsControlledByLocalPlayer()) continue;

		// Спрятавшиеся не трогаем: их мешом управляет логика укрытий.
		if (!Target->IsPerceivableByOthers()) continue;

		const bool bVisible = IsTargetInVision(Target) && HasLineOfSightTo(Target);
		Target->SetPerceivedVisible(bVisible);
	}
}

bool UFR_VisionComponent::IsTargetInVision(const AFR_CharacterBase* Target) const
{
	const AFR_CharacterBase* OwnerCharacter = Cast<AFR_CharacterBase>(GetOwner());
	if (!OwnerCharacter || !Target) return false;

	const FVector ToTarget = Target->GetActorLocation() - OwnerCharacter->GetActorLocation();
	const float Distance2D = ToTarget.Size2D();

	// Ближний круг: видно вокруг себя независимо от направления взгляда.
	if (Distance2D <= OwnerCharacter->GetNearVisionRadius()) return true;
	if (Distance2D > OwnerCharacter->GetForwardVisionDistance()) return false;

	// Конус: цель внутри угла обзора.
	const FVector Forward2D = OwnerCharacter->GetActorForwardVector().GetSafeNormal2D();
	const FVector Direction2D = ToTarget.GetSafeNormal2D();
	const float CosAngle = FVector::DotProduct(Forward2D, Direction2D);
	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(OwnerCharacter->GetViewingAngle() * 0.5f));

	return CosAngle >= CosHalfAngle;
}

bool UFR_VisionComponent::HasLineOfSightTo(AFR_CharacterBase* Target) const
{
	const AFR_CharacterBase* OwnerCharacter = Cast<AFR_CharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerCharacter || !Target || !World) return false;

	const FVector EyeLocation = OwnerCharacter->GetActorLocation() + FVector(0.f, 0.f, OwnerCharacter->GetVisionEyeOffsetZ());

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerCharacter);
	QueryParams.AddIgnoredActor(Target);

	const TArray<FVector> AnchorPoints = Target->GetVisionAnchorPoints();
	for (const FVector& AnchorPoint : AnchorPoints)
	{
		FHitResult HitResult;
		const bool bBlocked = World->LineTraceSingleByChannel(HitResult, EyeLocation, AnchorPoint, ECC_FOG, QueryParams);
		if (!bBlocked) return true;
	}

	return false;
}



