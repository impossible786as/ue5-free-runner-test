#include "GameTestCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

AGameTestCharacter::AGameTestCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 650.f;
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;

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

	// Realistic-proportioned base body from primitives (male: white baniyan + dark shorts).
	// Replaced by the real skinned mesh later; proportions/colors follow the approved design.
	const FLinearColor Skin(0.45f, 0.30f, 0.20f);
	const FLinearColor Baniyan(0.92f, 0.92f, 0.90f);
	const FLinearColor Shorts(0.08f, 0.08f, 0.10f);
	const FLinearColor Hair(0.03f, 0.03f, 0.03f);
	const FLinearColor Shoe(0.85f, 0.85f, 0.85f);

	const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");

	// Torso (baniyan), slightly tapered look via two boxes
	AddPart(TEXT("Torso"), Cube, FVector(0, 0, 28), FRotator::ZeroRotator, FVector(0.34f, 0.46f, 0.62f), Baniyan);
	AddPart(TEXT("Chest"), Cube, FVector(0, 0, 58), FRotator::ZeroRotator, FVector(0.36f, 0.52f, 0.30f), Baniyan);
	// Head + hair
	AddPart(TEXT("Head"), Sphere, FVector(0, 0, 92), FRotator::ZeroRotator, FVector(0.24f, 0.22f, 0.28f), Skin);
	AddPart(TEXT("Hair"), Sphere, FVector(-2, 0, 99), FRotator::ZeroRotator, FVector(0.25f, 0.23f, 0.24f), Hair);
	AddPart(TEXT("Neck"), Cylinder, FVector(0, 0, 72), FRotator::ZeroRotator, FVector(0.12f, 0.12f, 0.14f), Skin);
	// Arms (skin, sleeveless baniyan) angled slightly down
	AddPart(TEXT("ArmL"), Cylinder, FVector(0, -34, 30), FRotator(12.f, 0, 0), FVector(0.11f, 0.11f, 0.62f), Skin);
	AddPart(TEXT("ArmR"), Cylinder, FVector(0, 34, 30), FRotator(-12.f, 0, 0), FVector(0.11f, 0.11f, 0.62f), Skin);
	AddPart(TEXT("HandL"), Sphere, FVector(2, -40, -2), FRotator::ZeroRotator, FVector(0.10f, 0.09f, 0.12f), Skin);
	AddPart(TEXT("HandR"), Sphere, FVector(2, 40, -2), FRotator::ZeroRotator, FVector(0.10f, 0.09f, 0.12f), Skin);
	// Shorts + legs + shoes
	AddPart(TEXT("Shorts"), Cube, FVector(0, 0, -12), FRotator::ZeroRotator, FVector(0.36f, 0.48f, 0.34f), Shorts);
	AddPart(TEXT("LegL"), Cylinder, FVector(0, -13, -52), FRotator::ZeroRotator, FVector(0.14f, 0.14f, 0.58f), Skin);
	AddPart(TEXT("LegR"), Cylinder, FVector(0, 13, -52), FRotator::ZeroRotator, FVector(0.14f, 0.14f, 0.58f), Skin);
	AddPart(TEXT("ShoeL"), Cube, FVector(6, -13, -84), FRotator::ZeroRotator, FVector(0.30f, 0.13f, 0.09f), Shoe);
	AddPart(TEXT("ShoeR"), Cube, FVector(6, 13, -84), FRotator::ZeroRotator, FVector(0.30f, 0.13f, 0.09f), Shoe);
	// Simple rifle in right hand (SHIKARI-X4 placeholder shape)
	AddPart(TEXT("RifleBody"), Cube, FVector(26, 40, 6), FRotator(0, 0, 0), FVector(0.62f, 0.07f, 0.11f), FLinearColor(0.10f, 0.10f, 0.11f));
	AddPart(TEXT("RifleMag"), Cube, FVector(22, 40, -6), FRotator(0, 0, 0), FVector(0.09f, 0.06f, 0.20f), FLinearColor(0.15f, 0.15f, 0.16f));
	AddPart(TEXT("RifleSight"), Cylinder, FVector(24, 40, 16), FRotator(90.f, 0, 0), FVector(0.05f, 0.05f, 0.14f), FLinearColor(0.05f, 0.05f, 0.05f));
}

UStaticMeshComponent* AGameTestCharacter::AddPart(const FName& Name, const TCHAR* MeshPath,
	const FVector& Location, const FRotator& Rotation, const FVector& Scale,
	const FLinearColor& Color)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(GetCapsuleComponent());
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
	}
	return Part;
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
	if (Controller && Value != 0.f)
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
	}
}

void AGameTestCharacter::MoveRight(float Value)
{
	if (Controller && Value != 0.f)
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
	}
}

void AGameTestCharacter::Turn(float Value) { AddControllerYawInput(Value); }
void AGameTestCharacter::LookUp(float Value) { AddControllerPitchInput(Value); }
void AGameTestCharacter::StartJump() { Jump(); }

void AGameTestCharacter::Fire()
{
	if (!FollowCamera) return;
	const FVector Start = FollowCamera->GetComponentLocation();
	const FVector End = Start + FollowCamera->GetForwardVector() * 20000.f;
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	FVector Impact = End;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		Impact = Hit.ImpactPoint;
	}
	const FVector Muzzle = GetActorLocation() + GetActorForwardVector() * 60.f + FVector(0, 0, 20.f);
	DrawDebugLine(GetWorld(), Muzzle, Impact, FColor(255, 180, 60), false, 0.12f, 0, 2.5f);
	DrawDebugSphere(GetWorld(), Impact, 14.f, 10, FColor(255, 120, 40), false, 0.25f);
}
