#include "ControlWorkUEGameMode.h"

#include "ApocalypseMenuWidget.h"
#include "ZombieCharacter.h"
#include "ZombieWorldManager.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"

AControlWorkUEGameMode::AControlWorkUEGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AControlWorkUEGameMode::BeginPlay()
{
	Super::BeginPlay();
	bool bHasManager = false;
	for (TActorIterator<AZombieWorldManager> It(GetWorld()); It; ++It) { bHasManager = true; break; }
	if (!bHasManager)
	{
		UClass* ManagerClass = WorldManagerClass ? WorldManagerClass.Get() : AZombieWorldManager::StaticClass();
		GetWorld()->SpawnActor<AZombieWorldManager>(ManagerClass, FTransform::Identity);
	}
	GetWorldTimerManager().SetTimerForNextTick(this, &AControlWorkUEGameMode::InitializeMenu);
}

void AControlWorkUEGameMode::InitializeMenu()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		if (++MenuInitAttempts < 20) GetWorldTimerManager().SetTimer(NextWaveTimer, this, &AControlWorkUEGameMode::InitializeMenu, 0.1f, false);
		else UE_LOG(LogTemp, Error, TEXT("Apocalypse menu: PlayerController was not ready after retries."));
		return;
	}
	MenuWidget = MenuWidgetClass ? CreateWidget<UApocalypseMenuWidget>(PC, MenuWidgetClass) : CreateWidget<UApocalypseMenuWidget>(PC, UApocalypseMenuWidget::StaticClass());
	if (!MenuWidget)
	{
		UE_LOG(LogTemp, Error, TEXT("Apocalypse menu: CreateWidget failed for %s."), *GetNameSafe(MenuWidgetClass ? MenuWidgetClass.Get() : UApocalypseMenuWidget::StaticClass()));
		return;
	}
	MenuWidget->SetRepositoryURL(RepositoryURL);
	MenuWidget->SetIsFocusable(true);
	MenuWidget->AddToViewport(100);
	PC->bShowMouseCursor = true;
	PC->SetInputMode(FInputModeUIOnly());
	UGameplayStatics::SetGamePaused(this, true);
	UE_LOG(LogTemp, Display, TEXT("Apocalypse menu displayed. Repository URL: %s"), *RepositoryURL);
}

void AControlWorkUEGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bGameStarted || bGameWon || ZombiesRemainingToSpawn > 0 || ZombiesAlive > 0 || bWaveIntermissionScheduled) return;
	if (CurrentWave >= NumberOfWaves)
	{
		bGameWon = true;
		GetWorldTimerManager().ClearTimer(WaveStatusTimer);
		if (MenuWidget) MenuWidget->SetGameStatus(FText::FromString(TEXT("ПОБЕДА! Арена очищена. Ты пережил все волны.")), true);
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		if (PC) { PC->bShowMouseCursor = true; PC->SetInputMode(FInputModeGameAndUI()); }
		return;
	}
	bWaveIntermissionScheduled = true;
	GetWorldTimerManager().SetTimer(NextWaveTimer, this, &AControlWorkUEGameMode::BeginNextWave, 5.0f, false);
}

void AControlWorkUEGameMode::StartGameFromMenu()
{
	if (bGameStarted) return;
	bGameStarted = true;
	UGameplayStatics::SetGamePaused(this, false);
	if (MenuWidget) MenuWidget->SetGameStatus(FText::FromString(TEXT("Подготовка первой волны...")), false);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}
	for (TActorIterator<AZombieCharacter> It(GetWorld()); It; )
	{
		AZombieCharacter* Zombie = *It;
		++It;
		if (IsValid(Zombie)) Zombie->Destroy();
	}
	CurrentWave = 0;
	BeginNextWave();
}

void AControlWorkUEGameMode::BeginNextWave()
{
	if (!bGameStarted || bGameWon) return;
	bWaveIntermissionScheduled = false;
	++CurrentWave;
	ZombiesRemainingToSpawn = ZombiesInFirstWave + (CurrentWave - 1) * ExtraZombiesPerWave;
	UpdateMenuStatus();
	GetWorldTimerManager().SetTimer(WaveStatusTimer, this, &AControlWorkUEGameMode::HideWaveStatus, WaveAnnouncementSeconds, false);
	SpawnNextZombie();
}

void AControlWorkUEGameMode::SpawnNextZombie()
{
	if (ZombiesRemainingToSpawn <= 0 || !ZombieClass) return;
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn) return;
	FNavLocation NavPoint;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FVector SpawnLocation = PlayerPawn->GetActorLocation() + FMath::VRand() * SpawnRadius;
	SpawnLocation.Z = PlayerPawn->GetActorLocation().Z;
	if (Nav && Nav->GetRandomReachablePointInRadius(PlayerPawn->GetActorLocation(), SpawnRadius, NavPoint)) SpawnLocation = NavPoint.Location;
	const FRotator Facing = (PlayerPawn->GetActorLocation() - SpawnLocation).Rotation();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (AZombieCharacter* Zombie = GetWorld()->SpawnActor<AZombieCharacter>(ZombieClass, SpawnLocation, Facing, Params))
	{
		++ZombiesAlive;
		LiveZombies.Add(Zombie);
		Zombie->OnDestroyed.AddDynamic(this, &AControlWorkUEGameMode::HandleZombieDestroyed);
		for (TActorIterator<AZombieWorldManager> It(GetWorld()); It; ++It)
		{
			Zombie->SetNightMode(It->IsNight());
			break;
		}
		--ZombiesRemainingToSpawn;
	}
	if (ZombiesRemainingToSpawn > 0)
	{
		GetWorldTimerManager().SetTimer(SpawnTimer, this, &AControlWorkUEGameMode::SpawnNextZombie, 0.9f, false);
	}
}

void AControlWorkUEGameMode::NotifyZombieRemoved(AActor* DestroyedActor)
{
	HandleZombieDestroyed(DestroyedActor);
}

void AControlWorkUEGameMode::HandleZombieDestroyed(AActor* DestroyedActor)
{
	if (AZombieCharacter* Zombie = Cast<AZombieCharacter>(DestroyedActor))
	{
		if (LiveZombies.Remove(Zombie) > 0) ZombiesAlive = FMath::Max(0, ZombiesAlive - 1);
	}
}

void AControlWorkUEGameMode::UpdateMenuStatus()
{
	if (MenuWidget)
	{
		const FText Status = FText::Format(NSLOCTEXT("Apocalypse", "WaveStatus", "ВОЛНА {0}/{1}\nЗаражённых осталось: {2}"),
			FText::AsNumber(FMath::Max(CurrentWave, 1)), FText::AsNumber(NumberOfWaves), FText::AsNumber(ZombiesRemainingToSpawn + ZombiesAlive));
		MenuWidget->SetGameStatus(Status, false);
	}
}

void AControlWorkUEGameMode::HideWaveStatus()
{
	if (!bGameWon && MenuWidget) MenuWidget->HideGameStatus();
}

void AControlWorkUEGameMode::ReturnToMenu()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}
