#include "GameTestVehicle.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

static const TCHAR* CubeMesh = TEXT("/Engine/BasicShapes/Cube.Cube");
static const TCHAR* SphereMesh = TEXT("/Engine/BasicShapes/Sphere.Sphere");
static const TCHAR* CylinderMesh = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");

AGameTestVehicle::AGameTestVehicle()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;

	Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Hull"));
	Hull->InitBoxExtent(FVector(170.f, 85.f, 55.f));
	Hull->SetCollisionProfileName(TEXT("BlockAll"));
	RootComponent = Hull;

	BodyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyRoot"));
	BodyRoot->SetupAttachment(RootComponent);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 650.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 160.f);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 6.f;
	CameraBoom->bDoCollisionTest = false;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->SetFieldOfView(80.f);
}

UStaticMeshComponent* AGameTestVehicle::AddPart(const FName& Name, const TCHAR* MeshPath,
	const FVector& Location, const FRotator& Rotation, const FVector& Scale,
	const FLinearColor& Color, USceneComponent* Parent)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, Name);
	Part->SetupAttachment(Parent ? Parent : BodyRoot);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(true);
	if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath))
	{
		Part->SetStaticMesh(Mesh);
	}
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		Part->SetMaterial(0, MID);
	}
	Part->RegisterComponent();
	return Part;
}

void AGameTestVehicle::AddWheel(const FName& Name, const FVector& Location,
	float Radius, float Width, bool bFront)
{
	USceneComponent* SteerPivot = NewObject<USceneComponent>(this,
		*FString::Printf(TEXT("%sSteer"), *Name.ToString()));
	SteerPivot->SetupAttachment(BodyRoot);
	SteerPivot->SetRelativeLocation(Location);
	SteerPivot->RegisterComponent();

	USceneComponent* SpinPivot = NewObject<USceneComponent>(this,
		*FString::Printf(TEXT("%sSpin"), *Name.ToString()));
	SpinPivot->SetupAttachment(SteerPivot);
	SpinPivot->RegisterComponent();

	// Cylinder axis is Z; roll 90 makes the axle lie along Y.
	AddPart(Name, CylinderMesh, FVector::ZeroVector, FRotator(0.f, 0.f, 90.f),
		FVector(Radius * 2.f / 100.f, Radius * 2.f / 100.f, Width / 100.f),
		FLinearColor(0.03f, 0.03f, 0.03f), SpinPivot);
	// Hub cap so rotation is visible
	AddPart(*FString::Printf(TEXT("%sHub"), *Name.ToString()), CylinderMesh,
		FVector::ZeroVector, FRotator(0.f, 0.f, 90.f),
		FVector(Radius * 0.9f / 100.f, Radius * 0.9f / 100.f, (Width + 4.f) / 100.f),
		FLinearColor(0.55f, 0.55f, 0.58f), SpinPivot);
	// Spoke bar so spin reads clearly
	AddPart(*FString::Printf(TEXT("%sSpoke"), *Name.ToString()), CubeMesh,
		FVector::ZeroVector, FRotator::ZeroRotator,
		FVector(Radius * 1.7f / 100.f, (Width + 6.f) / 100.f, 0.09f),
		FLinearColor(0.75f, 0.75f, 0.78f), SpinPivot);

	FWheel W;
	W.SteerPivot = SteerPivot;
	W.SpinPivot = SpinPivot;
	W.Radius = Radius;
	W.bFront = bFront;
	Wheels.Add(W);
}

