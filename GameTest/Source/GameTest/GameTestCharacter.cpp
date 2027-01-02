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
#include "GameTestPlayerController.h"
#include "UObject/ConstructorHelpers.h"

static const TCHAR* CubeMesh = TEXT("/Engine/BasicShapes/Cube.Cube");
static const TCHAR* SphereMesh = TEXT("/Engine/BasicShapes/Sphere.Sphere");
static const TCHAR* CylinderMesh = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");

AGameTestCharacter::AGameTestCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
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

	// Hard references so BasicShapes cook into the standalone APK.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeRef(CubeMesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereRef(SphereMesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderRef(CylinderMesh);
	(void)CubeRef; (void)SphereRef; (void)CylinderRef;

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
	AddPart(TEXT("ArmL"), CylinderMesh, FVector(14, -20, 48), FRotator(38.f, 0, -24.f), FVector(0.11f, 0.11f, 0.54f), Skin);
	AddPart(TEXT("ArmR"), CylinderMesh, FVector(4, 33, 41), FRotator(12.f, 0, -8.f), FVector(0.11f, 0.11f, 0.51f), Skin);
	AddPart(TEXT("ForeL"), CylinderMesh, FVector(47, 9, 17), FRotator(58.f, -42.f, 0), FVector(0.09f, 0.09f, 0.55f), Skin);
	AddPart(TEXT("ForeR"), CylinderMesh, FVector(17, 31, 9), FRotator(55.f, 0, 0), FVector(0.09f, 0.09f, 0.30f), Skin);
	AddPart(TEXT("HandL"), SphereMesh, FVector(66, 26, 6), FRotator::ZeroRotator, FVector(0.10f, 0.09f, 0.12f), Skin);
	AddPart(TEXT("HandR"), SphereMesh, FVector(26, 26, 2), FRotator::ZeroRotator, FVector(0.10f, 0.09f, 0.12f), Skin);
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


	// ---- Deep detail pass v1.2: face, clothing trim, hands, knees, shoes ----
	const FLinearColor Dark(0.02f, 0.02f, 0.02f);
	const FLinearColor Trim(0.55f, 0.08f, 0.08f);
	const FLinearColor Lens(0.10f, 0.35f, 0.55f);
	// Face: eyes, brows, nose, mouth, ears, jaw
	AddPart(TEXT("EyeL"), SphereMesh, FVector(10, -7, 96), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.035f), Dark);
	AddPart(TEXT("EyeR"), SphereMesh, FVector(10, 7, 96), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.035f), Dark);
	AddPart(TEXT("BrowL"), CubeMesh, FVector(11, -7, 101), FRotator::ZeroRotator, FVector(0.03f, 0.07f, 0.018f), Hair);
	AddPart(TEXT("BrowR"), CubeMesh, FVector(11, 7, 101), FRotator::ZeroRotator, FVector(0.03f, 0.07f, 0.018f), Hair);
	AddPart(TEXT("Nose"), CubeMesh, FVector(12, 0, 92), FRotator::ZeroRotator, FVector(0.07f, 0.045f, 0.09f), Skin);
	AddPart(TEXT("Mouth"), CubeMesh, FVector(11, 0, 86), FRotator::ZeroRotator, FVector(0.025f, 0.08f, 0.02f), FLinearColor(0.35f,0.15f,0.12f));
	AddPart(TEXT("EarL"), SphereMesh, FVector(0, -11, 94), FRotator::ZeroRotator, FVector(0.05f, 0.03f, 0.07f), Skin);
	AddPart(TEXT("EarR"), SphereMesh, FVector(0, 11, 94), FRotator::ZeroRotator, FVector(0.05f, 0.03f, 0.07f), Skin);
	AddPart(TEXT("Jaw"), SphereMesh, FVector(4, 0, 84), FRotator::ZeroRotator, FVector(0.16f, 0.17f, 0.13f), Skin);
	// Hair sides/back volume
	AddPart(TEXT("HairBack"), SphereMesh, FVector(-7, 0, 97), FRotator::ZeroRotator, FVector(0.18f, 0.22f, 0.24f), Hair);
	AddPart(TEXT("HairTop"), SphereMesh, FVector(1, 0, 106), FRotator::ZeroRotator, FVector(0.22f, 0.21f, 0.14f), Hair);
	// Baniyan straps, neckline trim, side seams, hem
	AddPart(TEXT("StrapL"), CubeMesh, FVector(0, -20, 72), FRotator::ZeroRotator, FVector(0.30f, 0.10f, 0.16f), Baniyan);
	AddPart(TEXT("StrapR"), CubeMesh, FVector(0, 20, 72), FRotator::ZeroRotator, FVector(0.30f, 0.10f, 0.16f), Baniyan);
	AddPart(TEXT("NeckTrim"), CylinderMesh, FVector(0, 0, 70), FRotator::ZeroRotator, FVector(0.20f, 0.20f, 0.05f), Trim);
	AddPart(TEXT("Hem"), CubeMesh, FVector(0, 0, -4), FRotator::ZeroRotator, FVector(0.35f, 0.47f, 0.07f), Trim);
	AddPart(TEXT("PecL"), SphereMesh, FVector(15, -13, 56), FRotator::ZeroRotator, FVector(0.10f, 0.20f, 0.22f), Baniyan);
	AddPart(TEXT("PecR"), SphereMesh, FVector(15, 13, 56), FRotator::ZeroRotator, FVector(0.10f, 0.20f, 0.22f), Baniyan);
	// Elbows, wrists, finger blocks
	AddPart(TEXT("ElbowL"), SphereMesh, FVector(28, -8, 28), FRotator::ZeroRotator, FVector(0.10f,0.10f,0.10f), Skin);
	AddPart(TEXT("ElbowR"), SphereMesh, FVector(8, 36, 16), FRotator::ZeroRotator, FVector(0.10f,0.10f,0.10f), Skin);
	AddPart(TEXT("FingersL"), CubeMesh, FVector(70, 26, 2), FRotator(20.f,0,0), FVector(0.16f,0.08f,0.05f), Skin);
	AddPart(TEXT("FingersR"), CubeMesh, FVector(30, 26, -1), FRotator(20.f,0,0), FVector(0.16f,0.08f,0.05f), Skin);
	// Shorts waistband, pockets, leg hems; knees, calves, ankles, shoe soles/toes/stripes
	AddPart(TEXT("Waistband"), CubeMesh, FVector(0, 0, 6), FRotator::ZeroRotator, FVector(0.36f,0.48f,0.09f), Dark);
	AddPart(TEXT("PocketL"), CubeMesh, FVector(16, -17, -8), FRotator::ZeroRotator, FVector(0.04f,0.14f,0.18f), FLinearColor(0.14f,0.14f,0.17f));
	AddPart(TEXT("PocketR"), CubeMesh, FVector(16, 17, -8), FRotator::ZeroRotator, FVector(0.04f,0.14f,0.18f), FLinearColor(0.14f,0.14f,0.17f));
	AddPart(TEXT("ShortHemL"), CylinderMesh, FVector(0, -13, -27), FRotator::ZeroRotator, FVector(0.19f,0.19f,0.10f), Shorts);
	AddPart(TEXT("ShortHemR"), CylinderMesh, FVector(0, 13, -27), FRotator::ZeroRotator, FVector(0.19f,0.19f,0.10f), Shorts);
	AddPart(TEXT("KneeL"), SphereMesh, FVector(4, -13, -58), FRotator::ZeroRotator, FVector(0.12f,0.12f,0.12f), Skin);
	AddPart(TEXT("KneeR"), SphereMesh, FVector(4, 13, -58), FRotator::ZeroRotator, FVector(0.12f,0.12f,0.12f), Skin);
	AddPart(TEXT("CalfL"), SphereMesh, FVector(-5, -13, -68), FRotator::ZeroRotator, FVector(0.11f,0.11f,0.18f), Skin);
	AddPart(TEXT("CalfR"), SphereMesh, FVector(-5, 13, -68), FRotator::ZeroRotator, FVector(0.11f,0.11f,0.18f), Skin);
	AddPart(TEXT("SoleL"), CubeMesh, FVector(7, -13, -91), FRotator::ZeroRotator, FVector(0.36f,0.15f,0.045f), Trim);
	AddPart(TEXT("SoleR"), CubeMesh, FVector(7, 13, -91), FRotator::ZeroRotator, FVector(0.36f,0.15f,0.045f), Trim);
	AddPart(TEXT("ToeL"), SphereMesh, FVector(22, -13, -87), FRotator::ZeroRotator, FVector(0.10f,0.13f,0.08f), Shoe);
	AddPart(TEXT("ToeR"), SphereMesh, FVector(22, 13, -87), FRotator::ZeroRotator, FVector(0.10f,0.13f,0.08f), Shoe);
	// Gun detail: rails, muzzle, trigger guards, lens glass, mag ribs, bipod
	for (int32 i = 0; i < 6; ++i)
	{
		AddPart(*FString::Printf(TEXT("Gun0_Rail%d"), i), CubeMesh, FVector(30 + i * 9, 26, 26), FRotator::ZeroRotator, FVector(0.05f,0.08f,0.035f), GunDark);
		AddPart(*FString::Printf(TEXT("Gun1_Rail%d"), i), CubeMesh, FVector(30 + i * 9, 26, 26), FRotator::ZeroRotator, FVector(0.05f,0.08f,0.035f), GunDark);
	}
	AddPart(TEXT("Gun0_Muzzle"), CylinderMesh, FVector(112, 26, 20), FRotator(90.f,0,0), FVector(0.055f,0.055f,0.12f), GunMetal);
	AddPart(TEXT("Gun0_Foregrip"), CubeMesh, FVector(68, 26, 6), FRotator(-12.f,0,0), FVector(0.07f,0.06f,0.20f), GunDark);
	AddPart(TEXT("Gun0_Trigger"), CubeMesh, FVector(34, 26, 6), FRotator::ZeroRotator, FVector(0.14f,0.03f,0.10f), GunDark);
	AddPart(TEXT("Gun0_Lens"), CylinderMesh, FVector(58, 26, 30), FRotator(90.f,0,0), FVector(0.045f,0.045f,0.02f), Lens);
	AddPart(TEXT("Gun0_MagRib"), CubeMesh, FVector(50, 26, -2), FRotator(12.f,0,0), FVector(0.11f,0.075f,0.05f), GunMetal);
	AddPart(TEXT("Gun1_Muzzle"), CylinderMesh, FVector(108, 26, 20), FRotator(90.f,0,0), FVector(0.05f,0.05f,0.10f), GunMetal);
	AddPart(TEXT("Gun1_Lens"), CubeMesh, FVector(57, 26, 31), FRotator::ZeroRotator, FVector(0.02f,0.06f,0.09f), Lens);
	AddPart(TEXT("Gun1_MagRib"), CubeMesh, FVector(50, 26, -6), FRotator(24.f,0,0), FVector(0.11f,0.075f,0.05f), GunMetal);
	AddPart(TEXT("Gun1_Trigger"), CubeMesh, FVector(32, 26, 6), FRotator::ZeroRotator, FVector(0.14f,0.03f,0.10f), GunDark);
	AddPart(TEXT("Gun2_Muzzle"), CylinderMesh, FVector(138, 26, 20), FRotator(90.f,0,0), FVector(0.05f,0.05f,0.14f), GunMetal);
	AddPart(TEXT("Gun2_LensF"), CylinderMesh, FVector(68, 26, 33), FRotator(90.f,0,0), FVector(0.06f,0.06f,0.02f), Lens);
	AddPart(TEXT("Gun2_LensB"), CylinderMesh, FVector(36, 26, 33), FRotator(90.f,0,0), FVector(0.045f,0.045f,0.02f), Lens);
	AddPart(TEXT("Gun2_Turret"), CylinderMesh, FVector(52, 26, 40), FRotator::ZeroRotator, FVector(0.05f,0.05f,0.07f), GunDark);
	AddPart(TEXT("Gun2_BipodL"), CubeMesh, FVector(86, 19, 2), FRotator(0,0,18.f), FVector(0.04f,0.04f,0.34f), GunDark);
	AddPart(TEXT("Gun2_BipodR"), CubeMesh, FVector(86, 33, 2), FRotator(0,0,-18.f), FVector(0.04f,0.04f,0.34f), GunDark);
	AddPart(TEXT("Gun2_Trigger"), CubeMesh, FVector(36, 26, 7), FRotator::ZeroRotator, FVector(0.14f,0.03f,0.10f), GunDark);
	AddPart(TEXT("Gun2_Cheek"), CubeMesh, FVector(8, 26, 20), FRotator::ZeroRotator, FVector(0.26f,0.08f,0.07f), FLinearColor(0.20f,0.24f,0.17f));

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

	AddRuntime(TEXT("KameezSkirt"), CubeMesh, FVector(0, 0, -28), FRotator::ZeroRotator,
		FVector(0.40f, 0.56f, 0.55f), Kameez);
	AddRuntime(TEXT("KameezHem"), CubeMesh, FVector(0, 0, -55), FRotator::ZeroRotator,
		FVector(0.42f, 0.58f, 0.06f), Dupatta);
	AddRuntime(TEXT("SleeveL"), CylinderMesh, FVector(0, -36, 42), FRotator(0, 0, 8.f),
		FVector(0.14f, 0.14f, 0.42f), Kameez);
	AddRuntime(TEXT("SleeveR"), CylinderMesh, FVector(6, 36, 42), FRotator(0, 0, -8.f),
		FVector(0.14f, 0.14f, 0.42f), Kameez);
	AddRuntime(TEXT("DupattaTail"), CubeMesh, FVector(-16, 18, 18), FRotator(10.f, 0, -14.f),
		FVector(0.05f, 0.24f, 0.85f), Dupatta);
	AddRuntime(TEXT("ShalwarCuffL"), CylinderMesh, FVector(0, -13, -78), FRotator::ZeroRotator,
		FVector(0.14f, 0.14f, 0.12f), Shalwar);
	AddRuntime(TEXT("ShalwarCuffR"), CylinderMesh, FVector(0, 13, -78), FRotator::ZeroRotator,
		FVector(0.14f, 0.14f, 0.12f), Shalwar);
	AddRuntime(TEXT("HairLong"), CubeMesh, FVector(-13, 0, 62), FRotator::ZeroRotator,
		FVector(0.08f, 0.24f, 0.62f), FLinearColor(0.03f,0.03f,0.03f));
	// Lobby pose: arms relaxed at sides, not holding the hidden gun.
	auto SetPartTransform = [this](const FName& Name, const FVector& Loc, const FRotator& Rot)
	{
		if (UStaticMeshComponent** Part = Parts.Find(Name))
		{
			(*Part)->SetRelativeLocation(Loc);
			(*Part)->SetRelativeRotation(Rot);
		}
	};
	SetPartTransform(TEXT("ArmL"), FVector(0, -36, 38), FRotator(0, 0, 8.f));
	SetPartTransform(TEXT("ArmR"), FVector(0, 36, 38), FRotator(0, 0, -8.f));
	SetPartTransform(TEXT("ForeL"), FVector(6, -34, 6), FRotator(18.f, 0, 0));
	SetPartTransform(TEXT("ForeR"), FVector(6, 34, 6), FRotator(18.f, 0, 0));
	SetPartTransform(TEXT("HandL"), FVector(14, -32, -12), FRotator::ZeroRotator);
	SetPartTransform(TEXT("HandR"), FVector(14, 32, -12), FRotator::ZeroRotator);
	SetPartTransform(TEXT("ElbowL"), FVector(0, -36, 14), FRotator::ZeroRotator);
	SetPartTransform(TEXT("FingersL"), FVector(18, -32, -16), FRotator(20.f, 0, 0));
	SetPartTransform(TEXT("FingersR"), FVector(18, 32, -16), FRotator(20.f, 0, 0));
	SetPartTransform(TEXT("SleeveL"), FVector(0, -36, 42), FRotator(0, 0, 8.f));
	SetPartTransform(TEXT("SleeveR"), FVector(0, 36, 42), FRotator(0, 0, -8.f));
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
		// Fixed capsule for the simple test: changing half-height re-seats the
		// capsule and double-drops the body into the floor.
		BodyRoot->SetRelativeLocation(FVector(0, 0, -12));
		BodyRoot->SetRelativeRotation(FRotator(-14.f, 0, 0));
		GetCapsuleComponent()->SetCapsuleHalfHeight(88.f);
	}
	else
	{
		BodyRoot->SetRelativeLocation(FVector(0, 0, -68));
		BodyRoot->SetRelativeRotation(FRotator(-72.f, 0, 0));
		GetCapsuleComponent()->SetCapsuleHalfHeight(88.f);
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
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(Controller);
	if (Controller && Value != 0.f && !bDead && (!PC || PC->ScreenState == 2))
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
	}
}

