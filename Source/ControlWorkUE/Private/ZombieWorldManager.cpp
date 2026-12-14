#include "ZombieWorldManager.h"

#include "ZombieCharacter.h"
#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/PlayerStart.h"

AZombieWorldManager::AZombieWorldManager()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded()) RubbleMesh = CubeMesh.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RubbleMat(TEXT("/Game/Variant_Combat/Materials/MI_Box_Destroyed.MI_Box_Destroyed"));
	if (RubbleMat.Succeeded()) RubbleMaterial = RubbleMat.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EmberMat(TEXT("/Game/Variant_Combat/Materials/M_Lava.M_Lava"));
	if (EmberMat.Succeeded()) EmberMaterial = EmberMat.Object;
}

void AZombieWorldManager::BeginPlay()
{
	Super::BeginPlay();
	if (!SunLight) for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) { SunLight = *It; break; }
	if (!SkyLight) for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It) { SkyLight = *It; break; }
	AExponentialHeightFog* Fog = nullptr;
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It) { Fog = *It; break; }
	if (!Fog) Fog = GetWorld()->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (Fog && Fog->GetComponent())
	{
		UExponentialHeightFogComponent* FogComponent = Fog->GetComponent();
		FogComponent->SetFogInscatteringColor(FogColor);
		FogComponent->SetFogDensity(FogDensity);
		FogComponent->FogHeightFalloff = FogHeightFalloff;
		FogComponent->bEnableVolumetricFog = bEnableVolumetricFog;
		FogComponent->VolumetricFogScatteringDistribution = 0.72f;
		FogComponent->VolumetricFogExtinctionScale = 1.25f;
	}
	APostProcessVolume* ColorGrade = nullptr;
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It) { ColorGrade = *It; break; }
	if (!ColorGrade) ColorGrade = GetWorld()->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (ColorGrade)
	{
		ColorGrade->bUnbound = true;
		ColorGrade->Settings.bOverride_ColorSaturation = true;
		ColorGrade->Settings.ColorSaturation = ColorSaturation;
		ColorGrade->Settings.bOverride_ColorContrast = true;
		ColorGrade->Settings.ColorContrast = ColorContrast;
		ColorGrade->Settings.bOverride_ColorGain = true;
		ColorGrade->Settings.ColorGain = ColorGain;
		ColorGrade->Settings.bOverride_VignetteIntensity = true;
		ColorGrade->Settings.VignetteIntensity = VignetteIntensity;
	}
	if (bSpawnApocalypseDressing) CreateApocalypseDressing();
	ElapsedTime = StartingHour / 24.0f * FullDayDurationSeconds;
	UpdateWorldLighting();
}

void AZombieWorldManager::CreateApocalypseDressing()
{
	if (!RubbleMesh) return;
	FVector Center = FVector::ZeroVector;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It) { Center = It->GetActorLocation(); break; }
	for (int32 Index = 0; Index < RubblePieces; ++Index)
	{
		const float Angle = 2.0f * PI * static_cast<float>(Index) / FMath::Max(1, RubblePieces) + FMath::FRandRange(-0.2f, 0.2f);
		const float Radius = FMath::FRandRange(1150.0f, 2200.0f);
		const FVector Location = Center + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, FMath::FRandRange(35.0f, 100.0f));
		const FVector Scale(FMath::FRandRange(0.7f, 2.3f), FMath::FRandRange(0.7f, 2.0f), FMath::FRandRange(0.2f, 0.8f));
		AStaticMeshActor* Debris = GetWorld()->SpawnActor<AStaticMeshActor>(Location, FRotator(FMath::FRandRange(-12.0f, 12.0f), FMath::FRandRange(0.0f, 360.0f), FMath::FRandRange(-12.0f, 12.0f)));
		if (Debris)
		{
			Debris->SetActorScale3D(Scale);
			Debris->GetStaticMeshComponent()->SetStaticMesh(RubbleMesh);
			Debris->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Debris->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			if (RubbleMaterial) Debris->GetStaticMeshComponent()->SetMaterial(0, RubbleMaterial);
		}
	}
	if (EmberMaterial)
	{
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float Angle = 2.0f * PI * static_cast<float>(Index) / 4.0f;
			const FVector Location = Center + FVector(FMath::Cos(Angle) * 950.0f, FMath::Sin(Angle) * 950.0f, 8.0f);
			AStaticMeshActor* Ember = GetWorld()->SpawnActor<AStaticMeshActor>(Location, FRotator(0.0f, FMath::RadiansToDegrees(Angle), 0.0f));
			if (Ember)
			{
				Ember->SetActorScale3D(FVector(0.12f, 2.0f, 0.08f));
				Ember->GetStaticMeshComponent()->SetStaticMesh(RubbleMesh);
				Ember->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Ember->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Ember->GetStaticMeshComponent()->SetMaterial(0, EmberMaterial);
			}
		}
	}
}

void AZombieWorldManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ElapsedTime = FMath::Fmod(ElapsedTime + DeltaSeconds, FullDayDurationSeconds);
	UpdateWorldLighting();
}

void AZombieWorldManager::UpdateWorldLighting()
{
	const float Hour = ElapsedTime / FullDayDurationSeconds * 24.0f;
	const bool bNewNight = Hour >= NightStartHour || Hour < DayStartHour;
	if (bNewNight != bNight)
	{
		bNight = bNewNight;
		for (TActorIterator<AZombieCharacter> It(GetWorld()); It; ++It)
		{
			It->SetNightMode(bNight);
		}
	}
	if (SunLight)
	{
		const float SunAngle = (Hour / 24.0f) * 360.0f - 90.0f;
		SunLight->SetActorRotation(FRotator(SunAngle, -35.0f, 0.0f));
		const float DayFactor = FMath::Clamp((FMath::Sin(FMath::DegreesToRadians(SunAngle)) + 0.12f) / 0.9f, 0.0f, 1.0f);
		SunLight->GetLightComponent()->SetLightColor(FLinearColor::LerpUsingHSV(NightSunColor, DaySunColor, DayFactor));
		SunLight->GetLightComponent()->SetIntensity(FMath::Lerp(NightSunIntensity, DaySunIntensity, DayFactor));
	}
	if (SkyLight)
	{
		SkyLight->GetLightComponent()->SetLightColor(FLinearColor::LerpUsingHSV(NightSkyColor, DaySkyColor, FMath::Clamp((FMath::Sin(FMath::DegreesToRadians(SunLight ? SunLight->GetActorRotation().Pitch : -90.0f)) + 0.12f) / 0.9f, 0.0f, 1.0f)));
		SkyLight->GetLightComponent()->SetIntensity(bNight ? NightSkyIntensity : DaySkyIntensity);
	}
}
