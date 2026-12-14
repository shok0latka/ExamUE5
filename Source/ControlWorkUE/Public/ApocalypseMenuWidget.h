#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ApocalypseMenuWidget.generated.h"

class SWidget;
class STextBlock;
class SVerticalBox;
class SButton;

UCLASS()
class CONTROLWORKUE_API UApocalypseMenuWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetRepositoryURL(const FString& InURL) { RepositoryURL = InURL; }
	void SetGameStatus(const FText& InStatus, bool bInWon);
	void HideGameStatus();
	void ShowMenu();
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
private:
	FReply HandleStartClicked();
	FReply HandleRepositoryClicked();
	FReply HandleQuitClicked();
	FReply HandleReturnClicked();
	FString RepositoryURL;
	FText StatusText;
	bool bShowGame = false;
	bool bWon = false;
	TSharedPtr<STextBlock> StatusBlock;
	TSharedPtr<SVerticalBox> MenuPanel;
	TSharedPtr<SVerticalBox> GamePanel;
	TSharedPtr<SButton> ReturnButton;
};
