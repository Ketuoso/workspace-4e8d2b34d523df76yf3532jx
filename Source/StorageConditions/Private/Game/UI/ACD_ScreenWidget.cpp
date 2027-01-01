// Ketuoso Games

#include "Game/UI/ACD_ScreenWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Game/Items/ACD_ItemBase.h"
#include "Game/Managers/ACD_ShiftManager.h"
#include "Game/Player/ACD_PlayerController.h"
#include "Game/Storage/ACD_StorageRack.h"
#include "Game/UI/ACD_TagButton.h"
#include "Styling/CoreStyle.h"

namespace
{
	FSlateFontInfo ReportFont(int32 Size)
	{
		FSlateFontInfo Font = FCoreStyle::GetDefaultFont();
		Font.Size = Size;
		return Font;
	}

	FText DefaultPropertyDescription(FGameplayTag Tag)
	{
		const FString Name = Tag.ToString();
		if (Name == TEXT("Property.Visual.Rust")) return NSLOCTEXT("ACD_Property", "Rust", "Коричневые или рыжие участки коррозии на поверхности.");
		if (Name == TEXT("Property.Visual.Dirt")) return NSLOCTEXT("ACD_Property", "Dirt", "Тёмные неровные загрязнения и налипшие частицы.");
		if (Name == TEXT("Property.Visual.Worn")) return NSLOCTEXT("ACD_Property", "Worn", "Светлые вытертые области и следы длительного трения.");
		if (Name == TEXT("Property.Visual.Scratches")) return NSLOCTEXT("ACD_Property", "Scratches", "Тонкие линейные повреждения поверхности.");
		if (Name == TEXT("Property.Visual.Dents")) return NSLOCTEXT("ACD_Property", "Dents", "Локальные углубления и изменения формы поверхности.");
		if (Name == TEXT("Property.Visual.Cracks")) return NSLOCTEXT("ACD_Property", "Cracks", "Тонкие разветвлённые линии разлома материала.");
		if (Name == TEXT("Property.Visual.Discoloration")) return NSLOCTEXT("ACD_Property", "Discoloration", "Участки с необычным или неравномерным оттенком.");
		if (Name == TEXT("Property.Visual.Patina")) return NSLOCTEXT("ACD_Property", "Patina", "Зеленоватый или голубоватый слой окисления.");
		if (Name == TEXT("Property.Visual.ChippedPaint")) return NSLOCTEXT("ACD_Property", "ChippedPaint", "Небольшие участки отсутствующего покрытия.");
		if (Name == TEXT("Property.Visual.Stains")) return NSLOCTEXT("ACD_Property", "Stains", "Крупные мягкие пятна без ярко выраженного рельефа.");
		return NSLOCTEXT("ACD_Property", "Unknown", "Описание не заполнено в таблице свойств.");
	}

	FText DefaultAnomalyDescription(FGameplayTag Tag)
	{
		const FString Name = Tag.ToString();
		if (Name == TEXT("Anomaly.SelfCleaning")) return NSLOCTEXT("ACD_Anomaly", "SelfCleaning", "Предмет удаляет нанесённое загрязнение без внешнего воздействия.");
		if (Name == TEXT("Anomaly.HumidityGeneration")) return NSLOCTEXT("ACD_Anomaly", "Humidity", "Влажность рядом с предметом повышается.");
		if (Name == TEXT("Anomaly.HeatMassGrowth")) return NSLOCTEXT("ACD_Anomaly", "HeatMass", "Масса увеличивается при нагреве.");
		if (Name == TEXT("Anomaly.HeatResistance")) return NSLOCTEXT("ACD_Anomaly", "HeatResistance", "Предмет сопротивляется нагреву.");
		if (Name == TEXT("Anomaly.ShapeRestoration")) return NSLOCTEXT("ACD_Anomaly", "Shape", "Форма восстанавливается после деформации.");
		if (Name == TEXT("Anomaly.MassFluctuation")) return NSLOCTEXT("ACD_Anomaly", "MassFluctuation", "Масса периодически изменяется между измерениями.");
		if (Name == TEXT("Anomaly.MagneticPulse")) return NSLOCTEXT("ACD_Anomaly", "Magnetic", "Регистрируются периодические магнитные импульсы.");
		if (Name == TEXT("Anomaly.ElectrostaticCharge")) return NSLOCTEXT("ACD_Anomaly", "Charge", "Предмет накапливает электростатический заряд.");
		return NSLOCTEXT("ACD_Anomaly", "Unknown", "Описание не заполнено в таблице аномалий.");
	}

