// Ketuoso Games


#include "Game/Tools/ACD_ToolBase.h"
#include "Components/ArrowComponent.h"


AACD_ToolBase::AACD_ToolBase()
{
 	
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	InspectionPoint = CreateDefaultSubobject<USceneComponent>(TEXT("InspectionPoint"));
	InspectorPoint = CreateDefaultSubobject<USceneComponent>(TEXT("InspectorPoint"));
	ToolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolMesh"));
	ArrowDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("Direction"));

	RootComponent = SceneRoot;
	InspectionPoint->SetupAttachment(SceneRoot);
	InspectorPoint->SetupAttachment(SceneRoot);
	ToolMesh->SetupAttachment(SceneRoot);
	ArrowDirection->SetupAttachment(SceneRoot);
}


void AACD_ToolBase::BeginPlay()
{
	Super::BeginPlay();
	
}

bool AACD_ToolBase::CanInteract_Implementation(AACD_PlayerController* Interactor)
{
	return false;
}

void AACD_ToolBase::Activated_Implementation(AACD_PlayerController* Interactor)
{
	switch (ToolType)
	{
	case EACD_ToolType::None:
		break;
	case EACD_ToolType::Workbanch:
		break;
	case EACD_ToolType::Screen:
	{
		// Создание виджета экрана
		break;
	}
	case EACD_ToolType::IncomingReport:
		break;
	case EACD_ToolType::Lamp:
		break;
	case EACD_ToolType::Scales:
		break;
	default:
		break;
	}
}

void AACD_ToolBase::Deactivated_Implementation(AACD_PlayerController* Interactor)
{
	switch (ToolType)
	{
	case EACD_ToolType::None:
		break;
	case EACD_ToolType::Workbanch:
		break;
	case EACD_ToolType::Screen:
	{
		// Удаление виджета
		break;
	}
	case EACD_ToolType::IncomingReport:
		break;
	case EACD_ToolType::Lamp:
		break;
	case EACD_ToolType::Scales:
		break;
	default:
		break;
	}
}

void AACD_ToolBase::GetInspectorPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation)
{
	OutTargetLocation = InspectorPoint->GetComponentLocation();
	OutTargetRotation = InspectorPoint->GetComponentRotation();
}

void AACD_ToolBase::GetInspectionPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation)
{
	OutTargetLocation = InspectionPoint->GetComponentLocation();
	OutTargetRotation = FRotator::ZeroRotator;
}



