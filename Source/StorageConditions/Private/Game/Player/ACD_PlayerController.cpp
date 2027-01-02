// Fill out your copyright notice in the Description page of Project Settings.

#include "Game/Player/ACD_PlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Game/Core/ACD_LevelGameMode.h"
#include "Game/Core/ACD_GameFlowSubsystem.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "Game/Interaction/ACD_IncomingReport.h"
#include "Game/Items/ACD_ItemBase.h"
#include "Game/Managers/ACD_ShiftManager.h"
#include "Game/Managers/ACD_ToolManager.h"
#include "Game/Persistence/ACD_SaveGame.h"
#include "Game/Player/ACD_PlayerCharacter.h"
#include "Game/Storage/ACD_StorageRack.h"
#include "Game/Tools/ACD_ToolBase.h"
#include "Game/Tools/ACD_LampTool.h"
#include "Game/Tools/ACD_ScalesTool.h"
#include "Game/UI/ACD_PlayerHUD.h"
#include "Game/UI/ACD_ScreenWidget.h"
#include "Game/UI/ACD_ShiftSummaryWidget.h"
#include "Game/UI/ACD_GameMenuWidget.h"

AACD_PlayerController::AACD_PlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void AACD_PlayerController::BeginPlay()
{
	Super::BeginPlay();
	ControlledCharacter = Cast<AACD_PlayerCharacter>(GetPawn());
	if (!ControlledCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("AACD_PlayerController: controlled pawn is not AACD_PlayerCharacter."));
		return;
	}
	if (InputMappingContext)
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())) InputSubsystem->AddMappingContext(InputMappingContext, 0);
	}
	SetCursorAndInputMode(false);
	InitializeDependencies();
	RequestToolChange(Workbench);
	UpdateHUDToolNavigation();

	UACD_GameFlowSubsystem* Flow = GetGameInstance() ? GetGameInstance()->GetSubsystem<UACD_GameFlowSubsystem>() : nullptr;
	const EACD_GameStartRequest StartRequest = Flow ? Flow->ConsumeStartRequest() : EACD_GameStartRequest::Splash;
	switch (StartRequest)
	{
	case EACD_GameStartRequest::NewGame:
		bInMainMenu = false;
		ControlledCharacter->SetActorHiddenInGame(false);
		SetPause(false);
		RestoreGameplayInputMode();
		break;
	case EACD_GameStartRequest::LoadGame:
	{
		bInMainMenu = false;
		SetPause(false);
		FText Error;
		if (!RestoreProgressFromSlot(Error)) ShowMainMenuScreen(false, Error);
		break;
	}
	case EACD_GameStartRequest::Splash:
		ShowMainMenuScreen(true);
		break;
	case EACD_GameStartRequest::MainMenu:
	case EACD_GameStartRequest::None:
	default:
		ShowMainMenuScreen(false);
		break;
	}
}

void AACD_PlayerController::ExitCurrentTool()
{
	if (IsValid(ActiveIncomingReport)) { CloseIncomingReport(); return; }
	if (CurrentToolType == EACD_ToolType::None || CurrentToolType == EACD_ToolType::Workbench || !CanUseTools()) return;
	RequestToolChange(Workbench, true);
}

void AACD_PlayerController::ConfirmCurrentItemSubmission()
{
	if (CurrentToolType != EACD_ToolType::Screen || !ShiftManager || !CanUseTools()) return;
	if (AACD_ToolBase* Tool = Cast<AACD_ToolBase>(CurrentTool))
	{
		if (UACD_ScreenWidget* Report = Cast<UACD_ScreenWidget>(Tool->GetScreenWidget()))
		{
			Report->SubmitCurrentDecision();
		}
	}
}

AACD_ItemBase* AACD_PlayerController::GetCurrentItem() const
{
	return ShiftManager ? ShiftManager->GetCurrentItem() : nullptr;
}

void AACD_PlayerController::GetStorageRacks(TArray<TObjectPtr<AACD_StorageRack>>& OutRacks) const
{
	OutRacks.Reset();
	if (!GetWorld()) return;
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AACD_StorageRack::StaticClass(), FoundActors);
	for (AActor* Actor : FoundActors)
	{
		if (AACD_StorageRack* Rack = Cast<AACD_StorageRack>(Actor)) OutRacks.Add(Rack);
	}
}