void AGameTestVehicle::BuildBuggy()
{
	const FLinearColor Tan(0.55f, 0.45f, 0.30f);
	const FLinearColor Black(0.05f, 0.05f, 0.06f);
	const FLinearColor Seat(0.12f, 0.10f, 0.09f);
	const FLinearColor Chrome(0.70f, 0.72f, 0.75f);
	// Parts are relative to hull center (~55cm above ground at spawn z offset)
	AddPart(TEXT("Body"), CubeMesh, FVector(0, 0, 10), FRotator::ZeroRotator, FVector(3.4f, 1.7f, 0.55f), Tan);
	AddPart(TEXT("Hood"), CubeMesh, FVector(130, 0, 25), FRotator::ZeroRotator, FVector(1.1f, 1.5f, 0.35f), Tan);
	AddPart(TEXT("SeatL"), CubeMesh, FVector(-40, -45, 40), FRotator::ZeroRotator, FVector(0.7f, 0.55f, 0.7f), Seat);
	AddPart(TEXT("SeatR"), CubeMesh, FVector(-40, 45, 40), FRotator::ZeroRotator, FVector(0.7f, 0.55f, 0.7f), Seat);
	for (float DY : { -75.f, 75.f })
	{
		AddPart(*FString::Printf(TEXT("CageA%d"), (int32)DY), CubeMesh, FVector(-90, DY, 75), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 1.5f), Black);
		AddPart(*FString::Printf(TEXT("CageB%d"), (int32)DY), CubeMesh, FVector(60, DY, 75), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 1.5f), Black);
		AddPart(*FString::Printf(TEXT("CageC%d"), (int32)DY), CubeMesh, FVector(-15, DY, 150), FRotator::ZeroRotator, FVector(1.7f, 0.08f, 0.08f), Black);
	}
	AddPart(TEXT("CageTopA"), CubeMesh, FVector(-90, 0, 150), FRotator::ZeroRotator, FVector(0.08f, 1.58f, 0.08f), Black);
	AddPart(TEXT("CageTopB"), CubeMesh, FVector(60, 0, 150), FRotator::ZeroRotator, FVector(0.08f, 1.58f, 0.08f), Black);
	AddPart(TEXT("LightL"), CubeMesh, FVector(185, -50, 15), FRotator::ZeroRotator, FVector(0.15f, 0.3f, 0.3f), Chrome);
	AddPart(TEXT("LightR"), CubeMesh, FVector(185, 50, 15), FRotator::ZeroRotator, FVector(0.15f, 0.3f, 0.3f), Chrome);
	AddWheel(TEXT("WheelFL"), FVector(120, -85, -7), 48.f, 34.f, true);
	AddWheel(TEXT("WheelFR"), FVector(120, 85, -7), 48.f, 34.f, true);
	AddWheel(TEXT("WheelRL"), FVector(-120, -85, -7), 48.f, 34.f, false);
	AddWheel(TEXT("WheelRR"), FVector(-120, 85, -7), 48.f, 34.f, false);
}

void AGameTestVehicle::BuildBike()
{
	const FLinearColor Red(0.55f, 0.05f, 0.05f);
	const FLinearColor Black(0.05f, 0.05f, 0.06f);
	const FLinearColor Seat(0.12f, 0.10f, 0.09f);
	const FLinearColor Chrome(0.70f, 0.72f, 0.75f);
	AddPart(TEXT("Tank"), SphereMesh, FVector(10, 0, 45), FRotator::ZeroRotator, FVector(0.75f, 0.30f, 0.32f), Red);
	AddPart(TEXT("Seat"), CubeMesh, FVector(-45, 0, 49), FRotator::ZeroRotator, FVector(0.85f, 0.28f, 0.12f), Seat);
	AddPart(TEXT("Engine"), CubeMesh, FVector(-5, 0, 12), FRotator::ZeroRotator, FVector(0.55f, 0.30f, 0.40f), Chrome);
	AddPart(TEXT("Fork"), CubeMesh, FVector(68, 0, 37), FRotator(18.f, 0, 0), FVector(0.07f, 0.07f, 0.85f), Chrome);
	AddPart(TEXT("Handle"), CubeMesh, FVector(55, 0, 79), FRotator::ZeroRotator, FVector(0.07f, 0.62f, 0.07f), Black);
	AddPart(TEXT("Lamp"), SphereMesh, FVector(78, 0, 62), FRotator::ZeroRotator, FVector(0.16f, 0.22f, 0.22f), Chrome);
	AddPart(TEXT("Exhaust"), CubeMesh, FVector(-30, -18, -1), FRotator::ZeroRotator, FVector(0.9f, 0.09f, 0.09f), Chrome);
	AddWheel(TEXT("WheelF"), FVector(75, 0, 0), 33.f, 9.f, true);
	AddWheel(TEXT("WheelR"), FVector(-75, 0, 0), 33.f, 9.f, false);
}

