#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "YardArt.h"
#include "YardTypes.h"
#include "YardMap.h"
#include "YardWardrobe.h"
#include "YardHUD.generated.h"

class UCanvasPanel;
class UImage;

UCLASS()
class UYardButton : public UButton
{
	GENERATED_BODY()
public:
	UYardButton() { InitIsFocusable(false); }
	TFunction<void()> Action;
	UFUNCTION() void Invoke() { if (Action) Action(); }
};

class UTextBlock;
class UButton;
class AYardController;
class AYardMode;

UCLASS()
class UYardHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	bool BlocksWorldInput() const;
	TArray<FBox2D> VisibleAreas(const FBox2D& Rect) const;
	bool CancelTransfer();
	bool TrackingMap() const { return MapUser!=INDEX_NONE; }
	bool UpdateMapDrag();
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	const FYardMap& PeekMap() const { return ZoneMap; }
#endif
	void EndMapDrag();
	bool IsPreviewOpen() const { return Preview.IsOpen(); }
	bool Dragging() const { return Gesture.bDragging; }
	virtual FReply NativeOnMouseMove(const FGeometry& Geometry,const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry,const FPointerEvent& Event) override;
	virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& Event) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
		FSlateWindowElementList& Draw, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;

private:
	UPROPERTY()
	TObjectPtr<AYardMode> Mode;
	UPROPERTY()
	TObjectPtr<AYardController> PC;
	TArray<UWidget*> Cards;
	UPROPERTY()
	TObjectPtr<class UTexture2D> Atlas;
	FYardMap ZoneMap;
	bool CheckMapDrag();
	void ReceiveMapPointer(const FPointerEvent& Event);
	TOptional<FVector2D> MapPointer;
	FVector2D MapCursor = FVector2D::ZeroVector;
	int32 MapUser = INDEX_NONE;
	FIntPoint MapViewport;
	bool MapArena = false;
	TWeakObjectPtr<class AYardCharacter> MapRole;
	UCanvasPanel* CommandDeck;
	UWidget* CommandDock = nullptr;
	UCanvasPanel* HeroDeck;
	UCanvasPanel* Layout;
	UTextBlock* Objective;
	UTextBlock* SettlementRows[3];
	UTextBlock* ArenaInfo;
	UTextBlock* HeroStats;
	UTextBlock* HeroRank;
	UTextBlock* TargetInfo;
	UTextBlock* HealthValue;
	UTextBlock* XPValue;
	UTextBlock* XPBonus;
	UCanvasPanel* RewardFrame;
	UTextBlock* DoseValue;
	UImage* OrbHealth;
	UImage* OrbExperience;
	UImage* Portrait;
	UImage* HealthBar;
	UImage* JobBar;
	UImage* PortraitFrame;
	TArray<UImage*> SkillImages;
	TArray<UTextBlock*> TileHealth;
	TMap<UButton*,EYardKind> Plans;
	FSlateBrush Sprite(EYardArt Kind) const;
	void Place(UCanvasPanel* Parent,UWidget* Child,int X,int Y,int W,int H);
	UCanvasPanel* Canvas(UCanvasPanel* Parent,int X,int Y,int W,int H,bool bBlock=false);
	UImage* Box(UCanvasPanel* Parent,int X,int Y,int W,int H,FLinearColor Color);
	void Frame(UCanvasPanel* Parent,int X,int Y,int W,int H);
	UImage* Icon(UCanvasPanel* Parent,EYardArt Art,int X,int Y,int W,int H);
	UTextBlock* TextAt(UCanvasPanel* Parent,FName Id,int X,int Y,int W,int H,int Size,FLinearColor Color,bool bCenter=false);
	UYardButton* ActionAt(UCanvasPanel* Parent,FName Id,EYardArt Art,int X,int Y,int Size,TFunction<void()> Action);
	void Style(UButton* Button,EYardArt Art,bool bAvailable=true,bool bChosen=false);
	void MakeHeroDeck();
	void RefreshDeck();
	void FillOrb(UImage* Image,EYardArt Type,float Fraction);
	UTextBlock* Selection;
	UTextBlock* Header;
	UTextBlock* Stats;
	UTextBlock* Status;
	UTextBlock* Hint;
	UTextBlock* Notice;
	UCanvasPanel* NoticeFrame;
	UButton* ResetAction;
	UButton* SiegeButton;
	UButton* FighterButton;
	UTextBlock* SquadHint;
	UButton* ReviveButton;
	UButton* ToggleButton;
	UWidget* Tools;
	FTimerHandle Clock;
	FTimerHandle CooldownEnd;
	void Refresh();
	void CreatePanels(class UOverlay* Screen);
	void UpdatePanels();
	void UpdateProgress();
	UTextBlock* Label(FName Id, int32 Size = 14);
	UWidget* Commands;
	UWidget* Bar;
	UWidget* Goods;
	UWidget* Inventory;
	UWidget* SkillTree;
	UWidget* Hotbar;
	TArray<UButton*> Nodes;
	TArray<UButton*> SlotsUI;
	TArray<UTextBlock*> Keys;
	int32 CurrentNode = 0;
	int32 HoverNode = 0;
	TArray<UImage*> NodeEdges;
	TArray<UImage*> SlotEdges;
	TArray<UTextBlock*> NodeLabels;
	TArray<UTextBlock*> TargetMarks;
	TArray<UImage*> Links;
	UImage* SkillPicture;
	UButton* LearnButton;
	UTextBlock* SkillTitle;
	UTextBlock* SkillText;
	UTextBlock* SkillConditions;
	UTextBlock* LearnLabel;
	void BuildSkills();
	int32 SkillHit(FVector2D Point) const;
	void SkillDown(FVector2D Point,int32 Index);
	void SkillMove(FVector2D Point,FVector2D Local);
	void SkillUp(FVector2D Point);
	void ShowNode(int32 Node);
	void UpdateSkills();
	void Cooldowns();
	UButton* Potion;
	UTextBlock* Detail;
	UTextBlock* Caption;
	TArray<UButton*> Cells;
	struct FTransfer
	{
		int32 Source = INDEX_NONE;
		int32 Id = 0;
		int32 Revision = 0;
		FVector2D Start = FVector2D::ZeroVector;
		FVector2D Offset = FVector2D::ZeroVector;
		bool bDragging = false;
	};
	FTransfer Gesture;
	FYardPreview Preview;
	FTransfer SelectedItem;
	EYardScreen LastMenu = EYardScreen::None;
	UCanvasPanel* Modal;
	UCanvasPanel* BagBoard;
	UImage* Figure;
	UImage* Ghost;
	UTextBlock* Wallet;
	int32 HoverSocket = INDEX_NONE;
	UTextBlock* DetailTitle;
	UTextBlock* Compare;
	UTextBlock* Delta;
	UTextBlock* Attributes;
	TArray<UImage*> Items;
	TArray<UImage*> Edges;
	TArray<UImage*> Pads;
	UButton* CloseModal;
	TArray<UImage*> Sockets;
	TArray<UImage*> Targets;
	TArray<UButton*> Products;
	void MakeBag();
	void UpdateBag();
	void InspectItem(int32 Index);
	int32 ItemHit(FVector2D Point) const;
	int32 Destination(int32 Index) const;
	void HoverItem(FVector2D Point);
	void ItemDown(FVector2D Point,int32 Index,bool bRight);
	void ItemUp(FVector2D Point);
	bool TransferDown(const FPointerEvent& Event);
	void UpdateInventory();
	UCanvasPanel* Actions;
	UCanvasPanel* BuildEntry;
	UPROPERTY()
	UCanvasPanel* RotateEntry;
	UButton* RepairButton;
	UButton* GatherButton;
	UButton* DeliverButton;
	UButton* MoveButton;
	UButton* AttackButton;
	UImage* ChosenFrame;
	UButton* StopButton;
	UButton* HireButton;
	UButton* RallyButton;
	UButton* ClearRally;
	UButton* HoldButton;
	UButton* ExitButton;
	UButton* Strength;
	UButton* Frost;
	UWidget* Tiles;
	TArray<UButton*> Portraits;
	TArray<UButton*> QueueButtons;
	void ShowTime();

	UFUNCTION() void Wall();
	UFUNCTION() void Gate();
	UFUNCTION() void Tower();
	UFUNCTION() void Ice();
	UFUNCTION() void AddFighter();
	UFUNCTION() void Revive();
	UFUNCTION() void Toggle();
	UFUNCTION() void Siege();
	UFUNCTION() void Reset();
};