bool AACD_PlayerController::SubmitCurrentItemToStorage(AACD_StorageRack* Rack, int32 SlotIndex)
{
	if (CurrentToolType != EACD_ToolType::Screen || !CanUseTools() || !IsValid(Rack) || !Rack->IsSlotAvailable(SlotIndex)) return false;
	ExitCurrentTool();
	if (CurrentToolType != EACD_ToolType::Workbench || !ShiftManager) return false;
	return ShiftManager->SubmitCurrentItemToStorage(Rack, SlotIndex);
}

bool AACD_PlayerController::DestroyCurrentItem()
{
	if (CurrentToolType != EACD_ToolType::Screen || !CanUseTools()) return false;
	ExitCurrentTool();
	if (CurrentToolType != EACD_ToolType::Workbench || !ShiftManager) return false;
	return ShiftManager->DestroyCurrentItem();
}

void AACD_PlayerController::ContinueAfterShift()
{
	if (!ShiftManager || ShiftManager->GetShiftState() != EACD_ShiftState::Finished) return;
	ShiftManager->ContinueAfterShift();
}

void AACD_PlayerController::ShowShiftSummary()
{
	if (!ShiftManager) return;
	if (!IsValid(ActiveShiftSummary))
	{
		ActiveShiftSummary = CreateWidget<UACD_ShiftSummaryWidget>(this, UACD_ShiftSummaryWidget::StaticClass());
		if (ActiveShiftSummary) ActiveShiftSummary->AddToViewport(100);
	}
	ClearFocusedActor();
	SetCursorAndInputMode(true);
}

void AACD_PlayerController::HideShiftSummary()
{
	if (IsValid(ActiveShiftSummary)) ActiveShiftSummary->RemoveFromParent();
	ActiveShiftSummary = nullptr;
}

void AACD_PlayerController::CloseIncomingReport()
{
	if (IsValid(ActiveIncomingReport)) ActiveIncomingReport->CloseReport();
	else ActiveIncomingReport = nullptr;
}

void AACD_PlayerController::NotifyIncomingReportOpened(AACD_IncomingReport* Report)
{
	if (!IsValid(Report)) return;
	if (IsValid(ActiveIncomingReport) && ActiveIncomingReport != Report) ActiveIncomingReport->CloseReport();
	ActiveIncomingReport = Report;
	ClearFocusedActor();
	SetCursorAndInputMode(true);
	UpdateHUDToolNavigation();
}

void AACD_PlayerController::NotifyIncomingReportClosed(AACD_IncomingReport* Report)
{
	if (ActiveIncomingReport != Report) return;
	ActiveIncomingReport = nullptr;
	SetCursorAndInputMode(false);
	ClearFocusedActor();
	UpdateHUDToolNavigation();
}

bool AACD_PlayerController::StartNewGameFromMenu(FText& OutError)
{
	OutError = FText::GetEmpty();
	UACD_GameFlowSubsystem* Flow = GetGameInstance() ? GetGameInstance()->GetSubsystem<UACD_GameFlowSubsystem>() : nullptr;
	if (!Flow)
	{
		OutError = NSLOCTEXT("ACD_Menu", "NoGameFlow", "Система переходов игры недоступна.");
		return false;
	}
	ShowGameMenu(EACD_GameMenuMode::Loading);
	if (Flow->BeginNewGame(this)) return true;
	OutError = NSLOCTEXT("ACD_Menu", "LoadStartFailed", "Не удалось начать загрузку карты.");
	ShowMainMenuScreen(false, OutError);
	return false;
}

bool AACD_PlayerController::LoadGameFromMenu(FText& OutError)
{
	OutError = FText::GetEmpty();
	UACD_GameFlowSubsystem* Flow = GetGameInstance() ? GetGameInstance()->GetSubsystem<UACD_GameFlowSubsystem>() : nullptr;
	if (!Flow)
	{
		OutError = NSLOCTEXT("ACD_Menu", "NoGameFlow", "Система переходов игры недоступна.");
		return false;
	}
	ShowGameMenu(EACD_GameMenuMode::Loading);
	if (Flow->BeginLoadGame(this, OutError)) return true;
	ShowMainMenuScreen(false, OutError);
	return false;
}

