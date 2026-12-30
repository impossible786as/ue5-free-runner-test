#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameTestCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USceneComponent;
class UMaterialInstanceDynamic;

UCLASS()
class GAMETEST_API AGameTestCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AGameTestCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator, AActor* DamageCauser) override;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void StartJump();
	void Fire();

	// Stance: 0 stand, 1 crouch, 2 prone
	void SetStance(int32 NewStance);
	void SetADS(bool bNewADS);
	UFUNCTION(BlueprintCallable)
	void SetWeapon(int32 Index);
	void SetShirtColor(const FLinearColor& Color);
	UFUNCTION(BlueprintCallable)
	void BuildFemaleLook();
	void Die();
	void RespawnAt(const FVector& Location);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera)
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera)
	UCameraComponent* FollowCamera;

	// Gameplay state (read by HUD / controller)
	float Health = 100.f;
	float MaxHealth = 100.f;
	int32 Stance = 0;
	bool bADS = false;
	bool bDead = false;
	bool bIsBot = false;
	int32 Ammo = 30;
	int32 WeaponIndex = 0; // 0 SHIKARI-X4, 1 TOOFAN-47, 2 BAAZ-98
	float ReloadTimer = 0.f;
	float ProtectionTimer = 0.f; // invulnerable grace after Play/respawn
	float HitDirTimer = 0.f;
	float HitDirAngle = 0.f; // degrees relative to view, 0 = ahead
	bool bBotEngaging = false;

private:
	UStaticMeshComponent* AddPart(const FName& Name, const TCHAR* MeshPath,
		const FVector& Location, const FRotator& Rotation, const FVector& Scale,
		const FLinearColor& Color);
	void SetPartColor(const FName& Name, const FLinearColor& Color);
	void BotTick(float DeltaTime);
	void AnimateBody(float DeltaTime, float Speed2D);

	USceneComponent* BodyRoot = nullptr;
	TMap<FName, UStaticMeshComponent*> Parts;
	TMap<FName, UMaterialInstanceDynamic*> PartMats;

	float AnimPhase = 0.f;
	float DeathTimer = 0.f;
	// Bot AI
	FVector BotTarget = FVector::ZeroVector;
	float BotThinkTimer = 0.f;
	float BotFireTimer = 0.f;
	float BotReactionTimer = 0.f;
	float BotPauseTimer = 0.f;
	int32 BotBurstLeft = 0;
	bool bBotSawPlayer = false;
	int32 BotWaypointIndex = 0;
};
