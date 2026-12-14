#include "ApocalypseMenuWidget.h"

#include "ControlWorkUEGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/PlatformProcess.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SWeakWidget.h"

TSharedRef<SWidget> UApocalypseMenuWidget::RebuildWidget()
{
	StatusBlock.Reset();
	SAssignNew(MenuPanel, SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(8)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("ПОСЛЕДНИЙ РУБЕЖ")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 34)).Justification(ETextJustify::Center)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(8)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("Пепел. Тьма. И они всё ещё идут.")))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16)).Justification(ETextJustify::Center)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(8)
		[
			SNew(SButton).OnClicked_UObject(this, &UApocalypseMenuWidget::HandleStartClicked)
			.ContentPadding(FMargin(28, 12))
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("НАЧАТЬ ВЫЖИВАНИЕ"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(8)
		[
			SNew(SButton).OnClicked_UObject(this, &UApocalypseMenuWidget::HandleRepositoryClicked)
			.ContentPadding(FMargin(28, 10))
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("РЕПОЗИТОРИЙ ПРОЕКТА"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(8)
		[
			SNew(SButton).OnClicked_UObject(this, &UApocalypseMenuWidget::HandleQuitClicked)
			.ContentPadding(FMargin(28, 8))
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("ВЫХОД"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
			]
		];

	SAssignNew(GamePanel, SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(8)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("ПОСЛЕДНИЙ РУБЕЖ")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 30)).Justification(ETextJustify::Center)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(8)
		[
			SAssignNew(StatusBlock, STextBlock).Text(StatusText)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).Justification(ETextJustify::Center)
		];
	SAssignNew(ReturnButton, SButton).OnClicked_UObject(this, &UApocalypseMenuWidget::HandleReturnClicked)
		.ContentPadding(FMargin(28, 12))
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("В ГЛАВНОЕ МЕНЮ"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
		];
	GamePanel->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(12)[ReturnButton.ToSharedRef()];
	MenuPanel->SetVisibility(bShowGame ? EVisibility::Collapsed : EVisibility::Visible);
	GamePanel->SetVisibility(bShowGame ? EVisibility::Visible : EVisibility::Collapsed);
	ReturnButton->SetVisibility(bWon ? EVisibility::Visible : EVisibility::Collapsed);

	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderBackgroundColor(FLinearColor(0.055f, 0.035f, 0.028f, 0.92f))
			.Padding(FMargin(38, 30))
			[
				SNew(SBox).WidthOverride(440)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[MenuPanel.ToSharedRef()]
					+ SOverlay::Slot()[GamePanel.ToSharedRef()]
				]
			]
		];
}

void UApocalypseMenuWidget::SetGameStatus(const FText& InStatus, bool bInWon)
{
	StatusText = InStatus;
	bWon = bInWon;
	bShowGame = true;
	if (StatusBlock.IsValid())
	{
		StatusBlock->SetText(StatusText);
	}
	if (GamePanel.IsValid()) GamePanel->SetVisibility(EVisibility::Visible);
	if (MenuPanel.IsValid()) MenuPanel->SetVisibility(EVisibility::Collapsed);
	if (ReturnButton.IsValid()) ReturnButton->SetVisibility(bWon ? EVisibility::Visible : EVisibility::Collapsed);
}

void UApocalypseMenuWidget::ShowMenu()
{
	bShowGame = false;
	bWon = false;
	StatusBlock.Reset();
	if (MenuPanel.IsValid()) MenuPanel->SetVisibility(EVisibility::Visible);
	if (GamePanel.IsValid()) GamePanel->SetVisibility(EVisibility::Collapsed);
}

void UApocalypseMenuWidget::HideGameStatus()
{
	if (!bWon && GamePanel.IsValid()) GamePanel->SetVisibility(EVisibility::Collapsed);
}

FReply UApocalypseMenuWidget::HandleStartClicked()
{
	if (AControlWorkUEGameMode* GM = Cast<AControlWorkUEGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->StartGameFromMenu();
	}
	return FReply::Handled();
}

FReply UApocalypseMenuWidget::HandleRepositoryClicked()
{
	if (RepositoryURL.StartsWith(TEXT("https://")) || RepositoryURL.StartsWith(TEXT("http://")))
	{
		FPlatformProcess::LaunchURL(*RepositoryURL, nullptr, nullptr);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Set RepositoryURL in DefaultGame.ini to your repository URL."));
	}
	return FReply::Handled();
}

FReply UApocalypseMenuWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
	return FReply::Handled();
}

FReply UApocalypseMenuWidget::HandleReturnClicked()
{
	if (AControlWorkUEGameMode* GM = Cast<AControlWorkUEGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->ReturnToMenu();
	}
	return FReply::Handled();
}