	UTexture2D* CreatePropertyPreview(FGameplayTag Tag, UObject* Outer)
	{
		constexpr int32 Size = 96;
		const FString Name = Tag.ToString();
		TArray<FColor> Pixels;
		Pixels.SetNum(Size * Size);
		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				const float Noise = FMath::Frac(FMath::Sin(X * 12.9898f + Y * 78.233f) * 43758.5453f);
				FColor Color(55, 64, 59, 255);
				if (Name == TEXT("Property.Visual.Scratches"))
				{
					if (((X + Y * 3) % 31) < 2 || ((X * 2 + Y * 5) % 47) < 2) Color = FColor(190, 195, 184, 255);
				}
				else if (Name == TEXT("Property.Visual.Cracks"))
				{
					const float LineA = FMath::Abs(Y - 0.65f * X - 12.0f * FMath::Sin(X * 0.12f));
					const float LineB = FMath::Abs(X - 0.35f * Y - 33.0f - 8.0f * FMath::Sin(Y * 0.18f));
					if (LineA < 1.4f || (X > 45 && LineB < 1.2f)) Color = FColor(15, 17, 15, 255);
				}
				else if (Name == TEXT("Property.Visual.Dents"))
				{
					const float DX = X - 52.0f;
					const float DY = Y - 48.0f;
					const float Distance = FMath::Sqrt(DX * DX + DY * DY);
					if (Distance < 27.0f) Color = FColor(35 + static_cast<uint8>(Distance), 42 + static_cast<uint8>(Distance), 39 + static_cast<uint8>(Distance), 255);
				}
				else
				{
					const bool bMark = Name == TEXT("Property.Visual.Worn") ? (Y % 17 < 3 && Noise > 0.35f) : Noise > 0.69f;
					if (bMark)
					{
						if (Name == TEXT("Property.Visual.Rust")) Color = FColor(145, 66, 32, 255);
						else if (Name == TEXT("Property.Visual.Patina")) Color = FColor(45, 116, 91, 255);
						else if (Name == TEXT("Property.Visual.Discoloration")) Color = FColor(132, 106, 57, 255);
						else if (Name == TEXT("Property.Visual.Worn")) Color = FColor(163, 169, 155, 255);
						else Color = FColor(45, 37, 28, 255);
					}
				}
				Pixels[Y * Size + X] = Color;
			}
		}

		UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
		if (!Texture || !Texture->GetPlatformData() || Texture->GetPlatformData()->Mips.IsEmpty()) return nullptr;
		Texture->NeverStream = true;
		FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
		void* RawData = Mip.BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(RawData, Pixels.GetData(), Pixels.Num() * sizeof(FColor));
		Mip.BulkData.Unlock();
		Texture->UpdateResource();
		return Texture;
	}
}

void UACD_ScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();
	PC = Cast<AACD_PlayerController>(GetOwningPlayer());
	Item = PC ? PC->GetCurrentItem() : nullptr;
	BuildLayout();
	LoadDocumentAndDraft();
	RefreshTagLists();
	RefreshDestinationUI();
}

void UACD_ScreenWidget::NativeDestruct()
{
	if (IsValid(ActivePicker)) ActivePicker->RemoveFromParent();
	ActivePicker = nullptr;
	Super::NativeDestruct();
}

