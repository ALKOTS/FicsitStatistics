#include "UI/SFicsitCapacityView.h"

#include "FGRecipe.h"
#include "Resources/FGItemDescriptor.h"
#include "UI/FicsitStatsStyle.h"
#include "UI/SFicsitWidgets.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "FicsitStatistics"

// Named (not anonymous) namespace: the module is a unity build, and the window's own helpers live in the same file.
namespace FicsitCapacityUI
{
	const FLinearColor& OnProduced()  { static const FLinearColor C(0.30f, 0.78f, 0.22f); return C; }
	const FLinearColor& OffProduced() { static const FLinearColor C(0.09f, 0.27f, 0.07f); return C; }
	const FLinearColor& OffConsumed() { static const FLinearColor C(0.33f, 0.07f, 0.06f); return C; }
	const FLinearColor& OnConsumed()  { static const FLinearColor C(0.88f, 0.20f, 0.15f); return C; }
	/** Text versions of the bar colors, a little lighter so they read on the dark rows. */
	const FLinearColor& ProducedText()    { static const FLinearColor C(0.45f, 0.88f, 0.36f); return C; }
	const FLinearColor& OffProducedText() { static const FLinearColor C(0.30f, 0.52f, 0.27f); return C; }
	const FLinearColor& ConsumedText()    { static const FLinearColor C(0.95f, 0.38f, 0.32f); return C; }
	const FLinearColor& OffConsumedText() { static const FLinearColor C(0.62f, 0.30f, 0.27f); return C; }

	constexpr float RateColumn = 175.f;
	/** Below this, a rate counts as zero (rates are floats summed over many machines). */
	constexpr float Epsilon = 0.005f;

