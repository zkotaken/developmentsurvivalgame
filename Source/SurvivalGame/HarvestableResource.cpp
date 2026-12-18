// Copyright V Game Development.

#include "HarvestableResource.h"
#include "SurvivalCharacter.h"
#include "SurvivalStatsComponent.h"
#include "InventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"

namespace
{
	struct FResourceLook
	{
		UStaticMesh* BaseMesh = nullptr;
		FVector BaseScale = FVector::OneVector;
		FLinearColor BaseColor = FLinearColor::White;
		bool bHasCrown = false;
		FVector CrownScale = FVector::OneVector;
		FVector CrownOffset = FVector::ZeroVector;
		FLinearColor CrownColor = FLinearColor::White;
	};
}

static UStaticMesh* GCylinder = nullptr;
static UStaticMesh* GSphere = nullptr;
static UStaticMesh* GCone = nullptr;
static UStaticMesh* GCube = nullptr;
static UMaterialInterface* GShapeMaterial = nullptr;

AHarvestableResource::AHarvestableResource()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	GCylinder = CylinderFinder.Object;
	GSphere = SphereFinder.Object;
	GCone = ConeFinder.Object;
	GCube = CubeFinder.Object;
	GShapeMaterial = MaterialFinder.Object;

	// The actor's origin sits on the ground; meshes are lifted above it in ApplyLook.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	Crown = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crown"));
	Crown->SetupAttachment(Mesh);
	Crown->SetCollisionProfileName(TEXT("BlockAll"));
}

void AHarvestableResource::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyLook();
}

void AHarvestableResource::BeginPlay()
{
	Super::BeginPlay();
	// Set here rather than in OnConstruction: placed actors do not rerun construction when a level loads or PIE starts.
	HitsRemaining = MaxHits;
	SetDepleted(false);
}

void AHarvestableResource::ApplyLook()
{
	FResourceLook Look;
	switch (ResourceType)
	{
	case EResourceType::Tree:
		Look.BaseMesh = GCylinder;
		Look.BaseScale = FVector(0.4f, 0.4f, 4.f);
		Look.BaseColor = FLinearColor(0.25f, 0.15f, 0.07f);
		Look.bHasCrown = true;
		Look.CrownScale = FVector(3.f, 3.f, 4.5f);
		Look.CrownOffset = FVector(0.f, 0.f, 350.f);
		Look.CrownColor = FLinearColor(0.08f, 0.25f, 0.08f);
		break;
	case EResourceType::Rock:
		Look.BaseMesh = GSphere;
		Look.BaseScale = FVector(2.2f, 1.8f, 1.2f);
		Look.BaseColor = FLinearColor(0.35f, 0.35f, 0.33f);
		break;
	case EResourceType::BerryBush:
		Look.BaseMesh = GSphere;
		Look.BaseScale = FVector(1.2f, 1.2f, 0.9f);
		Look.BaseColor = FLinearColor(0.12f, 0.3f, 0.1f);
		Look.bHasCrown = true;
		Look.CrownScale = FVector(0.35f);
		Look.CrownOffset = FVector(30.f, 30.f, 40.f);
		Look.CrownColor = FLinearColor(0.5f, 0.02f, 0.1f);
		break;
	case EResourceType::Water:
		Look.BaseMesh = GCylinder;
		Look.BaseScale = FVector(4.f, 4.f, 0.05f);
		Look.BaseColor = FLinearColor(0.05f, 0.2f, 0.4f);
		break;
	}

	Mesh->SetStaticMesh(Look.BaseMesh);
	Mesh->SetRelativeScale3D(Look.BaseScale);
	// Engine basic shapes are 100 cm and centred on their pivot. Rocks sink a little into the ground.
	const float SinkFactor = ResourceType == EResourceType::Rock ? 0.6f : 1.f;
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 50.f * Look.BaseScale.Z * SinkFactor));

	Crown->SetVisibility(Look.bHasCrown && !bDepleted);
	Crown->SetCollisionEnabled(Look.bHasCrown && !bDepleted ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	if (Look.bHasCrown)
	{
		Crown->SetStaticMesh(ResourceType == EResourceType::Tree ? GCone : GSphere);
		// Crown is attached to the scaled base, so undo the base scale for its own size and offset.
		Crown->SetRelativeScale3D(Look.CrownScale / Look.BaseScale);
		Crown->SetRelativeLocation(Look.CrownOffset / Look.BaseScale);
	}

	if (GShapeMaterial)
	{
		if (UMaterialInstanceDynamic* BaseMID = Mesh->CreateDynamicMaterialInstance(0, GShapeMaterial))
		{
			BaseMID->SetVectorParameterValue(TEXT("Color"), Look.BaseColor);
		}
		if (Look.bHasCrown)
		{
			if (UMaterialInstanceDynamic* CrownMID = Crown->CreateDynamicMaterialInstance(0, GShapeMaterial))
			{
				CrownMID->SetVectorParameterValue(TEXT("Color"), Look.CrownColor);
			}
		}
	}
}

