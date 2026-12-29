#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameTestVehicle.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USceneComponent;
class UBoxComponent;

// Drivable primitive vehicle: 0 Registan Buggy, 1 SATTAR-70 bike, 2 RAJA-800.
// Manual arcade driving: throttle/brake/steer inputs set by controller,
// wheels spin by speed/radius, front wheels yaw with steering, dust puffs.
UCLASS()
class GAMETEST_API AGameTestVehicle : public APawn
{
	GENERATED_BODY()

public:
	AGameTestVehicle();

	virtual void Tick(float DeltaTime) override;

	// Call right after spawn (before first tick matters) to build the body.
	UFUNCTION(BlueprintCallable)
	void SetupVehicle(int32 InType);
	int32 VehicleType = 0;
	FString VehicleName = TEXT("VEHICLE");

	// Inputs from player controller, -1..1 / bool
	float ThrottleInput = 0.f; // + accelerate, - reverse
	float SteerInput = 0.f;    // + right, - left
	bool bBrakeInput = false;
	bool bOccupied = false;

	float Speed = 0.f; // cm/s, signed
	float GetSpeedKmh() const { return FMath::Abs(Speed) * 0.036f; }

	USpringArmComponent* CameraBoom = nullptr;
	UCameraComponent* FollowCamera = nullptr;

private:
	struct FWheel
	{
		USceneComponent* SteerPivot = nullptr;
		USceneComponent* SpinPivot = nullptr;
		float Radius = 40.f;
		bool bFront = false;
	};
	TArray<FWheel> Wheels;

	struct FDust
	{
		UStaticMeshComponent* Mesh = nullptr;
		float Age = 999.f;
		float Life = 1.f;
		FVector Vel = FVector::ZeroVector;
	};
	TArray<FDust> DustPool;
	float DustTimer = 0.f;
	float SteerAngle = 0.f; // degrees, smoothed
	float WheelSpin = 0.f;  // degrees accumulated

	USceneComponent* BodyRoot = nullptr;
	UBoxComponent* Hull = nullptr;

	UStaticMeshComponent* AddPart(const FName& Name, const TCHAR* MeshPath,
		const FVector& Location, const FRotator& Rotation, const FVector& Scale,
		const FLinearColor& Color, USceneComponent* Parent = nullptr);
	void AddWheel(const FName& Name, const FVector& Location, float Radius,
		float Width, bool bFront);
	void BuildBuggy();
	void BuildBike();
	void BuildHatchback();
	void SpawnDust(const FVector& WorldPos);
};
