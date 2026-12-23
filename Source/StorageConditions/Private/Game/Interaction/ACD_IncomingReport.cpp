// Ketuoso Games


#include "Game/Interaction/ACD_IncomingReport.h"
#include "Blueprint/UserWidget.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Game/Core/ACD_LevelGameMode.h"
#include "Game/Items/ACD_ItemBase.h"
#include "Game/Managers/ACD_ShiftManager.h"
#include "Game/Player/ACD_PlayerController.h"
#include "Game/UI/ACD_IncomingReportInterface.h"

AACD_IncomingReport::AACD_IncomingReport()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ReportMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReportMesh"));
	ReportMesh->SetupAttachment(SceneRoot);
}

bool AACD_IncomingReport::CanInteract_Implementation(AACD_PlayerController* Interactor)
{
	if (!Interactor)
	{
		return false;
	}

	if (ReportWidget)
	{
		return true;
	}

	AACD_LevelGameMode* LevelGameMode = GetWorld() ? Cast<AACD_LevelGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	AACD_ShiftManager* ShiftManager = LevelGameMode ? LevelGameMode->GetShiftManager() : nullptr;

	return ShiftManager
		&& ShiftManager->GetShiftState() == EACD_ShiftState::ItemProcessing
		&& IsValid(ShiftManager->GetCurrentItem());
}

FText AACD_IncomingReport::GetInteractionText_Implementation(AACD_PlayerController* Interactor)
{
	return ReportWidget
		? NSLOCTEXT("ACD_IncomingReport", "CloseReport", "Закрыть документацию")
		: NSLOCTEXT("ACD_IncomingReport", "OpenReport", "Просмотреть документацию");
}

void AACD_IncomingReport::Interact_Implementation(AACD_PlayerController* Interactor)
{
	if (ReportWidget)
	{
		CloseReport();
		return;
	}

	if (!CanInteract_Implementation(Interactor) || !ReportWidgetClass)
	{
		return;
	}

	ReportWidget = CreateWidget<UUserWidget>(Interactor, ReportWidgetClass);
	if (!ReportWidget)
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

	if (ReportWidget->Implements<UACD_IncomingReportInterface>())
	{
		IACD_IncomingReportInterface::Execute_SetInspectorProfile(ReportWidget, InspectorProfile);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("AACD_IncomingReport: WBP_IncomingReport should implement ACD_IncomingReportInterface."));
	}

	ReportWidget->AddToViewport(10);
	OwningController = Interactor;
	OwningController->NotifyIncomingReportOpened(this);
}

void AACD_IncomingReport::CloseReport()
{
	if (ReportWidget)
	{
		ReportWidget->RemoveFromParent();
		ReportWidget = nullptr;
	}

	if (IsValid(OwningController))
	{
		AACD_PlayerController* Controller = OwningController;
		OwningController = nullptr;
		Controller->NotifyIncomingReportClosed(this);
	}
	else
	{
		OwningController = nullptr;
	}
}

void AACD_IncomingReport::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseReport();
	Super::EndPlay(EndPlayReason);
}