bool AACD_PlayerController::SaveProgressToSlot(FText& OutMessage)
{
	OutMessage = FText::GetEmpty();
	if (bInMainMenu || !ShiftManager || !GetWorld())
	{
		OutMessage = NSLOCTEXT("ACD_Save", "SaveUnavailable", "Сохранение сейчас недоступно.");
		return false;
	}

	UACD_SaveGame* Save = Cast<UACD_SaveGame>(UGameplayStatics::CreateSaveGameObject(UACD_SaveGame::StaticClass()));
	if (!Save)
	{
		OutMessage = NSLOCTEXT("ACD_Save", "CreateSaveFailed", "Не удалось создать объект сохранения.");
		return false;
	}
	if (!ShiftManager->CaptureSaveData(*Save, OutMessage)) return false;

	Save->SavedAtUtc = FDateTime::UtcNow();
	Save->LevelName = UGameplayStatics::GetCurrentLevelName(GetWorld(), true);
	Save->PlayerTransform = ControlledCharacter ? ControlledCharacter->GetActorTransform() : FTransform::Identity;
	Save->ViewRotation = GetControlRotation();
	Save->CurrentToolIndex = CurrentToolIndex == INDEX_NONE ? 0 : CurrentToolIndex;

	if (!UGameplayStatics::SaveGameToSlot(Save, UACD_SaveGame::ProgressSlotName, UACD_SaveGame::ProgressUserIndex))
	{
		OutMessage = NSLOCTEXT("ACD_Save", "WriteSaveFailed", "Не удалось записать файл сохранения.");
		return false;
	}
	OutMessage = NSLOCTEXT("ACD_Save", "SaveSucceeded", "Игра сохранена.");
	return true;
}

void AACD_PlayerController::ClosePauseMenu()
{
	if (!IsValid(ActiveGameMenu) || ActiveGameMenu->GetMenuMode() != EACD_GameMenuMode::Pause) return;
	CloseActiveGameMenu();
	SetPause(false);
	RestoreGameplayInputMode();
}

void AACD_PlayerController::ReturnToMainMenu()
{
	if (UACD_GameFlowSubsystem* Flow = GetGameInstance() ? GetGameInstance()->GetSubsystem<UACD_GameFlowSubsystem>() : nullptr)
	{
		Flow->ReturnToMainMenu(this);
	}
}

void AACD_PlayerController::HandleMapLoadFailed(const FText& Error)
{
	ShowMainMenuScreen(false, Error);
}

