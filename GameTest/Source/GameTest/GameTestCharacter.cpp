#include "GameTestCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/DamageType.h"

static const TCHAR* CubeMesh = TEXT("/Engine/BasicShapes/Cube.Cube");
static const TCHAR* SphereMesh = TEXT("/Engine/BasicShapes/Sphere.Sphere");
static const TCHAR* CylinderMesh = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");

AGameTestCharacter::AGameTestCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 600.f;
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 420.f;
	CameraBoom->SocketOffset = FVector(0.f, 60.f, 90.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(80.f);

	BodyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyRoot"));
	BodyRoot->SetupAttachment(GetCapsuleComponent());

	// Approved design: male base, white baniyan + dark shorts, realistic proportions.
	const FLinearColor Skin(0.42f, 0.28f, 0.18f);
	const FLinearColor Baniyan(0.90f, 0.90f, 0.88f);
	const FLinearColor Shorts(0.07f, 0.07f, 0.09f);
	const FLinearColor Hair(0.03f, 0.03f, 0.03f);
	const FLinearColor Shoe(0.80f, 0.80f, 0.80f);
	const FLinearColor GunMetal(0.08f, 0.08f, 0.09f);
	const FLinearColor GunDark(0.13f, 0.13f, 0.14f);
	const FLinearColor Wood(0.30f, 0.16f, 0.07f);

	// Torso: chest + waist, slight taper, shoulders
	AddPart(TEXT("Torso"), CubeMesh, FVector(0, 0, 22), FRotator::ZeroRotator, FVector(0.32f, 0.44f, 0.58f), Baniyan);
	AddPart(TEXT("Chest"), CubeMesh, FVector(0, 0, 56), FRotator::ZeroRotator, FVector(0.36f, 0.54f, 0.34f), Baniyan);
	AddPart(TEXT("ShoulderL"), SphereMesh, FVector(0, -30, 66), FRotator::ZeroRotator, FVector(0.20f, 0.20f, 0.20f), Skin);
	AddPart(TEXT("ShoulderR"), SphereMesh, FVector(0, 30, 66), FRotator::ZeroRotator, FVector(0.20f, 0.20f, 0.20f), Skin);
	// Head, hair, neck, ears hint
	AddPart(TEXT("Head"), SphereMesh, FVector(0, 0, 94), FRotator::ZeroRotator, FVector(0.23f, 0.21f, 0.27f), Skin);
	AddPart(TEXT("Hair"), SphereMesh, FVector(-3, 0, 101), FRotator::ZeroRotator, FVector(0.24f, 0.22f, 0.22f), Hair);
	AddPart(TEXT("Neck"), CylinderMesh, FVector(0, 0, 74), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.14f), Skin);
	// Arms: upper + forearm + hands (animated)
	AddPart(TEXT("ArmL"), CylinderMesh, FVector(0, -36, 38), FRotator(0, 0, 8.f), FVector(0.11f, 0.11f, 0.52f), Skin);
	AddPart(TEXT("ArmR"), CylinderMesh, FVector(6, 36, 38), FRotator(0, 0, -8.f), FVector(0.11f, 0.11f, 0.52f), Skin);
	AddPart(TEXT("ForeL"), CylinderMesh, FVector(10, -34, 6), FRotator(35.f, 0, 0), FVector(0.09f, 0.09f, 0.42f), Skin);
	AddPart(TEXT("ForeR"), CylinderMesh, FVector(16, 34, 10), FRotator(55.f, 0, 0), FVector(0.09f, 0.09f, 0.42f), Skin);
	AddPart(TEXT("HandL"), SphereMesh, FVector(24, -30, -6), FRotator::ZeroRotator, FVector(0.10f, 0.09f, 0.12f), Skin);
	AddPart(TEXT("HandR"), SphereMesh, FVector(30, 32, 2), FRotator::ZeroRotator, FVector(0.10f, 0.09f, 0.12f), Skin);
	// Shorts, thighs, shins, shoes (animated legs)
	AddPart(TEXT("Shorts"), CubeMesh, FVector(0, 0, -10), FRotator::ZeroRotator, FVector(0.34f, 0.46f, 0.36f), Shorts);
	AddPart(TEXT("LegL"), CylinderMesh, FVector(0, -13, -46), FRotator::ZeroRotator, FVector(0.15f, 0.15f, 0.52f), Skin);
	AddPart(TEXT("LegR"), CylinderMesh, FVector(0, 13, -46), FRotator::ZeroRotator, FVector(0.15f, 0.15f, 0.52f), Skin);
	AddPart(TEXT("ShinL"), CylinderMesh, FVector(0, -13, -72), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.34f), Skin);
	AddPart(TEXT("ShinR"), CylinderMesh, FVector(0, 13, -72), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.34f), Skin);
	AddPart(TEXT("ShoeL"), CubeMesh, FVector(7, -13, -86), FRotator::ZeroRotator, FVector(0.32f, 0.13f, 0.09f), Shoe);
	AddPart(TEXT("ShoeR"), CubeMesh, FVector(7, 13, -86), FRotator::ZeroRotator, FVector(0.32f, 0.13f, 0.09f), Shoe);

	// ---- Three approved guns, held forward. Only active weapon visible. ----
	// SHIKARI-X4: modern AR, red dot
	AddPart(TEXT("Gun0_Body"), CubeMesh, FVector(42, 26, 18), FRotator::ZeroRotator, FVector(0.66f, 0.07f, 0.12f), GunMetal);
	AddPart(TEXT("Gun0_Barrel"), CylinderMesh, FVector(88, 26, 20), FRotator(90.f, 0, 0), FVector(0.035f, 0.035f, 0.42f), GunDark);
	AddPart(TEXT("Gun0_Stock"), CubeMesh, FVector(2, 26, 14), FRotator::ZeroRotator, FVector(0.24f, 0.06f, 0.14f), GunDark);
	AddPart(TEXT("Gun0_Mag"), CubeMesh, FVector(48, 26, 2), FRotator(12.f, 0, 0), FVector(0.09f, 0.06f, 0.24f), GunDark);
	AddPart(TEXT("Gun0_Grip"), CubeMesh, FVector(26, 26, 4), FRotator(-18.f, 0, 0), FVector(0.07f, 0.06f, 0.18f), GunMetal);
	AddPart(TEXT("Gun0_Sight"), CubeMesh, FVector(52, 26, 30), FRotator::ZeroRotator, FVector(0.12f, 0.07f, 0.10f), GunMetal);
	AddPart(TEXT("Gun0_Dot"), SphereMesh, FVector(52, 26, 31), FRotator::ZeroRotator, FVector(0.03f, 0.03f, 0.03f), FLinearColor(1.f, 0.1f, 0.1f));
	// TOOFAN-47: wooden stock AR, holo sight, curved mag
	AddPart(TEXT("Gun1_Body"), CubeMesh, FVector(42, 26, 18), FRotator::ZeroRotator, FVector(0.62f, 0.07f, 0.12f), GunMetal);
	AddPart(TEXT("Gun1_Barrel"), CylinderMesh, FVector(86, 26, 20), FRotator(90.f, 0, 0), FVector(0.035f, 0.035f, 0.40f), GunDark);
	AddPart(TEXT("Gun1_Stock"), CubeMesh, FVector(0, 26, 12), FRotator(6.f, 0, 0), FVector(0.28f, 0.07f, 0.16f), Wood);
	AddPart(TEXT("Gun1_Handguard"), CubeMesh, FVector(66, 26, 17), FRotator::ZeroRotator, FVector(0.26f, 0.09f, 0.11f), Wood);
	AddPart(TEXT("Gun1_Mag"), CubeMesh, FVector(46, 26, 0), FRotator(24.f, 0, 0), FVector(0.09f, 0.06f, 0.28f), GunDark);
	AddPart(TEXT("Gun1_Grip"), CubeMesh, FVector(24, 26, 4), FRotator(-18.f, 0, 0), FVector(0.07f, 0.06f, 0.18f), Wood);
	AddPart(TEXT("Gun1_Sight"), CubeMesh, FVector(50, 26, 31), FRotator::ZeroRotator, FVector(0.14f, 0.08f, 0.12f), GunMetal);
	// BAAZ-98: bolt sniper, long barrel, big scope
	AddPart(TEXT("Gun2_Body"), CubeMesh, FVector(46, 26, 18), FRotator::ZeroRotator, FVector(0.72f, 0.07f, 0.11f), GunDark);
	AddPart(TEXT("Gun2_Barrel"), CylinderMesh, FVector(104, 26, 20), FRotator(90.f, 0, 0), FVector(0.03f, 0.03f, 0.62f), GunMetal);
	AddPart(TEXT("Gun2_Stock"), CubeMesh, FVector(2, 26, 12), FRotator(5.f, 0, 0), FVector(0.30f, 0.07f, 0.17f), FLinearColor(0.16f, 0.20f, 0.14f));
	AddPart(TEXT("Gun2_Mag"), CubeMesh, FVector(50, 26, 5), FRotator::ZeroRotator, FVector(0.10f, 0.06f, 0.16f), GunMetal);
	AddPart(TEXT("Gun2_Scope"), CylinderMesh, FVector(52, 26, 33), FRotator(90.f, 0, 0), FVector(0.055f, 0.055f, 0.30f), GunMetal);
	AddPart(TEXT("Gun2_Bolt"), SphereMesh, FVector(34, 33, 18), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.05f), GunDark);

	for (auto& Pair : Parts)
	{
		const FString Name = Pair.Key.ToString();
		if (Name.StartsWith(TEXT("Gun1_")) || Name.StartsWith(TEXT("Gun2_")))
		{
			Pair.Value->SetVisibility(false);
		}
	}
}

