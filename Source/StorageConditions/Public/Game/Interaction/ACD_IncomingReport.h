// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "ACD_IncomingReport.generated.h"

class AACD_PlayerController;
class USceneComponent;
class UStaticMeshComponent;
class UUserWidget;

UCLASS()
class STORAGECONDITIONS_API AACD_IncomingReport : public AActor, public IACD_Interactable
{
	GENERATED_BODY()
	
public:	

	AACD_IncomingReport();

	virtual bool CanInteract_Implementation(AACD_PlayerController* Interactor) override;
	virtual FText GetInteractionText_Implementation(AACD_PlayerController* Interactor) override;
	virtual void Interact_Implementation(AACD_PlayerController* Interactor) override;

	void CloseReport();

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ReportMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> ReportWidgetClass;

private:

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ReportWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AACD_PlayerController> OwningController = nullptr;

};
