#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ControlWorkUEGameMode.generated.h"

class AZombieCharacter;
class AZombieWorldManager;
class UApocalypseMenuWidget;

UCLASS(abstract)
class AControlWorkUEGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AControlWorkUEGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	void StartGameFromMenu();
	void ReturnToMenu();
	void SpawnNextZombie();
	void NotifyZombieRemoved(AActor* DestroyedActor);

protected:
	UPROPERTY(EditDefaultsOnly, Category="World")
	TSubclassOf<AZombieWorldManager> WorldManagerClass;
	UPROPERTY(EditDefaultsOnly, Category="Waves")
	TSubclassOf<AZombieCharacter> ZombieClass;
	UPROPERTY(EditDefaultsOnly, Category="Waves", meta=(ClampMin="1"))
	int32 NumberOfWaves = 4;
	UPROPERTY(EditDefaultsOnly, Category="Waves", meta=(ClampMin="1"))
	int32 ZombiesInFirstWave = 4;
	UPROPERTY(EditDefaultsOnly, Category="Waves", meta=(ClampMin="0"))
	int32 ExtraZombiesPerWave = 2;
	UPROPERTY(EditDefaultsOnly, Category="Waves", meta=(ClampMin="1000"))
	float SpawnRadius = 2400.0f;
	UPROPERTY(EditDefaultsOnly, Category="Waves|UI", meta=(ClampMin="0.5"))
	float WaveAnnouncementSeconds = 4.0f;
	UPROPERTY(EditDefaultsOnly, Category="Menu")
	FString RepositoryURL;
	UPROPERTY(EditDefaultsOnly, Category="Menu")
	TSubclassOf<UApocalypseMenuWidget> MenuWidgetClass;

private:
	void InitializeMenu();
	void BeginNextWave();
	void UpdateMenuStatus();
	void HideWaveStatus();
	UFUNCTION()
	void HandleZombieDestroyed(AActor* DestroyedActor);
	TObjectPtr<UApocalypseMenuWidget> MenuWidget;
	TSet<TWeakObjectPtr<AZombieCharacter>> LiveZombies;
	FTimerHandle SpawnTimer;
	FTimerHandle NextWaveTimer;
	FTimerHandle WaveStatusTimer;
	int32 CurrentWave = 0;
	int32 ZombiesRemainingToSpawn = 0;
	int32 ZombiesAlive = 0;
	bool bGameStarted = false;
	bool bGameWon = false;
	bool bWaveIntermissionScheduled = false;
	int32 MenuInitAttempts = 0;
};
