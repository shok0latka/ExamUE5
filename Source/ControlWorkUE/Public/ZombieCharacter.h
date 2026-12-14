#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "ZombieCharacter.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UWidgetComponent;
class UInputAction;
class UInputMappingContext;
class UNiagaraSystem;
class UUserWidget;

UENUM(BlueprintType)
enum class EZombieState : uint8
{
	Patrol,
	Chase,
	Attack,
	Stunned,
	Dead
};

UCLASS(Blueprintable)
class CONTROLWORKUE_API AZombieCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AZombieCharacter();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

	UFUNCTION(BlueprintCallable, Category="Zombie|Combat")
	void ApplySpellDamage(float Damage, AActor* DamageCauser);

	UFUNCTION(BlueprintCallable, Category="Zombie|Combat")
	void Stun(float Duration);

	UFUNCTION(BlueprintCallable, Category="Zombie|Combat")
	void NotifyBiteImpact();

	UFUNCTION(BlueprintCallable, Category="Zombie|AI")
	void SetNightMode(bool bIsNight);

	UFUNCTION(BlueprintPure, Category="Zombie|Health")
	float GetHealthFraction() const;
	void CastFireball();
	void CastStun();

	UFUNCTION(BlueprintPure, Category="Zombie|AI")
	EZombieState GetZombieState() const { return State; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Zombie|Components")
	TObjectPtr<UWidgetComponent> HealthBar;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|UI")
	TSubclassOf<UUserWidget> HealthBarWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|AI", meta=(ClampMin="100"))
	float DetectionRadius = 1100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|AI", meta=(ClampMin="0"))
	float LoseTargetRadius = 1450.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|AI", meta=(ClampMin="0"))
	float AttackRange = 150.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|AI", meta=(ClampMin="0"))
	float PatrolRadius = 800.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|AI", meta=(ClampMin="0"))
	float PatrolWalkSpeed = 170.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|AI", meta=(ClampMin="0"))
	float ChaseWalkSpeed = 330.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|AI", meta=(ClampMin="0"))
	float NightSpeedMultiplier = 1.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Health", meta=(ClampMin="1"))
	float MaxHealth = 100.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Zombie|Health")
	float CurrentHealth = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Combat", meta=(ClampMin="0"))
	float BiteDamage = 15.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Combat", meta=(ClampMin="0.1"))
	float AttackCooldown = 1.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Combat")
	TObjectPtr<UAnimMontage> AttackMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Animation")
	TObjectPtr<UAnimSequenceBase> LongIdleAnimation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Animation")
	TObjectPtr<UAnimSequenceBase> DeathAnimation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Combat", meta=(ClampMin="0.1"))
	float DeathCleanupDelay = 4.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Magic")
	TSubclassOf<class AMagicProjectile> FireballClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Magic", meta=(ClampMin="0"))
	float StunRadius = 450.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Magic", meta=(ClampMin="0"))
	float StunDuration = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zombie|Effects")
	TObjectPtr<UNiagaraSystem> StunEffect;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Magic")
	TObjectPtr<UNiagaraSystem> StunCastEffect;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Magic")
	TObjectPtr<UInputMappingContext> SpellMappingContext;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Magic")
	TObjectPtr<UInputAction> FireballInputAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player|Magic")
	TObjectPtr<UInputAction> StunInputAction;

	UFUNCTION(BlueprintImplementableEvent, Category="Zombie|Events")
	void OnZombieStateChanged(EZombieState NewState);
	UFUNCTION(BlueprintImplementableEvent, Category="Zombie|Events")
	void OnZombieHealthChanged(float HealthFraction);

private:
	void UpdateHealthBar();
	void UpdateMovementSpeed();
	void PickPatrolPoint();
	void StartAttack();
	void FinishAttack();
	void Die();
	void SetState(EZombieState NewState);
	void HandleFireballInput(const FInputActionValue& Value);
	void HandleStunInput(const FInputActionValue& Value);

	TWeakObjectPtr<APawn> TargetPlayer;
	FVector HomeLocation = FVector::ZeroVector;
	FVector PatrolDestination = FVector::ZeroVector;
	EZombieState State = EZombieState::Patrol;
	FTimerHandle AttackTimer;
	FTimerHandle PatrolTimer;
	FTimerHandle StunTimer;
	FTimerHandle DeathTimer;
	float LastAttackTime = -1000.0f;
	float LastIdleVariationTime = 0.0f;
	float LastMoveRequestTime = -1000.0f;
	bool bNightMode = false;
	bool bBiteAppliedThisAttack = false;
	
};