FName AHarvestableResource::GetItemId() const
{
	switch (ResourceType)
	{
	case EResourceType::Tree: return TEXT("Wood");
	case EResourceType::Rock: return TEXT("Stone");
	case EResourceType::BerryBush: return TEXT("Berries");
	default: return NAME_None;
	}
}

FText AHarvestableResource::GetPromptText() const
{
	switch (ResourceType)
	{
	case EResourceType::Tree: return NSLOCTEXT("V", "ChopTree", "[E] Chop tree");
	case EResourceType::Rock: return NSLOCTEXT("V", "MineRock", "[E] Mine rock");
	case EResourceType::BerryBush: return NSLOCTEXT("V", "PickBerries", "[E] Pick berries");
	case EResourceType::Water: return NSLOCTEXT("V", "Drink", "[E] Drink");
	}
	return FText::GetEmpty();
}

EHarvestResult AHarvestableResource::Harvest(ASurvivalCharacter* Harvester)
{
	if (bDepleted || !Harvester)
	{
		return EHarvestResult::Unavailable;
	}
	USurvivalStatsComponent* Stats = Harvester->GetStats();
	UInventoryComponent* Inventory = Harvester->GetInventory();
	if (!Stats || !Inventory || Stats->IsDead())
	{
		return EHarvestResult::Unavailable;
	}

	if (ResourceType == EResourceType::Water)
	{
		if (Stats->Thirst >= Stats->MaxThirst - 1.f)
		{
			return EHarvestResult::NotThirsty;
		}
		Stats->Drink(25.f);
		return EHarvestResult::Drank;
	}

	// Check every cost before paying any of them, so a failed attempt loses nothing.
	const FName ItemId = GetItemId();
	// The right tool doubles the yield: a hatchet for trees, a pickaxe for rocks.
	const FName ToolId = ResourceType == EResourceType::Tree ? FName(TEXT("StoneHatchet"))
		: ResourceType == EResourceType::Rock ? FName(TEXT("StonePickaxe")) : NAME_None;
	const int32 Yield = (!ToolId.IsNone() && Inventory->HasItems(ToolId, 1)) ? YieldPerHit * 2 : YieldPerHit;
	if (Inventory->GetRoomFor(ItemId) < Yield)
	{
		return EHarvestResult::InventoryFull;
	}
	if (!Stats->TryConsumeStamina(StaminaCostPerHit))
	{
		return EHarvestResult::TooTired;
	}

	Inventory->AddItem(ItemId, Yield);
	HitsRemaining = FMath::Max(HitsRemaining - 1, 0);
	if (HitsRemaining == 0)
	{
		SetDepleted(true);
		if (RespawnSeconds > 0.f)
		{
			GetWorldTimerManager().SetTimer(RespawnTimer, this, &AHarvestableResource::Respawn, RespawnSeconds, false);
		}
	}
	return EHarvestResult::Gathered;
}

void AHarvestableResource::SetDepleted(bool bNewDepleted)
{
	bDepleted = bNewDepleted;
	SetActorHiddenInGame(bDepleted);
	SetActorEnableCollision(!bDepleted);
}

void AHarvestableResource::Respawn()
{
	HitsRemaining = MaxHits;
	SetDepleted(false);
}
