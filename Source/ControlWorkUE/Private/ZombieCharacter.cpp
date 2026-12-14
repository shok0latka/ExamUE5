#include "ZombieCharacter.h"

#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "AIController.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "Components/WidgetComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Components/CapsuleComponent.h"
#include "CombatLifeBar.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"
#include "Engine/EngineTypes.h"
#include "Engine/DamageEvents.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "MagicProjectile.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

AZombieCharacter::AZombieCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 420.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = PatrolWalkSpeed;

	HealthBar = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBar"));
	HealthBar->SetupAttachment(GetRootComponent());
	HealthBar->SetRelativeLocation(FVector(0, 0, 115));
	HealthBar->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBar->SetDrawSize(FVector2D(90, 12));

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AZombieCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (HealthBar && HealthBarWidgetClass) HealthBar->SetWidgetClass(HealthBarWidgetClass);
	CurrentHealth = MaxHealth;
	HomeLocation = GetActorLocation();
	PickPatrolPoint();
	GetWorldTimerManager().SetTimerForNextTick(this, &AZombieCharacter::UpdateHealthBar);
	UpdateHealthBar();
	UpdateMovementSpeed();
	LastIdleVariationTime = GetWorld()->GetTimeSeconds();
}

void AZombieCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (FireballInputAction)
		{
			Enhanced->BindAction(FireballInputAction, ETriggerEvent::Started, this, &AZombieCharacter::HandleFireballInput);
		}
		if (StunInputAction)
		{
			Enhanced->BindAction(StunInputAction, ETriggerEvent::Started, this, &AZombieCharacter::HandleStunInput);
		}
	}
}

void AZombieCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (IsPlayerControlled() && SpellMappingContext)
	{
		if (APlayerController* PC = Cast<APlayerController>(NewController))
		{
			if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
			{
				if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
				{
					Subsystem->AddMappingContext(SpellMappingContext, 1);
				}
			}
		}
	}
}

void AZombieCharacter::UnPossessed()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Subsystem->RemoveMappingContext(SpellMappingContext);
			}
		}
	}
	Super::UnPossessed();
}

void AZombieCharacter::HandleFireballInput(const FInputActionValue&)
{
	CastFireball();
}

void AZombieCharacter::HandleStunInput(const FInputActionValue&)
{
	CastStun();
}

void AZombieCharacter::CastFireball()
{
	if (!IsPlayerControlled() || !FireballClass || !GetController())
	{
		return;
	}
	const FVector SpawnLocation = GetActorLocation() + GetActorForwardVector() * 100.0f + FVector(0, 0, 55.0f);
	const FRotator AimRotation = GetController()->GetControlRotation();
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	GetWorld()->SpawnActor<AMagicProjectile>(FireballClass, SpawnLocation, AimRotation, Params);
}

void AZombieCharacter::CastStun()
{
	if (!IsPlayerControlled())
	{
		return;
	}
	if (StunCastEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, StunCastEffect, GetActorLocation());
	}
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(this);
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(StunRadius), Query);
	TSet<AZombieCharacter*> Stunned;
	for (const FOverlapResult& Result : Overlaps)
	{
		if (AZombieCharacter* Zombie = Cast<AZombieCharacter>(Result.GetActor()))
		{
			if (Zombie != this && !Stunned.Contains(Zombie))
			{
				Stunned.Add(Zombie);
				Zombie->Stun(StunDuration);
				if (Zombie->StunEffect)
				{
					UNiagaraFunctionLibrary::SpawnSystemAttached(Zombie->StunEffect, Zombie->GetRootComponent(), NAME_None, FVector(0,0,80), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
				}
			}
		}
	}
}

void AZombieCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (State == EZombieState::Dead || State == EZombieState::Stunned || State == EZombieState::Attack)
	{
		return;
	}
	if (State == EZombieState::Patrol && GetCharacterMovement()->Velocity.IsNearlyZero())
	{
		if (IdleAnimation && GetWorld()->GetTimeSeconds() - LastIdleVariationTime > 3.0f)
		{
			if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
			{
				Anim->PlaySlotAnimationAsDynamicMontage(IdleAnimation, TEXT("DefaultSlot"));
			}
			LastIdleVariationTime = GetWorld()->GetTimeSeconds();
		}
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (IsValid(PlayerPawn))
	{
		const float Distance = FVector::Dist2D(GetActorLocation(), PlayerPawn->GetActorLocation());
		const bool bCanSeePlayer = Distance <= DetectionRadius && GetController() && GetController()->LineOfSightTo(PlayerPawn);
		const bool bStillPursuing = TargetPlayer.IsValid() && Distance <= LoseTargetRadius;
		if (bCanSeePlayer || bStillPursuing)
		{
			TargetPlayer = PlayerPawn;
			if (Distance <= AttackRange)
			{
				UE_LOG(LogTemp, Warning,
        TEXT("ZOMBIE: Player in attack range. Distance: %f"),
        Distance);

				StartAttack();
				return;
			}
			SetState(EZombieState::Chase);
			UpdateMovementSpeed();
			if (AAIController* AI = Cast<AAIController>(GetController()))
			{
    			const float CurrentTime = GetWorld()->GetTimeSeconds();

    			if (AI->GetMoveStatus() != EPathFollowingStatus::Moving && CurrentTime - LastMoveRequestTime >= 0.5f)
    			{
        			AI->MoveToActor(
            			PlayerPawn,
            			AttackRange * 0.7f,
            			true,
            			true,
            			false,
            			nullptr,
            			true
        			);

        			LastMoveRequestTime = CurrentTime;
    			}
			}
			return;
		}
	}

	if (State == EZombieState::Chase)
	{
		TargetPlayer.Reset();
		SetState(EZombieState::Patrol);
		PickPatrolPoint();
	}

	
	if (State == EZombieState::Patrol)
	{
    	AAIController* AI = Cast<AAIController>(GetController());

    	if (!AI)
    	{
    	    return;
    	}

    	const float DistanceToPatrolPoint =
    	    FVector::Dist2D(GetActorLocation(), PatrolDestination);

    	if (DistanceToPatrolPoint < 100.0f)
    	{
    	    if (AI->GetMoveStatus() == EPathFollowingStatus::Moving)
    	    {
    	        AI->StopMovement();
    	    }

    	    PickPatrolPoint();
    	}

	    const float CurrentTime = GetWorld()->GetTimeSeconds();

	    if (AI->GetMoveStatus() != EPathFollowingStatus::Moving &&
	        CurrentTime - LastMoveRequestTime >= 0.5f)
	    {
	        AI->MoveToLocation(
	            PatrolDestination,
	            50.0f,
	            true
	        );

	        LastMoveRequestTime = CurrentTime;
	    }

	    if (LongIdleAnimation &&
	        GetVelocity().IsNearlyZero() &&
	        CurrentTime - LastIdleVariationTime > 8.0f)
	    {
	        if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	        {
	            Anim->PlaySlotAnimationAsDynamicMontage(
	                LongIdleAnimation,
                	TEXT("DefaultSlot")
            	);
        	}

        	LastIdleVariationTime = CurrentTime;
    	}
	}

}

void AZombieCharacter::PickPatrolPoint()
{
    UNavigationSystemV1* NavSystem =
        FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());

    if (!NavSystem)
    {
        return;
    }

    FNavLocation RandomLocation;

    const bool bFoundPoint =
        NavSystem->GetRandomReachablePointInRadius(
            HomeLocation,
            PatrolRadius,
            RandomLocation
        );

    if (bFoundPoint)
    {
        PatrolDestination = RandomLocation.Location;
    }
}

void AZombieCharacter::SetState(EZombieState NewState)
{
	if (State == NewState)
	{
		return;
	}
	State = NewState;
	OnZombieStateChanged(NewState);
}

void AZombieCharacter::UpdateMovementSpeed()
{
	const float BaseSpeed = State == EZombieState::Chase ? ChaseWalkSpeed : PatrolWalkSpeed;
	const float HealthRatio = GetHealthFraction();
	const float WoundMultiplier = State == EZombieState::Chase ? FMath::Lerp(1.0f, 1.65f, 1.0f - HealthRatio) : 1.0f;
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed * WoundMultiplier * (bNightMode ? NightSpeedMultiplier : 1.0f);
}

