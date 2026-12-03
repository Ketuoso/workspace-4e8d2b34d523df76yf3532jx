


#include "Core/Actor/PowerRouting/PR_PowerTile.h"



APR_PowerTile::APR_PowerTile()
{

	PrimaryActorTick.bCanEverTick = true;

	SceneRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Tile = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tile"));
	RootComponent = SceneRootComponent;
	Tile->SetupAttachment(SceneRootComponent);

}

void APR_PowerTile::SetSettingsTile(EPR_TileType NewTileType)
{

	//if (TileType == NewTileType) return; // для None случаев
	TileType = NewTileType;

	
	if (IsValid(TileConfig))
	{
		Tile->SetStaticMesh(TileConfig->FindMeshByType(TileType));
		TileMID = Tile->CreateDynamicMaterialInstance(1);
	}

	switch (TileType)
	{
	case EPR_TileType::None:
	{

		SetConnetions(false, false, false, false);
		break;
	}
	case EPR_TileType::Straight:
	{
		SetConnetions(true, false, true, false);
		break;
	}
	case EPR_TileType::Corner:
	{
		SetConnetions(true, false, false, true);
		break;
	}
	case EPR_TileType::Cross:
	{
		SetConnetions(true, true, true, true);
		break;
	}
	case EPR_TileType::TJunction:
	{
		SetConnetions(true, false, true, true);
		break;
	}
	case EPR_TileType::Emitter:
	{
		if (TileMID)
		{
			TileMID->SetVectorParameterValue(TEXT("AlarmColor"), ActiveColor);
		}
		SetConnetions(false, true, false, false);
		break;
	}
	case EPR_TileType::Receiver:
	{
		SetConnetions(false, true, false, false);
		break;
	}
	default:
		break;
	}
}

void APR_PowerTile::SetConnetions(bool NewUp, bool NewRight, bool NewDown, bool NewLeft)
{
	CurrentTileConnections.bUp = NewUp;
	CurrentTileConnections.bRight = NewRight;
	CurrentTileConnections.bDown = NewDown;
	CurrentTileConnections.bLeft = NewLeft;
}


void APR_PowerTile::SetPowerTile(EPowerTileState NewPowerState)
{
	if (NewPowerState == CurrentPowerTileState) return;
	CurrentPowerTileState = NewPowerState;

	switch (CurrentPowerTileState)
	{
	case EPowerTileState::Powered:
	{
		if (TileMID)
		{
			TileMID->SetVectorParameterValue(TEXT("AlarmColor"), ActiveColor);
		}

		break;
	}
	case EPowerTileState::Unpowered:
	{
		if (TileMID)
		{
			TileMID->SetVectorParameterValue(TEXT("AlarmColor"), DeactiveColor);
		}
		break;
	}
	default:
		break;
	}
			
}

void APR_PowerTile::BeginPlay()
{
	Super::BeginPlay();
	
	SetActorTickEnabled(false);
	CurrentTileRotator = Tile->GetRelativeRotation();
}


void APR_PowerTile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bMove)
	{
		float Step = AlphaSpeed * DeltaTime;
		if (!bUp)
		{
			Step *= -1.f;
		}
		Alpha += Step;
		Alpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
		float CurrentSLocationZ = FMath::Lerp(MinLocationZ, MaxLocationZ, Alpha);
		Tile->SetRelativeLocation(FVector(0.f, 0.f, CurrentSLocationZ));
		if (Alpha <= 0.0f)
		{
			bUp = true;
			bMove = false;
			SetActorTickEnabled(false);
			OnUpdateTilesStateDelegate.Broadcast();
		}
		if (Alpha >= 1.0f)
		{
			bUp = false;
			bMove = false;
			bRotate = true;
		}
	}
	if (bRotate)
	{
		float Step = AlphaSpeedRotate * DeltaTime;
		AlphaRotate += Step;
		AlphaRotate = FMath::Clamp(AlphaRotate, 0.0f, 1.0f);
		float CurrentRotate = FMath::Lerp(CurrentTileRotator.Yaw, CurrentTileRotator.Yaw + 90, AlphaRotate);
		Tile->SetRelativeRotation(FRotator(0.f, CurrentRotate, 0.f));
		if (AlphaRotate >= 1.0f)
		{
			CurrentTileRotator.Yaw += 90.f;
			AlphaRotate = 0.f;
			bRotate = false;
			bMove = true;
			RotateConnections();
		}
	}
}

void APR_PowerTile::Interact_Implementation(APlayerController* InteractingController, FHitResult HitResult)
{
	if (!CanInteract_Implementation(InteractingController)) return;
	SetActorTickEnabled(true);
	bMove = true;
}

bool APR_PowerTile::CanInteract_Implementation(APlayerController* InteractingController) const
{
	if (TileType == EPR_TileType::None) return false;
	if (TileType == EPR_TileType::Receiver) return false;
	if (TileType == EPR_TileType::Emitter) return false;
	if (bMove || bRotate) return false;
	return true;
}

void APR_PowerTile::RotateConnections()
{
	bool OldUp = CurrentTileConnections.bUp;
	bool OldRight = CurrentTileConnections.bRight;
	bool OldDown = CurrentTileConnections.bDown;
	bool OldLeft = CurrentTileConnections.bLeft;

	SetConnetions(OldLeft,OldUp,OldRight,OldDown);
}

