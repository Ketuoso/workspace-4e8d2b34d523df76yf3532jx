// Ketuoso Games

#include "Game/Items/ACD_ItemBase.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "UObject/ConstructorHelpers.h"

AACD_ItemBase::AACD_ItemBase()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PatchMeshAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PatchMeshAsset.Succeeded())
	{
		VisualPatchMesh = PatchMeshAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PatchMaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (PatchMaterialAsset.Succeeded())
	{
		VisualPatchMaterial = PatchMaterialAsset.Object;
	}

	InitializeDefaultVisualPropertyStyles();
}

void AACD_ItemBase::BeginPlay()
{
	Super::BeginPlay();
	RebuildVisualProperties();
}

void AACD_ItemBase::SetItemData(const FACD_AnomalyData& NewItemData)
{
	ItemData = NewItemData;

	if (!ItemMesh)
	{
		return;
	}

	ItemMesh->SetStaticMesh(ItemData.Mesh);
	ItemMesh->SetRelativeLocation(ItemData.MeshOffset);
	ItemMesh->SetRelativeRotation(ItemData.MeshRotation);
	ItemMesh->SetRelativeScale3D(ItemData.MeshScale);

	// ShiftManager задаёт данные до FinishSpawningActor. В этот момент компоненты создавать рано.
	if (HasActorBegunPlay())
	{
		RebuildVisualProperties();
	}
}

void AACD_ItemBase::SetInspectorProfile(const FACD_InspectorProfile& NewInspectorProfile)
{
	InspectorProfile = NewInspectorProfile;
}

void AACD_ItemBase::SetIncomingReportData(const FACD_IncomingReportData& NewReportData)
{
	IncomingReportData = NewReportData;
}