void UACD_ScreenWidget::BuildLayout()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ReportRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Backdrop->SetBrushColor(FLinearColor(0.006f, 0.013f, 0.011f, 0.97f));
	UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop);
	BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	BackdropSlot->SetOffsets(FMargin(0.0f));

	USizeBox* WindowSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	WindowSize->SetWidthOverride(1160.0f);
	WindowSize->SetHeightOverride(650.0f);
	UCanvasPanelSlot* WindowSlot = Root->AddChildToCanvas(WindowSize);
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	WindowSlot->SetAutoSize(true);
	UBorder* Window = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Window->SetBrushColor(FLinearColor(0.022f, 0.050f, 0.043f, 1.0f));
	Window->SetPadding(FMargin(20.0f));
	WindowSize->SetContent(Window);
	UVerticalBox* Main = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Window->SetContent(Main);

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetText(NSLOCTEXT("ACD_Report", "Title", "ОФОРМЛЕНИЕ ОТЧЁТА ОБ ОСМОТРЕ"));
	Title->SetFont(ReportFont(23));
	Title->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.70f, 0.30f)));
	Main->AddChild(Title);
	UTextBlock* Subtitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Subtitle->SetText(NSLOCTEXT("ACD_Report", "Subtitle", "Реквизиты перенесены из приходного акта. Поля осмотра заполняются текущим инспектором."));
	Subtitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.72f, 0.79f, 0.73f)));
	Main->AddChild(Subtitle);

	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Main->AddChild(Columns);
	USizeBox* DocumentSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DocumentSize->SetWidthOverride(350.0f);
	DocumentSize->SetHeightOverride(480.0f);
	Columns->AddChildToHorizontalBox(DocumentSize)->SetPadding(FMargin(0.0f, 12.0f, 18.0f, 0.0f));
	UBorder* DocumentBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	DocumentBorder->SetBrushColor(FLinearColor(0.04f, 0.075f, 0.064f, 1.0f));
	DocumentBorder->SetPadding(FMargin(14.0f));
	DocumentSize->SetContent(DocumentBorder);
	UScrollBox* DocumentScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	DocumentBorder->SetContent(DocumentScroll);
	UTextBlock* DocumentText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("DocumentText"));
	DocumentText->SetAutoWrapText(true);
	DocumentText->SetColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.86f, 0.81f)));
	DocumentScroll->AddChild(DocumentText);

	USizeBox* EditorSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	EditorSize->SetWidthOverride(710.0f);
	EditorSize->SetHeightOverride(480.0f);
	Columns->AddChildToHorizontalBox(EditorSize)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));
	UScrollBox* EditorScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	EditorSize->SetContent(EditorScroll);
	UVerticalBox* Editor = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	EditorScroll->AddChild(Editor);

	UTextBlock* MassLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	MassLabel->SetText(NSLOCTEXT("ACD_Report", "Mass", "ИЗМЕРЕННАЯ МАССА, г"));
	MassLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.70f, 0.30f)));
	Editor->AddChild(MassLabel);
	MassInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("MassInput"));
	MassInput->SetHintText(NSLOCTEXT("ACD_Report", "MassHint", "Например: 155.0"));
	MassInput->OnTextChanged.AddDynamic(this, &UACD_ScreenWidget::HandleMassChanged);
	Editor->AddChild(MassInput);

	AddPropertyButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	AddPropertyButton->OnClicked.AddDynamic(this, &UACD_ScreenWidget::AddProperty);
	UTextBlock* AddPropertyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	AddPropertyText->SetText(NSLOCTEXT("ACD_Report", "AddProperty", "+ ДОБАВИТЬ СВОЙСТВО"));
	AddPropertyButton->SetContent(AddPropertyText);
	Editor->AddChildToVerticalBox(AddPropertyButton)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 5.0f));
	PropertiesList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PropertiesList"));
	Editor->AddChild(PropertiesList);

	AddAnomalyButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	AddAnomalyButton->OnClicked.AddDynamic(this, &UACD_ScreenWidget::AddAnomaly);
	UTextBlock* AddAnomalyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	AddAnomalyText->SetText(NSLOCTEXT("ACD_Report", "AddAnomaly", "+ ДОБАВИТЬ АНОМАЛИЮ"));
	AddAnomalyButton->SetContent(AddAnomalyText);
	Editor->AddChildToVerticalBox(AddAnomalyButton)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 5.0f));
	AnomaliesList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("AnomaliesList"));
	Editor->AddChild(AnomaliesList);

	UHorizontalBox* DestinationRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Editor->AddChildToVerticalBox(DestinationRow)->SetPadding(FMargin(0.0f, 18.0f, 0.0f, 8.0f));
	UButton* StorageButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	StorageButton->OnClicked.AddDynamic(this, &UACD_ScreenWidget::SelectStorage);
	UTextBlock* StorageText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	StorageText->SetText(NSLOCTEXT("ACD_Report", "Storage", "НА СКЛАД"));
	StorageButton->SetContent(StorageText);
	DestinationRow->AddChildToHorizontalBox(StorageButton)->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	UButton* DestroyButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	DestroyButton->OnClicked.AddDynamic(this, &UACD_ScreenWidget::SelectDestroy);
	UTextBlock* DestroyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	DestroyText->SetText(NSLOCTEXT("ACD_Report", "Destroy", "УНИЧТОЖИТЬ"));
	DestroyText->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.35f, 0.30f)));
	DestroyButton->SetContent(DestroyText);
	DestinationRow->AddChildToHorizontalBox(DestroyButton);

	RackLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	RackLabel->SetText(NSLOCTEXT("ACD_Report", "Rack", "СТЕЛЛАЖ"));
	Editor->AddChild(RackLabel);
	RackCombo = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("RackCombo"));
	RackCombo->OnSelectionChanged.AddDynamic(this, &UACD_ScreenWidget::HandleRackChanged);
	Editor->AddChild(RackCombo);
	SlotLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	SlotLabel->SetText(NSLOCTEXT("ACD_Report", "Slot", "СВОБОДНЫЙ СЛОТ"));
	Editor->AddChild(SlotLabel);
	SlotCombo = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("SlotCombo"));
	SlotCombo->OnSelectionChanged.AddDynamic(this, &UACD_ScreenWidget::HandleSlotChanged);
	Editor->AddChild(SlotCombo);

	DestinationHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	DestinationHint->SetAutoWrapText(true);
	Editor->AddChildToVerticalBox(DestinationHint)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 4.0f));
	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	StatusText->SetAutoWrapText(true);
	Editor->AddChild(StatusText);
	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Editor->AddChildToVerticalBox(Actions)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));
	UButton* CancelButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	CancelButton->OnClicked.AddDynamic(this, &UACD_ScreenWidget::CancelReport);
	UTextBlock* CancelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	CancelText->SetText(NSLOCTEXT("ACD_Report", "Cancel", "ОТМЕНА"));
	CancelButton->SetContent(CancelText);
	Actions->AddChildToHorizontalBox(CancelButton)->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	UButton* SubmitButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	SubmitButton->OnClicked.AddDynamic(this, &UACD_ScreenWidget::SubmitCurrentDecision);
	SubmitButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	SubmitButtonText->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.70f, 0.30f)));
	SubmitButton->SetContent(SubmitButtonText);
	Actions->AddChildToHorizontalBox(SubmitButton);
}