void AGameTestCharacter::MoveRight(float Value)
{
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(Controller);
	if (Controller && Value != 0.f && !bDead && (!PC || PC->ScreenState == 2))
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
	}
}

void AGameTestCharacter::Turn(float Value) { AddControllerYawInput(Value); }
void AGameTestCharacter::LookUp(float Value) { AddControllerPitchInput(Value); }
void AGameTestCharacter::StartJump()
{
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetController());
	if (!bDead && Stance == 0 && (!PC || PC->ScreenState == 2)) Jump();
}

void AGameTestCharacter::Fire()
{
	if (bDead || ReloadTimer > 0.f) return;
	if (!bIsBot)
	{
		AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetController());
		if (PC && PC->ScreenState != 2) return;
	}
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
	if (!bIsBot)
	{
		if (!GetController()) return 0.f; // lobby dummy is never a combat target
		// No damage in lobby/settings, and 5s invulnerable grace after Play/respawn.
		AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetController());
		if (ProtectionTimer > 0.f || (PC && PC->ScreenState != 2 && PC->ScreenState != 3))
			return 0.f;
		if (DamageCauser)
		{
			const FVector To = DamageCauser->GetActorLocation() - GetActorLocation();
			const float ViewYaw = PC ? PC->GetControlRotation().Yaw : GetActorRotation().Yaw;
			HitDirAngle = FRotator::NormalizeAxis(To.Rotation().Yaw - ViewYaw);
			HitDirTimer = 1.4f;
		}
	}
	Health = FMath::Max(0.f, Health - DamageAmount);
	if (Health <= 0.f) Die();
	return DamageAmount;
}

