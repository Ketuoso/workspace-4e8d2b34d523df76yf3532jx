// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "ACD_ItemBase.generated.h"

UCLASS()
class STORAGECONDITIONS_API AACD_ItemBase : public AActor, public IACD_Interactable
{
	GENERATED_BODY()
	
public:	

	AACD_ItemBase();

	//SACD_ItemData ItemData;
	void RotateItem(FVector2D ActionValue);


	virtual void MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation) override;

protected:

	virtual void BeginPlay() override;


};
