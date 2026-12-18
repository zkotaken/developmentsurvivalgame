// Copyright V Game Development.

#include "SurvivalCharacter.h"
#include "SurvivalStatsComponent.h"
#include "InventoryComponent.h"
#include "CraftingComponent.h"
#include "SurvivalGameGameModeBase.h"
#include "HarvestableResource.h"
#include "SurvivalPlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FPieceCost
	{
		int32 Wood = 0;
		int32 Stone = 0;
	};

	FPieceCost GetCost(EBuildPieceType Piece)
	{
		return Piece == EBuildPieceType::Wall ? FPieceCost{ 4, 2 } : FPieceCost{ 6, 0 };
	}

	const FName WoodId(TEXT("Wood"));
	const FName StoneId(TEXT("Stone"));
	const FName BerriesId(TEXT("Berries"));
}

ASurvivalCharacter::ASurvivalCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 540.f, 0.f);
	Move->MaxWalkSpeed = WalkSpeed;
	Move->JumpZVelocity = 500.f;
	Move->AirControl = 0.3f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 300.f;
	// Over-the-shoulder: the survivor sits left of the crosshair instead of blocking it.
	CameraBoom->SocketOffset = FVector(0.f, 80.f, 75.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetStaticMesh(CylinderFinder.Object);
	BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.5f));
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(RootComponent);
	HeadMesh->SetStaticMesh(SphereFinder.Object);
	HeadMesh->SetRelativeScale3D(FVector(0.4f));
	HeadMesh->SetRelativeLocation(FVector(10.f, 0.f, 75.f));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Stats = CreateDefaultSubobject<USurvivalStatsComponent>(TEXT("Stats"));
	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
	Crafting = CreateDefaultSubobject<UCraftingComponent>(TEXT("Crafting"));
}

void ASurvivalCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	Stats->OnDied.AddDynamic(this, &ASurvivalCharacter::HandleDeath);
	Crafting->OnCraftFinished.AddDynamic(this, &ASurvivalCharacter::HandleCraftFinished);
}

void ASurvivalCharacter::CreateInput()
{
	if (MappingContext)
	{
		return;
	}

	// Built in code so the prototype needs no input assets. These move to data assets once controls settle.
	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Survival"));

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type, FKey Key, FKey AltKey = FKey())
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		MappingContext->MapKey(Action, Key);
		if (AltKey.IsValid())
		{
			MappingContext->MapKey(Action, AltKey);
		}
		return Action;
	};

	MoveForwardAction = MakeAction(TEXT("IA_MoveForward"), EInputActionValueType::Axis1D, EKeys::W);
	MoveBackAction = MakeAction(TEXT("IA_MoveBack"), EInputActionValueType::Axis1D, EKeys::S);
	MoveRightAction = MakeAction(TEXT("IA_MoveRight"), EInputActionValueType::Axis1D, EKeys::D);
	MoveLeftAction = MakeAction(TEXT("IA_MoveLeft"), EInputActionValueType::Axis1D, EKeys::A);
	LookAction = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D, EKeys::Mouse2D);
	JumpAction = MakeAction(TEXT("IA_Jump"), EInputActionValueType::Boolean, EKeys::SpaceBar);
	SprintAction = MakeAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean, EKeys::LeftShift);
	PrimaryInputAction = MakeAction(TEXT("IA_Primary"), EInputActionValueType::Boolean, EKeys::LeftMouseButton, EKeys::E);
	EatAction = MakeAction(TEXT("IA_Eat"), EInputActionValueType::Boolean, EKeys::F);
	BuildModeAction = MakeAction(TEXT("IA_BuildMode"), EInputActionValueType::Boolean, EKeys::B);
	SelectFoundationAction = MakeAction(TEXT("IA_SelectFoundation"), EInputActionValueType::Boolean, EKeys::One);
	SelectWallAction = MakeAction(TEXT("IA_SelectWall"), EInputActionValueType::Boolean, EKeys::Two);
	SelectThirdAction = MakeAction(TEXT("IA_SelectThird"), EInputActionValueType::Boolean, EKeys::Three);
	CraftMenuAction = MakeAction(TEXT("IA_CraftMenu"), EInputActionValueType::Boolean, EKeys::C);
	QuickSaveAction = MakeAction(TEXT("IA_QuickSave"), EInputActionValueType::Boolean, EKeys::F5);
	QuickLoadAction = MakeAction(TEXT("IA_QuickLoad"), EInputActionValueType::Boolean, EKeys::F9);
}

void ASurvivalCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	CreateInput();
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}
}

void ASurvivalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	CreateInput();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogTemp, Error, TEXT("SurvivalCharacter needs the Enhanced Input component (Project Settings > Input)."));
		return;
	}

	Input->BindAction(MoveForwardAction, ETriggerEvent::Triggered, this, &ASurvivalCharacter::MoveForward);
	Input->BindActionValueLambda(MoveBackAction, ETriggerEvent::Triggered, [this](const FInputActionValue& Value) { MoveForward(FInputActionValue(-Value.Get<float>())); });
	Input->BindAction(MoveRightAction, ETriggerEvent::Triggered, this, &ASurvivalCharacter::MoveRight);
	Input->BindActionValueLambda(MoveLeftAction, ETriggerEvent::Triggered, [this](const FInputActionValue& Value) { MoveRight(FInputActionValue(-Value.Get<float>())); });
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASurvivalCharacter::Look);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ASurvivalCharacter::StartJump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ASurvivalCharacter::StartSprint);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASurvivalCharacter::StopSprint);
	Input->BindAction(PrimaryInputAction, ETriggerEvent::Triggered, this, &ASurvivalCharacter::PrimaryAction);
	Input->BindAction(EatAction, ETriggerEvent::Started, this, &ASurvivalCharacter::EatFood);
	Input->BindAction(BuildModeAction, ETriggerEvent::Started, this, &ASurvivalCharacter::ToggleBuildMode);
	Input->BindAction(SelectFoundationAction, ETriggerEvent::Started, this, &ASurvivalCharacter::SelectFoundation);
	Input->BindAction(SelectWallAction, ETriggerEvent::Started, this, &ASurvivalCharacter::SelectWall);
	Input->BindAction(SelectThirdAction, ETriggerEvent::Started, this, &ASurvivalCharacter::SelectThird);
	Input->BindAction(CraftMenuAction, ETriggerEvent::Started, this, &ASurvivalCharacter::ToggleCraftMenu);
	Input->BindAction(QuickSaveAction, ETriggerEvent::Started, this, &ASurvivalCharacter::QuickSave);
	Input->BindAction(QuickLoadAction, ETriggerEvent::Started, this, &ASurvivalCharacter::QuickLoad);
}

void ASurvivalCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	GatherCooldownLeft = FMath::Max(GatherCooldownLeft - DeltaSeconds, 0.f);
	StatusMessageTimeLeft = FMath::Max(StatusMessageTimeLeft - DeltaSeconds, 0.f);

	// Once stamina runs out, sprinting stays off until it has recovered to a threshold or Shift is released,
	// so stamina can actually regenerate while Shift is held.
	if (bSprintExhausted && Stats->Stamina >= Stats->MaxStamina * SprintRecoverFraction)
	{
		bSprintExhausted = false;
	}
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bMoving = GetVelocity().SizeSquared2D() > 100.f && Move->IsMovingOnGround();
	bool bSprinting = false;
	if (bWantsSprint && bMoving && !bSprintExhausted && !Stats->IsDead())
	{
		bSprinting = Stats->TryConsumeStamina(SprintStaminaPerSecond * DeltaSeconds);
		bSprintExhausted = !bSprinting;
	}
	Move->MaxWalkSpeed = bSprinting ? SprintSpeed : WalkSpeed;

	if (Stats->IsDead())
	{
		FocusedResource.Reset();
	}
	else
	{
		UpdateFocus();
	}
}

void ASurvivalCharacter::MoveForward(const FInputActionValue& Value)
{
	if (Controller && !Stats->IsDead())
	{
		const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value.Get<float>());
	}
}

void ASurvivalCharacter::MoveRight(const FInputActionValue& Value)
{
	if (Controller && !Stats->IsDead())
	{
		const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value.Get<float>());
	}
}

void ASurvivalCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(-Axis.Y);
}

void ASurvivalCharacter::StartJump()
{
	if (!Stats->IsDead() && CanJump() && Stats->TryConsumeStamina(JumpStaminaCost))
	{
		Jump();
	}
}

