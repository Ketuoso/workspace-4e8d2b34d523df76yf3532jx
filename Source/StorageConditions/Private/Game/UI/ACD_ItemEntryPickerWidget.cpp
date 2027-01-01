// Ketuoso Games

#include "Game/UI/ACD_ItemEntryPickerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Game/UI/ACD_TagButton.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

namespace
{
	FSlateFontInfo PickerFont(int32 Size)
	{
		FSlateFontInfo Font = FCoreStyle::GetDefaultFont();
		Font.Size = Size;
		return Font;
	}
}

void UACD_ItemEntryPickerWidget::Configure(const FText& InTitle, const TArray<FACD_PickerEntry>& InEntries)
{
	PickerTitle = InTitle;
	Entries = InEntries;
}

void UACD_ItemEntryPickerWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BuildContent();
}

void UACD_ItemEntryPickerWidget::BuildContent()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PickerRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
	Backdrop->SetBrushColor(FLinearColor(0.008f, 0.015f, 0.013f, 0.94f));
	UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop);
	BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BackdropSlot->SetOffsets(FMargin(0.0f));

	USizeBox* WindowSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WindowSize"));
	WindowSize->SetWidthOverride(820.0f);
	WindowSize->SetHeightOverride(470.0f);
	UCanvasPanelSlot* WindowSlot = Root->AddChildToCanvas(WindowSize);
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	WindowSlot->SetAutoSize(true);
	UBorder* Window = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Window"));
	Window->SetBrushColor(FLinearColor(0.025f, 0.055f, 0.048f, 1.0f));
	Window->SetPadding(FMargin(18.0f));
	WindowSize->SetContent(Window);
	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Main"));
	Window->SetContent(Main);

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Header"));
	Main->AddChild(Header);
	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Title"));
	Title->SetText(PickerTitle);
	Title->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.70f, 0.30f)));
	Title->SetFont(PickerFont(20));
	UHorizontalBoxSlot* TitleSlot = Header->AddChildToHorizontalBox(Title);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 14.0f));
	UButton* CloseButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CloseButton"));
	CloseButton->OnClicked.AddDynamic(this, &UACD_ItemEntryPickerWidget::ClosePicker);
	UTextBlock* CloseText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CloseText"));
	CloseText->SetText(NSLOCTEXT("ACD_Report", "Close", "ЗАКРЫТЬ"));
	CloseButton->SetContent(CloseText);
	Header->AddChildToHorizontalBox(CloseButton);

	UScrollBox* List = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("Entries"));
	Main->AddChild(List);
	if (Entries.IsEmpty())
	{
		UTextBlock* Empty = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Empty"));
		Empty->SetText(NSLOCTEXT("ACD_Report", "NoEntries", "Все доступные записи уже добавлены."));
		Empty->SetAutoWrapText(true);
		List->AddChild(Empty);
		return;
	}

	for (const FACD_PickerEntry& Entry : Entries)
	{
		UACD_TagButton* EntryButton = WidgetTree->ConstructWidget<UACD_TagButton>(UACD_TagButton::StaticClass());
		EntryButton->Tag = Entry.Tag;
		EntryButton->SetPadding(FMargin(10.0f));
		EntryButton->SetColorAndOpacity(FLinearColor(0.72f, 0.78f, 0.72f, 1.0f));
		EntryButton->OnTagClicked.AddLambda([this](FGameplayTag ChosenTag)
		{
			OnTagChosen.Broadcast(ChosenTag);
			RemoveFromParent();
		});
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		EntryButton->SetContent(Row);
		if (Entry.PreviewImage)
		{
			USizeBox* ImageSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			ImageSize->SetWidthOverride(88.0f);
			ImageSize->SetHeightOverride(88.0f);
			UImage* Preview = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			FSlateBrush Brush;
			Brush.SetResourceObject(Entry.PreviewImage);
			Brush.ImageSize = FVector2D(88.0f, 88.0f);
			Preview->SetBrush(Brush);
			ImageSize->SetContent(Preview);
			Row->AddChildToHorizontalBox(ImageSize)->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
		}
		UVerticalBox* TextColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Name->SetText(Entry.DisplayName);
		Name->SetFont(PickerFont(15));
		Name->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.70f, 0.30f)));
		TextColumn->AddChild(Name);
		UTextBlock* Description = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Description->SetText(Entry.Description);
		Description->SetAutoWrapText(true);
		Description->SetColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.87f, 0.82f)));
		TextColumn->AddChild(Description);
		Row->AddChildToHorizontalBox(TextColumn)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		List->AddChild(EntryButton);
	}
}

void UACD_ItemEntryPickerWidget::ClosePicker()
{
	RemoveFromParent();
}
