// Ketuoso Games

#include "Game/UI/ACD_GameMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Game/Core/ACD_GameFlowSubsystem.h"
#include "Game/Persistence/ACD_SaveGame.h"
#include "Game/Player/ACD_PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"

namespace
{
	FSlateFontInfo MenuFont(int32 Size)
	{
		FSlateFontInfo Font = FCoreStyle::GetDefaultFont();
		Font.Size = Size;
		return Font;
	}

	const FLinearColor Gold(0.88f, 0.70f, 0.30f);
	const FLinearColor TextColor(0.84f, 0.88f, 0.84f);
	const FLinearColor MutedColor(0.50f, 0.60f, 0.55f);
}

void UACD_GameMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	PC = Cast<AACD_PlayerController>(GetOwningPlayer());
	SetMenuMode(InitialMode);
}

void UACD_GameMenuWidget::SetMenuMode(EACD_GameMenuMode NewMode)
{
	CurrentMode = NewMode;
	SplashElapsed = 0.0f;
	ProgressRefreshElapsed = 0.0f;
	StatusText = nullptr;
	PercentText = nullptr;
	LoadProgressBar = nullptr;
	LoadButton = nullptr;
	BuildLayout();
}

void UACD_GameMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (CurrentMode == EACD_GameMenuMode::Splash)
	{
		SplashElapsed += InDeltaTime;
		if (SplashElapsed >= 2.0f) SetMenuMode(EACD_GameMenuMode::MainMenu);
		return;
	}

	if (CurrentMode != EACD_GameMenuMode::Loading || !PC) return;
	ProgressRefreshElapsed += InDeltaTime;
	if (ProgressRefreshElapsed < 0.1f) return;
	ProgressRefreshElapsed = 0.0f;

	const UACD_GameFlowSubsystem* Flow = PC->GetGameInstance()
		? PC->GetGameInstance()->GetSubsystem<UACD_GameFlowSubsystem>() : nullptr;
	const float Progress = Flow ? Flow->GetMapLoadProgress() : 0.0f;
	if (LoadProgressBar) LoadProgressBar->SetPercent(Progress);
	if (PercentText)
	{
		PercentText->SetText(FText::FromString(FString::Printf(
			TEXT("%d%%"), FMath::RoundToInt(Progress * 100.0f))));
	}
}