void ASurvivalCharacter::StartSprint() { bWantsSprint = true; }
void ASurvivalCharacter::StopSprint() { bWantsSprint = false; }

void ASurvivalCharacter::UpdateFocus()
{
	FocusedResource.Reset();
	if (!FollowCamera || bBuildMode)
	{
		return;
	}

	// 1. Whatever is under the crosshair, if the survivor is close enough to reach it.
	const FVector Start = FollowCamera->GetComponentLocation();
	const FVector End = Start + FollowCamera->GetForwardVector() * (CameraBoom->TargetArmLength + InteractRange);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SurvivalFocus), false, this);
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(15.f), Params))
	{
		AHarvestableResource* Resource = Cast<AHarvestableResource>(Hit.GetActor());
		if (Resource && !Resource->IsDepleted() && FVector::Dist(Hit.ImpactPoint, GetActorLocation()) <= InteractRange)
		{
			FocusedResource = Resource;
			return;
		}
	}

	// 2. Otherwise the closest node in front of the survivor (within about 60 degrees of where the camera faces),
	//    so gathering does not depend on pixel-perfect aim in third person.
	FVector Facing = FollowCamera->GetForwardVector();
	Facing.Z = 0.f;
	if (!Facing.Normalize())
	{
		return;
	}
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectTypes(ECC_WorldStatic);
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, ObjectTypes, FCollisionShape::MakeSphere(InteractRange), Params);
	float BestDistance = TNumericLimits<float>::Max();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AHarvestableResource* Resource = Cast<AHarvestableResource>(Overlap.GetActor());
		UPrimitiveComponent* Component = Overlap.GetComponent();
		if (!Resource || Resource->IsDepleted() || !Component)
		{
			continue;
		}
		FVector ClosestPoint;
		const float Distance = Component->GetClosestPointOnCollision(GetActorLocation(), ClosestPoint);
		FVector ToResource = Resource->GetActorLocation() - GetActorLocation();
		ToResource.Z = 0.f;
		const bool bInFront = ToResource.IsNearlyZero() || FVector::DotProduct(ToResource.GetSafeNormal(), Facing) > 0.5f;
		if (Distance >= 0.f && Distance <= InteractRange && bInFront && Distance < BestDistance)
		{
			BestDistance = Distance;
			FocusedResource = Resource;
		}
	}
}

void ASurvivalCharacter::PrimaryAction()
{
	if (Stats->IsDead() || GatherCooldownLeft > 0.f)
	{
		return;
	}
	GatherCooldownLeft = GatherCooldown;

	if (bBuildMode)
	{
		TryPlacePiece();
		return;
	}

	if (AHarvestableResource* Resource = FocusedResource.Get())
	{
		switch (Resource->Harvest(this))
		{
		case EHarvestResult::TooTired:
			ShowStatus(NSLOCTEXT("V", "TooTired", "Too tired. Rest a moment."));
			break;
		case EHarvestResult::InventoryFull:
			ShowStatus(NSLOCTEXT("V", "InventoryFull", "Your inventory is full."));
			break;
		case EHarvestResult::NotThirsty:
			ShowStatus(NSLOCTEXT("V", "NotThirsty", "You are not thirsty."));
			break;
		default:
			break;
		}
	}
}

void ASurvivalCharacter::EatFood()
{
	if (Stats->IsDead())
	{
		return;
	}
	if (Stats->Hunger >= Stats->MaxHunger - 1.f)
	{
		ShowStatus(NSLOCTEXT("V", "NotHungry", "You are not hungry."));
		return;
	}
	if (Inventory->RemoveItem(BerriesId, 1))
	{
		Stats->Eat(8.f);
		Stats->Drink(2.f);
	}
	else
	{
		ShowStatus(NSLOCTEXT("V", "NoFood", "You have nothing to eat. Find a berry bush."));
	}
}

void ASurvivalCharacter::ToggleBuildMode()
{
	if (!Stats->IsDead())
	{
		bBuildMode = !bBuildMode;
		if (bBuildMode)
		{
			bCraftMenuOpen = false;
		}
	}
}

void ASurvivalCharacter::ToggleCraftMenu()
{
	if (!Stats->IsDead())
	{
		bCraftMenuOpen = !bCraftMenuOpen;
		if (bCraftMenuOpen)
		{
			bBuildMode = false;
		}
	}
}