void UACD_ScreenWidget::LoadDocumentAndDraft()
{
	if (!IsValid(Item))
	{
		SetStatus(NSLOCTEXT("ACD_Report", "NoItem", "Текущий предмет не найден."), true);
		return;
	}
	const FACD_IncomingReportData& Source = Item->GetIncomingReportData();
	const FString Document = FString::Printf(
		TEXT("ПРИХОДНЫЕ ДАННЫЕ\n\nФорма: %s\nРегистрационный номер: %s\nСмена: %s\nОбъект: %s\nДата изъятия: %s\nДата осмотра: %s\n\nПредмет: %s\n\nОписание:\n%s\n\nМасса по приходному акту: %s\n\nПодразделение:\n%s"),
		*Source.FormCode.ToString(), *Source.RegistrationNumber.ToString(), *Source.ShiftNumber.ToString(),
		*Source.ObjectNumber.ToString(), *Source.SeizureDate.ToString(), *Source.InspectionDate.ToString(),
		*Source.ItemDisplayName.ToString(), *Source.ObjectDescription.ToString(),
		Source.DocumentedMass.IsEmpty() ? *FString::Printf(TEXT("%.2f г"), Source.DocumentedMassGrams) : *Source.DocumentedMass.ToString(),
		*Source.DestinationDepartment.ToString());
	if (UTextBlock* DocumentText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("DocumentText"))))
	{
		DocumentText->SetText(FText::FromString(Document));
	}
	Draft = Item->GetPlayerReportData();
	if (MassInput && Draft.bMassSpecified) MassInput->SetText(FText::AsNumber(Draft.ReportedMassGrams));
}