void AACD_ItemBase::RotateItem(FVector2D ActionValue)
{
	const float YawDegrees = ActionValue.X * RotationSensitivity;
	const float PitchDegrees = ActionValue.Y * RotationSensitivity;
	const FQuat YawRotation(FVector::UpVector, FMath::DegreesToRadians(YawDegrees));
	const FQuat PitchRotation(FVector::RightVector, FMath::DegreesToRadians(PitchDegrees));
	const FQuat DeltaRotation = YawRotation * PitchRotation;

	const FBox MeshBounds = GetItemMeshBounds();
	if (!MeshBounds.IsValid)
	{
		SetActorRotation((DeltaRotation * GetActorQuat()).Rotator());
		return;
	}

	// Вращаем модель вокруг центра её Bounds, а не вокруг произвольного Actor Pivot.
	const FVector RotationCenter = MeshBounds.GetCenter();
	const FVector NewActorLocation = RotationCenter + DeltaRotation.RotateVector(GetActorLocation() - RotationCenter);
	const FRotator NewActorRotation = (DeltaRotation * GetActorQuat()).Rotator();
	SetActorLocationAndRotation(NewActorLocation, NewActorRotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void AACD_ItemBase::SetVisualPropertiesVisible(bool bVisible)
{
	bVisualPropertiesVisible = bVisible;
	for (UStaticMeshComponent* PropertyComponent : VisualPropertyComponents)
	{
		if (IsValid(PropertyComponent))
		{
			PropertyComponent->SetVisibility(bVisible);
			PropertyComponent->SetHiddenInGame(!bVisible);
		}
	}
}

FBox AACD_ItemBase::GetItemMeshBounds() const
{
	if (!ItemMesh || !ItemMesh->GetStaticMesh())
	{
		return FBox(ForceInit);
	}
	return ItemMesh->CalcBounds(ItemMesh->GetComponentToWorld()).Box;
}

void AACD_ItemBase::MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation)
{
	SetActorLocationAndRotation(TargetLocation, TargetRotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void AACD_ItemBase::InitializeDefaultVisualPropertyStyles()
{
	VisualPropertyStyles.Reset();

	auto AddStyle = [this](const TCHAR* TagName, const FLinearColor& Color, int32 PatchCount, float SizeMultiplier, float AspectRatio)
	{
		const FGameplayTag PropertyTag = FGameplayTag::RequestGameplayTag(FName(TagName), false);
		if (!PropertyTag.IsValid())
		{
			return;
		}
		FACD_VisualPropertyStyle Style;
		Style.Color = Color;
		Style.PatchCount = PatchCount;
		Style.SizeMultiplier = SizeMultiplier;
		Style.AspectRatio = AspectRatio;
		VisualPropertyStyles.Add(PropertyTag, Style);
	};

	AddStyle(TEXT("Property.Visual.Rust"), FLinearColor(0.32f, 0.065f, 0.012f), 8, 1.0f, 0.80f);
	AddStyle(TEXT("Property.Visual.Dirt"), FLinearColor(0.035f, 0.025f, 0.015f), 10, 1.25f, 0.90f);
	AddStyle(TEXT("Property.Visual.Worn"), FLinearColor(0.38f, 0.37f, 0.32f), 5, 1.10f, 0.35f);
	AddStyle(TEXT("Property.Visual.Scratches"), FLinearColor(0.60f, 0.60f, 0.56f), 7, 1.15f, 0.07f);
	AddStyle(TEXT("Property.Visual.Dents"), FLinearColor(0.055f, 0.060f, 0.065f), 4, 0.90f, 0.65f);
	AddStyle(TEXT("Property.Visual.Cracks"), FLinearColor(0.012f, 0.012f, 0.012f), 5, 1.50f, 0.045f);
	AddStyle(TEXT("Property.Visual.Discoloration"), FLinearColor(0.20f, 0.16f, 0.075f), 4, 1.70f, 0.90f);
	AddStyle(TEXT("Property.Visual.Patina"), FLinearColor(0.035f, 0.24f, 0.16f), 7, 1.10f, 0.85f);
	AddStyle(TEXT("Property.Visual.ChippedPaint"), FLinearColor(0.085f, 0.070f, 0.050f), 8, 0.90f, 0.75f);
	AddStyle(TEXT("Property.Visual.Stains"), FLinearColor(0.13f, 0.075f, 0.025f), 6, 1.45f, 0.85f);
}

void AACD_ItemBase::RebuildVisualProperties()
{
	ClearVisualProperties();
	if (!ItemMesh || !ItemMesh->GetStaticMesh() || !VisualPatchMesh || !VisualPatchMaterial)
	{
		return;
	}

	TArray<FGameplayTag> PropertyTags;
	ItemData.PropertyTags.GetGameplayTagArray(PropertyTags);
	for (const FGameplayTag& PropertyTag : PropertyTags)
	{
		if (!PropertyTag.IsValid())
		{
			continue;
		}

		const FACD_VisualPropertyStyle DefaultStyle;
		const FACD_VisualPropertyStyle* ConfiguredStyle = VisualPropertyStyles.Find(PropertyTag);
		CreateVisualPatchesForProperty(PropertyTag, ConfiguredStyle ? *ConfiguredStyle : DefaultStyle);
	}
	SetVisualPropertiesVisible(false);
}

void AACD_ItemBase::ClearVisualProperties()
{
	for (UStaticMeshComponent* PropertyComponent : VisualPropertyComponents)
	{
		if (IsValid(PropertyComponent))
		{
			PropertyComponent->DestroyComponent();
		}
	}
	VisualPropertyComponents.Reset();
}

void AACD_ItemBase::CreateVisualPatchesForProperty(const FGameplayTag& PropertyTag, const FACD_VisualPropertyStyle& Style)
{
	const UStaticMesh* SourceMesh = ItemMesh ? ItemMesh->GetStaticMesh() : nullptr;
	if (!SourceMesh)
	{
		return;
	}

	const FBoxSphereBounds SourceBounds = SourceMesh->GetBounds();
	const FVector BoundsMin = SourceBounds.Origin - SourceBounds.BoxExtent;
	const FVector BoundsMax = SourceBounds.Origin + SourceBounds.BoxExtent;
	const float MaxDimension = SourceBounds.BoxExtent.GetMax() * 2.0f;
	if (MaxDimension <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const int32 StreamSeed = static_cast<int32>(GetTypeHash(PropertyTag) ^ GetTypeHash(ItemData.ItemID));
	FRandomStream Random(StreamSeed);
	const int32 PatchCount = FMath::Clamp(Style.PatchCount, 1, 32);
	const int32 FaceOffset = Random.RandRange(0, 5);

	for (int32 PatchIndex = 0; PatchIndex < PatchCount; ++PatchIndex)
	{
		UStaticMeshComponent* Patch = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		if (!Patch)
		{
			continue;
		}
		Patch->SetMobility(EComponentMobility::Movable);
		Patch->SetStaticMesh(VisualPatchMesh);
		Patch->AttachToComponent(ItemMesh, FAttachmentTransformRules::KeepRelativeTransform);
		Patch->RegisterComponent();
		Patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Patch->SetCastShadow(false);

		const float PatchSize = FMath::Clamp(
			MaxDimension * 0.16f * Style.SizeMultiplier * Random.FRandRange(0.65f, 1.25f),
			0.75f,
			20.0f);
		const float PatchScale = PatchSize / 100.0f; // Engine Plane имеет размер 100 x 100 см.
		Patch->SetRelativeScale3D(FVector(PatchScale, PatchScale * FMath::Max(0.02f, Style.AspectRatio), 1.0f));

		const int32 FaceIndex = (PatchIndex + FaceOffset) % 6;
		FVector Normal = FVector::UpVector;
		FVector PatchLocation = SourceBounds.Origin;
		const float SurfaceOffset = 0.08f;

		auto RandomRangeInside = [&Random](float Min, float Max)
		{
			const float Margin = (Max - Min) * 0.18f;
			return Random.FRandRange(Min + Margin, Max - Margin);
		};

		switch (FaceIndex)
		{
		case 0: // +X
			Normal = FVector::XAxisVector;
			PatchLocation.X = BoundsMax.X + SurfaceOffset;
			PatchLocation.Y = RandomRangeInside(BoundsMin.Y, BoundsMax.Y);
			PatchLocation.Z = RandomRangeInside(BoundsMin.Z, BoundsMax.Z);
			break;
		case 1: // -X
			Normal = -FVector::XAxisVector;
			PatchLocation.X = BoundsMin.X - SurfaceOffset;
			PatchLocation.Y = RandomRangeInside(BoundsMin.Y, BoundsMax.Y);
			PatchLocation.Z = RandomRangeInside(BoundsMin.Z, BoundsMax.Z);
			break;
		case 2: // +Y
			Normal = FVector::YAxisVector;
			PatchLocation.X = RandomRangeInside(BoundsMin.X, BoundsMax.X);
			PatchLocation.Y = BoundsMax.Y + SurfaceOffset;
			PatchLocation.Z = RandomRangeInside(BoundsMin.Z, BoundsMax.Z);
			break;
		case 3: // -Y
			Normal = -FVector::YAxisVector;
			PatchLocation.X = RandomRangeInside(BoundsMin.X, BoundsMax.X);
			PatchLocation.Y = BoundsMin.Y - SurfaceOffset;
			PatchLocation.Z = RandomRangeInside(BoundsMin.Z, BoundsMax.Z);
			break;
		case 4: // +Z
			Normal = FVector::ZAxisVector;
			PatchLocation.X = RandomRangeInside(BoundsMin.X, BoundsMax.X);
			PatchLocation.Y = RandomRangeInside(BoundsMin.Y, BoundsMax.Y);
			PatchLocation.Z = BoundsMax.Z + SurfaceOffset;
			break;
		default: // -Z
			Normal = -FVector::ZAxisVector;
			PatchLocation.X = RandomRangeInside(BoundsMin.X, BoundsMax.X);
			PatchLocation.Y = RandomRangeInside(BoundsMin.Y, BoundsMax.Y);
			PatchLocation.Z = BoundsMin.Z - SurfaceOffset;
			break;
		}

		Patch->SetRelativeLocation(PatchLocation);
		Patch->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector, Normal).Rotator());

		if (UMaterialInstanceDynamic* PatchMaterial = UMaterialInstanceDynamic::Create(VisualPatchMaterial, this))
		{
			PatchMaterial->SetVectorParameterValue(TEXT("Color"), Style.Color);
			Patch->SetMaterial(0, PatchMaterial);
		}

		Patch->SetVisibility(bVisualPropertiesVisible);
		Patch->SetHiddenInGame(!bVisualPropertiesVisible);
		VisualPropertyComponents.Add(Patch);
	}
}