	/**
	 * One item's bar: production grows from the left (on, then off), use from the right (on, then off), each part sized
	 * by its share of all four. Where green meets red shows the balance: past the middle tick, production wins.
	 */
	class SCapacityBar : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCapacityBar) {}
			SLATE_ARGUMENT(TSharedPtr<const SFicsitCapacityView::FRow>, Row)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { Row = InArgs._Row; }

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(40.f, 10.f); }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& OutDrawElements,
			int32 LayerId, const FWidgetStyle& Style, bool) const override
		{
			const FVector2D Size = Geometry.GetLocalSize();
			const FLinearColor Tint = Style.GetColorAndOpacityTint();
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Geometry.ToPaintGeometry(), FicsitStatsStyle::White(), ESlateDrawEffect::None,
				FLinearColor(0.f, 0.f, 0.f, 0.35f) * Tint);
			if (!Row.IsValid())
			{
				return LayerId;
			}
			const float Parts[4] = {Row->ProducedActive, Row->ProducedOff, Row->ConsumedOff, Row->ConsumedActive};
			const FLinearColor Colors[4] = {OnProduced(), OffProduced(), OffConsumed(), OnConsumed()};
			float Total = 0.f;
			for (const float Part : Parts)
			{
				Total += FMath::Max(0.f, Part);
			}
			if (Total > Epsilon)
			{
				float X = 0.f;
				for (int32 Index = 0; Index < 4; ++Index)
				{
					const float Width = Size.X * FMath::Max(0.f, Parts[Index]) / Total;
					if (Width > 0.25f)
					{
						FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
							Geometry.ToPaintGeometry(FVector2D(Width, Size.Y), FSlateLayoutTransform(FVector2D(X, 0.f))),
							FicsitStatsStyle::White(), ESlateDrawEffect::None, Colors[Index] * Tint);
					}
					X += Width;
				}
			}
			// The middle: where green and red would meet if production and use (on and off together) were equal.
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
				Geometry.ToPaintGeometry(FVector2D(2.f, Size.Y + 4.f), FSlateLayoutTransform(FVector2D(Size.X * 0.5f - 1.f, -2.f))),
				FicsitStatsStyle::White(), ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, 0.55f) * Tint);
			return LayerId + 2;
		}

	private:
		TSharedPtr<const SFicsitCapacityView::FRow> Row;
	};

	TSharedRef<SWidget> MakeSwatch(const FLinearColor& Color)
	{
		return SNew(SBox)
			.WidthOverride(12.f)
			.HeightOverride(12.f)
			[
				SNew(SBorder)
				.BorderImage(FicsitStatsStyle::White())
				.BorderBackgroundColor(Color)
			];
	}

	TSharedRef<SWidget> MakeLegendEntry(const FLinearColor& Color, const FText& Label)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[MakeSwatch(Color)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5.f, 0.f, 0.f, 0.f)[FicsitWidgets::MakeText(Label, FicsitStatsStyle::FontSize::Small, FicsitStatsStyle::TextSecondary())];
	}

	TSharedRef<SWidget> MakeStrip(const TAttribute<FText>& Title, const TAttribute<FText>& Right)
	{
		return SNew(SBorder)
			.BorderImage(FicsitStatsStyle::White())
			.BorderBackgroundColor(FicsitStatsStyle::SectionStrip())
			.Padding(FMargin(10.f, 5.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[FicsitWidgets::MakeText(Title, FicsitStatsStyle::FontSize::Body)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[FicsitWidgets::MakeText(Right, FicsitStatsStyle::FontSize::Small)]
			];
	}

	TSharedRef<SWidget> MakeLine(const TAttribute<FText>& Key, const TAttribute<FText>& Value, const TAttribute<FSlateColor>& ValueColor,
		const TAttribute<EVisibility>& Visibility = EVisibility::Visible)
	{
		return SNew(SBox)
			.Visibility(Visibility)
			.Padding(FMargin(0.f, 2.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(Key)
					.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Small))
					.ColorAndOpacity(FicsitStatsStyle::TextSecondary())
					.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text(Value)
					.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Body, true))
					.ColorAndOpacity(ValueColor)
				]
			];
	}

	/** "+60 /min off", or empty when the turned-off machines add nothing. */
	FText OffText(float Off, TSubclassOf<UFGItemDescriptor> Item)
	{
		return Off > Epsilon
			? FText::Format(LOCTEXT("CapacityOffSuffix", "+{0} off"), FicsitStatsStyle::FormatRate(Off, Item))
			: FText::GetEmpty();
	}

	/**
	 * Production minus use, or 0 when they're equal apart from rounding. The rates are float sums over many machines and
	 * clock speeds have four decimals, so a balanced item can be off by a hair: it must not count as missing.
	 */
	float NetRate(float Produced, float Consumed)
	{
		const float Net = Produced - Consumed;
		return FMath::Abs(Net) <= FMath::Max(Epsilon, 1.e-5f * FMath::Max(Produced, Consumed)) ? 0.f : Net;
	}

	/** What's left of the production once everything that uses the item is fed: "660 /min spare" or "60 /min missing". */
	FText BalanceText(float Produced, float Consumed, TSubclassOf<UFGItemDescriptor> Item)
	{
		const float Net = NetRate(Produced, Consumed);
		if (Net > 0.f)
		{
			return FText::Format(LOCTEXT("CapacitySpare", "{0} not used"), FicsitStatsStyle::FormatRate(Net, Item));
		}
		if (Net < 0.f)
		{
			return FText::Format(LOCTEXT("CapacityMissing", "{0} missing"), FicsitStatsStyle::FormatRate(-Net, Item));
		}
		return LOCTEXT("CapacityBalanced", "Balanced");
	}

	FSlateColor BalanceColor(float Produced, float Consumed)
	{
		const float Net = NetRate(Produced, Consumed);
		return Net < 0.f ? FicsitStatsStyle::Deficit() : (Net > 0.f ? FicsitStatsStyle::Surplus() : FicsitStatsStyle::TextSecondary());
	}

	FText GroupName(const FFicsitCapacityGroup& Group)
	{
		if (Group.bVehicles)
		{
			return LOCTEXT("CapacityVehicleFuel", "Vehicle fuel");
		}
		if (Group.Recipe)
		{
			return UFGRecipe::GetRecipeName(Group.Recipe);
		}
		return Group.Building ? UFGItemDescriptor::GetItemName(Group.Building) : LOCTEXT("CapacityUnknownBuilding", "Unknown building");
	}

	/** Consumers show what they make (the recipe's first product), so "used by Cable" reads at a glance. Producers show the building. */
	TSubclassOf<UFGItemDescriptor> GroupIcon(const FFicsitCapacityGroup& Group, bool bProducer)
	{
		if (!bProducer && Group.Recipe)
		{
			for (const FItemAmount& Product : Group.Recipe.GetDefaultObject()->GetProducts())
			{
				if (Product.ItemClass)
				{
					return Product.ItemClass;
				}
			}
		}
		return Group.Building;
	}

	FText GroupMachines(const FFicsitCapacityGroup& Group)
	{
		const FText Building = Group.Building ? UFGItemDescriptor::GetItemName(Group.Building) : LOCTEXT("CapacityMachines", "machines");
		const int32 Count = Group.ActiveCount + Group.OffCount;
		const FText Machines = Group.bVehicles
			? FText::Format(LOCTEXT("CapacityVehicleStations", "refuelled at {0} × {1}"), FText::AsNumber(Count), Building)
			: FText::Format(LOCTEXT("CapacityMachineCount", "{0} × {1}"), FText::AsNumber(Count), Building);
		return Group.OffCount > 0
			? FText::Format(LOCTEXT("CapacityMachineCountOff", "{0} · {1} turned off"), Machines, FText::AsNumber(Group.OffCount))
			: Machines;
	}

	float GroupTotal(const FFicsitCapacityGroup& Group) { return Group.Active + Group.Off; }
}