void AGameTestCharacter::Die()
{
	bDead = true;
	bADS = false;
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
	bADS = false;
	ReloadTimer = 0.f;
	ProtectionTimer = 5.f;
	HitDirTimer = 0.f;
	bBotEngaging = false; bBotSawPlayer = false; BotBurstLeft = 0;
	Health = MaxHealth;
	Ammo = 30;
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
	SetActorLocation(Location + FVector(0, 0, 120), false, nullptr, ETeleportType::TeleportPhysics);
	SetStance(0);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void AGameTestCharacter::AnimateBody(float DeltaTime, float Speed2D)
{
	const float Target = FMath::Clamp(Speed2D / 600.f, 0.f, 1.3f);
	AnimPhase += DeltaTime * (4.f + Target * 7.f) * (Speed2D > 30.f ? 1.f : 0.f);
	const float StanceSwingScale = (Stance == 2) ? 0.08f : ((Stance == 1) ? 0.45f : 1.f);
	const float Swing = FMath::Sin(AnimPhase) * 38.f * Target * StanceSwingScale;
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
	// Both hands stay on the gun: support arm does not swing.
	SetRot(TEXT("ArmL"), FRotator(38.f, 0, -24.f));
	SetRot(TEXT("ForeL"), FRotator(58.f, -42.f, 0));
	if (BodyRoot && Stance == 0 && !bDead)
	{
		// Idle breathing when still; bob + forward lean while running.
		const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		const float Breathe = (Speed2D <= 30.f) ? FMath::Sin(Time * 1.8f) * 1.2f : 0.f;
		const float Bob = FMath::Abs(FMath::Sin(AnimPhase)) * 4.f * Target + Breathe;
		BodyRoot->SetRelativeLocation(FVector(0, 0, Bob));
		BodyRoot->SetRelativeRotation(FRotator(-Target * 7.f, FMath::Sin(AnimPhase) * 3.f * Target, 0.f));
		SetRot(TEXT("Head"), FRotator(FMath::Sin(AnimPhase * 2.f) * 2.f * Target, 0, 0));
	}
}

void AGameTestCharacter::BotTick(float DeltaTime)
{
	// Bots act ONLY in gameplay (not lobby/settings). Frozen otherwise.
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(
		UGameplayStatics::GetPlayerController(this, 0));
	if (!PC || (PC->ScreenState != 2 && PC->ScreenState != 3))
	{
		bBotEngaging = false; bBotSawPlayer = false;
		AnimateBody(DeltaTime, 0.f);
		return;
	}
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	AGameTestCharacter* PlayerChar = Cast<AGameTestCharacter>(PlayerPawn);
	const FVector MyLoc = GetActorLocation();
	bool bCanSee = false;
	FVector PlayerLoc = FVector::ZeroVector;
	float PlayerDist = 1e9f;
	if (PlayerPawn && PlayerPawn != this && PlayerChar && !PlayerChar->bDead
		&& PlayerChar->ProtectionTimer <= 0.f)
	{
		PlayerLoc = PlayerPawn->GetActorLocation();
		PlayerDist = FVector::Dist(MyLoc, PlayerLoc);
		if (PlayerDist < 3800.f) // engage range 38m
		{
			FHitResult Hit;
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(this);
			const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, MyLoc + FVector(0, 0, 50),
				PlayerLoc + FVector(0, 0, 40), ECC_Visibility, Params)
				&& Hit.GetActor() != PlayerPawn;
			bCanSee = !bBlocked;
		}
	}
	// Max 2 bots engaging at once.
	bool bEngage = false;
	if (bCanSee)
	{
		if (bBotEngaging) bEngage = true;
		else
		{
			TArray<AActor*> All;
			UGameplayStatics::GetAllActorsOfClass(this, AGameTestCharacter::StaticClass(), All);
			int32 Engaging = 0;
			for (AActor* A : All)
			{
				AGameTestCharacter* C = Cast<AGameTestCharacter>(A);
				if (C && C != this && C->bIsBot && C->bBotEngaging && !C->bDead) Engaging++;
			}
			bEngage = Engaging < 2;
		}
	}
	bBotEngaging = bEngage;
	if (bEngage && !bBotSawPlayer)
	{
		BotReactionTimer = FMath::FRandRange(0.8f, 1.5f); // reaction delay
		BotBurstLeft = 0; BotPauseTimer = 0.f; BotFireTimer = 0.f;
	}
	bBotSawPlayer = bEngage;

	FVector MoveDir = FVector::ZeroVector;
	float Speed = 340.f;
	if (bEngage)
	{
		const FVector ToPlayer = (PlayerLoc - MyLoc);
		const float Dist = ToPlayer.Size2D();
		SetActorRotation(FRotator(0, ToPlayer.Rotation().Yaw, 0));
		if (Dist > 1600.f) MoveDir = ToPlayer.GetSafeNormal2D();
		else if (Dist < 900.f) MoveDir = -ToPlayer.GetSafeNormal2D();
		else MoveDir = FVector::CrossProduct(FVector::UpVector, ToPlayer.GetSafeNormal2D())
			* ((BotWaypointIndex % 2 == 0) ? 1.f : -1.f);
		Speed = 300.f;
		BotReactionTimer -= DeltaTime;
		BotPauseTimer -= DeltaTime;
		BotFireTimer -= DeltaTime;
		if (BotReactionTimer <= 0.f && BotPauseTimer <= 0.f && BotFireTimer <= 0.f)
		{
			if (BotBurstLeft <= 0) BotBurstLeft = 3; // burst of 3, then pause
			BotBurstLeft--;
			BotFireTimer = 0.20f;
			if (BotBurstLeft <= 0) BotPauseTimer = FMath::FRandRange(1.3f, 2.0f);
			// ~22% hit chance, scaling down with distance
			const float HitChance = 0.22f * FMath::Clamp(1.25f - PlayerDist / 3800.f, 0.55f, 1.15f);
			if (FMath::FRand() < HitChance)
			{
				UGameplayStatics::ApplyDamage(PlayerPawn, FMath::FRandRange(3.f, 6.f),
					nullptr, this, UDamageType::StaticClass());
			}
			const FVector Muzzle = MyLoc + GetActorForwardVector() * 110.f + FVector(0, 0, 18.f);
			const FVector Impact = PlayerLoc + FVector(FMath::FRandRange(-120.f, 120.f),
				FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-30.f, 70.f));
			DrawDebugLine(GetWorld(), Muzzle, Impact, FColor(255, 90, 60), false, 0.10f, 0, 2.5f);
		}
	}
	else
	{
		BotThinkTimer -= DeltaTime;
		if (BotThinkTimer <= 0.f || FVector::Dist2D(MyLoc, BotTarget) < 250.f
			|| FVector::Dist2D(BotTarget, FVector::ZeroVector) < 4000.f)
		{
			BotThinkTimer = FMath::FRandRange(4.f, 8.f);
			BotWaypointIndex++;
			// Roam excludes spawn plaza: targets always >=40m from center
			for (int32 Tries = 0; Tries < 12; ++Tries)
			{
				BotTarget = FVector(FMath::FRandRange(-12000.f, 12000.f),
					FMath::FRandRange(-12000.f, 12000.f), MyLoc.Z);
				if (FVector::Dist2D(BotTarget, FVector::ZeroVector) >= 4000.f) break;
			}
		}
		// If somehow inside plaza radius, walk out first
		if (FVector::Dist2D(MyLoc, FVector::ZeroVector) < 3500.f)
			MoveDir = FVector(MyLoc.X, MyLoc.Y, 0.f).GetSafeNormal2D();
		else
			MoveDir = (BotTarget - MyLoc).GetSafeNormal2D();
		if (!MoveDir.IsNearlyZero())
			SetActorRotation(FRotator(0, MoveDir.Rotation().Yaw, 0));
	}
	if (!MoveDir.IsNearlyZero())
	{
		FVector NewLoc = MyLoc + MoveDir * Speed * DeltaTime;
		// Never enter 35m plaza radius while roaming
		if (!bEngage && FVector::Dist2D(NewLoc, FVector::ZeroVector) < 3500.f)
			NewLoc = MyLoc;
		NewLoc.Z = 88.f;
		const FVector BeforeLoc = GetActorLocation();
		SetActorLocation(NewLoc, true);
		if (!bEngage && FVector::Dist2D(GetActorLocation(), BeforeLoc) < Speed * DeltaTime * 0.2f)
			BotThinkTimer = 0.f; // blocked by a house: pick a new roam target
		AnimateBody(DeltaTime, Speed);
	}
	else AnimateBody(DeltaTime, 0.f);
}

void AGameTestCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	{
		AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetController());
		if (bIsBot || !PC || PC->ScreenState == 2 || PC->ScreenState == 3)
			ProtectionTimer = FMath::Max(0.f, ProtectionTimer - DeltaTime);
	}
	HitDirTimer = FMath::Max(0.f, HitDirTimer - DeltaTime);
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
				// Safe bot respawn: >=90m from player, outside plaza
				APawn* PP = UGameplayStatics::GetPlayerPawn(this, 0);
				FVector Spot(11000.f, 11000.f, 0.f);
				for (int32 Tries = 0; Tries < 20; ++Tries)
				{
					FVector Cand(FMath::FRandRange(-13000.f, 13000.f),
						FMath::FRandRange(-13000.f, 13000.f), 0.f);
					if (FVector::Dist2D(Cand, FVector::ZeroVector) < 4000.f) continue;
					if (PP && FVector::Dist2D(Cand, PP->GetActorLocation()) < 9000.f) continue;
					Spot = Cand; break;
				}
				RespawnAt(Spot);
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
