// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BuildPiece.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EBuildPieceType : uint8
{
	Foundation,
	Wall
};

/** A placed building block. Placeholder cube until the art pass gives us timber and stone kits. */
UCLASS()
class SURVIVALGAME_API ABuildPiece : public AActor
{
	GENERATED_BODY()

public:
	ABuildPiece();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Size of the building grid in centimetres. */
	static constexpr float GridSize = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building") EBuildPieceType PieceType = EBuildPieceType::Foundation;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Building") TObjectPtr<UStaticMeshComponent> Mesh;
};