void SFicsitCapacityView::Construct(const FArguments& InArgs)
{
	using namespace FicsitCapacityUI;

	ChildSlot
	[
		SNew(SHorizontalBox)
		// The list of items with their bars.
		+ SHorizontalBox::Slot()
		.FillWidth(1.35f)
		.Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(FicsitStatsStyle::White())
				.BorderBackgroundColor(FicsitStatsStyle::SectionStrip())
				.Padding(FMargin(10.f, 6.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						FicsitWidgets::MakeText(LOCTEXT("CapacityTitle", "Maximum production and use"), FicsitStatsStyle::FontSize::Body)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)[MakeLegendEntry(OnProduced(), LOCTEXT("CapacityLegendMade", "Made"))]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)[MakeLegendEntry(OffProduced(), LOCTEXT("CapacityLegendMadeOff", "Made if turned on"))]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)[MakeLegendEntry(OffConsumed(), LOCTEXT("CapacityLegendUsedOff", "Used if turned on"))]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)[MakeLegendEntry(OnConsumed(), LOCTEXT("CapacityLegendUsed", "Used"))]
				]
			]
			// Column labels, lined up with the rows' numbers.
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 4.f, 0.f, 2.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[SNullWidget::NullWidget]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(RateColumn)
					[
						FicsitWidgets::MakeText(LOCTEXT("CapacityColumnMade", "Max production"), FicsitStatsStyle::FontSize::Small, FicsitStatsStyle::TextSecondary())
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 16.f, 0.f)
				[
					SNew(SBox).WidthOverride(RateColumn).HAlign(HAlign_Right)
					[
						FicsitWidgets::MakeText(LOCTEXT("CapacityColumnUsed", "Max use"), FicsitStatsStyle::FontSize::Small, FicsitStatsStyle::TextSecondary())
					]
				]
			]
			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(List, SVerticalBox)
				]
			]
		]
		// The selected item: which recipes and buildings make and use it.
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.Padding(6.f, 0.f, 0.f, 0.f)
		[
			SNew(SBorder)
			.BorderImage(FicsitStatsStyle::White())
			.BorderBackgroundColor(FicsitStatsStyle::RowTile())
			.Padding(FMargin(14.f, 12.f))
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(DetailsBox, SVerticalBox)
				]
			]
		]
	];

	RebuildDetails();
}

void SFicsitCapacityView::Select(TSubclassOf<UFGItemDescriptor> Item)
{
	Selected = Item;
	UpdateDetail(true);
}

