// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Game/Tools/ACD_ToolBase.h"
#include "ACD_ScalesTool.generated.h"

class AACD_ItemBase;
class UUserWidget;

UCLASS(Blueprintable)
class STORAGECONDITIONS_API AACD_ScalesTool : public AACD_ToolBase
{
	GENERATED_BODY()

public:

	AACD_ScalesTool();

	virtual void Activated_Implementation(AACD_PlayerController* Interactor) override;
	virtual void Deactivated_Implementation(AACD_PlayerController* Interactor) override;

	// Ставит предмет нижней границей меша на InspectionPoint независимо от pivot.
	UFUNCTION(BlueprintCallable, Category = "Scales|Placement")
	void PlaceItemOnPlatform(AACD_ItemBase* Item);

	// Запускает одно измерение. Повторный вызов после завершения обновляет результат.
	UFUNCTION(BlueprintCallable, Category = "Scales")
	void StartWeighing(AACD_ItemBase* Item);

	UFUNCTION(BlueprintPure, Category = "Scales")
	float GetLastMeasuredMassGrams() const { return LastMeasuredMassGrams; }

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> ScalesWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scales", meta = (ClampMin = "0.0"))
	float WeighingDuration = 0.6f;

	// 1 — обычные электронные весы, 0.1 — более точный будущий тир.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scales", meta = (ClampMin = "0.01"))
	float PrecisionGrams = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scales|Placement", meta = (ClampMin = "0.0"))
	float SurfaceClearance = 0.1f;

private:

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ScalesWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AACD_ItemBase> ItemToWeigh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Scales", meta = (AllowPrivateAccess = "true"))
	float LastMeasuredMassGrams = 0.0f;

	FTimerHandle WeighingTimer;
	bool bIsWeighing = false;

	void CompleteWeighing();
	void SetStatus(const FText& StatusText);
	void SetWeight(float MassGrams, const FText& MassText);
};
