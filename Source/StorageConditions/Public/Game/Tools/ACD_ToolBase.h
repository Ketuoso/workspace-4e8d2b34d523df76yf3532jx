// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "Game/Data/Enums/ACD_ToolType.h"
#include "ACD_ToolBase.generated.h"

class UArrowComponent;

UCLASS()
class STORAGECONDITIONS_API AACD_ToolBase : public AActor, public IACD_Interactable
{
	GENERATED_BODY()
	
public:	

	AACD_ToolBase();



	virtual bool CanInteract_Implementation(AACD_PlayerController* Interactor) override;
	virtual void Activated_Implementation(AACD_PlayerController* Interactor) override;
	virtual void Deactivated_Implementation(AACD_PlayerController* Interactor) override;
	
	virtual EACD_ToolType GetToolType_Implementation() override { return ToolType; }
	virtual void GetInspectorPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation);
	virtual void GetInspectionPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation);
	

protected:

	virtual void BeginPlay() override;

	EACD_ToolType ToolType = EACD_ToolType::None;

	UPROPERTY(EditAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(EditAnywhere) TObjectPtr<UStaticMeshComponent> ToolMesh;
	UPROPERTY(EditAnywhere) TObjectPtr<USceneComponent> InspectionPoint;
	UPROPERTY(EditAnywhere) TObjectPtr<USceneComponent> InspectorPoint;
	UPROPERTY(EditAnywhere) TObjectPtr<UArrowComponent> ArrowDirection;

};
