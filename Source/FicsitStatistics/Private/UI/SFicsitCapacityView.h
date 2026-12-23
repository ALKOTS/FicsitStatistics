#pragma once

#include "CoreMinimal.h"
#include "FicsitStatisticsTypes.h"
#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class SVerticalBox;
class UFGItemDescriptor;

/**
 * The Capacity tab: every item with its maximum production and use (at 100% productivity, current clock speeds),
 * as one bar per item:
 *   bright green = what the machines that are on could make,  dark green = what the turned-off machines would add,
 *   dark red     = what the turned-off machines would use,     bright red = what the machines that are on could use.
 * Clicking an item lists every recipe / building that makes or uses it, and how much of the production is left over
 * (or missing).
 */
class SFicsitCapacityView : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFicsitCapacityView) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/**
	 * Bring the list and the details up to date. Passes says which items the sidebar and the search let through.
	 * bIsHost: whether the scan runs here (clients don't get the per-machine data).
	 * bOnlyDeficits: list only items whose running machines could use more than the running machines could make.
	 */
	void Refresh(const FFicsitProductionSnapshot& Snapshot, bool bIsHost, bool bOnlyDeficits, TFunctionRef<bool(TSubclassOf<UFGItemDescriptor>)> Passes);

	/** One list row's values. Rows are long-lived widgets that read these through attributes. */
	struct FRow
	{
		TSubclassOf<UFGItemDescriptor> Item;
		FText Name;
		float ProducedActive = 0.f;
		float ProducedOff = 0.f;
		float ConsumedActive = 0.f;
		float ConsumedOff = 0.f;
	};

private:
	TSharedRef<SWidget> BuildRow(const TSharedRef<FRow>& Data);
	TSharedRef<SWidget> BuildGroupRow(int32 Index, bool bProducer);
	void RebuildDetails();
	void Select(TSubclassOf<UFGItemDescriptor> Item);
	/** Copy the selected item's data out of LastCapacity, and rebuild the details if their layout changed (or bForce). */
	void UpdateDetail(bool bForce);

	/** The latest scan's capacity data (kept so a click can show its item right away). */
	FFicsitCapacityMap LastCapacity;

	TSharedPtr<SVerticalBox> List;
	TSharedPtr<SVerticalBox> DetailsBox;

	// Rows are built once per item and updated in place (rebuilding every refresh would make the list flash).
	TMap<UClass*, TSharedRef<FRow>> RowData;
	TMap<UClass*, TSharedRef<SWidget>> RowWidgets;
	TArray<UClass*> Order;
	bool bListBuilt = false;
	FText EmptyText;
	FText ShownEmptyText;

	TSubclassOf<UFGItemDescriptor> Selected;
	/** The selected item's values, copied every refresh (the details widgets read them). */
	TSharedRef<FFicsitItemCapacity> Detail = MakeShared<FFicsitItemCapacity>();
	/** The details layout is only rebuilt when this changes: another item, or a recipe / building showing up or going away. */
	FString DetailLayoutKey;
	bool bDetailBuilt = false;
};