void AGameTestVehicle::BuildHatchback()
{
	const FLinearColor White(0.85f, 0.85f, 0.83f);
	const FLinearColor Glass(0.08f, 0.14f, 0.20f);
	const FLinearColor Black(0.05f, 0.05f, 0.06f);
	const FLinearColor Chrome(0.70f, 0.72f, 0.75f);
	AddPart(TEXT("Body"), CubeMesh, FVector(0, 0, 7), FRotator::ZeroRotator, FVector(3.3f, 1.45f, 0.62f), White);
	AddPart(TEXT("Cabin"), CubeMesh, FVector(-15, 0, 67), FRotator::ZeroRotator, FVector(1.7f, 1.32f, 0.58f), Glass);
	AddPart(TEXT("Roof"), CubeMesh, FVector(-15, 0, 100), FRotator::ZeroRotator, FVector(1.8f, 1.38f, 0.08f), White);
	AddPart(TEXT("BumperF"), CubeMesh, FVector(168, 0, -10), FRotator::ZeroRotator, FVector(0.18f, 1.5f, 0.32f), Black);
	AddPart(TEXT("BumperR"), CubeMesh, FVector(-168, 0, -10), FRotator::ZeroRotator, FVector(0.18f, 1.5f, 0.32f), Black);
	AddPart(TEXT("LightL"), CubeMesh, FVector(166, -48, 23), FRotator::ZeroRotator, FVector(0.08f, 0.34f, 0.20f), Chrome);
	AddPart(TEXT("LightR"), CubeMesh, FVector(166, 48, 23), FRotator::ZeroRotator, FVector(0.08f, 0.34f, 0.20f), Chrome);
	AddWheel(TEXT("WheelFL"), FVector(110, -72, -24), 31.f, 18.f, true);
	AddWheel(TEXT("WheelFR"), FVector(110, 72, -24), 31.f, 18.f, true);
	AddWheel(TEXT("WheelRL"), FVector(-110, -72, -24), 31.f, 18.f, false);
	AddWheel(TEXT("WheelRR"), FVector(-110, 72, -24), 31.f, 18.f, false);
}

void AGameTestVehicle::SetupVehicle(int32 InType)
{
	VehicleType = FMath::Clamp(InType, 0, 2);
	if (VehicleType == 0) { VehicleName = TEXT("REGISTAN BUGGY"); BuildBuggy(); }
	else if (VehicleType == 1)
	{
		VehicleName = TEXT("SATTAR-70");
		Hull->InitBoxExtent(FVector(95.f, 30.f, 55.f));
		BuildBike();
	}
	else { VehicleName = TEXT("RAJA-800"); BuildHatchback(); }

	// Dust puff pool (world-space, detached)
	for (int32 i = 0; i < 36; ++i)
	{
		FDust D;
		D.Mesh = NewObject<UStaticMeshComponent>(this,
			*FString::Printf(TEXT("Dust%d"), i));
		D.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		D.Mesh->SetCastShadow(false);
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, SphereMesh))
		{
			D.Mesh->SetStaticMesh(Mesh);
		}
		UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (BaseMat)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.72f, 0.62f, 0.45f));
			D.Mesh->SetMaterial(0, MID);
		}
		D.Mesh->SetVisibility(false);
		D.Mesh->RegisterComponent();
		DustPool.Add(D);
	}
}

void AGameTestVehicle::SpawnDust(const FVector& WorldPos)
{
	for (FDust& D : DustPool)
	{
		if (D.Age >= D.Life)
		{
			D.Age = 0.f;
			D.Life = FMath::FRandRange(0.7f, 1.2f);
			D.Vel = FVector(FMath::FRandRange(-40.f, 40.f),
				FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(40.f, 90.f))
				- GetActorForwardVector() * FMath::Abs(Speed) * 0.25f;
			D.Mesh->SetWorldLocation(WorldPos);
			D.Mesh->SetWorldScale3D(FVector(0.35f, 0.35f, 0.22f));
			D.Mesh->SetVisibility(true);
			return;
		}
	}
}

