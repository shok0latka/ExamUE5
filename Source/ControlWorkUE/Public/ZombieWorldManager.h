#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZombieWorldManager.generated.h"

class ADirectionalLight;
class ASkyLight;
class UStaticMesh;
class UMaterialInterface;

UCLASS(Blueprintable)
class CONTROLWORKUE_API AZombieWorldManager : public AActor
{
	GENERATED_BODY()
public:
	AZombieWorldManager();
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION(BlueprintPure, Category="World|Time")
	bool IsNight() const { return bNight; }
protected:
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time", meta=(ClampMin="1"))
	float FullDayDurationSeconds = 600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time", meta=(ClampMin="0", ClampMax="24"))
	float StartingHour = 17.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time", meta=(ClampMin="0", ClampMax="24"))
	float NightStartHour = 20.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time", meta=(ClampMin="0", ClampMax="24"))
	float DayStartHour = 6.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time")
	TObjectPtr<ADirectionalLight> SunLight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time")
	TObjectPtr<ASkyLight> SkyLight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time", meta=(ClampMin="0", ClampMax="1"))
	float NightSunIntensity = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting")
	float DaySunIntensity = 18.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting")
	FLinearColor DaySunColor = FLinearColor(1.0f, 0.43f, 0.22f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting")
	FLinearColor NightSunColor = FLinearColor(0.18f, 0.055f, 0.04f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting")
	FLinearColor DaySkyColor = FLinearColor(0.65f, 0.33f, 0.2f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting")
	FLinearColor NightSkyColor = FLinearColor(0.24f, 0.11f, 0.09f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting", meta=(ClampMin="0"))
	float DaySkyIntensity = 0.55f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting", meta=(ClampMin="0"))
	float NightSkyIntensity = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Atmosphere")
	FLinearColor FogColor = FLinearColor(0.31f, 0.095f, 0.055f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Atmosphere", meta=(ClampMin="0", ClampMax="0.1"))
	float FogDensity = 0.012f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Atmosphere", meta=(ClampMin="0", ClampMax="1"))
	float FogHeightFalloff = 0.16f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Atmosphere")
	bool bEnableVolumetricFog = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Color Grading")
	FVector4 ColorSaturation = FVector4(0.78f, 0.70f, 0.64f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Color Grading")
	FVector4 ColorContrast = FVector4(1.12f, 1.06f, 1.02f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Color Grading")
	FVector4 ColorGain = FVector4(1.08f, 0.88f, 0.76f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Color Grading", meta=(ClampMin="0", ClampMax="1"))
	float VignetteIntensity = 0.38f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Dressing")
	bool bSpawnApocalypseDressing = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Dressing", meta=(ClampMin="0", ClampMax="100"))
	int32 RubblePieces = 16;
private:
	void UpdateWorldLighting();
	void CreateApocalypseDressing();
	TObjectPtr<UStaticMesh> RubbleMesh;
	TObjectPtr<UMaterialInterface> RubbleMaterial;
	TObjectPtr<UMaterialInterface> EmberMaterial;
	float ElapsedTime = 0.0f;
	bool bNight = false;
};