UStaticMeshComponent* AGameTestCharacter::AddPart(const FName& Name, const TCHAR* MeshPath,
	const FVector& Location, const FRotator& Rotation, const FVector& Scale,
	const FLinearColor& Color)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(BodyRoot);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(true);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath))
	{
		Part->SetStaticMesh(Mesh);
	}
	if (BaseMat.Succeeded())
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat.Object, this);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		Part->SetMaterial(0, MID);
		PartMats.Add(Name, MID);
	}
	Parts.Add(Name, Part);
	return Part;
}

void AGameTestCharacter::SetPartColor(const FName& Name, const FLinearColor& Color)
{
	if (UMaterialInstanceDynamic** MID = PartMats.Find(Name))
	{
		(*MID)->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void AGameTestCharacter::SetShirtColor(const FLinearColor& Color)
{
	SetPartColor(TEXT("Torso"), Color);
	SetPartColor(TEXT("Chest"), Color);
}

void AGameTestCharacter::BuildFemaleLook()
{
	// Approved female base: light shalwar kameez + dupatta.
	const FLinearColor Kameez(0.62f, 0.72f, 0.66f);
	const FLinearColor Shalwar(0.85f, 0.85f, 0.82f);
	const FLinearColor Dupatta(0.75f, 0.45f, 0.55f);
	SetShirtColor(Kameez);
	SetPartColor(TEXT("Shorts"), Kameez);
	SetPartColor(TEXT("LegL"), Shalwar);
	SetPartColor(TEXT("LegR"), Shalwar);
	SetPartColor(TEXT("ShinL"), Shalwar);
	SetPartColor(TEXT("ShinR"), Shalwar);
	if (UStaticMeshComponent** Torso = Parts.Find(TEXT("Torso")))
	{
		(*Torso)->SetRelativeScale3D(FVector(0.34f, 0.48f, 0.85f));
		(*Torso)->SetRelativeLocation(FVector(0, 0, 8));
	}
	// Dupatta sash across chest + over head sides (runtime parts)
	auto AddRuntime = [this](const FName& Name, const TCHAR* MeshPath, const FVector& Loc,
		const FRotator& Rot, const FVector& Scale, const FLinearColor& Color)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, Name);
		Part->SetupAttachment(BodyRoot);
		Part->SetRelativeLocation(Loc);
		Part->SetRelativeRotation(Rot);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath)) Part->SetStaticMesh(Mesh);
		UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (BaseMat)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			Part->SetMaterial(0, MID);
		}
		Part->RegisterComponent();
		Parts.Add(Name, Part);
	};
	AddRuntime(TEXT("Dupatta"), CubeMesh, FVector(14, 0, 44), FRotator(0, 0, 38.f),
		FVector(0.06f, 0.55f, 0.16f), Dupatta);
	AddRuntime(TEXT("DupattaHead"), SphereMesh, FVector(-4, 0, 100), FRotator::ZeroRotator,
		FVector(0.27f, 0.25f, 0.26f), Dupatta);
	// Hide gun for lobby female character
	for (auto& Pair : Parts)
	{
		if (Pair.Key.ToString().StartsWith(TEXT("Gun"))) Pair.Value->SetVisibility(false);
	}
}