void AGameTestVehicle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (DeltaTime <= 0.f) return;

	// --- Driving model: proper accel / brake / reverse / drag, no sideways slide
	const float MaxForward = (VehicleType == 1) ? 2400.f : 2900.f; // cm/s
	const float MaxReverse = 900.f;
	const float EngineAccel = 1500.f;
	const float BrakeDecel = 3200.f;

	if (bOccupied && bBrakeInput)
	{
		const float Dec = BrakeDecel * DeltaTime;
		Speed = (FMath::Abs(Speed) <= Dec) ? 0.f : Speed - FMath::Sign(Speed) * Dec;
	}
	else if (bOccupied && ThrottleInput > 0.f)
	{
		// Accelerate forward; if rolling backwards, throttle acts as brake first
		Speed += EngineAccel * ThrottleInput * DeltaTime;
	}
	else if (bOccupied && ThrottleInput < 0.f)
	{
		Speed += EngineAccel * 0.7f * ThrottleInput * DeltaTime; // brake then reverse
	}
	else
	{
		// Rolling resistance + drag
		const float Dec = (260.f + FMath::Abs(Speed) * 0.35f) * DeltaTime;
		Speed = (FMath::Abs(Speed) <= Dec) ? 0.f : Speed - FMath::Sign(Speed) * Dec;
	}
	Speed = FMath::Clamp(Speed, -MaxReverse, MaxForward);

	// Steering: smooth toward input, less angle at high speed
	const float MaxSteer = FMath::Lerp(34.f, 13.f,
		FMath::Clamp(FMath::Abs(Speed) / MaxForward, 0.f, 1.f));
	const float TargetSteer = bOccupied ? SteerInput * MaxSteer : 0.f;
	SteerAngle = FMath::FInterpTo(SteerAngle, TargetSteer, DeltaTime, 7.f);

	// Bicycle model yaw
	const float WheelBase = (VehicleType == 1) ? 150.f : 235.f;
	if (FMath::Abs(Speed) > 1.f)
	{
		const float YawRateDeg = FMath::RadiansToDegrees(
			Speed / WheelBase * FMath::Tan(FMath::DegreesToRadians(SteerAngle)));
		AddActorWorldRotation(FRotator(0.f, YawRateDeg * DeltaTime, 0.f));
	}

	// Move along facing only (no lateral slide), sweep against world, ground clamp
	if (FMath::Abs(Speed) > 0.1f)
	{
		FVector NewLoc = GetActorLocation() + GetActorForwardVector() * Speed * DeltaTime;
		NewLoc.Z = GetActorLocation().Z; // flat map
		FHitResult Hit;
		SetActorLocation(NewLoc, true, &Hit);
		if (Hit.bBlockingHit)
		{
			Speed *= 0.25f; // bump: kill most speed
		}
		// Keep inside map bounds
		FVector Loc = GetActorLocation();
		Loc.X = FMath::Clamp(Loc.X, -19500.f, 19500.f);
		Loc.Y = FMath::Clamp(Loc.Y, -19500.f, 19500.f);
		SetActorLocation(Loc, false);
	}

	// Wheels: front yaw with steering, all spin by speed / radius
	WheelSpin = FMath::Fmod(WheelSpin + FMath::RadiansToDegrees(Speed * DeltaTime / 40.f), 360.f);
	for (const FWheel& W : Wheels)
	{
		if (W.SteerPivot)
		{
			W.SteerPivot->SetRelativeRotation(FRotator(0.f, W.bFront ? SteerAngle : 0.f, 0.f));
		}
		if (W.SpinPivot)
		{
			const float Spin = WheelSpin * (40.f / FMath::Max(10.f, W.Radius));
			W.SpinPivot->SetRelativeRotation(FRotator(Spin, 0.f, 0.f));
		}
	}

	// Light dust from rear wheels while moving
	DustTimer -= DeltaTime;
	if (FMath::Abs(Speed) > 350.f && DustTimer <= 0.f)
	{
		DustTimer = 0.06f;
		for (const FWheel& W : Wheels)
		{
			if (!W.bFront && W.SteerPivot)
			{
				FVector P = W.SteerPivot->GetComponentLocation();
				P.Z = 25.f;
				SpawnDust(P);
			}
		}
	}
	for (FDust& D : DustPool)
	{
		if (D.Age < D.Life && D.Mesh)
		{
			D.Age += DeltaTime;
			const float T = FMath::Clamp(D.Age / D.Life, 0.f, 1.f);
			D.Mesh->SetWorldLocation(D.Mesh->GetComponentLocation() + D.Vel * DeltaTime);
			const float S = FMath::Lerp(0.35f, 1.5f, T);
			D.Mesh->SetWorldScale3D(FVector(S, S, S * 0.55f));
			if (T >= 1.f) D.Mesh->SetVisibility(false);
		}
	}

	// Camera boom follows controller look direction relative to vehicle
	if (bOccupied && CameraBoom)
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			const FRotator Ctrl = PC->GetControlRotation();
			const float RelYaw = FRotator::NormalizeAxis(Ctrl.Yaw - GetActorRotation().Yaw);
			CameraBoom->SetRelativeRotation(FRotator(
				FMath::Clamp(FRotator::NormalizeAxis(Ctrl.Pitch), -45.f, 25.f), RelYaw, 0.f));
		}
	}
}
