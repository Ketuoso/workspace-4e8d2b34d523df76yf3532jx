// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "Game/Data/Enums/ACD_ToolType.h"
#include "ACD_ToolBase.generated.h"

class UArrowComponent;
class USceneComponent;
class UStaticMeshComponent;
class UUserWidget;

UCLASS(Blueprintable)
class STORAGECONDITIONS_API AACD_ToolBase : public AActor, public IACD_Interactable
{
	GENERATED_BODY()

public:

	AACD_ToolBase();

	virtual bool CanInteract_Implementation(AACD_PlayerController* Interactor) override;
	virtual FText GetInteractionText_Implementation(AACD_PlayerController* Interactor) override;
	virtual void Activated_Implementation(AACD_PlayerController* Interactor) override;
	virtual void Deactivated_Implementation(AACD_PlayerController* Interactor) override;

	virtual EACD_ToolType GetToolType_Implementation() override { return ToolType; }
	virtual void GetInspectorPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation) override;
	virtual void GetInspectionPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation) override;

	UFUNCTION(BlueprintPure, Category = "Tool")
	FText GetToolDisplayName() const;

protected:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tool")
	EACD_ToolType ToolType = EACD_ToolType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tool")
	FText ToolDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tool")
	FText InteractionText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ToolMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> InspectionPoint = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> InspectorPoint = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UArrowComponent> ArrowDirection = nullptr;

	// Для Screen назначить WBP_Screen / WBP_ScreenWidget.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> ScreenWidgetClass;

	// Для IncomingReport назначить WBP_IncomingReport.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> IncomingReportWidgetClass;

private:

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ScreenWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> IncomingReportWidget = nullptr;

	void CreateScreenWidget(AACD_PlayerController* Interactor);
	void CreateIncomingReportWidget(AACD_PlayerController* Interactor);
};