void AGameTestCharacter::SetStance(int32 NewStance)
{
	Stance = FMath::Clamp(NewStance, 0, 2);
	if (!BodyRoot) return;
	if (Stance == 0)
	{
		BodyRoot->SetRelativeLocation(FVector::ZeroVector);
		BodyRoot->SetRelativeRotation(FRotator::ZeroRotator);
		GetCapsuleComponent()->SetCapsuleHalfHeight(88.f);
	}
	else if (Stance == 1)
	{
		BodyRoot->SetRelativeLocation(FVector(0, 0, -34));
		BodyRoot->SetRelativeRotation(FRotator(12.f, 0, 0));
		GetCapsuleComponent()->SetCapsuleHalfHeight(62.f);
	}
	else
	{
		BodyRoot->SetRelativeLocation(FVector(0, 0, -58));
		BodyRoot->SetRelativeRotation(FRotator(72.f, 0, 0));
		GetCapsuleComponent()->SetCapsuleHalfHeight(40.f);
	}
}

void AGameTestCharacter::SetADS(bool bNewADS)
{
	bADS = bNewADS;
}

void AGameTestCharacter::SetWeapon(int32 Index)
{
	WeaponIndex = FMath::Clamp(Index, 0, 2);
	Ammo = 30;
	ReloadTimer = 0.f;
	const FString Prefix = FString::Printf(TEXT("Gun%d_"), WeaponIndex);
	for (auto& Pair : Parts)
	{
		const FString Name = Pair.Key.ToString();
		if (Name.StartsWith(TEXT("Gun")))
		{
			Pair.Value->SetVisibility(Name.StartsWith(Prefix));
		}
	}
}

void AGameTestCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AGameTestCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AGameTestCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AGameTestCharacter::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AGameTestCharacter::LookUp);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &AGameTestCharacter::StartJump);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AGameTestCharacter::Fire);
}

void AGameTestCharacter::MoveForward(float Value)
{
	if (Controller && Value != 0.f && !bDead)
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
	}
}

void AGameTestCharacter::MoveRight(float Value)
{
	if (Controller && Value != 0.f && !bDead)
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
	}
}

void AGameTestCharacter::Turn(float Value) { AddControllerYawInput(Value); }
void AGameTestCharacter::LookUp(float Value) { AddControllerPitchInput(Value); }
void AGameTestCharacter::StartJump() { if (!bDead && Stance == 0) Jump(); }

void AGameTestCharacter::Fire()
{
	if (bDead || ReloadTimer > 0.f) return;
	if (Ammo <= 0)
	{
		ReloadTimer = 1.6f;
		return;
	}
	Ammo--;
	if (Ammo == 0) ReloadTimer = 1.6f;

	const float Damage = (WeaponIndex == 2) ? 80.f : (WeaponIndex == 1 ? 28.f : 24.f);
	FVector Start, Dir;
	if (bIsBot)
	{
		Start = GetActorLocation() + FVector(0, 0, 40);
		Dir = GetActorForwardVector();
	}
	else
	{
		if (!FollowCamera) return;
		Start = FollowCamera->GetComponentLocation();
		Dir = FollowCamera->GetForwardVector();
		// Small spread when not ADS
		if (!bADS)
		{
			Dir = (Dir + FVector(FMath::FRandRange(-0.015f, 0.015f),
				FMath::FRandRange(-0.015f, 0.015f), FMath::FRandRange(-0.01f, 0.01f))).GetSafeNormal();
		}
	}
	const FVector End = Start + Dir * 30000.f;
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	FVector Impact = End;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		Impact = Hit.ImpactPoint;
		if (AActor* HitActor = Hit.GetActor())
		{
			UGameplayStatics::ApplyDamage(HitActor, Damage, GetController(), this, UDamageType::StaticClass());
		}
	}
	const FVector Muzzle = GetActorLocation() + GetActorForwardVector() * 110.f + FVector(0, 0, 18.f);
	DrawDebugLine(GetWorld(), Muzzle, Impact, FColor(255, 190, 70), false, 0.10f, 0, 2.5f);
	DrawDebugSphere(GetWorld(), Impact, 12.f, 8, FColor(255, 130, 40), false, 0.22f);
}

float AGameTestCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead) return 0.f;
	Health = FMath::Max(0.f, Health - DamageAmount);
	if (Health <= 0.f) Die();
	return DamageAmount;
}

void AGameTestCharacter::Die()
{
	bDead = true;
	DeathTimer = 4.f;
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (BodyRoot)
	{
		BodyRoot->SetRelativeLocation(FVector(0, 0, -70));
		BodyRoot->SetRelativeRotation(FRotator(88.f, 0, 0));
	}
}

void AGameTestCharacter::RespawnAt(const FVector& Location)
{
	bDead = false;
	Health = MaxHealth;
	Ammo = 30;
	SetActorLocation(Location + FVector(0, 0, 120), false, nullptr, ETeleportType::TeleportPhysics);
	SetStance(0);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void AGameTestCharacter::AnimateBody(float DeltaTime, float Speed2D)
{
	const float Target = FMath::Clamp(Speed2D / 600.f, 0.f, 1.3f);
	AnimPhase += DeltaTime * (4.f + Target * 7.f) * (Speed2D > 30.f ? 1.f : 0.f);
	const float Swing = FMath::Sin(AnimPhase) * 38.f * Target;
	auto SetRot = [this](const FName& Name, const FRotator& Rot)
	{
		if (UStaticMeshComponent** P = Parts.Find(Name)) (*P)->SetRelativeRotation(Rot);
	};
	SetRot(TEXT("LegL"), FRotator(Swing, 0, 0));
	SetRot(TEXT("LegR"), FRotator(-Swing, 0, 0));
	SetRot(TEXT("ShinL"), FRotator(FMath::Max(0.f, -Swing) * 0.7f, 0, 0));
	SetRot(TEXT("ShinR"), FRotator(FMath::Max(0.f, Swing) * 0.7f, 0, 0));
	SetRot(TEXT("ShoeL"), FRotator(Swing * 0.8f, 0, 0));
	SetRot(TEXT("ShoeR"), FRotator(-Swing * 0.8f, 0, 0));
	// Left arm swings, right arm holds gun steady
	SetRot(TEXT("ArmL"), FRotator(-Swing * 0.8f, 0, 8.f));
	if (BodyRoot && Stance == 0 && !bDead)
	{
		const float Bob = FMath::Abs(FMath::Sin(AnimPhase)) * 4.f * Target;
		BodyRoot->SetRelativeLocation(FVector(0, 0, Bob));
	}
}

void AGameTestCharacter::BotTick(float DeltaTime)
{
	// Simple trained-bot mind: roam waypoints, engage player on sight.
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector MyLoc = GetActorLocation();
	bool bEngage = false;
	FVector PlayerLoc = FVector::ZeroVector;
	if (PlayerPawn && PlayerPawn != this)
	{
		PlayerLoc = PlayerPawn->GetActorLocation();
		const float Dist = FVector::Dist(MyLoc, PlayerLoc);
		if (Dist < 6500.f)
		{
			FHitResult Hit;
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(this);
			const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, MyLoc + FVector(0, 0, 50),
				PlayerLoc + FVector(0, 0, 40), ECC_Visibility, Params)
				&& Hit.GetActor() != PlayerPawn;
			bEngage = !bBlocked;
		}
	}

	FVector MoveDir = FVector::ZeroVector;
	float Speed = 340.f;
	if (bEngage)
	{
		const FVector ToPlayer = (PlayerLoc - MyLoc);
		const float Dist = ToPlayer.Size2D();
		SetActorRotation(FRotator(0, ToPlayer.Rotation().Yaw, 0));
		if (Dist > 1600.f) MoveDir = ToPlayer.GetSafeNormal2D();
		else if (Dist < 700.f) MoveDir = -ToPlayer.GetSafeNormal2D();
		else MoveDir = FVector::CrossProduct(FVector::UpVector, ToPlayer.GetSafeNormal2D())
			* ((BotWaypointIndex % 2 == 0) ? 1.f : -1.f); // strafe
		Speed = 300.f;
		BotFireTimer -= DeltaTime;
		if (BotFireTimer <= 0.f)
		{
			BotFireTimer = FMath::FRandRange(0.45f, 0.9f);
			// Accuracy: most shots hit near player, some miss
			if (FMath::FRand() < 0.55f)
			{
				UGameplayStatics::ApplyDamage(PlayerPawn, FMath::FRandRange(5.f, 10.f),
					nullptr, this, UDamageType::StaticClass());
			}
			const FVector Muzzle = MyLoc + GetActorForwardVector() * 110.f + FVector(0, 0, 18.f);
			const FVector Impact = PlayerLoc + FVector(FMath::FRandRange(-90.f, 90.f),
				FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-30.f, 70.f));
			DrawDebugLine(GetWorld(), Muzzle, Impact, FColor(255, 90, 60), false, 0.10f, 0, 2.5f);
		}
	}
	else
	{
		BotThinkTimer -= DeltaTime;
		if (BotThinkTimer <= 0.f || FVector::Dist2D(MyLoc, BotTarget) < 250.f)
		{
			BotThinkTimer = FMath::FRandRange(4.f, 8.f);
			BotWaypointIndex++;
			BotTarget = FVector(FMath::FRandRange(-9000.f, 9000.f),
				FMath::FRandRange(-9000.f, 9000.f), MyLoc.Z);
		}
		MoveDir = (BotTarget - MyLoc).GetSafeNormal2D();
		if (!MoveDir.IsNearlyZero())
		{
			SetActorRotation(FRotator(0, MoveDir.Rotation().Yaw, 0));
		}
	}

	if (!MoveDir.IsNearlyZero())
	{
		FVector NewLoc = MyLoc + MoveDir * Speed * DeltaTime;
		NewLoc.Z = 95.f; // flat test ground
		SetActorLocation(NewLoc, true);
		AnimateBody(DeltaTime, Speed);
	}
	else
	{
		AnimateBody(DeltaTime, 0.f);
	}
}

void AGameTestCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ReloadTimer > 0.f)
	{
		ReloadTimer -= DeltaTime;
		if (ReloadTimer <= 0.f) Ammo = 30;
	}

	if (bDead)
	{
		if (bIsBot)
		{
			DeathTimer -= DeltaTime;
			if (DeathTimer <= 0.f)
			{
				RespawnAt(FVector(FMath::FRandRange(-7000.f, 7000.f),
					FMath::FRandRange(-7000.f, 7000.f), 0));
			}
		}
		return;
	}

	if (bIsBot)
	{
		BotTick(DeltaTime);
		return;
	}

	// Player: speed by stance, ADS camera, body animation
	float Speed = 600.f;
	if (Stance == 1) Speed = 320.f;
	else if (Stance == 2) Speed = 190.f;
	else if (bADS) Speed = 380.f;
	GetCharacterMovement()->MaxWalkSpeed = Speed;

	if (FollowCamera && CameraBoom)
	{
		const float TargetFOV = bADS ? (WeaponIndex == 2 ? 32.f : 52.f) : 80.f;
		FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 10.f));
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength,
			bADS ? 190.f : 420.f, DeltaTime, 10.f);
	}

	const float Speed2D = GetVelocity().Size2D();
	AnimateBody(DeltaTime, Speed2D);
}
