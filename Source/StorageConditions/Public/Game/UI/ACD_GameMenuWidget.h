// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ACD_GameMenuWidget.generated.h"

class AACD_PlayerController;
class UButton;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

UENUM()
enum class EACD_GameMenuMode : uint8
{
	Splash,
	MainMenu,
	Pause,
	Loading
};

UCLASS()
class STORAGECONDITIONS_API UACD_GameMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	EACD_GameMenuMode InitialMode = EACD_GameMenuMode::MainMenu;
	EACD_GameMenuMode GetMenuMode() const { return CurrentMode; }
	void SetMenuMode(EACD_GameMenuMode NewMode);
	void SetStatusMessage(const FText& Message);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY(Transient) TObjectPtr<AACD_PlayerController> PC = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PercentText = nullptr;
	UPROPERTY(Transient) TObjectPtr<UProgressBar> LoadProgressBar = nullptr;
	UPROPERTY(Transient) TObjectPtr<UButton> LoadButton = nullptr;

	EACD_GameMenuMode CurrentMode = EACD_GameMenuMode::MainMenu;
	float SplashElapsed = 0.0f;
	float ProgressRefreshElapsed = 0.0f;

	void BuildLayout();
	UTextBlock* AddText(UVerticalBox* Parent, const FText& Text, int32 Size, FLinearColor Color, FMargin Padding);
	UButton* AddButton(UVerticalBox* Parent, const FText& Text);
	void RefreshLoadAvailability();

	UFUNCTION() void StartNewGame();
	UFUNCTION() void LoadSavedGame();
	UFUNCTION() void QuitApplication();
	UFUNCTION() void ResumeGame();
	UFUNCTION() void SaveProgress();
	UFUNCTION() void SaveProgressAndExit();
	UFUNCTION() void ExitWithoutSaving();
};
