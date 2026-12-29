// Ketuoso Games


#include "Game/Tools/ACD_ToolBase.h"
#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Blueprint/UserWidget.h"
#include "Game/Player/ACD_PlayerController.h"

AACD_ToolBase::AACD_ToolBase()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	InspectionPoint = CreateDefaultSubobject<USceneComponent>(TEXT("InspectionPoint"));
	InspectionPoint->SetupAttachment(SceneRoot);

	InspectorPoint = CreateDefaultSubobject<USceneComponent>(TEXT("InspectorPoint"));
	InspectorPoint->SetupAttachment(SceneRoot);

	ToolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolMesh"));
	ToolMesh->SetupAttachment(SceneRoot);

	ArrowDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("Direction"));
	ArrowDirection->SetupAttachment(SceneRoot);

	InteractionText = NSLOCTEXT("ACD_Tool", "DefaultInteractionText", "Взаимодействовать");
}

bool AACD_ToolBase::CanInteract_Implementation(AACD_PlayerController* Interactor)
{
	return ToolType != EACD_ToolType::None;
}

FText AACD_ToolBase::GetInteractionText_Implementation(AACD_PlayerController* Interactor)
{
	return InteractionText;
}

void AACD_ToolBase::Activated_Implementation(AACD_PlayerController* Interactor)
{
	if (ToolType != EACD_ToolType::Screen || ScreenWidget || !ScreenWidgetClass || !Interactor)
	{
		return;
	}

	ScreenWidget = CreateWidget<UUserWidget>(Interactor, ScreenWidgetClass);
	if (ScreenWidget)
	{
		ScreenWidget->AddToViewport(10);
	}
}

void AACD_ToolBase::Deactivated_Implementation(AACD_PlayerController* Interactor)
{
	if (ScreenWidget)
	{
		ScreenWidget->RemoveFromParent();
		ScreenWidget = nullptr;
	}
}

void AACD_ToolBase::GetInspectorPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation)
{
	if (!InspectorPoint)
	{
		return;
	}

	OutTargetLocation = InspectorPoint->GetComponentLocation();
	OutTargetRotation = InspectorPoint->GetComponentRotation();

	if (!InspectionPoint)
	{
		return;
	}

	const FVector LookDirection = InspectionPoint->GetComponentLocation() - OutTargetLocation;
	if (!LookDirection.IsNearlyZero())
	{
		// Камера должна смотреть на рабочую зону, а не зависеть от ручного поворота InspectorPoint.
		OutTargetRotation = LookDirection.Rotation();
	}
}

void AACD_ToolBase::GetInspectionPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation)
{
	if (!InspectionPoint)
	{
		return;
	}

	OutTargetLocation = InspectionPoint->GetComponentLocation();
	OutTargetRotation = InspectionPoint->GetComponentRotation();
}

FText AACD_ToolBase::GetToolDisplayName() const
{
	if (!ToolDisplayName.IsEmpty())
	{
		return ToolDisplayName;
	}

	switch (ToolType)
	{
	case EACD_ToolType::Workbench:
		return NSLOCTEXT("ACD_Tool", "WorkbenchName", "Рабочий стол");
	case EACD_ToolType::Screen:
		return NSLOCTEXT("ACD_Tool", "ScreenName", "Компьютер");
	case EACD_ToolType::Lamp:
		return NSLOCTEXT("ACD_Tool", "LampName", "Лампа");
	case EACD_ToolType::Scales:
		return NSLOCTEXT("ACD_Tool", "ScalesName", "Весы");
	default:
		return FText::GetEmpty();
	}
}