void SFicsitCapacityView::Refresh(const FFicsitProductionSnapshot& Snapshot, bool bIsHost, bool bOnlyDeficits,
	TFunctionRef<bool(TSubclassOf<UFGItemDescriptor>)> Passes)
{
	using namespace FicsitCapacityUI;

	// Rows: every item some machine makes or uses, A to Z.
	TArray<FRow> Rows;
	Rows.Reserve(Snapshot.Capacity.Num());
	for (const auto& Pair : Snapshot.Capacity)
	{
		const TSubclassOf<UFGItemDescriptor> Item = Pair.Key;
		if (!Item || !Passes(Item))
		{
			continue;
		}
		// The same test as the row's red "missing" line: turned-off machines don't count.
		if (bOnlyDeficits && NetRate(Pair.Value.ProducedActive, Pair.Value.ConsumedActive) >= 0.f)
		{
			continue;
		}
		FRow& Row = Rows.AddDefaulted_GetRef();
		Row.Item = Item;
		Row.Name = UFGItemDescriptor::GetItemName(Item);
		Row.ProducedActive = Pair.Value.ProducedActive;
		Row.ProducedOff = Pair.Value.ProducedOff;
		Row.ConsumedActive = Pair.Value.ConsumedActive;
		Row.ConsumedOff = Pair.Value.ConsumedOff;
	}
	Rows.Sort([](const FRow& A, const FRow& B) { return A.Name.CompareToCaseIgnored(B.Name) < 0; });

	TArray<UClass*> NewOrder;
	NewOrder.Reserve(Rows.Num());
	for (const FRow& Row : Rows)
	{
		UClass* Key = Row.Item.Get();
		NewOrder.Add(Key);
		if (TSharedRef<FRow>* Existing = RowData.Find(Key))
		{
			**Existing = Row;
		}
		else
		{
			TSharedRef<FRow> Data = MakeShared<FRow>(Row);
			RowData.Add(Key, Data);
			RowWidgets.Add(Key, BuildRow(Data));
		}
	}

	EmptyText = !bIsHost
		? LOCTEXT("CapacityClientOnly", "This tab reads every machine in the world, which only the host's game can do. Ask the host to check it.")
		: (Snapshot.Capacity.Num() == 0
			? LOCTEXT("CapacityNoMachines", "No machines found yet. The first scan runs a few seconds after the save loads.")
			: (bOnlyDeficits
				? LOCTEXT("CapacityNoDeficits", "Nothing is missing: no item here is used faster than it can be made.")
				: LOCTEXT("CapacityNoMatch", "No items match.")));

	if (!bListBuilt || NewOrder != Order || (Rows.Num() == 0 && !EmptyText.IdenticalTo(ShownEmptyText)))
	{
		bListBuilt = true;
		Order = MoveTemp(NewOrder);
		List->ClearChildren();
		for (UClass* Key : Order)
		{
			List->AddSlot().AutoHeight()[RowWidgets.FindChecked(Key)];
		}
		ShownEmptyText = Rows.Num() == 0 ? EmptyText : FText::GetEmpty();
		if (Rows.Num() == 0)
		{
			List->AddSlot().AutoHeight().Padding(12.f)
			[
				SNew(STextBlock)
				.Text(EmptyText)
				.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Small))
				.ColorAndOpacity(FicsitStatsStyle::TextSecondary())
				.AutoWrapText(true)
			];
		}
	}

	LastCapacity = Snapshot.Capacity;
	UpdateDetail(false);
}

void SFicsitCapacityView::UpdateDetail(bool bForce)
{
	using namespace FicsitCapacityUI;

	// A copy of the selected item's data, groups biggest first.
	FString Key;
	if (Selected)
	{
		if (const FFicsitItemCapacity* Found = LastCapacity.Find(Selected))
		{
			*Detail = *Found;
		}
		else
		{
			*Detail = FFicsitItemCapacity();
		}
		auto SortGroups = [](TArray<FFicsitCapacityGroup>& Groups)
		{
			Groups.Sort([](const FFicsitCapacityGroup& A, const FFicsitCapacityGroup& B)
			{
				const float TotalA = GroupTotal(A), TotalB = GroupTotal(B);
				if (!FMath::IsNearlyEqual(TotalA, TotalB, 0.01f))
				{
					return TotalA > TotalB;
				}
				// Stable order for equal rates, so rows don't swap places between refreshes.
				return A.Recipe.Get() != B.Recipe.Get() ? A.Recipe.Get() < B.Recipe.Get() : A.Building.Get() < B.Building.Get();
			});
		};
		SortGroups(Detail->Producers);
		SortGroups(Detail->Consumers);

		Key = FString::Printf(TEXT("%p|"), Selected.Get());
		for (const FFicsitCapacityGroup& Group : Detail->Producers)
		{
			Key += FString::Printf(TEXT("p%p/%p,"), Group.Recipe.Get(), Group.Building.Get());
		}
		for (const FFicsitCapacityGroup& Group : Detail->Consumers)
		{
			Key += FString::Printf(TEXT("c%p/%p,"), Group.Recipe.Get(), Group.Building.Get());
		}
	}
	if (bForce || !bDetailBuilt || Key != DetailLayoutKey)
	{
		DetailLayoutKey = MoveTemp(Key);
		RebuildDetails();
	}
}

