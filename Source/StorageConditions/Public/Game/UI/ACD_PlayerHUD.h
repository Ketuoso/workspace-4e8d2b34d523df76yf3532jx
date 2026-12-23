// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ACD_PlayerHUD.generated.h"

class UUserWidget;

/**
 * 
 */
UCLASS(Blueprintable)
class STORAGECONDITIONS_API AACD_PlayerHUD : public AHUD
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void SetInteractionText(const FText& NewInteractionText);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void SetToolNavigation(
		const FText& PreviousToolName,
		const FText& CurrentToolName,
		const FText& NextToolName,
		bool bCanNavigate);

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Назначить WBP_PlayerHUD в Blueprint-классе, унаследованном от ACD_PlayerHUD.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> PlayerHUDWidgetClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UUserWidget> PlayerHUDWidget = nullptr;

private:

	FText CachedInteractionText;
	FText CachedPreviousToolName;
	FText CachedCurrentToolName;
	FText CachedNextToolName;
	bool bCachedCanNavigate = false;

	void ApplyInteractionText();
	void ApplyToolNavigation();
};
