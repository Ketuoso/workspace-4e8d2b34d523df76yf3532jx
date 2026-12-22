// Ketuoso Games


#include "Game/Items/ACD_ItemBase.h"


AACD_ItemBase::AACD_ItemBase()
{

	PrimaryActorTick.bCanEverTick = false;

}

void AACD_ItemBase::RotateItem(FVector2D ActionValue)
{
	FRotator DeltaRotation;
	DeltaRotation.Pitch = ActionValue.Y * 2;
	DeltaRotation.Yaw = ActionValue.X * 2;
	AddActorWorldRotation(DeltaRotation);
}

void AACD_ItemBase::MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation)
{
	SetActorLocation(TargetLocation,false);
	SetActorRotation(TargetRotation);
}


void AACD_ItemBase::BeginPlay()
{
	Super::BeginPlay();
	
}