TSharedRef<SWidget> SFicsitCapacityView::BuildRow(const TSharedRef<FRow>& Data)
{
	using namespace FicsitCapacityUI;
	const TSubclassOf<UFGItemDescriptor> Item = Data->Item;

	auto RateCell = [Data, Item](float FRow::* On, float FRow::* Off, const FLinearColor& OnColor, const FLinearColor& OffColor, bool bRight)
	{
		return SNew(SBox)
			.WidthOverride(RateColumn)
			.HAlign(bRight ? HAlign_Right : HAlign_Left)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(bRight ? HAlign_Right : HAlign_Left)
				[
					FicsitWidgets::MakeText(TAttribute<FText>::CreateLambda([Data, Item, On]() { return FicsitStatsStyle::FormatRate((*Data).*On, Item); }), FicsitStatsStyle::FontSize::Body, OnColor)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(bRight ? HAlign_Right : HAlign_Left)
				[
					FicsitWidgets::MakeText(TAttribute<FText>::CreateLambda([Data, Item, Off]() { return OffText((*Data).*Off, Item); }), FicsitStatsStyle::FontSize::Caption, OffColor)
				]
			];
	};

	return SNew(SBox)
		.Padding(0.f, 0.f, 4.f, 3.f)
		[
			SNew(SFicsitClickBox)
			.Color_Lambda([this, Item]() { return Selected == Item ? FicsitStatsStyle::RowTileHover() : FicsitStatsStyle::RowTile(); })
			.HoverColor(FicsitStatsStyle::RowTileHover())
			.OnClicked_Lambda([this, Item]()
			{
				Select(Item);
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(8.f, 4.f, 12.f, 2.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SBox)
							.WidthOverride(38.f)
							.HeightOverride(38.f)
							[
								SNew(SImage).Image(FicsitStatsStyle::ItemIcon(Item))
							]
						]
						+ SHorizontalBox::Slot()
						.FillWidth(1.f)
						.VAlign(VAlign_Center)
						.Padding(10.f, 0.f, 8.f, 0.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(STextBlock)
								.Text_Lambda([Data]() { return Data->Name; })
								.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Body))
								.ColorAndOpacity(FicsitStatsStyle::TextPrimary())
								.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
							]
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SNew(STextBlock)
								.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Caption))
								.Text_Lambda([Data, Item]() { return BalanceText(Data->ProducedActive, Data->ConsumedActive, Item); })
								.ColorAndOpacity_Lambda([Data]() { return BalanceColor(Data->ProducedActive, Data->ConsumedActive); })
							]
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							RateCell(&FRow::ProducedActive, &FRow::ProducedOff, ProducedText(), OffProducedText(), false)
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							RateCell(&FRow::ConsumedActive, &FRow::ConsumedOff, ConsumedText(), OffConsumedText(), true)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(8.f, 2.f, 12.f, 7.f)
					[
						SNew(SBox)
						.HeightOverride(10.f)
						[
							SNew(SCapacityBar).Row(Data)
						]
					]
				]
				// Orange edge on the selected row.
				+ SOverlay::Slot()
				.HAlign(HAlign_Left)
				[
					SNew(SBox)
					.WidthOverride(3.f)
					.Visibility_Lambda([this, Item]() { return Selected == Item ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
					[
						SNew(SBorder)
						.BorderImage(FicsitStatsStyle::White())
						.BorderBackgroundColor(FicsitStatsStyle::Orange())
					]
				]
			]
		];
}

