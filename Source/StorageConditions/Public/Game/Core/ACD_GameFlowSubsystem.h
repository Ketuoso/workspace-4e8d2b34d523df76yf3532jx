// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/UObjectGlobals.h"
#include "ACD_GameFlowSubsystem.generated.h"

class AACD_PlayerController;
class UPackage;

UENUM()
enum class EACD_GameStartRequest : uint8
{
	None,
	Splash,
	MainMenu,
	NewGame,
	LoadGame
};

/** Сохраняет намерение перехода между перезагрузками одной игровой карты. */
UCLASS()
class STORAGECONDITIONS_API UACD_GameFlowSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	EACD_GameStartRequest ConsumeStartRequest();

	bool BeginNewGame(AACD_PlayerController* Controller);
	bool BeginLoadGame(AACD_PlayerController* Controller, FText& OutError);
	void ReturnToMainMenu(AACD_PlayerController* Controller);

	float GetMapLoadProgress() const;
	bool IsMapLoadInProgress() const { return bMapLoadInProgress; }

private:
	EACD_GameStartRequest NextStartRequest = EACD_GameStartRequest::Splash;
	TWeakObjectPtr<AACD_PlayerController> RequestingController;
	FName MapPackageName = NAME_None;
	FName MapLevelName = NAME_None;
	bool bMapLoadInProgress = false;
	mutable float LastKnownLoadProgress = 0.0f;

	bool BeginMapLoad(EACD_GameStartRequest Request, AACD_PlayerController* Controller, FText& OutError);
	void HandleMapPackageLoaded(const FName& PackageName, UPackage* LoadedPackage, EAsyncLoadingResult::Type Result);
};