// The number keys pick a building piece in build mode and a recipe while the crafting menu is open.
void ASurvivalCharacter::SelectFoundation()
{
	if (Stats->IsDead())
	{
		return;
	}
	if (bCraftMenuOpen)
	{
		TryCraft(0);
	}
	else
	{
		SelectedPiece = EBuildPieceType::Foundation;
	}
}

void ASurvivalCharacter::SelectWall()
{
	if (Stats->IsDead())
	{
		return;
	}
	if (bCraftMenuOpen)
	{
		TryCraft(1);
	}
	else
	{
		SelectedPiece = EBuildPieceType::Wall;
	}
}

void ASurvivalCharacter::SelectThird()
{
	if (!Stats->IsDead() && bCraftMenuOpen)
	{
		TryCraft(2);
	}
}

void ASurvivalCharacter::TryCraft(int32 RecipeIndex)
{
	if (!Crafting->GetRecipes().IsValidIndex(RecipeIndex))
	{
		return;
	}
	switch (Crafting->StartCraft(RecipeIndex))
	{
	case ECraftResult::Started:
		ShowStatus(FText::Format(NSLOCTEXT("V", "Crafting", "Crafting {0}..."), Crafting->GetRecipes()[RecipeIndex].DisplayName), Crafting->GetRecipes()[RecipeIndex].CraftSeconds);
		break;
	case ECraftResult::Busy:
		ShowStatus(NSLOCTEXT("V", "CraftBusy", "You are already crafting something."));
		break;
	case ECraftResult::MissingIngredients:
		ShowStatus(FText::Format(NSLOCTEXT("V", "CraftMissing", "You need {0}."), Crafting->GetCostText(RecipeIndex)));
		break;
	case ECraftResult::NoRoom:
		ShowStatus(NSLOCTEXT("V", "CraftNoRoom", "Your inventory is full."));
		break;
	default:
		break;
	}
}

void ASurvivalCharacter::HandleCraftFinished(FName ItemId)
{
	for (const FCraftingRecipe& Recipe : Crafting->GetRecipes())
	{
		if (Recipe.OutputItemId == ItemId)
		{
			ShowStatus(FText::Format(NSLOCTEXT("V", "Crafted", "Crafted {0}."), Recipe.DisplayName));
			return;
		}
	}
}

void ASurvivalCharacter::QuickSave()
{
	ASurvivalGameGameModeBase* GameMode = GetWorld()->GetAuthGameMode<ASurvivalGameGameModeBase>();
	if (Stats->IsDead() || !GameMode)
	{
		return;
	}
	ShowStatus(GameMode->SaveNow() ? NSLOCTEXT("V", "Saved", "Game saved.") : NSLOCTEXT("V", "SaveFailed", "The game could not be saved."));
}

void ASurvivalCharacter::QuickLoad()
{
	ASurvivalGameGameModeBase* GameMode = GetWorld()->GetAuthGameMode<ASurvivalGameGameModeBase>();
	if (!GameMode || !GameMode->QuickLoad())
	{
		ShowStatus(NSLOCTEXT("V", "NoSave", "There is no saved game to load."));
	}
}

FText ASurvivalCharacter::GetPieceCostText(EBuildPieceType Piece) const
{
	const FPieceCost Cost = GetCost(Piece);
	return Cost.Stone > 0
		? FText::Format(NSLOCTEXT("V", "CostWoodStone", "{0} wood, {1} stone"), Cost.Wood, Cost.Stone)
		: FText::Format(NSLOCTEXT("V", "CostWood", "{0} wood"), Cost.Wood);
}