void AACD_PlayerController::ShowGameMenu(EACD_GameMenuMode Mode)
{
	CloseActiveGameMenu();
	ActiveGameMenu = CreateWidget<UACD_GameMenuWidget>(this, UACD_GameMenuWidget::StaticClass());
	if (!ActiveGameMenu) return;
	ActiveGameMenu->InitialMode = Mode;
	ActiveGameMenu->AddToViewport(1000);
	SetShowMouseCursor(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ActiveGameMenu->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void AACD_PlayerController::CloseActiveGameMenu()
{
	if (IsValid(ActiveGameMenu)) ActiveGameMenu->RemoveFromParent();
	ActiveGameMenu = nullptr;
}

void AACD_PlayerController::ShowMainMenuScreen(bool bShowSplash, const FText& Error)
{
	bInMainMenu = true;
	bIsInspectingItem = false;
	HideShiftSummary();
	if (IsValid(ActiveIncomingReport)) ActiveIncomingReport->CloseReport();
	ActiveIncomingReport = nullptr;
	ClearFocusedActor();
	if (ControlledCharacter) ControlledCharacter->SetActorHiddenInGame(true);
	SetPause(true);
	ShowGameMenu(bShowSplash ? EACD_GameMenuMode::Splash : EACD_GameMenuMode::MainMenu);
	if (IsValid(ActiveGameMenu) && !Error.IsEmpty()) ActiveGameMenu->SetStatusMessage(Error);
}

void AACD_PlayerController::RestoreGameplayInputMode()
{
	if (bInMainMenu || IsValid(ActiveGameMenu)) return;
	const bool bNeedsCursor = IsValid(ActiveIncomingReport)
		|| IsValid(ActiveShiftSummary)
		|| CurrentToolType == EACD_ToolType::Screen;
	SetCursorAndInputMode(bNeedsCursor);
}

bool AACD_PlayerController::RestoreProgressFromSlot(FText& OutError)
{
	OutError = FText::GetEmpty();
	if (!ShiftManager || !GetWorld())
	{
		OutError = NSLOCTEXT("ACD_Save", "LoadUnavailable", "Менеджер смены недоступен для загрузки.");
		return false;
	}
	UACD_SaveGame* Save = Cast<UACD_SaveGame>(UGameplayStatics::LoadGameFromSlot(
		UACD_SaveGame::ProgressSlotName, UACD_SaveGame::ProgressUserIndex));
	if (!Save)
	{
		OutError = NSLOCTEXT("ACD_Save", "ReadSaveFailed", "Не удалось прочитать файл сохранения.");
		return false;
	}
	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(GetWorld(), true);
	if (Save->LevelName != CurrentLevelName)
	{
		OutError = NSLOCTEXT("ACD_Save", "WrongMap", "Сохранение относится к другой игровой карте.");
		return false;
	}
	if (!ShiftManager->RestoreSaveData(*Save, OutError)) return false;

	if (ControlledCharacter)
	{
		ControlledCharacter->SetActorHiddenInGame(false);
		ControlledCharacter->SetActorTransform(Save->PlayerTransform, false, nullptr, ETeleportType::TeleportPhysics);
	}
	SetControlRotation(Save->ViewRotation);
	if (ShiftManager->GetShiftState() == EACD_ShiftState::ItemProcessing && ToolManager)
	{
		if (AActor* SavedTool = ToolManager->GetToolByIndex(Save->CurrentToolIndex)) RequestToolChange(SavedTool);
	}
	RestoreGameplayInputMode();
	return true;
}

void AACD_PlayerController::HandleEscapePressed()
{
	if (IsValid(ActiveGameMenu))
	{
		if (ActiveGameMenu->GetMenuMode() == EACD_GameMenuMode::Pause) ClosePauseMenu();
		return;
	}
	if (bInMainMenu) return;
	bIsInspectingItem = false;
	ClearFocusedActor();
	ShowGameMenu(EACD_GameMenuMode::Pause);
	SetPause(true);
}

void AACD_PlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseActiveGameMenu();
	HideShiftSummary();
	CloseIncomingReport();
	if (InputMappingContext)
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())) InputSubsystem->RemoveMappingContext(InputMappingContext);
	}
	if (ShiftManager) ShiftManager->OnShiftStateChanged.RemoveDynamic(this, &AACD_PlayerController::HandleShiftStateChanged);
	if (IsValid(CurrentTool)) IACD_Interactable::Execute_Deactivated(CurrentTool, this);
	Super::EndPlay(EndPlayReason);
}

void AACD_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AACD_PlayerController::HandleEscapePressed).bConsumeInput = false;
	}
	UEnhancedInputComponent* EnhancedComponent = CastChecked<UEnhancedInputComponent>(InputComponent);
	if (MoveAction) EnhancedComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AACD_PlayerController::HandleMove);
	if (InteractAction) EnhancedComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &AACD_PlayerController::Interact);
	if (NextToolAction) EnhancedComponent->BindAction(NextToolAction, ETriggerEvent::Started, this, &AACD_PlayerController::SelectNextTool);
	if (PreviousToolAction) EnhancedComponent->BindAction(PreviousToolAction, ETriggerEvent::Started, this, &AACD_PlayerController::SelectPreviousTool);
	if (MouseMoveAction) EnhancedComponent->BindAction(MouseMoveAction, ETriggerEvent::Triggered, this, &AACD_PlayerController::HandleMouseMove);
	if (InspectItemAction)
	{
		EnhancedComponent->BindAction(InspectItemAction, ETriggerEvent::Started, this, &AACD_PlayerController::StartItemInspection);
		EnhancedComponent->BindAction(InspectItemAction, ETriggerEvent::Completed, this, &AACD_PlayerController::StopItemInspection);
		EnhancedComponent->BindAction(InspectItemAction, ETriggerEvent::Canceled, this, &AACD_PlayerController::StopItemInspection);
	}
}

void AACD_PlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bInMainMenu || IsValid(ActiveGameMenu)) return;
	if (CurrentToolType == EACD_ToolType::Workbench && !IsValid(ActiveIncomingReport) && !IsValid(ActiveShiftSummary)) Trace();
}

void AACD_PlayerController::InitializeDependencies()
{
	AACD_LevelGameMode* LevelGameMode = GetWorld() ? Cast<AACD_LevelGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	if (!LevelGameMode) return;
	ShiftManager = LevelGameMode->GetShiftManager();
	ToolManager = LevelGameMode->GetToolManager();
	Workbench = ToolManager ? ToolManager->GetToolByIndex(0) : nullptr;
	if (ShiftManager) ShiftManager->OnShiftStateChanged.AddDynamic(this, &AACD_PlayerController::HandleShiftStateChanged);
}

