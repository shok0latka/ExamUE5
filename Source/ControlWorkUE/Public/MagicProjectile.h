#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MagicProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UNiagaraSystem;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS(Blueprintable)
class CONTROLWORKUE_API AMagicProjectile : public AActor
{
	GENERATED_BODY()
public:
	AMagicProjectile();
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spell")
	TObjectPtr<USphereComponent> Collision;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spell", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> VisualMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spell", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UPointLightComponent> ProjectileLight;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spell")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spell|Damage", meta=(ClampMin="0"))
	float DirectDamage = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spell|Damage", meta=(ClampMin="0"))
	float ExplosionDamage = 45.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spell|Damage", meta=(ClampMin="0"))
	float ExplosionRadius = 300.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spell|Flight", meta=(ClampMin="0.1"))
	float MaxFlightSeconds = 8.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spell|Effects")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

protected:
	UFUNCTION()
	void OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);
private:
	TSet<TWeakObjectPtr<AActor>> DamagedActors;
};
