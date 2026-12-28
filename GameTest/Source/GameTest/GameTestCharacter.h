#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameTestCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;

UCLASS()
class GAMETEST_API AGameTestCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AGameTestCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void StartJump();
	void Fire();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera)
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera)
	UCameraComponent* FollowCamera;

private:
	UStaticMeshComponent* AddPart(const FName& Name, const TCHAR* MeshPath,
		const FVector& Location, const FRotator& Rotation, const FVector& Scale,
		const FLinearColor& Color);
};