void AACD_PlayerController::Trace()
{
	FVector WorldLocation;
	FVector WorldDirection;
	int32 SizeX = 0;
	int32 SizeY = 0;
	GetViewportSize(SizeX, SizeY);
	if (!DeprojectScreenPositionToWorld(SizeX * 0.5f, SizeY * 0.5f, WorldLocation, WorldDirection) || !GetWorld()) { ClearFocusedActor(); return; }
	const FVector StartLocation = WorldLocation;
	const FVector EndLocation = StartLocation + WorldDirection * InteractionDistance;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetPawn());
	FHitResult HitResult;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, StartLocation, EndLocation, ECC_Visibility, QueryParams, FCollisionResponseParams::DefaultResponseParam);
	AActor* HitActor = bHit ? HitResult.GetActor() : nullptr;
	if (!IsValid(HitActor) || !HitActor->Implements<UACD_Interactable>() || !IACD_Interactable::Execute_CanInteract(HitActor, this)) { ClearFocusedActor(); return; }
	const EACD_ToolType HitToolType = IACD_Interactable::Execute_GetToolType(HitActor);
	if (HitToolType != EACD_ToolType::None && !CanUseTools()) { ClearFocusedActor(); return; }
	if (FocusedActor == HitActor) return;
	FocusedActor = HitActor;
	InteractionPrompt = IACD_Interactable::Execute_GetInteractionText(FocusedActor, this);
	if (AACD_PlayerHUD* PlayerHUD = GetPlayerHUD()) PlayerHUD->SetInteractionText(InteractionPrompt);
}

void AACD_PlayerController::ClearFocusedActor()
{
	const bool bHadInteraction = IsValid(FocusedActor) || !InteractionPrompt.IsEmpty();
	FocusedActor = nullptr;
	InteractionPrompt = FText::GetEmpty();
	if (bHadInteraction)
	{
		if (AACD_PlayerHUD* PlayerHUD = GetPlayerHUD()) PlayerHUD->SetInteractionText(FText::GetEmpty());
	}
}

void AACD_PlayerController::RequestToolChange(AActor* NewTool, bool bExitAtCurrentTool)
{
	if (!IsValid(NewTool) || !NewTool->Implements<UACD_Interactable>()) return;
	const EACD_ToolType NewToolType = IACD_Interactable::Execute_GetToolType(NewTool);
	if (NewToolType == EACD_ToolType::None) return;
	const bool bInitialWorkbench = CurrentToolType == EACD_ToolType::None && NewToolType == EACD_ToolType::Workbench;
	if (!bInitialWorkbench && !CanUseTools()) return;
	if (CurrentTool == NewTool && CurrentToolType == NewToolType) return;
	bIsInspectingItem = false;
	if (IsValid(CurrentTool)) IACD_Interactable::Execute_Deactivated(CurrentTool, this);
	CurrentTool = NewTool;
	CurrentToolType = NewToolType;
	CurrentToolIndex = ToolManager ? ToolManager->GetToolIndex(CurrentTool) : INDEX_NONE;
	switch (CurrentToolType)
	{
	case EACD_ToolType::Workbench:
		if (!bInitialWorkbench && !bExitAtCurrentTool) MoveToTool();
		if (ControlledCharacter) ControlledCharacter->ResumeFreeRoamAtCurrentPosition();
		ReturnItemToCapsule();
		SetCursorAndInputMode(false);
		break;
	case EACD_ToolType::Screen:
		MoveToTool();
		ReturnItemToCapsule();
		SetCursorAndInputMode(true);
		break;
	case EACD_ToolType::Lamp:
	case EACD_ToolType::Scales:
		MoveToTool();
		MoveItemToInspectionPoint();
		SetCursorAndInputMode(false);
		break;
	default: return;
	}
	IACD_Interactable::Execute_Activated(CurrentTool, this);
	ClearFocusedActor();
	UpdateCurrentToolPrompt();
	UpdateHUDToolNavigation();
}