void UACD_GameMenuWidget::BuildLayout()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MenuRoot"));
	WidgetTree->RootWidget = Root;

	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	const float BackdropAlpha = CurrentMode == EACD_GameMenuMode::Pause ? 0.82f : 0.985f;
	Backdrop->SetBrushColor(FLinearColor(0.004f, 0.010f, 0.009f, BackdropAlpha));
	UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop);
	BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BackdropSlot->SetOffsets(FMargin(0.0f));

	USizeBox* WindowSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	WindowSize->SetWidthOverride(560.0f);
	UCanvasPanelSlot* WindowSlot = Root->AddChildToCanvas(WindowSize);
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	WindowSlot->SetAutoSize(true);

	UBorder* Window = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Window->SetBrushColor(FLinearColor(0.018f, 0.042f, 0.036f, 1.0f));
	Window->SetPadding(FMargin(38.0f, 32.0f));
	WindowSize->SetContent(Window);

	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Window->SetContent(Main);

	AddText(Main, NSLOCTEXT("ACD_Menu", "Department", "ГБАО // ОТДЕЛ КАРАНТИННОГО КОНТРОЛЯ"),
		12, MutedColor, FMargin(0.0f, 0.0f, 0.0f, 12.0f));

	if (CurrentMode == EACD_GameMenuMode::Pause)
	{
		AddText(Main, NSLOCTEXT("ACD_Menu", "Pause", "ПАУЗА"), 34, Gold, FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		AddText(Main, NSLOCTEXT("ACD_Menu", "PauseSubtitle", "Текущая смена остановлена"),
			14, MutedColor, FMargin(0.0f, 0.0f, 0.0f, 26.0f));

		UButton* Continue = AddButton(Main, NSLOCTEXT("ACD_Menu", "Continue", "ПРОДОЛЖИТЬ"));
		Continue->OnClicked.AddDynamic(this, &UACD_GameMenuWidget::ResumeGame);
		UButton* Save = AddButton(Main, NSLOCTEXT("ACD_Menu", "Save", "СОХРАНИТЬ"));
		Save->OnClicked.AddDynamic(this, &UACD_GameMenuWidget::SaveProgress);
		UButton* SaveExit = AddButton(Main, NSLOCTEXT("ACD_Menu", "SaveExit", "СОХРАНИТЬ И ВЫЙТИ"));
		SaveExit->OnClicked.AddDynamic(this, &UACD_GameMenuWidget::SaveProgressAndExit);
		UButton* Exit = AddButton(Main, NSLOCTEXT("ACD_Menu", "ExitNoSave", "ВЫЙТИ БЕЗ СОХРАНЕНИЯ"));
		Exit->OnClicked.AddDynamic(this, &UACD_GameMenuWidget::ExitWithoutSaving);
		StatusText = AddText(Main, FText::GetEmpty(), 13, Gold, FMargin(0.0f, 16.0f, 0.0f, 0.0f));
		StatusText->SetAutoWrapText(true);
		return;
	}

	if (CurrentMode == EACD_GameMenuMode::Loading)
	{
		AddText(Main, NSLOCTEXT("ACD_Menu", "Loading", "ЗАГРУЗКА СМЕНЫ"), 30, Gold, FMargin(0.0f, 0.0f, 0.0f, 10.0f));
		AddText(Main, NSLOCTEXT("ACD_Menu", "LoadingData", "Асинхронная загрузка данных карты"),
			14, MutedColor, FMargin(0.0f, 0.0f, 0.0f, 24.0f));
		LoadProgressBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		LoadProgressBar->SetPercent(0.0f);
		LoadProgressBar->SetFillColorAndOpacity(Gold);
		Main->AddChildToVerticalBox(LoadProgressBar)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		PercentText = AddText(Main, NSLOCTEXT("ACD_Menu", "ZeroPercent", "0%"), 26, TextColor, FMargin(0.0f));
		PercentText->SetJustification(ETextJustify::Center);
		return;
	}

	AddText(Main, NSLOCTEXT("ACD_Menu", "GameTitle", "КАРАНТИН ВЕЩЕЙ"), 32, Gold, FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	AddText(Main, NSLOCTEXT("ACD_Menu", "Registry", "РЕЕСТР АНОМАЛЬНЫХ МАТЕРИАЛОВ // ПК-07"),
		12, MutedColor, FMargin(0.0f, 0.0f, 0.0f, 28.0f));

	if (CurrentMode == EACD_GameMenuMode::Splash)
	{
		AddText(Main, NSLOCTEXT("ACD_Menu", "Initializing", "ИНИЦИАЛИЗАЦИЯ СИСТЕМЫ..."),
			14, TextColor, FMargin(0.0f, 18.0f, 0.0f, 8.0f));
		AddText(Main, NSLOCTEXT("ACD_Menu", "SecureArchive", "Защищённый архивный контур"),
			12, MutedColor, FMargin(0.0f));
		return;
	}

	UButton* NewGame = AddButton(Main, NSLOCTEXT("ACD_Menu", "NewGame", "НАЧАТЬ ИГРУ"));
	NewGame->OnClicked.AddDynamic(this, &UACD_GameMenuWidget::StartNewGame);
	LoadButton = AddButton(Main, NSLOCTEXT("ACD_Menu", "LoadGame", "ЗАГРУЗИТЬ ИГРУ"));
	LoadButton->OnClicked.AddDynamic(this, &UACD_GameMenuWidget::LoadSavedGame);
	UButton* Quit = AddButton(Main, NSLOCTEXT("ACD_Menu", "Quit", "ВЫХОД"));
	Quit->OnClicked.AddDynamic(this, &UACD_GameMenuWidget::QuitApplication);
	StatusText = AddText(Main, FText::GetEmpty(), 13, Gold, FMargin(0.0f, 16.0f, 0.0f, 0.0f));
	StatusText->SetAutoWrapText(true);
	RefreshLoadAvailability();
}

UTextBlock* UACD_GameMenuWidget::AddText(UVerticalBox* Parent, const FText& Text, int32 Size, FLinearColor Color, FMargin Padding)
{
	UTextBlock* Result = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Result->SetText(Text);
	Result->SetFont(MenuFont(Size));
	Result->SetColorAndOpacity(FSlateColor(Color));
	Parent->AddChildToVerticalBox(Result)->SetPadding(Padding);
	return Result;
}

UButton* UACD_GameMenuWidget::AddButton(UVerticalBox* Parent, const FText& Text)
{
	USizeBox* ButtonSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ButtonSize->SetHeightOverride(48.0f);
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(FLinearColor(0.10f, 0.16f, 0.13f, 1.0f));
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Text);
	Label->SetFont(MenuFont(15));
	Label->SetColorAndOpacity(FSlateColor(TextColor));
	Label->SetJustification(ETextJustify::Center);
	Button->SetContent(Label);
	ButtonSize->SetContent(Button);
	Parent->AddChildToVerticalBox(ButtonSize)->SetPadding(FMargin(0.0f, 4.0f));
	return Button;
}

void UACD_GameMenuWidget::RefreshLoadAvailability()
{
	if (!LoadButton || !PC) return;
	LoadButton->SetIsEnabled(UGameplayStatics::DoesSaveGameExist(
		PC, UACD_SaveGame::ProgressSlotName, UACD_SaveGame::ProgressUserIndex));
}

void UACD_GameMenuWidget::SetStatusMessage(const FText& Message)
{
	if (StatusText) StatusText->SetText(Message);
}

void UACD_GameMenuWidget::StartNewGame()
{
	FText Error;
	if (!PC || !PC->StartNewGameFromMenu(Error)) SetStatusMessage(Error);
}

void UACD_GameMenuWidget::LoadSavedGame()
{
	FText Error;
	if (!PC || !PC->LoadGameFromMenu(Error)) SetStatusMessage(Error);
}

void UACD_GameMenuWidget::QuitApplication()
{
	UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
}

void UACD_GameMenuWidget::ResumeGame()
{
	if (PC) PC->ClosePauseMenu();
}

void UACD_GameMenuWidget::SaveProgress()
{
	FText Message;
	if (PC) PC->SaveProgressToSlot(Message);
	SetStatusMessage(Message);
}

void UACD_GameMenuWidget::SaveProgressAndExit()
{
	FText Message;
	if (PC && PC->SaveProgressToSlot(Message)) PC->ReturnToMainMenu();
	else SetStatusMessage(Message);
}

void UACD_GameMenuWidget::ExitWithoutSaving()
{
	if (PC) PC->ReturnToMainMenu();
}
