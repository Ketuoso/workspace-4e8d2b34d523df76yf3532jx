// Ketuoso Games

#include "Game/Tools/ACD_ToolBase.h"
#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "Game/Core/ACD_LevelGameMode.h"
#include "Game/Items/ACD_ItemBase.h"
#include "Game/Managers/ACD_ShiftManager.h"
#include "Game/Player/ACD_PlayerController.h"
#include "Game/UI/ACD_IncomingReportInterface.h"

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
	case EACD_ToolType::IncomingReport:
		return NSLOCTEXT("ACD_Tool", "IncomingReportName", "Документация");
	case EACD_ToolType::Lamp:
		return NSLOCTEXT("ACD_Tool", "LampName", "Лампа");
	case EACD_ToolType::Scales:
		return NSLOCTEXT("ACD_Tool", "ScalesName", "Весы");
	default:
		return FText::GetEmpty();
	}
}

void AACD_ToolBase::Activated_Implementation(AACD_PlayerController* Interactor)
{
	if (!Interactor)
	{
		return;
	}

	switch (ToolType)
	{
	case EACD_ToolType::Screen:
		CreateScreenWidget(Interactor);
		break;
	case EACD_ToolType::IncomingReport:
		CreateIncomingReportWidget(Interactor);
		break;
	default:
		break;
	}
}

void AACD_ToolBase::CreateScreenWidget(AACD_PlayerController* Interactor)
{
	if (ScreenWidget || !ScreenWidgetClass)
	{
		return;
	}

	ScreenWidget = CreateWidget<UUserWidget>(Interactor, ScreenWidgetClass);
	if (ScreenWidget)
	{
		ScreenWidget->AddToViewport(10);
	}
}

void AACD_ToolBase::CreateIncomingReportWidget(AACD_PlayerController* Interactor)
{
	if (IncomingReportWidget || !IncomingReportWidgetClass)
	{
		return;
	}

	IncomingReportWidget = CreateWidget<UUserWidget>(Interactor, IncomingReportWidgetClass);
	if (!IncomingReportWidget)
	{
		return;
	}

	FACD_InspectorProfile InspectorProfile;
	AACD_LevelGameMode* LevelGameMode = GetWorld() ? Cast<AACD_LevelGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	if (LevelGameMode)
	{
		AACD_ShiftManager* ShiftManager = LevelGameMode->GetShiftManager();
		const AACD_ItemBase* CurrentItem = ShiftManager ? ShiftManager->GetCurrentItem() : nullptr;
		if (IsValid(CurrentItem))
		{
			InspectorProfile = CurrentItem->GetInspectorProfile();
		}
	}

	if (IncomingReportWidget->Implements<UACD_IncomingReportInterface>())
	{
		// Передаём профиль до AddToViewport, чтобы виджет успел подготовить поля при Construct.
		IACD_IncomingReportInterface::Execute_SetInspectorProfile(IncomingReportWidget, InspectorProfile);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("AACD_ToolBase: WBP_IncomingReport should implement ACD_IncomingReportInterface."));
	}

	IncomingReportWidget->AddToViewport(10);
}

void AACD_ToolBase::Deactivated_Implementation(AACD_PlayerController* Interactor)
{
	if (ScreenWidget)
	{
		ScreenWidget->RemoveFromParent();
		ScreenWidget = nullptr;
	}

	if (IncomingReportWidget)
	{
		IncomingReportWidget->RemoveFromParent();
		IncomingReportWidget = nullptr;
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