void AACD_PlayerController::MoveToTool()
{
	if (!IsValid(CurrentTool) || !ControlledCharacter) return;
	FVector TargetLocation = FVector::ZeroVector;
	FRotator TargetRotation = FRotator::ZeroRotator;
	IACD_Interactable::Execute_GetInspectorPoint(CurrentTool, TargetLocation, TargetRotation);
	ControlledCharacter->MoveToTool(TargetLocation, TargetRotation);
}

void AACD_PlayerController::MoveItemToInspectionPoint()
{
	AACD_ItemBase* Item = ShiftManager ? ShiftManager->GetCurrentItem() : nullptr;
	if (!IsValid(Item) || !IsValid(CurrentTool)) return;
	if (AACD_LampTool* Lamp = Cast<AACD_LampTool>(CurrentTool)) { Lamp->PlaceItemForInspection(Item); return; }
	if (AACD_ScalesTool* Scales = Cast<AACD_ScalesTool>(CurrentTool)) { Scales->PlaceItemOnPlatform(Item); return; }
	FVector TargetLocation = FVector::ZeroVector;
	FRotator TargetRotation = FRotator::ZeroRotator;
	IACD_Interactable::Execute_GetInspectionPoint(CurrentTool, TargetLocation, TargetRotation);
	IACD_Interactable::Execute_MoveItemToLocation(Item, TargetLocation, TargetRotation);
}

void AACD_PlayerController::ReturnItemToCapsule()
{
	AACD_ItemBase* Item = ShiftManager ? ShiftManager->GetCurrentItem() : nullptr;
	if (!IsValid(Item) || !ShiftManager) return;
	const FTransform SpawnTransform = ShiftManager->GetItemSpawnTransform();
	IACD_Interactable::Execute_MoveItemToLocation(Item, SpawnTransform.GetLocation(), SpawnTransform.GetRotation().Rotator());
}

void AACD_PlayerController::SetCursorAndInputMode(bool bShowCursor)
{
	if (IsValid(ActiveGameMenu)) return;
	SetShowMouseCursor(bShowCursor);
	if (bShowCursor)
	{
		int32 SizeX = 0;
		int32 SizeY = 0;
		GetViewportSize(SizeX, SizeY);
		SetMouseLocation(SizeX / 2, SizeY / 2);
		SetInputMode(FInputModeGameAndUI());
	}
	else SetInputMode(FInputModeGameOnly());
}

AACD_PlayerHUD* AACD_PlayerController::GetPlayerHUD() const { return Cast<AACD_PlayerHUD>(GetHUD()); }

void AACD_PlayerController::UpdateCurrentToolPrompt()
{
	const bool bIsManagedTool = CurrentToolIndex != INDEX_NONE;
	const bool bNeedsExitPrompt = CurrentToolType != EACD_ToolType::Workbench && CurrentToolType != EACD_ToolType::Screen;
	if (!CanUseTools() || !bIsManagedTool || !bNeedsExitPrompt) return;
	if (CurrentToolType == EACD_ToolType::Lamp) InteractionPrompt = NSLOCTEXT("ACD_Interaction", "LampInspectionControls", "Удерживайте ЛКМ и двигайте мышь — вращение | F — выйти");
	else InteractionPrompt = NSLOCTEXT("ACD_Interaction", "ExitTool", "Вернуться к рабочему столу");
	if (AACD_PlayerHUD* PlayerHUD = GetPlayerHUD()) PlayerHUD->SetInteractionText(InteractionPrompt);
}

void AACD_PlayerController::UpdateHUDToolNavigation()
{
	AACD_PlayerHUD* PlayerHUD = GetPlayerHUD();
	if (!PlayerHUD) return;
	AActor* PreviousTool = nullptr;
	AActor* NextTool = nullptr;
	if (ToolManager)
	{
		if (CurrentToolIndex == INDEX_NONE) { PreviousTool = Workbench; NextTool = Workbench; }
		else { PreviousTool = ToolManager->GetPreviousTool(CurrentToolIndex); NextTool = ToolManager->GetNextTool(CurrentToolIndex); }
	}
	PlayerHUD->SetToolNavigation(GetToolName(PreviousTool), GetToolName(CurrentTool), GetToolName(NextTool), CanSwitchTool() && ToolManager != nullptr);
}

FText AACD_PlayerController::GetToolName(const AActor* Tool) const
{
	const AACD_ToolBase* ToolBase = Cast<AACD_ToolBase>(Tool);
	return ToolBase ? ToolBase->GetToolDisplayName() : FText::GetEmpty();
}