void UACD_ScreenWidget::RefreshTagLists()
{
	if (!PropertiesList || !AnomaliesList) return;
	PropertiesList->ClearChildren();
	AnomaliesList->ClearChildren();
	auto AddEmpty = [this](UVerticalBox* List, const FText& Message)
	{
		UTextBlock* Empty = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Empty->SetText(Message);
		Empty->SetColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.62f, 0.57f)));
		List->AddChild(Empty);
	};
	auto AddRow = [this](UVerticalBox* List, FGameplayTag Tag, const FText& Name, bool bAnomaly)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UTextBlock* NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		NameText->SetText(Name);
		Row->AddChildToHorizontalBox(NameText)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		UACD_TagButton* Remove = WidgetTree->ConstructWidget<UACD_TagButton>(UACD_TagButton::StaticClass());
		Remove->Tag = Tag;
		UTextBlock* RemoveText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		RemoveText->SetText(NSLOCTEXT("ACD_Report", "Remove", "Удалить"));
		Remove->SetContent(RemoveText);
		Remove->OnTagClicked.AddLambda([this, bAnomaly](FGameplayTag RemovedTag)
		{
			if (bAnomaly) Draft.ReportedAnomalyTags.RemoveTag(RemovedTag);
			else Draft.ReportedPropertyTags.RemoveTag(RemovedTag);
			SaveDraft();
			RefreshTagLists();
		});
		Row->AddChildToHorizontalBox(Remove);
		List->AddChild(Row);
	};

	TArray<FGameplayTag> Properties;
	Draft.ReportedPropertyTags.GetGameplayTagArray(Properties);
	if (Properties.IsEmpty()) AddEmpty(PropertiesList, NSLOCTEXT("ACD_Report", "NoProperties", "Свойств не обнаружено"));
	for (const FGameplayTag& Tag : Properties) AddRow(PropertiesList, Tag, GetPropertyName(Tag), false);
	TArray<FGameplayTag> Anomalies;
	Draft.ReportedAnomalyTags.GetGameplayTagArray(Anomalies);
	if (Anomalies.IsEmpty()) AddEmpty(AnomaliesList, NSLOCTEXT("ACD_Report", "NoAnomalies", "Аномалий не обнаружено"));
	for (const FGameplayTag& Tag : Anomalies) AddRow(AnomaliesList, Tag, GetAnomalyName(Tag), true);
}

