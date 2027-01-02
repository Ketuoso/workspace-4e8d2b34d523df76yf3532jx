// Ketuoso Games

#include "Game/Core/ACD_GameFlowSubsystem.h"
#include "Engine/World.h"
#include "Game/Persistence/ACD_SaveGame.h"
#include "Game/Player/ACD_PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/Package.h"

EACD_GameStartRequest UACD_GameFlowSubsystem::ConsumeStartRequest()
{
	const EACD_GameStartRequest Result = NextStartRequest;
	NextStartRequest = EACD_GameStartRequest::None;
	return Result;
}

bool UACD_GameFlowSubsystem::BeginNewGame(AACD_PlayerController* Controller)
{
	FText Error;
	return BeginMapLoad(EACD_GameStartRequest::NewGame, Controller, Error);
}

bool UACD_GameFlowSubsystem::BeginLoadGame(AACD_PlayerController* Controller, FText& OutError)
{
	if (!UGameplayStatics::DoesSaveGameExist(Controller, UACD_SaveGame::ProgressSlotName, UACD_SaveGame::ProgressUserIndex))
	{
		OutError = NSLOCTEXT("ACD_Menu", "SaveNotFound", "Сохранение не найдено.");
		return false;
	}
	return BeginMapLoad(EACD_GameStartRequest::LoadGame, Controller, OutError);
}

bool UACD_GameFlowSubsystem::BeginMapLoad(EACD_GameStartRequest Request, AACD_PlayerController* Controller, FText& OutError)
{
	if (bMapLoadInProgress) return false;
	UWorld* World = IsValid(Controller) ? Controller->GetWorld() : nullptr;
	if (!World || !World->GetOutermost())
	{
		OutError = NSLOCTEXT("ACD_Menu", "MapNotFound", "Не удалось определить игровую карту.");
		return false;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);
	if (LevelName.IsEmpty())
	{
		OutError = NSLOCTEXT("ACD_Menu", "MapNameEmpty", "Имя игровой карты пусто.");
		return false;
	}

	NextStartRequest = Request;
	RequestingController = Controller;
	MapPackageName = World->GetOutermost()->GetFName();
	MapLevelName = FName(*LevelName);
	LastKnownLoadProgress = 0.0f;
	bMapLoadInProgress = true;

	// Процент относится к фактической асинхронной загрузке пакета карты, а не к таймеру.
	LoadPackageAsync(
		MapPackageName.ToString(),
		FLoadPackageAsyncDelegate::CreateUObject(this, &UACD_GameFlowSubsystem::HandleMapPackageLoaded),
		0,
		LOAD_None,
		INDEX_NONE);
	return true;
}

void UACD_GameFlowSubsystem::HandleMapPackageLoaded(const FName& PackageName, UPackage* LoadedPackage, EAsyncLoadingResult::Type Result)
{
	bMapLoadInProgress = false;
	LastKnownLoadProgress = Result == EAsyncLoadingResult::Succeeded ? 1.0f : LastKnownLoadProgress;

	AACD_PlayerController* Controller = RequestingController.Get();
	if (Result != EAsyncLoadingResult::Succeeded || !IsValid(Controller))
	{
		if (IsValid(Controller))
		{
			Controller->HandleMapLoadFailed(NSLOCTEXT("ACD_Menu", "MapLoadFailed", "Не удалось загрузить пакет игровой карты."));
		}
		return;
	}

	Controller->SetPause(false);
	UGameplayStatics::OpenLevel(Controller->GetWorld(), MapLevelName);
}

float UACD_GameFlowSubsystem::GetMapLoadProgress() const
{
	if (!bMapLoadInProgress) return LastKnownLoadProgress;
	const float Percentage = GetAsyncLoadPercentage(MapPackageName);
	if (Percentage >= 0.0f)
	{
		LastKnownLoadProgress = FMath::Clamp(Percentage / 100.0f, 0.0f, 1.0f);
	}
	return LastKnownLoadProgress;
}

void UACD_GameFlowSubsystem::ReturnToMainMenu(AACD_PlayerController* Controller)
{
	if (!IsValid(Controller) || !Controller->GetWorld() || bMapLoadInProgress) return;
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(Controller->GetWorld(), true);
	if (LevelName.IsEmpty()) return;

	NextStartRequest = EACD_GameStartRequest::MainMenu;
	Controller->SetPause(false);
	UGameplayStatics::OpenLevel(Controller->GetWorld(), FName(*LevelName));
}