bool ASurvivalCharacter::ComputePlacement(FTransform& OutTransform) const
{
	const FVector Start = FollowCamera->GetComponentLocation();
	const FVector End = Start + FollowCamera->GetForwardVector() * (CameraBoom->TargetArmLength + BuildRange);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SurvivalBuild), false, this);
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return false;
	}

	const float Grid = ABuildPiece::GridSize;
	auto SnapToCell = [Grid](const FVector& Point)
	{
		return FVector(FMath::GridSnap(Point.X - Grid * 0.5f, Grid) + Grid * 0.5f, FMath::GridSnap(Point.Y - Grid * 0.5f, Grid) + Grid * 0.5f, Point.Z);
	};
	// The horizontal axis direction (+-X or +-Y) closest to a vector.
	auto DominantAxis = [](const FVector& V)
	{
		return FMath::Abs(V.X) >= FMath::Abs(V.Y) ? FVector(FMath::Sign(V.X), 0.f, 0.f) : FVector(0.f, FMath::Sign(V.Y), 0.f);
	};

	const FVector AimPoint = Hit.ImpactPoint;
	const bool bPlacingWall = SelectedPiece == EBuildPieceType::Wall;
	FVector Cell = SnapToCell(AimPoint);

	if (const ABuildPiece* HitPiece = Cast<ABuildPiece>(Hit.GetActor()))
	{
		const FVector PieceBase = HitPiece->GetActorLocation();
		const float PieceTop = HitPiece->GetComponentsBoundingBox().Max.Z;
		const bool bTopHit = Hit.ImpactNormal.Z > 0.7f;

		if (bTopHit && HitPiece->PieceType == EBuildPieceType::Wall && bPlacingWall)
		{
			// Stack a wall straight on top of the wall below.
			OutTransform = FTransform(HitPiece->GetActorRotation(), FVector(PieceBase.X, PieceBase.Y, PieceTop));
			return true;
		}

		if (bTopHit && HitPiece->PieceType == EBuildPieceType::Foundation && !bPlacingWall)
		{
			// Aiming at a floor while holding a foundation extends the floor into the neighbouring cell.
			FVector Direction = DominantAxis(AimPoint - PieceBase);
			if (Direction.IsNearlyZero())
			{
				Direction = DominantAxis(FollowCamera->GetForwardVector());
			}
			Cell = PieceBase + Direction * Grid;
			Cell.Z = PieceBase.Z;
		}
		else if (bTopHit)
		{
			// Walls stand on a floor; floors go on top of walls (the next storey).
			Cell = SnapToCell(AimPoint);
			Cell.Z = PieceTop;
		}
		else
		{
			// Side hit: build at the same level, in the cell on the side being looked at.
			Cell = SnapToCell(AimPoint + DominantAxis(Hit.ImpactNormal) * 10.f);
			Cell.Z = PieceBase.Z;
		}
	}

	// A floor cannot go where the survivor is standing: move it one cell further out in the direction they face.
	if (!bPlacingWall)
	{
		const FVector Offset = GetActorLocation() - Cell;
		const float Reach = Grid * 0.5f + GetCapsuleComponent()->GetScaledCapsuleRadius();
		if (FMath::Abs(Offset.X) < Reach && FMath::Abs(Offset.Y) < Reach && FMath::Abs(Offset.Z) < Grid)
		{
			Cell += DominantAxis(FollowCamera->GetForwardVector()) * Grid;
		}
	}

	FRotator Rotation = FRotator::ZeroRotator;
	FVector Location = Cell;
	if (bPlacingWall)
	{
		// The wall goes on the edge of the cell that the crosshair is closest to.
		FVector Edge = DominantAxis(AimPoint - Cell);
		if (Edge.IsNearlyZero())
		{
			Edge = DominantAxis(FollowCamera->GetForwardVector());
		}
		Location += Edge * Grid * 0.5f;
		Rotation.Yaw = FMath::IsNearlyZero(Edge.X) ? 0.f : 90.f;
	}

	OutTransform = FTransform(Rotation, Location);
	return true;
}