void UACD_ScreenWidget::RefreshDestinationUI()
{
	const bool bStorage = Draft.Destination == EACD_ItemDestination::Storage;
	if (MassInput) MassInput->SetIsEnabled(bStorage);
	if (AddPropertyButton) AddPropertyButton->SetIsEnabled(bStorage);
	if (AddAnomalyButton) AddAnomalyButton->SetIsEnabled(bStorage);
	if (RackCombo) RackCombo->SetVisibility(bStorage ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (SlotCombo) SlotCombo->SetVisibility(bStorage ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (RackLabel) RackLabel->SetVisibility(bStorage ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (SlotLabel) SlotLabel->SetVisibility(bStorage ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (DestinationHint) DestinationHint->SetText(bStorage
		? NSLOCTEXT("ACD_Report", "StorageHint", "Свойства и аномалии можно оставить пустыми. Для отправки укажите массу, стеллаж и свободный слот.")
		: NSLOCTEXT("ACD_Report", "DestroyHint", "Для уничтожения масса, свойства, аномалии и слот не требуются. Предмет будет удалён."));
	if (SubmitButtonText) SubmitButtonText->SetText(bStorage
		? NSLOCTEXT("ACD_Report", "SubmitStorage", "ОТПРАВИТЬ НА СКЛАД")
		: NSLOCTEXT("ACD_Report", "SubmitDestroy", "УНИЧТОЖИТЬ ПРЕДМЕТ"));
	if (bStorage) RefreshRacks();
	SaveDraft();
}

void UACD_ScreenWidget::RefreshRacks()
{
	Racks.Reset();
	if (PC) PC->GetStorageRacks(Racks);
	Racks.Sort([](const TObjectPtr<AACD_StorageRack>& A, const TObjectPtr<AACD_StorageRack>& B)
	{
		return A->GetRackDisplayName().ToString() < B->GetRackDisplayName().ToString();
	});
	if (!RackCombo) return;
	RackCombo->ClearOptions();
	for (AACD_StorageRack* Rack : Racks)
	{
		if (IsValid(Rack)) RackCombo->AddOption(FString::Printf(TEXT("%s  ·  свободно %d"), *Rack->GetRackDisplayName().ToString(), Rack->GetAvailableSlotIndices().Num()));
	}
	if (!Racks.IsEmpty()) RackCombo->SetSelectedIndex(0);
	RefreshSlots();
}

void UACD_ScreenWidget::RefreshSlots()
{
	VisibleSlotIndices.Reset();
	if (!SlotCombo) return;
	SlotCombo->ClearOptions();
	const int32 RackIndex = RackCombo ? RackCombo->GetSelectedIndex() : INDEX_NONE;
	if (Racks.IsValidIndex(RackIndex) && IsValid(Racks[RackIndex]))
	{
		VisibleSlotIndices = Racks[RackIndex]->GetAvailableSlotIndices();
		for (int32 SlotIndex : VisibleSlotIndices) SlotCombo->AddOption(FString::Printf(TEXT("Слот %02d"), SlotIndex + 1));
	}
	if (!VisibleSlotIndices.IsEmpty()) SlotCombo->SetSelectedIndex(0);
}

void UACD_ScreenWidget::SaveDraft()
{
	if (IsValid(Item)) Item->SetPlayerReportData(Draft);
}

void UACD_ScreenWidget::OpenPicker(bool bAnomalies)
{
	if (!PC || !IsValid(Item) || Draft.Destination != EACD_ItemDestination::Storage) return;
	if (IsValid(ActivePicker)) ActivePicker->RemoveFromParent();
	ActivePicker = CreateWidget<UACD_ItemEntryPickerWidget>(PC, UACD_ItemEntryPickerWidget::StaticClass());
	if (!ActivePicker) return;
	const TArray<FACD_PickerEntry> Entries = bAnomalies ? CollectAnomalyEntries() : CollectPropertyEntries();
	ActivePicker->Configure(bAnomalies ? NSLOCTEXT("ACD_Report", "AnomalyPicker", "ВЫБОР АНОМАЛИИ") : NSLOCTEXT("ACD_Report", "PropertyPicker", "ВЫБОР ВИЗУАЛЬНОГО СВОЙСТВА"), Entries);
	ActivePicker->OnTagChosen.AddLambda([this, bAnomalies](FGameplayTag ChosenTag)
	{
		if (bAnomalies) Draft.ReportedAnomalyTags.AddTag(ChosenTag);
		else Draft.ReportedPropertyTags.AddTag(ChosenTag);
		SaveDraft();
		RefreshTagLists();
		ActivePicker = nullptr;
	});
	ActivePicker->AddToViewport(30);
}

TArray<FACD_PickerEntry> UACD_ScreenWidget::CollectPropertyEntries()
{
	TArray<FACD_PickerEntry> Result;
	const UDataTable* Definitions = PC && PC->GetShiftManager() ? PC->GetShiftManager()->GetPropertyDefinitions() : nullptr;
	if (!Definitions) return Result;
	for (const FName& RowName : Definitions->GetRowNames())
	{
		const FACD_PropertyDefinition* Definition = Definitions->FindRow<FACD_PropertyDefinition>(RowName, TEXT("Report property picker"), false);
		if (!Definition || !Definition->PropertyTag.IsValid() || Draft.ReportedPropertyTags.HasTag(Definition->PropertyTag)) continue;
		FACD_PickerEntry Entry;
		Entry.Tag = Definition->PropertyTag;
		Entry.DisplayName = Definition->DisplayName.IsEmpty() ? FText::FromString(Definition->PropertyTag.GetTagName().ToString()) : Definition->DisplayName;
		Entry.Description = Definition->Description.IsEmpty() ? DefaultPropertyDescription(Entry.Tag) : Definition->Description;
		Entry.PreviewImage = Definition->PreviewImage ? Definition->PreviewImage : CreatePropertyPreview(Entry.Tag, this);
		Result.Add(Entry);
	}
	return Result;
}

TArray<FACD_PickerEntry> UACD_ScreenWidget::CollectAnomalyEntries()
{
	TArray<FACD_PickerEntry> Result;
	const UDataTable* Definitions = PC && PC->GetShiftManager() ? PC->GetShiftManager()->GetAnomalyDefinitions() : nullptr;
	if (!Definitions) return Result;
	for (const FName& RowName : Definitions->GetRowNames())
	{
		const FACD_AnomalyDefinition* Definition = Definitions->FindRow<FACD_AnomalyDefinition>(RowName, TEXT("Report anomaly picker"), false);
		if (!Definition || !Definition->AnomalyTag.IsValid() || Draft.ReportedAnomalyTags.HasTag(Definition->AnomalyTag)) continue;
		FACD_PickerEntry Entry;
		Entry.Tag = Definition->AnomalyTag;
		Entry.DisplayName = Definition->DisplayName.IsEmpty() ? FText::FromString(Definition->AnomalyTag.GetTagName().ToString()) : Definition->DisplayName;
		Entry.Description = Definition->Description.IsEmpty() ? DefaultAnomalyDescription(Entry.Tag) : Definition->Description;
		Result.Add(Entry);
	}
	return Result;
}

FText UACD_ScreenWidget::GetPropertyName(FGameplayTag Tag) const
{
	const UDataTable* Definitions = PC && PC->GetShiftManager() ? PC->GetShiftManager()->GetPropertyDefinitions() : nullptr;
	if (Definitions)
	{
		for (const FName& RowName : Definitions->GetRowNames())
		{
			const FACD_PropertyDefinition* Definition = Definitions->FindRow<FACD_PropertyDefinition>(RowName, TEXT("Property name"), false);
			if (Definition && Definition->PropertyTag == Tag && !Definition->DisplayName.IsEmpty()) return Definition->DisplayName;
		}
	}
	return FText::FromString(Tag.GetTagName().ToString());
}

FText UACD_ScreenWidget::GetAnomalyName(FGameplayTag Tag) const
{
	const UDataTable* Definitions = PC && PC->GetShiftManager() ? PC->GetShiftManager()->GetAnomalyDefinitions() : nullptr;
	if (Definitions)
	{
		for (const FName& RowName : Definitions->GetRowNames())
		{
			const FACD_AnomalyDefinition* Definition = Definitions->FindRow<FACD_AnomalyDefinition>(RowName, TEXT("Anomaly name"), false);
			if (Definition && Definition->AnomalyTag == Tag && !Definition->DisplayName.IsEmpty()) return Definition->DisplayName;
		}
	}
	return FText::FromString(Tag.GetTagName().ToString());
}

void UACD_ScreenWidget::SetStatus(const FText& Message, bool bError)
{
	if (!StatusText) return;
	StatusText->SetText(Message);
	StatusText->SetColorAndOpacity(FSlateColor(bError ? FLinearColor(0.90f, 0.28f, 0.22f) : FLinearColor(0.55f, 0.78f, 0.62f)));
}

void UACD_ScreenWidget::AddProperty() { OpenPicker(false); }
void UACD_ScreenWidget::AddAnomaly() { OpenPicker(true); }
void UACD_ScreenWidget::SelectStorage() { Draft.Destination = EACD_ItemDestination::Storage; RefreshDestinationUI(); }
void UACD_ScreenWidget::SelectDestroy() { Draft.Destination = EACD_ItemDestination::Destroy; RefreshDestinationUI(); }
void UACD_ScreenWidget::CancelReport() { SaveDraft(); if (PC) PC->ExitCurrentTool(); }

void UACD_ScreenWidget::HandleMassChanged(const FText& NewText)
{
	const FString Clean = NewText.ToString().Replace(TEXT(","), TEXT(".")).TrimStartAndEnd();
	const bool bIsNumeric = !Clean.IsEmpty() && Clean.IsNumeric();
	const float Value = bIsNumeric ? FCString::Atof(*Clean) : 0.0f;
	Draft.bMassSpecified = bIsNumeric && FMath::IsFinite(Value) && Value >= 0.0f;
	Draft.ReportedMassGrams = Draft.bMassSpecified ? Value : 0.0f;
	SaveDraft();
}

void UACD_ScreenWidget::HandleRackChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (SelectionType != ESelectInfo::Direct) RefreshSlots();
}

void UACD_ScreenWidget::HandleSlotChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	// Выбор читается непосредственно при подтверждении.
}

void UACD_ScreenWidget::SubmitCurrentDecision()
{
	if (!PC || !IsValid(Item)) return;
	SaveDraft();
	if (Draft.Destination == EACD_ItemDestination::Destroy)
	{
		if (!PC->DestroyCurrentItem()) SetStatus(NSLOCTEXT("ACD_Report", "DestroyFailed", "Не удалось уничтожить предмет."), true);
		return;
	}
	if (!Draft.bMassSpecified)
	{
		SetStatus(NSLOCTEXT("ACD_Report", "MassRequired", "Укажите корректную массу в граммах."), true);
		return;
	}
	const int32 RackIndex = RackCombo ? RackCombo->GetSelectedIndex() : INDEX_NONE;
	const int32 SlotOption = SlotCombo ? SlotCombo->GetSelectedIndex() : INDEX_NONE;
	if (!Racks.IsValidIndex(RackIndex) || !VisibleSlotIndices.IsValidIndex(SlotOption))
	{
		SetStatus(NSLOCTEXT("ACD_Report", "SlotRequired", "Выберите стеллаж и свободный слот."), true);
		return;
	}
	AACD_StorageRack* Rack = Racks[RackIndex];
	const int32 SlotIndex = VisibleSlotIndices[SlotOption];
	if (!IsValid(Rack) || !Rack->IsSlotAvailable(SlotIndex))
	{
		SetStatus(NSLOCTEXT("ACD_Report", "SlotBusy", "Слот уже занят. Обновите выбор."), true);
		RefreshRacks();
		return;
	}
	if (!PC->SubmitCurrentItemToStorage(Rack, SlotIndex)) SetStatus(NSLOCTEXT("ACD_Report", "StorageFailed", "Не удалось отправить предмет на склад."), true);
}