bool AACD_PlayerController::CanUseTools() const { return !bInMainMenu && !IsValid(ActiveGameMenu) && ShiftManager && ShiftManager->GetShiftState() == EACD_ShiftState::ItemProcessing && IsValid(ShiftManager->GetCurrentItem()); }
bool AACD_PlayerController::CanSwitchTool() const { return CanUseTools() && !IsValid(ActiveIncomingReport); }
bool AACD_PlayerController::CanMoveFreely() const { return !bInMainMenu && !IsValid(ActiveGameMenu) && CurrentToolType == EACD_ToolType::Workbench && !IsValid(ActiveIncomingReport) && !IsValid(ActiveShiftSummary); }

void AACD_PlayerController::Interact()
{
	if (bInMainMenu || IsValid(ActiveGameMenu)) return;
	if (IsValid(ActiveIncomingReport)) { CloseIncomingReport(); return; }
	if (CurrentToolType != EACD_ToolType::None && CurrentToolType != EACD_ToolType::Workbench) { ExitCurrentTool(); return; }
	if (IsValid(FocusedActor))
	{
		const EACD_ToolType RequestedToolType = IACD_Interactable::Execute_GetToolType(FocusedActor);
		if (RequestedToolType == EACD_ToolType::None) IACD_Interactable::Execute_Interact(FocusedActor, this);
		else RequestToolChange(FocusedActor);
		return;
	}
	RequestToolChange(Workbench);
}

void AACD_PlayerController::HandleMove(const FInputActionValue& InputActionValue)
{
	if (!CanMoveFreely() || !ControlledCharacter) return;
	ControlledCharacter->AddMoveInput(InputActionValue.Get<FVector2D>());
}

void AACD_PlayerController::HandleMouseMove(const FInputActionValue& InputActionValue)
{
	if (bInMainMenu || IsValid(ActiveGameMenu) || IsValid(ActiveIncomingReport)) return;
	const FVector2D ActionValue = InputActionValue.Get<FVector2D>();
	if (bIsInspectingItem)
	{
		AACD_ItemBase* Item = ShiftManager ? ShiftManager->GetCurrentItem() : nullptr;
		if (IsValid(Item)) Item->RotateItem(ActionValue);
		return;
	}
	if (CanMoveFreely() && ControlledCharacter) ControlledCharacter->AddLookInput(ActionValue);
}

void AACD_PlayerController::SelectNextTool()
{
	if (IsValid(ActiveIncomingReport)) { CloseIncomingReport(); return; }
	if (!CanSwitchTool() || !ToolManager) return;
	if (CurrentToolIndex == INDEX_NONE) { RequestToolChange(Workbench); return; }
	RequestToolChange(ToolManager->GetNextTool(CurrentToolIndex));
}

void AACD_PlayerController::SelectPreviousTool()
{
	if (IsValid(ActiveIncomingReport)) { CloseIncomingReport(); return; }
	if (!CanSwitchTool() || !ToolManager) return;
	if (CurrentToolIndex == INDEX_NONE) { RequestToolChange(Workbench); return; }
	RequestToolChange(ToolManager->GetPreviousTool(CurrentToolIndex));
}

void AACD_PlayerController::StartItemInspection()
{
	if (CurrentToolType == EACD_ToolType::Scales && CanUseTools())
	{
		if (AACD_ScalesTool* Scales = Cast<AACD_ScalesTool>(CurrentTool)) Scales->StartWeighing(ShiftManager->GetCurrentItem());
		bIsInspectingItem = false;
		return;
	}
	bIsInspectingItem = CurrentToolType == EACD_ToolType::Lamp && CanUseTools();
}

void AACD_PlayerController::StopItemInspection() { bIsInspectingItem = false; }

void AACD_PlayerController::HandleShiftStateChanged(EACD_ShiftState NewState)
{
	if (bInMainMenu) return;
	if (IsValid(ActiveIncomingReport) && !CanUseTools()) CloseIncomingReport();
	if (NewState == EACD_ShiftState::Finished)
	{
		ShowShiftSummary();
	}
	else if (IsValid(ActiveShiftSummary))
	{
		HideShiftSummary();
		SetCursorAndInputMode(CurrentToolType == EACD_ToolType::Screen);
	}
	ClearFocusedActor();
	UpdateCurrentToolPrompt();
	UpdateHUDToolNavigation();
}
