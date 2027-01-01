// Ketuoso Games

#include "Game/Items/ACD_ItemBase.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AACD_ItemBase::AACD_ItemBase()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> VisualMaterialAsset(
		TEXT("/Game/Materials/M_ItemVisualProperties.M_ItemVisualProperties"));
	if (VisualMaterialAsset.Succeeded())
	{
		VisualPropertiesMaterial = VisualMaterialAsset.Object;
	}

	InitializeVisualPropertyParameters();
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

	// ShiftManager задаёт данные до FinishSpawningActor. Материал создаётся после инициализации актора.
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

void AACD_ItemBase::InitializeVisualPropertyParameters()
{
	VisualPropertyParameters.Reset();

	auto AddParameter = [this](const TCHAR* TagName, const FName& ParameterName)
	{
		const FGameplayTag PropertyTag = FGameplayTag::RequestGameplayTag(FName(TagName), false);
		if (PropertyTag.IsValid())
		{
			VisualPropertyParameters.Add(PropertyTag, ParameterName);
		}
	};

	AddParameter(TEXT("Property.Visual.Rust"), TEXT("RustAmount"));
	AddParameter(TEXT("Property.Visual.Dirt"), TEXT("DirtAmount"));
	AddParameter(TEXT("Property.Visual.Worn"), TEXT("WornAmount"));
	AddParameter(TEXT("Property.Visual.Scratches"), TEXT("ScratchesAmount"));
	AddParameter(TEXT("Property.Visual.Dents"), TEXT("DentsAmount"));
	AddParameter(TEXT("Property.Visual.Cracks"), TEXT("CracksAmount"));
	AddParameter(TEXT("Property.Visual.Discoloration"), TEXT("DiscolorationAmount"));
	AddParameter(TEXT("Property.Visual.Patina"), TEXT("PatinaAmount"));
	AddParameter(TEXT("Property.Visual.ChippedPaint"), TEXT("ChippedPaintAmount"));
	AddParameter(TEXT("Property.Visual.Stains"), TEXT("StainsAmount"));
}

void AACD_ItemBase::RebuildVisualProperties()
{
	ClearVisualProperties();
	if (!ItemMesh || !ItemMesh->GetStaticMesh() || !VisualPropertiesMaterial)
	{
		return;
	}

	VisualPropertiesMID = UMaterialInstanceDynamic::Create(VisualPropertiesMaterial, this);
	if (!VisualPropertiesMID)
	{
		return;
	}

	for (const TPair<FGameplayTag, FName>& ParameterPair : VisualPropertyParameters)
	{
		if (ParameterPair.Value.IsNone())
		{
			continue;
		}
		const float PropertyAmount = ItemData.PropertyTags.HasTag(ParameterPair.Key) ? 1.0f : 0.0f;
		VisualPropertiesMID->SetScalarParameterValue(ParameterPair.Value, PropertyAmount);
	}

	// Применяется один раз и остаётся на предмете независимо от выбранного инструмента.
	ItemMesh->SetOverlayMaterial(VisualPropertiesMID);
}

void AACD_ItemBase::ClearVisualProperties()
{
	if (ItemMesh)
	{
		ItemMesh->SetOverlayMaterial(nullptr);
	}
	VisualPropertiesMID = nullptr;
}
