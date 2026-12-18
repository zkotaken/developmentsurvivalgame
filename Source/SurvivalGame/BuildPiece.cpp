// Copyright V Game Development.

#include "BuildPiece.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ABuildPiece::ABuildPiece()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetStaticMesh(CubeFinder.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}

void ABuildPiece::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// The engine cube is 100 cm and centred on its pivot. The actor's origin is the bottom centre of the piece.
	const float Thickness = 20.f;
	const bool bWall = PieceType == EBuildPieceType::Wall;
	const FVector Size = bWall ? FVector(GridSize, Thickness, GridSize) : FVector(GridSize, GridSize, Thickness);
	Mesh->SetRelativeScale3D(Size / 100.f);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, Size.Z * 0.5f));

	static UMaterialInterface* ShapeMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMaterial)
	{
		if (UMaterialInstanceDynamic* MID = Mesh->CreateDynamicMaterialInstance(0, ShapeMaterial))
		{
			MID->SetVectorParameterValue(TEXT("Color"), bWall ? FLinearColor(0.4f, 0.27f, 0.15f) : FLinearColor(0.3f, 0.2f, 0.1f));
		}
	}
}
