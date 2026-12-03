

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interface/WP_Interactable.h"
#include "Core/Actor/PowerRouting/PowerTileConfig.h"
#include "PR_PowerTile.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnUpdateTilesState);

class PowerTileConfig;

UENUM(BlueprintType)
enum class EPowerTileState : uint8
{
	Powered,
	Unpowered
};

USTRUCT(BlueprintType)
struct FPR_Connections
{
	GENERATED_BODY()


	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUp = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRight = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bDown = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bLeft = false;
};

UCLASS()
class SPHEREIMPULSE_API APR_PowerTile : public AActor, public IWP_Interactable
{
	GENERATED_BODY()
	
public:	

	APR_PowerTile();

	void SetSettingsTile(EPR_TileType NewTileType);
	void SetConnetions(bool NewUp, bool NewRight, bool NewDown, bool NewLeft);

	bool GetUpConnection() { return CurrentTileConnections.bUp; }
	bool GetRightConnection() { return CurrentTileConnections.bRight; }
	bool GetDownConnection() { return CurrentTileConnections.bDown; }
	bool GetLeftConnection() { return CurrentTileConnections.bLeft; }

	EPowerTileState GetPowerState() { return CurrentPowerTileState; }
	EPR_TileType GetTileType() { return TileType; }

	void SetPowerTile(EPowerTileState NewPowerState);

	FOnUpdateTilesState OnUpdateTilesStateDelegate;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void Interact_Implementation(APlayerController* InteractingController, FHitResult HitResult) override;
	virtual bool CanInteract_Implementation(APlayerController* InteractingController) const override;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Button") FLinearColor ActiveColor = FLinearColor::Green;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Button") FLinearColor DeactiveColor = FLinearColor::Red;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Button") TObjectPtr<UStaticMeshComponent> Tile;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Button") TObjectPtr<USceneComponent> SceneRootComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config") TObjectPtr<UPowerTileConfig> TileConfig = nullptr;

private:	

	void RotateConnections();

	UPROPERTY() UMaterialInstanceDynamic* TileMID;
	UPROPERTY() EPowerTileState CurrentPowerTileState = EPowerTileState::Unpowered;
	UPROPERTY() FPR_Connections CurrentTileConnections;
 	UPROPERTY(EditAnywhere) EPR_TileType TileType = EPR_TileType::None;


	bool bMove = false;
	bool bRotate = false;
	float MinLocationZ = 25;
	float MaxLocationZ = 50;
	float Alpha = 0.f;
	float AlphaRotate = 0.f;
	float AlphaSpeedRotate = 2.f;
	float AlphaSpeed = 2.f;
	bool bUp = true;

	FRotator CurrentTileRotator = FRotator::ZeroRotator;
};
