// Ketuoso Games

#include "Game/UI/ACD_ShiftSummaryWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Game/Managers/ACD_ShiftManager.h"
#include "Game/Player/ACD_PlayerController.h"
#include "Styling/CoreStyle.h"

namespace
{
	FSlateFontInfo SummaryFont(int32 Size)
	{
		FSlateFontInfo Font = FCoreStyle::GetDefaultFont();
		Font.Size = Size;
		return Font;
	}

	FString Money(int64 Value, bool bExplicitPlus = false)
	{
		const FString Sign = bExplicitPlus && Value > 0 ? TEXT("+") : TEXT("");
		return FString::Printf(TEXT("%s%s ед."), *Sign, *FText::AsNumber(Value).ToString());
	}
}

void UACD_ShiftSummaryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	PC = Cast<AACD_PlayerController>(GetOwningPlayer());
	BuildLayout();
	PopulateSummary();
}

void UACD_ShiftSummaryWidget::BuildLayout()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("SummaryRoot"));
	WidgetTree->RootWidget = Root;

	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Backdrop->SetBrushColor(FLinearColor(0.004f, 0.009f, 0.008f, 0.97f));
	UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop);
	BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BackdropSlot->SetOffsets(FMargin(0.0f));

	USizeBox* WindowSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	WindowSize->SetWidthOverride(820.0f);
	WindowSize->SetHeightOverride(590.0f);
	UCanvasPanelSlot* WindowSlot = Root->AddChildToCanvas(WindowSize);
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	WindowSlot->SetAutoSize(true);

	UBorder* Window = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Window->SetBrushColor(FLinearColor(0.022f, 0.050f, 0.043f, 1.0f));
	Window->SetPadding(FMargin(26.0f));
	WindowSize->SetContent(Window);
	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Window->SetContent(Main);

	auto AddText = [this, Main](const FText& Value, int32 Size, FLinearColor Color, FMargin Padding)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(Value);
		Text->SetFont(SummaryFont(Size));
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetAutoWrapText(true);
		Main->AddChildToVerticalBox(Text)->SetPadding(Padding);
		return Text;
	};

	TitleText = AddText(FText::GetEmpty(), 25, FLinearColor(0.88f, 0.70f, 0.30f), FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	SubtitleText = AddText(FText::GetEmpty(), 14, FLinearColor(0.72f, 0.79f, 0.73f), FMargin(0.0f, 0.0f, 0.0f, 30.0f));
	HeadlineText = AddText(FText::GetEmpty(), 14, FLinearColor(0.72f, 0.79f, 0.73f), FMargin(0.0f, 0.0f, 0.0f, 5.0f));
	HeadlineValue = AddText(FText::GetEmpty(), 34, FLinearColor(0.88f, 0.70f, 0.30f), FMargin(0.0f, 0.0f, 0.0f, 24.0f));
	DetailsText = AddText(FText::GetEmpty(), 14, FLinearColor(0.82f, 0.86f, 0.81f), FMargin(0.0f, 0.0f, 0.0f, 28.0f));
	DetailsText->SetLineHeightPercentage(1.45f);

	ContinueButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	ContinueButton->OnClicked.AddDynamic(this, &UACD_ShiftSummaryWidget::ContinueToNextShift);
	ContinueButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ContinueButtonText->SetFont(SummaryFont(15));
	ContinueButtonText->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.70f, 0.30f)));
	ContinueButton->SetContent(ContinueButtonText);
	Main->AddChildToVerticalBox(ContinueButton)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
}

void UACD_ShiftSummaryWidget::PopulateSummary()
{
	const AACD_ShiftManager* Manager = PC ? PC->GetShiftManager() : nullptr;
	if (!Manager || !TitleText || !SubtitleText || !HeadlineText || !HeadlineValue || !DetailsText || !ContinueButtonText) return;

	const FACD_ShiftSummaryData Summary = Manager->GetLastShiftSummary();
	TitleText->SetText(FText::FromString(FString::Printf(TEXT("СМЕНА %d ЗАВЕРШЕНА"), Summary.ShiftNumber)));
	SubtitleText->SetText(FText::FromString(FString::Printf(
		TEXT("Смена %d из %d в текущем цикле"), Summary.CycleShiftNumber, Manager->GetShiftsPerCycle())));

	if (Summary.bCycleFinished)
	{
		HeadlineText->SetText(NSLOCTEXT("ACD_ShiftSummary", "FinalHeadline", "ПРИБЫЛЬ ЦИКЛА ПОСЛЕ ФАКТИЧЕСКОГО ПЕРЕСЧЁТА И ШТРАФОВ"));
		HeadlineValue->SetText(FText::FromString(Money(Summary.NetProfit)));
		DetailsText->SetText(FText::FromString(FString::Printf(
			TEXT("Оценка склада по отчётам до пересчёта: %s\nПредметов в перерасчёте: %d\n\nБазовая стоимость предметов: %s\nВерно выявлено (%d): %s\nШтраф за пропущенные (%d): -%s\nШтраф за ложные записи (%d): -%s\n\nСчёт игрока после начисления: %s\n\nПосле продолжения предметы со склада будут удалены."),
			*Money(Summary.ReportedWarehouseValue), Summary.StoredItemCount,
			*Money(Summary.ActualBaseValue, true),
			Summary.CorrectFindingsCount, *Money(Summary.CorrectFindingsValue, true),
			Summary.MissedFindingsCount, *Money(Summary.MissedFindingsPenalty),
			Summary.FalseFindingsCount, *Money(Summary.FalseFindingsPenalty),
			*Money(Summary.AccountBalance))));
	}
	else
	{
		HeadlineText->SetText(NSLOCTEXT("ACD_ShiftSummary", "ReportedHeadline", "ТЕКУЩАЯ СТОИМОСТЬ СКЛАДА ПО ОТЧЁТАМ ИГРОКА"));
		HeadlineValue->SetText(FText::FromString(Money(Summary.ReportedWarehouseValue)));
		DetailsText->SetText(FText::FromString(FString::Printf(
			TEXT("Предметов на складе: %d\n\nСтоимость пересчитывается после каждой смены на основе записанных свойств и аномалий.\nФактические данные пока не влияют на эту оценку. Полный перерасчёт, прибыль и штрафы будут показаны после смены %d.\n\nСчёт игрока: %s"),
			Summary.StoredItemCount, Manager->GetShiftsPerCycle(), *Money(Summary.AccountBalance))));
	}

	ContinueButtonText->SetText(FText::FromString(FString::Printf(
		Summary.bCycleFinished ? TEXT("ОЧИСТИТЬ СКЛАД И НАЧАТЬ СМЕНУ %d") : TEXT("НАЧАТЬ СМЕНУ %d"),
		Summary.ShiftNumber + 1)));
}

void UACD_ShiftSummaryWidget::ContinueToNextShift()
{
	if (!PC) return;
	if (ContinueButton) ContinueButton->SetIsEnabled(false);
	PC->ContinueAfterShift();
	if (ContinueButton) ContinueButton->SetIsEnabled(true);
}