TSharedRef<SWidget> SFicsitCapacityView::BuildGroupRow(int32 Index, bool bProducer)
{
	using namespace FicsitCapacityUI;
	const TSharedRef<FFicsitItemCapacity> Data = Detail;
	const TSubclassOf<UFGItemDescriptor> Item = Selected;
	const TArray<FFicsitCapacityGroup>& Groups = bProducer ? Data->Producers : Data->Consumers;
	if (!Groups.IsValidIndex(Index))
	{
		return SNullWidget::NullWidget;
	}
	const FFicsitCapacityGroup& Initial = Groups[Index];
	auto Group = [Data, Index, bProducer]() -> const FFicsitCapacityGroup*
	{
		const TArray<FFicsitCapacityGroup>& List = bProducer ? Data->Producers : Data->Consumers;
		return List.IsValidIndex(Index) ? &List[Index] : nullptr;
	};

	return SNew(SBox)
		.Padding(0.f, 0.f, 0.f, 3.f)
		[
			SNew(SBorder)
			.BorderImage(FicsitStatsStyle::White())
			.BorderBackgroundColor(FicsitStatsStyle::SectionStrip())
			.Padding(FMargin(8.f, 4.f, 10.f, 4.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SBox)
					.WidthOverride(30.f)
					.HeightOverride(30.f)
					[
						SNew(SImage).Image(FicsitStatsStyle::ItemIcon(GroupIcon(Initial, bProducer)))
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Center)
				.Padding(8.f, 0.f, 8.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(GroupName(Initial))
						.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Body))
						.ColorAndOpacity(FicsitStatsStyle::TextPrimary())
						.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([Group]() { const FFicsitCapacityGroup* G = Group(); return G ? GroupMachines(*G) : FText::GetEmpty(); })
						.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Caption))
						.ColorAndOpacity(FicsitStatsStyle::TextSecondary())
						.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Right)
					[
						FicsitWidgets::MakeText(TAttribute<FText>::CreateLambda([Group, Item]() { const FFicsitCapacityGroup* G = Group(); return G ? FicsitStatsStyle::FormatRate(G->Active, Item) : FText::GetEmpty(); }),
							FicsitStatsStyle::FontSize::Body, bProducer ? ProducedText() : ConsumedText())
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Right)
					[
						FicsitWidgets::MakeText(TAttribute<FText>::CreateLambda([Group, Item]() { const FFicsitCapacityGroup* G = Group(); return G ? OffText(G->Off, Item) : FText::GetEmpty(); }),
							FicsitStatsStyle::FontSize::Caption, bProducer ? OffProducedText() : OffConsumedText())
					]
				]
			]
		];
}

