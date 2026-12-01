

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interface/FR_Interactable.h"
#include "FR_ControlPanel.generated.h"

class AFR_CharacterBase;
class UFR_ObjectiveSourceComponent;

UENUM()
enum class EFR_ControlPanelState : uint8
{
	ReadyForDiagnosis,
	ReadyForRepair,
	Repairing,
	Repaired
};

enum class EFR_ControlPanelInteractionAction : uint8
{
	None,
	Press,
	Repair
};

UCLASS()
class FALSEROUTES_API AFR_ControlPanel : public AActor, public IFR_Interactable
{
	GENERATED_BODY()
	
public:	

	AFR_ControlPanel();

	virtual void Interact_Implementation(AFR_CharacterBase* Interactor) override;
	virtual bool CanInteract_Implementation(AFR_CharacterBase* Interactor) override;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Repair", meta = (ClampMin = "0.0")) float RepairDuration = 1.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Repair") EFR_ControlPanelState ControlPanelState = EFR_ControlPanelState::ReadyForDiagnosis;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Objectives") TObjectPtr<UFR_ObjectiveSourceComponent> ObjectiveSource;

private:

	EFR_ControlPanelInteractionAction ResolveInteractionAction(AFR_CharacterBase* Interactor) const;
	void PressPanel(AFR_CharacterBase* Interactor);
	void StartRepair(AFR_CharacterBase* Interactor);
	void CompleteRepair();
	void CancelRepair();
	bool ResolveObjectiveId(FName SourceNodeId, FName& OutObjectiveId) const;

	FTimerHandle RepairTimerHandle;
	TWeakObjectPtr<AFR_CharacterBase> RepairInstigator;

};