void AZombieCharacter::StartAttack()
{
	UE_LOG(LogTemp, Warning, TEXT("ZOMBIE: StartAttack called"));

    if (State == EZombieState::Dead ||
        State == EZombieState::Stunned ||
        GetWorld()->GetTimeSeconds() - LastAttackTime < AttackCooldown)
    {
        UE_LOG(LogTemp, Warning, TEXT("ZOMBIE: Attack blocked by state or cooldown"));
        return;
    }

	if (State == EZombieState::Dead || State == EZombieState::Stunned || GetWorld()->GetTimeSeconds() - LastAttackTime < AttackCooldown)
	{
		return;
	}
	SetState(EZombieState::Attack);
	GetCharacterMovement()->StopMovementImmediately();
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		if (TargetPlayer.IsValid())
		{
			AI->SetFocus(TargetPlayer.Get());
		}
	}
	bBiteAppliedThisAttack = false;
	LastAttackTime = GetWorld()->GetTimeSeconds();
	float Duration = AttackCooldown;
	if (!AttackMontage)
{
    UE_LOG(LogTemp, Error, TEXT("ZOMBIE: AttackMontage is NULL"));
}
else
{
    UAnimInstance* Anim = GetMesh()->GetAnimInstance();

    if (!Anim)
    {
        UE_LOG(LogTemp, Error, TEXT("ZOMBIE: AnimInstance is NULL"));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("ZOMBIE: Trying to play montage: %s"),
            *AttackMontage->GetName());

        const float MontageDuration = Anim->Montage_Play(AttackMontage);

        UE_LOG(LogTemp, Warning, TEXT("ZOMBIE: Montage_Play returned: %f"),
            MontageDuration);

        if (MontageDuration > 0.0f)
        {
            Duration = MontageDuration;
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("ZOMBIE: Montage failed to play"));
        }
    }
}
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AZombieCharacter::FinishAttack, Duration, false);
}

void AZombieCharacter::FinishAttack()
{
	if (State != EZombieState::Attack)
	{
		return;
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
	SetState(EZombieState::Chase);
	UpdateMovementSpeed();
}

void AZombieCharacter::NotifyBiteImpact()
{
	if (State != EZombieState::Attack || bBiteAppliedThisAttack || !TargetPlayer.IsValid())
	{
		return;
	}
	if (FVector::Dist2D(GetActorLocation(), TargetPlayer->GetActorLocation()) > AttackRange * 1.35f)
	{
		return;
	}
	bBiteAppliedThisAttack = true;
	UGameplayStatics::ApplyDamage(TargetPlayer.Get(), BiteDamage, GetController(), this, nullptr);
}

void AZombieCharacter::ApplySpellDamage(float Damage, AActor* DamageCauser)
{
	if (Damage > 0.0f)
	{
		UGameplayStatics::ApplyDamage(this, Damage, DamageCauser ? DamageCauser->GetInstigatorController() : nullptr, DamageCauser, nullptr);
	}
}

float AZombieCharacter::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (Damage <= 0.0f || State == EZombieState::Dead)
	{
		return 0.0f;
	}
	CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0.0f, MaxHealth);
	UpdateHealthBar();
	OnZombieHealthChanged(GetHealthFraction());
	UpdateMovementSpeed();
	if (CurrentHealth <= 0.0f)
	{
		Die();
	}
	return Damage;
}

float AZombieCharacter::GetHealthFraction() const
{
	return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
}

void AZombieCharacter::UpdateHealthBar()
{
	if (UCombatLifeBar* LifeBar = HealthBar ? Cast<UCombatLifeBar>(HealthBar->GetUserWidgetObject()) : nullptr)
	{
		LifeBar->SetLifePercentage(GetHealthFraction());
	}
}

void AZombieCharacter::Stun(float Duration)
{
	if (State == EZombieState::Dead || Duration <= 0.0f)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(AttackTimer);
	if (AttackMontage)
	{
		if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		{
			Anim->Montage_Stop(0.1f, AttackMontage);
		}
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
	SetState(EZombieState::Stunned);
	GetWorldTimerManager().SetTimer(StunTimer, [this]()
	{
		if (State == EZombieState::Stunned)
		{
			SetState(TargetPlayer.IsValid() ? EZombieState::Chase : EZombieState::Patrol);
			UpdateMovementSpeed();
		}
	}, Duration, false);
}

void AZombieCharacter::SetNightMode(bool bIsNight)
{
	bNightMode = bIsNight;
	UpdateMovementSpeed();
}

void AZombieCharacter::Die()
{
	SetState(EZombieState::Dead);
	GetWorldTimerManager().ClearTimer(AttackTimer);
	GetWorldTimerManager().ClearTimer(PatrolTimer);
	GetWorldTimerManager().ClearTimer(StunTimer);
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (HealthBar)
	{
		HealthBar->SetHiddenInGame(true);
	}
	if (DeathAnimation)
	{
		GetMesh()->PlayAnimation(DeathAnimation, false);
	}
	else if (AttackMontage)
	{
		if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		{
			Anim->Montage_Stop(0.1f);
		}
	}
	const float AnimationLength = DeathAnimation ? DeathAnimation->GetPlayLength() : 0.0f;
	GetWorldTimerManager().SetTimer(DeathTimer, this, &AActor::K2_DestroyActor, FMath::Max(DeathCleanupDelay, AnimationLength), false);
}