void SFicsitCapacityView::RebuildDetails()
{
	using namespace FicsitCapacityUI;
	if (!DetailsBox.IsValid())
	{
		return;
	}
	bDetailBuilt = true;
	DetailsBox->ClearChildren();

	const TSubclassOf<UFGItemDescriptor> Item = Selected;
	if (!Item)
	{
		DetailsBox->AddSlot()
			.AutoHeight()
			.Padding(4.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("CapacityPickItem", "Click a resource to see every machine that makes or uses it, and how much of it is left over or missing."))
				.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Small))
				.ColorAndOpacity(FicsitStatsStyle::TextSecondary())
				.AutoWrapText(true)
			];
		return;
	}

	const TSharedRef<FFicsitItemCapacity> Data = Detail;
	const bool bAnyOff = Data->ProducedOff > Epsilon || Data->ConsumedOff > Epsilon;

	// Title
	DetailsBox->AddSlot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(48.f)
				.HeightOverride(48.f)
				[
					SNew(SImage).Image(FicsitStatsStyle::ItemIcon(Item))
				]
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			.Padding(12.f, 0.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text(UFGItemDescriptor::GetItemName(Item))
				.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Display, true))
				.ColorAndOpacity(FicsitStatsStyle::TextPrimary())
				.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
			]
		];

	// Summary: what the machines that are on could make and use, and what's left.
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeLine(LOCTEXT("CapacityHave", "Max production"),
			TAttribute<FText>::CreateLambda([Data, Item]() { return FicsitStatsStyle::FormatRate(Data->ProducedActive, Item); }),
			FSlateColor(ProducedText()))
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeLine(LOCTEXT("CapacityUsed", "Max use"),
			TAttribute<FText>::CreateLambda([Data, Item]() { return FicsitStatsStyle::FormatRate(Data->ConsumedActive, Item); }),
			FSlateColor(ConsumedText()))
	];
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeLine(TAttribute<FText>::CreateLambda([Data]() { return NetRate(Data->ProducedActive, Data->ConsumedActive) >= 0.f ? LOCTEXT("CapacityNotUsedKey", "Not used") : LOCTEXT("CapacityMissingKey", "Missing"); }),
			TAttribute<FText>::CreateLambda([Data, Item]()
			{
				return FicsitStatsStyle::FormatRate(FMath::Abs(NetRate(Data->ProducedActive, Data->ConsumedActive)), Item);
			}),
			TAttribute<FSlateColor>::CreateLambda([Data]() { return BalanceColor(Data->ProducedActive, Data->ConsumedActive); }))
	];

	// With the turned-off machines back on.
	if (bAnyOff)
	{
		DetailsBox->AddSlot()
			.AutoHeight()
			.Padding(0.f, 8.f, 0.f, 0.f)
			[
				FicsitWidgets::MakeText(LOCTEXT("CapacityIfOn", "If the turned-off machines were on"), FicsitStatsStyle::FontSize::Small, FicsitStatsStyle::TextSecondary())
			];
		DetailsBox->AddSlot().AutoHeight()
		[
			MakeLine(LOCTEXT("CapacityOffMade", "They would make"),
				TAttribute<FText>::CreateLambda([Data, Item]() { return FicsitStatsStyle::FormatRate(Data->ProducedOff, Item); }),
				FSlateColor(OffProducedText()))
		];
		DetailsBox->AddSlot().AutoHeight()
		[
			MakeLine(LOCTEXT("CapacityOffUsed", "They would use"),
				TAttribute<FText>::CreateLambda([Data, Item]() { return FicsitStatsStyle::FormatRate(Data->ConsumedOff, Item); }),
				FSlateColor(OffConsumedText()))
		];
		DetailsBox->AddSlot().AutoHeight()
		[
			MakeLine(LOCTEXT("CapacityAllOn", "With everything on"),
				TAttribute<FText>::CreateLambda([Data, Item]()
				{
					return BalanceText(Data->ProducedActive + Data->ProducedOff, Data->ConsumedActive + Data->ConsumedOff, Item);
				}),
				TAttribute<FSlateColor>::CreateLambda([Data]()
				{
					return BalanceColor(Data->ProducedActive + Data->ProducedOff, Data->ConsumedActive + Data->ConsumedOff);
				}))
		];
	}

	// Who uses it, then who makes it.
	auto AddGroups = [this, Data, Item](bool bProducer)
	{
		const TArray<FFicsitCapacityGroup>& Groups = bProducer ? Data->Producers : Data->Consumers;
		DetailsBox->AddSlot()
			.AutoHeight()
			.Padding(0.f, 14.f, 0.f, 4.f)
			[
				MakeStrip(bProducer ? LOCTEXT("CapacityMadeBy", "Made by") : LOCTEXT("CapacityUsedBy", "Used by"),
					TAttribute<FText>::CreateLambda([Data, Item, bProducer]()
					{
						return FicsitStatsStyle::FormatRate(bProducer ? Data->ProducedActive : Data->ConsumedActive, Item);
					}))
			];
		if (Groups.Num() == 0)
		{
			DetailsBox->AddSlot()
				.AutoHeight()
				.Padding(4.f, 2.f)
				[
					FicsitWidgets::MakeText(bProducer ? LOCTEXT("CapacityNoMakers", "No machine makes this.") : LOCTEXT("CapacityNoUsers", "No machine uses this."),
						FicsitStatsStyle::FontSize::Small, FicsitStatsStyle::TextSecondary())
				];
			return;
		}
		for (int32 Index = 0; Index < Groups.Num(); ++Index)
		{
			DetailsBox->AddSlot().AutoHeight()[BuildGroupRow(Index, bProducer)];
		}
	};
	AddGroups(false);
	AddGroups(true);

	DetailsBox->AddSlot()
		.AutoHeight()
		.Padding(0.f, 14.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("CapacityNote", "Rates are what the machines would do at 100% productivity at their current clock speeds and Somersloops. Turned off means paused or without power. Vehicle fuel is the average the truck stations and drone ports measured from recent trips, not a maximum. The AWESOME Sink and the Space Elevator aren't counted as use."))
			.Font(FicsitStatsStyle::Font(FicsitStatsStyle::FontSize::Caption))
			.ColorAndOpacity(FicsitStatsStyle::TextSecondary())
			.AutoWrapText(true)
		];
}

#undef LOCTEXT_NAMESPACE
