#include "MagicProjectile.h"

#include "ZombieCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

AMagicProjectile::AMagicProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(18.0f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	RootComponent = Collision;
	Collision->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FireballVisual"));
		VisualMesh->SetupAttachment(RootComponent);
		VisualMesh->SetStaticMesh(SphereMesh.Object);
		VisualMesh->SetRelativeScale3D(FVector(0.32f));
		VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		static ConstructorHelpers::FObjectFinder<UMaterialInterface> FireMaterial(TEXT("/Game/Variant_Combat/Materials/M_Lava.M_Lava"));
		if (FireMaterial.Succeeded()) VisualMesh->SetMaterial(0, FireMaterial.Object);
	}
	ProjectileLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireballGlow"));
	ProjectileLight->SetupAttachment(RootComponent);
	ProjectileLight->SetIntensity(2500.0f);
	ProjectileLight->SetAttenuationRadius(500.0f);
	ProjectileLight->SetLightColor(FColor(255, 75, 12));
	ProjectileLight->SetCastShadows(false);
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->InitialSpeed = 1400.0f;
	ProjectileMovement->MaxSpeed = 1400.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bSweepCollision = true;
	ProjectileMovement->bShouldBounce = false;
}

void AMagicProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(MaxFlightSeconds);
	if (AActor* OwnerActor = GetOwner()) Collision->IgnoreActorWhenMoving(OwnerActor, true);
	if (APawn* InstigatorPawn = GetInstigator()) Collision->IgnoreActorWhenMoving(InstigatorPawn, true);
	Collision->OnComponentHit.AddDynamic(this, &AMagicProjectile::OnProjectileHit);
}

void AMagicProjectile::OnProjectileHit(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, FVector, const FHitResult& Hit)
{
	if (OtherActor == GetOwner() || OtherActor == GetInstigator())
	{
		return;
	}
	const FVector Center = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : GetActorLocation();
	if (ImpactEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ImpactEffect, Center);
	}
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(this);
	Query.AddIgnoredActor(GetOwner());
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(ExplosionRadius), Query);
	bool bDirectTargetHit = false;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!IsValid(Actor) || Actor == GetInstigator() || DamagedActors.Contains(Actor))
		{
			continue;
		}
		DamagedActors.Add(Actor);
		const bool bDirectHit = Actor == OtherActor;
		bDirectTargetHit |= bDirectHit;
		const float Distance = FVector::Dist(Center, Actor->GetActorLocation());
		const float Falloff = ExplosionRadius > 0.0f ? FMath::Clamp(1.0f - Distance / ExplosionRadius, 0.0f, 1.0f) : 1.0f;
		const float Damage = bDirectHit ? DirectDamage : ExplosionDamage * Falloff;
		if (AZombieCharacter* Zombie = Cast<AZombieCharacter>(Actor))
		{
			Zombie->ApplySpellDamage(Damage, this);
		}
		else
		{
			UGameplayStatics::ApplyDamage(Actor, Damage, GetInstigatorController(), this, nullptr);
		}
	}
	if (IsValid(OtherActor) && OtherActor != GetInstigator() && !bDirectTargetHit)
	{
		if (AZombieCharacter* Zombie = Cast<AZombieCharacter>(OtherActor))
		{
			Zombie->ApplySpellDamage(DirectDamage, this);
		}
		else
		{
			UGameplayStatics::ApplyDamage(OtherActor, DirectDamage, GetInstigatorController(), this, nullptr);
		}
	}
	Destroy();
}