void ASurvivalCharacter::TryPlacePiece()
{
	FTransform Placement;
	if (!ComputePlacement(Placement))
	{
		ShowStatus(NSLOCTEXT("V", "NoSpot", "Nowhere to build there."));
		return;
	}

	// Refuse to build inside another piece, a resource node, or any character (the player included).
	const bool bWall = SelectedPiece == EBuildPieceType::Wall;
	const FVector HalfExtent = bWall ? FVector(140.f, 5.f, 140.f) : FVector(140.f, 140.f, 5.f);
	const FVector Center = Placement.GetLocation() + FVector(0.f, 0.f, HalfExtent.Z + 2.f);
	FCollisionObjectQueryParams ObjectTypes;
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectTypes.AddObjectTypesToQuery(ECC_Pawn);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, Placement.GetRotation(), ObjectTypes, FCollisionShape::MakeBox(HalfExtent), FCollisionQueryParams(SCENE_QUERY_STAT(SurvivalBuildOverlap), false));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const AActor* Other = Overlap.GetActor();
		if (Cast<ABuildPiece>(Other) || Cast<AHarvestableResource>(Other) || Cast<APawn>(Other))
		{
			ShowStatus(NSLOCTEXT("V", "Occupied", "Something is in the way."));
			return;
		}
	}

	const FPieceCost Cost = GetCost(SelectedPiece);
	if (!Inventory->HasItems(WoodId, Cost.Wood) || !Inventory->HasItems(StoneId, Cost.Stone))
	{
		ShowStatus(FText::Format(NSLOCTEXT("V", "NeedMaterials", "You need {0}."), GetPieceCostText(SelectedPiece)));
		return;
	}

	ABuildPiece* Piece = GetWorld()->SpawnActorDeferred<ABuildPiece>(ABuildPiece::StaticClass(), Placement, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Piece)
	{
		return;
	}
	Piece->PieceType = SelectedPiece;
	Piece->FinishSpawning(Placement);

	Inventory->RemoveItem(WoodId, Cost.Wood);
	Inventory->RemoveItem(StoneId, Cost.Stone);
}

void ASurvivalCharacter::ShowStatus(const FText& Message, float Duration)
{
	StatusMessage = Message;
	StatusMessageTimeLeft = Duration;
}

void ASurvivalCharacter::HandleDeath()
{
	Crafting->CancelCraft();
	bCraftMenuOpen = false;
	// Movement input is already ignored while dead; the body is left to fall and settle naturally.
	bBuildMode = false;
	bWantsSprint = false;
	ShowStatus(NSLOCTEXT("V", "Died", "You died. Respawning..."), RespawnDelay);
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &ASurvivalCharacter::Respawn, RespawnDelay, false);
}

void ASurvivalCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
	// Falling off the world counts as a death, so the normal respawn runs instead of leaving the player without a body.
	if (HasAuthority() && !Stats->IsDead())
	{
		GetCharacterMovement()->DisableMovement();
		SetActorHiddenInGame(true);
		Stats->ApplyDamage(Stats->Health);
	}
}

void ASurvivalCharacter::Respawn()
{
	AController* OldController = GetController();
	AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	if (!OldController || !GameMode)
	{
		return;
	}
	OldController->UnPossess();
	Destroy();
	GameMode->RestartPlayer(OldController);
}

void ASurvivalCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	ApplyBodyLook();
	// After Continue, put the survivor back where the save left them.
	if (ASurvivalGameGameModeBase* GameMode = GetWorld()->GetAuthGameMode<ASurvivalGameGameModeBase>())
	{
		GameMode->ApplyPendingPlayerRestore(this);
	}
}

void ASurvivalCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	ApplyBodyLook();
}

void ASurvivalCharacter::ApplyBodyLook()
{
	const ASurvivalPlayerState* State = GetPlayerState<ASurvivalPlayerState>();
	const bool bFemale = State && State->Body == ESurvivorBody::Female;

	// Placeholder proportions only. Real male and female meshes replace these in the art phase.
	BodyMesh->SetRelativeScale3D(bFemale ? FVector(0.6f, 0.55f, 1.42f) : FVector(0.75f, 0.68f, 1.52f));
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, bFemale ? -25.f : -20.f));
	HeadMesh->SetRelativeScale3D(FVector(bFemale ? 0.36f : 0.4f));
	HeadMesh->SetRelativeLocation(FVector(10.f, 0.f, bFemale ? 66.f : 75.f));

	static UMaterialInterface* ShapeMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMaterial)
	{
		const FLinearColor Clothing = bFemale ? FLinearColor(0.35f, 0.12f, 0.12f) : FLinearColor(0.2f, 0.22f, 0.3f);
		const FLinearColor Skin(0.62f, 0.45f, 0.36f);
		if (UMaterialInstanceDynamic* BodyMID = BodyMesh->CreateDynamicMaterialInstance(0, ShapeMaterial))
		{
			BodyMID->SetVectorParameterValue(TEXT("Color"), Clothing);
		}
		if (UMaterialInstanceDynamic* HeadMID = HeadMesh->CreateDynamicMaterialInstance(0, ShapeMaterial))
		{
			HeadMID->SetVectorParameterValue(TEXT("Color"), Skin);
		}
	}
}
