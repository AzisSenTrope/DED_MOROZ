#include "YardHUD.h"

#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#if WITH_EDITOR
#include "Editor.h"
#endif
#include "ProfilingDebugging/CsvProfiler.h"
#include "TimerManager.h"
#include "YardBuildComponent.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardController.h"
#include "YardMode.h"
#include "YardStructure.h"
#include "Rendering/DrawElements.h"

#define LOCTEXT_NAMESPACE "YardHUD"

void UYardHUD::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	PC = CastChecked<AYardController>(GetOwningPlayer());
	Mode = GetWorld()->GetAuthGameMode<AYardMode>();
	auto* Screen = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Screen;
	Screen->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (!Mode->bFoundation)
	{
		CreatePanels(Screen);
		return;
	}
	const FLinearColor Gold(1,.72f,.24f);
	const FLinearColor Mint(.4f,1,.84f);

	auto Card = [&](EHorizontalAlignment X, EVerticalAlignment Y)
	{
		auto* Frame = WidgetTree->ConstructWidget<UBorder>();
		auto* SlotOnScreen = Screen->AddChildToOverlay(Frame);
		SlotOnScreen->SetHorizontalAlignment(X);
		SlotOnScreen->SetVerticalAlignment(Y);
		SlotOnScreen->SetPadding(FMargin(Mode->ScreenMargin.X,Mode->ScreenMargin.Y));
		Cards.Add(Frame);
		Frame->SetBrushColor(Mode->PanelColor);
		Frame->SetPadding(FMargin(Mode->PanelPadding.X,Mode->PanelPadding.Y));
		auto* Stack = WidgetTree->ConstructWidget<UVerticalBox>();
		Frame->SetContent(Stack);
		return Stack;
	};

	auto Text = [&](FName Id,int32 Size,FLinearColor Color)
	{
		auto* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Id);
		auto Font = Label->GetFont();
		Font.Size = Mode->BodyFontSize + Size - 16;
		Label->SetFont(Font);
		Label->SetColorAndOpacity(Color);
		Label->SetVisibility(ESlateVisibility::HitTestInvisible);
		return Label;
	};
	auto* Left = Card(HAlign_Left,VAlign_Top);
	Left->AddChild(Header = Text("Header",22,Mint));
	Left->AddChild(Stats = Text("Stats",16,FLinearColor::White));
	Left->AddChild(Selection = Text("Selection",16,Mint));
	Left->AddChild(Status = Text("Status",16,Gold));
	auto* Right = Card(HAlign_Right,VAlign_Top);
	auto* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	Right->AddChild(Line);
	auto Button = [&](FName Id,FText Title)
	{
		auto* B = WidgetTree->ConstructWidget<UButton>(UYardButton::StaticClass(),Id);
		B->SetBackgroundColor(FLinearColor(.05f,.18f,.27f));
		auto* Label = Text(NAME_None,16,FLinearColor::White);
		Label->SetText(Title);
		B->SetContent(Label);
		Line->AddChildToHorizontalBox(B)->SetPadding(FMargin(Mode->ButtonSpacing.X,Mode->ButtonSpacing.Y));
		return B;
	};
	FighterButton = Button("FighterButton", FText::GetEmpty());
	FighterButton->SetBackgroundColor(Gold);
	auto* FighterLabel = CastChecked<UTextBlock>(FighterButton->GetContent());
	FighterLabel->SetColorAndOpacity(FLinearColor(.01f,.03f,.06f));
	auto FighterFont = FighterLabel->GetFont();
	FighterFont.Size += 3;
	FighterLabel->SetFont(FighterFont);
	FighterButton->OnClicked.AddDynamic(this,&ThisClass::AddFighter);
	Right->AddChild(SquadHint = Text("SquadHint",16,Mint));
	SquadHint->SetText(LOCTEXT("SquadHint","Выделите отряд рамкой ЛКМ\nПКМ — идти или атаковать"));
	Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	CastChecked<UVerticalBoxSlot>(Right->AddChild(Line))->SetHorizontalAlignment(HAlign_Right);
	Button("ResetButton",LOCTEXT("Reset"," Сброс двора "))->OnClicked.AddDynamic(this,&ThisClass::Reset);
	Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	Left->AddChild(Line);
	ReviveButton = Button("ReviveButton",LOCTEXT("Revive"," Воскресить Клауса "));
	ReviveButton->OnClicked.AddDynamic(this,&ThisClass::Revive);
	auto* Bottom = Card(HAlign_Center,VAlign_Bottom);
	Bottom->AddChild(Notice = Text("Notice",18,Gold));
	Bottom->AddChild(Hint = Text("Hint",16,Mint));
	Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	Bottom->AddChild(Line);
	CastChecked<UVerticalBoxSlot>(Line->Slot)->SetHorizontalAlignment(HAlign_Center);
	Tools = Line;
	auto Price = [&](FText Title, EYardKind Kind)
	{
		return FText::Format(LOCTEXT("Price"," {0} · {1} "), Title, Mode->Construction.Price(Kind));
	};
	Button("WallButton",Price(LOCTEXT("Wall","Стена"), EYardKind::Wall))->OnClicked.AddDynamic(this,&ThisClass::Wall);
	Button("GateButton",Price(LOCTEXT("Gate","Ворота"), EYardKind::Gate))->OnClicked.AddDynamic(this,&ThisClass::Gate);
	Button("TowerButton",Price(LOCTEXT("Tower","Башня"), EYardKind::Tower))->OnClicked.AddDynamic(this,&ThisClass::Tower);
	Button("IceButton",Price(LOCTEXT("Ice","Ледяная"), EYardKind::IceTower))->OnClicked.AddDynamic(this,&ThisClass::Ice);
	Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	Bottom->AddChild(Line);
	ToggleButton = Button("ToggleButton", FText::GetEmpty());
	ToggleButton->OnClicked.AddDynamic(this,&ThisClass::Toggle);
	SiegeButton = Button("SiegeButton", FText::Format(LOCTEXT("Siege"," Выбрать осадный удар  +{0} "),
		Mode->Santa->Combat->Strike.SiegeBonus));
	SiegeButton->OnClicked.AddDynamic(this,&ThisClass::Siege);
}

void UYardHUD::NativeConstruct()
{
	Super::NativeConstruct();
	Refresh();
	Mode->OnChanged.AddUObject(this,&ThisClass::Refresh);
#if WITH_EDITOR
	FEditorDelegates::OnSwitchBeginPIEAndSIE.AddWeakLambda(this, [this](bool){ Refresh(); });
#endif
}

void UYardHUD::NativeDestruct()
{
	EndMapDrag();
	if (Mode)
	{
		Mode->OnChanged.RemoveAll(this);
	}
	GetWorld()->GetTimerManager().ClearTimer(Clock);
	GetWorld()->GetTimerManager().ClearTimer(CooldownEnd);
#if WITH_EDITOR
	FEditorDelegates::OnSwitchBeginPIEAndSIE.RemoveAll(this);
#endif
	Preview.Close();
	Super::NativeDestruct();
}

void UYardHUD::Refresh()
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardRefresh);
	if (!Mode->bFoundation)
	{
		ZoneMap.Invalidate();
		UpdatePanels();
		return;
	}
	const bool bSanta = PC->Active->bSanta;
	const bool bDone = Mode->bFinished;
	const bool bRTS = !bSanta && !bDone;
	const bool bBuilder = bRTS && PC->HasBuilder();
	const AYardStructure* Building = PC->SingleBuilding();
	const bool bGate = bRTS && Building && Building->Kind == EYardKind::Gate && Building->bComplete;
	Tools->SetVisibility(bBuilder ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	ToggleButton->SetVisibility(bGate ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bGate)
	{
		CastChecked<UTextBlock>(ToggleButton->GetContent())->SetText(Building->bOpen
			? LOCTEXT("Close", " Закрыть ") : LOCTEXT("Open", " Открыть "));
	}
	const bool bSquad = Mode->IsTestPIE() && !bDone;
	SquadHint->SetVisibility(bSquad && bRTS ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	FighterButton->SetVisibility(bSquad ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	FighterButton->SetIsEnabled(Mode->CanAddFighter());
	CastChecked<UTextBlock>(FighterButton->GetContent())->SetText(FText::Format(
		LOCTEXT("Fighters", " Добавить бойца   {0} / {1} "), Mode->Fighters.Num(), FYardRun::FighterLimit));
	ReviveButton->SetVisibility(Mode->CanRevive() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Selection->SetVisibility(bRTS ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bRTS)
	{
		FText Selected = LOCTEXT("Empty", "Нет выделения");
		if (Building)
		{
			Selected = FText::Format(LOCTEXT("Building", "{0}    {1} / {2}"), YardBuild::Name(Building->Kind),
				Building->Health, Mode->Construction.MaxHealth);
		}
		else if (PC->SelectedBuildings.Num() > 1)
		{
			Selected = FText::Format(LOCTEXT("Buildings", "Укрепления  {0}"), PC->SelectedBuildings.Num());
		}
		else if (PC->SelectedUnits.Num() > 1)
		{
			Selected = FText::Format(LOCTEXT("Group", "В группе  {0}"), PC->SelectedUnits.Num());
		}
		else if (PC->SelectedUnits.Num() == 1 && PC->SelectedUnits[0].IsValid())
		{
			const auto* Unit = PC->SelectedUnits[0].Get();
			Selected = bBuilder ? LOCTEXT("Builder", "Строитель") :
				FText::Format(LOCTEXT("Unit", "Боец    {0} / {1}"), Unit->Health, Unit->MaxHealth);
		}
		Selection->SetText(Selected);
	}
	const bool bChoice = Mode->bFoundation && Mode->Run.CanChoose();
	SiegeButton->SetVisibility(bSanta && bChoice && !bDone ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Header->SetText(FText::Format(LOCTEXT("Health","{0}    {1} / {2}"),
		bSanta ? LOCTEXT("Santa","КЛАУС") : LOCTEXT("Survivor","ВЫЖИВАЮЩИЙ"),PC->Active->Health,PC->Active->MaxHealth));
	Stats->SetText(bSanta
		? FText::Format(LOCTEXT("XP","Опыт  {0}    ·    {1}"),Mode->Run.XP, Mode->HasSiege() ?
			LOCTEXT("Applied","Осадный удар") : bChoice ? LOCTEXT("Available","Есть улучшение") :
			FText::Format(LOCTEXT("Locked","Осада требует победы на арене и опыта от {0}"),Mode->Run.Settings.SiegeThreshold))
		: FText::Format(LOCTEXT("Stock","Материалы  {0}    ·    Резерв  {1}"), Mode->Stock.Wood, PC->Active->Build->Reserved()));
	Notice->SetText(bDone ? LOCTEXT("Victory","КЛАУС ПОБЕДИЛ") : Mode->Notice);
	Notice->SetVisibility(Notice->GetText().IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	FText Help = LOCTEXT("Help","ЛКМ  Выбор    ·    Рамка или Shift  Группа    ·    Tab  Смена роли");
	if (bSanta)
	{
		Help = LOCTEXT("SantaHelp","ЛКМ  Идти или атаковать    ·    Удержание на земле  Вести    ·    Q  Рывок    ·    Tab  Смена роли");
	}
	else if (PC->Tool != EYardKind::None)
	{
		Help = LOCTEXT("Drag","ЛКМ  Один объект    ·    Протянуть ЛКМ  Ряд    ·    ПКМ или Esc  Отмена");
	}
	else if (bGate)
	{
		Help = Building->bOpen ? LOCTEXT("Opened","Створ открыт") : LOCTEXT("Closed","Створ закрыт");
	}
	else if (!PC->SelectedBuildings.IsEmpty())
	{
		Help = LOCTEXT("SelectType","Двойной ЛКМ  Все этого типа на экране    ·    Shift  Изменить группу    ·    Tab  Смена роли");
	}
	else if (!PC->SelectedUnits.IsEmpty())
	{
		Help = bBuilder ? FText::Format(LOCTEXT("Commands","ЛКМ  Выбор    ·    ПКМ  Идти, атаковать или чинить за {0}    ·    Tab  Смена роли"),
			Mode->Construction.RepairPrice)
			: LOCTEXT("Orders","ЛКМ  Выбор    ·    Shift  Изменить группу    ·    ПКМ  Идти или атаковать    ·    Tab  Смена роли");
	}
	if (bSanta && Mode->bArena)
	{
		Help = LOCTEXT("Goal","Сломайте рубеж и дойдите до золотой отметки справа");
	}
	if (!bDone && PC->Tool == EYardKind::None)
	{
		Help = FText::Format(LOCTEXT("PanHelp", "{0}    ·    Край или СКМ  Обзор    ·    Пробел  К герою"), Help);
	}
	Hint->SetText(bDone ? LOCTEXT("Again","Начните новый прогон кнопкой «Сброс двора»") : Help);
	ShowTime();
}

void UYardHUD::ShowTime()
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardClock);
	if (!Mode->bFoundation)
	{
		UpdateProgress();
		return;
	}
	auto& Timers = GetWorld()->GetTimerManager();
	const double Now = GetWorld()->GetTimeSeconds();
	FText Value;
	bool bCount = false;
	if (PC->Active->bSanta)
	{
		const int32 Dash = FMath::CeilToInt(PC->Active->Combat->DashRemaining());
		Value = Dash ? FText::Format(LOCTEXT("DashTime","Рывок через {0} с"),Dash) : LOCTEXT("Ready","Рывок готов");
		bCount = Dash > 0 || Mode->bArena;
		if (Mode->bArena)
		{
			Value = FText::Format(LOCTEXT("Arena","{0}    ·    Арена  {1} с"),Value,FMath::CeilToInt(Mode->Run.FinishAt-Now));
		}
	}
	else
	{
		Value = PC->Active->Build->Status();
		bCount = !Value.IsEmpty() || Mode->Run.RespawnAt > 0;
		if (Mode->Run.RespawnAt > 0)
		{
			Value = FText::Format(LOCTEXT("Back","Клаус вернётся через {0} с    {1}"),FMath::CeilToInt(Mode->Run.RespawnAt-Now),Value);
		}
	}
	if (PC->Active->bSanta && PC->Active->Combat->HasDeferredOrder())
	{
		Value = FText::Format(LOCTEXT("Queued", "{0}    ·    Приказ ожидает"), Value);
	}
	if (Mode->IsWaitingForPlace())
	{
		Value = FText::Format(LOCTEXT("ReturnWait", "Клаус ждёт свободного места    {0}"), Value);
	}
	Status->SetText(Value);
	Status->SetVisibility(Value.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (bCount && !Mode->bFinished)
	{
		if (!Timers.IsTimerActive(Clock))
		{
			Timers.SetTimer(Clock,this,&ThisClass::ShowTime,.2f,true);
		}
	}
	else
	{
		Timers.ClearTimer(Clock);
	}
}

TArray<FBox2D> UYardHUD::VisibleAreas(const FBox2D& Rect) const
{
	FIntPoint Size;
	PC->GetViewportSize(Size.X,Size.Y);
	const auto& View = GetCachedGeometry();
	if (View.GetLocalSize().IsNearlyZero()) return {};
	const FVector2D Scale = FVector2D(Size)/FVector2D(View.GetLocalSize());
	TArray<FBox2D> Areas{Rect};
	for (const UWidget* Card : Cards)
	{
		if (!Card->IsVisible() || (Card->GetParent() && !Card->GetParent()->IsVisible())) continue;
		const auto& Bounds = Card->GetCachedGeometry();
		const FVector2D A = Scale*FVector2D(View.AbsoluteToLocal(Bounds.LocalToAbsolute(FVector2D::ZeroVector)));
		const FVector2D B = Scale*FVector2D(View.AbsoluteToLocal(Bounds.LocalToAbsolute(Bounds.GetLocalSize())));
		// Вырезаем перекрытие по границам панелей в пикселях viewport.
		for (int I=Areas.Num()-1; I>=0; --I)
		{
			const auto R = Areas[I];
			if (!R.Intersect(FBox2D(A,B))) continue;
			Areas.RemoveAtSwap(I);
			if (R.Min.X<A.X) Areas.Emplace(R.Min,FVector2D(A.X-.001,R.Max.Y));
			if (R.Max.X>B.X) Areas.Emplace(FVector2D(B.X+.001,R.Min.Y),R.Max);
			const double L=FMath::Max(A.X,R.Min.X), H=FMath::Min(B.X,R.Max.X);
			if (R.Min.Y<A.Y) Areas.Emplace(FVector2D(L,R.Min.Y),FVector2D(H,A.Y-.001));
			if (R.Max.Y>B.Y) Areas.Emplace(FVector2D(L,B.Y+.001),FVector2D(H,R.Max.Y));
		}
	}
	return Areas;
}

bool UYardHUD::BlocksWorldInput() const
{
	FVector2D PointerPos;
	FIntPoint Size;
	PC->GetViewportSize(Size.X, Size.Y);
	if (!PC->GetMousePosition(PointerPos.X, PointerPos.Y) || Size.X <= 0 || Size.Y <= 0)
	{
		return true;
	}
	const FGeometry& Bounds = GetCachedGeometry();
	if (!Mode->bFoundation && Bounds.GetLocalSize().IsNearlyZero()) return true;
	const FVector2D Point = Bounds.LocalToAbsolute(PointerPos * Bounds.GetLocalSize() / FVector2D(Size));
	for (const UWidget* Card : Cards)
	{
		if (Card->IsVisible() && (!Card->GetParent() || Card->GetParent()->IsVisible()) && Card->GetCachedGeometry().IsUnderLocation(Point))
		{
			return true;
		}
	}
	return false;
}

void UYardHUD::EndMapDrag()
{
	if (!TrackingMap()) return;
	const int32 User = MapUser;
	PC->StopMapMotion();
	MapPointer.Reset();
	MapUser = INDEX_NONE;
	MapRole.Reset();
	if (FSlateApplication::IsInitialized() && HasMouseCapture())
		if (auto SlateUser = FSlateApplication::Get().GetUser(User))
			SlateUser->ReleaseCapture(FSlateApplication::CursorPointerIndex);
}

bool UYardHUD::CheckMapDrag()
{
	if (!TrackingMap()) return false;
	FIntPoint Size;
	PC->GetViewportSize(Size.X,Size.Y);
	if (Size!=MapViewport || !HasMouseCapture() || !PC->HasGameFocus() || !MapRole.IsValid() ||
		MapRole.Get()!=PC->Active || PC->Active->Health<=0 || MapArena!=(PC->Active->bSanta && Mode->bArena) ||
		PC->Menu!=EYardScreen::None || Mode->bFinished)
	{
		EndMapDrag();
		return false;
	}
	return true;
}

void UYardHUD::ReceiveMapPointer(const FPointerEvent& Event)
{
	MapPointer = Event.GetScreenSpacePosition();
	MapCursor = *MapPointer;
	if (MapCursor==MapCursor.RoundToVector()) return;

	// Дробное событие точнее платформенного пикселя. Запоминаем, где
	// находился курсор именно при его доставке, до обновления камеры.
	if (const auto Pointer = FSlateApplication::Get().GetPlatformCursor())
	{
		const FVector2D Current = Pointer->GetPosition();
		// Округление в окне и перевод в экранные координаты.
		if (Current.Equals(MapCursor,1.5)) MapCursor = Current;
	}
}

bool UYardHUD::UpdateMapDrag()
{
	if (!CheckMapDrag()) return false;
	auto& Slate = FSlateApplication::Get();
	const auto User = Slate.GetUser(MapUser);
	if (const auto Pointer = User && User==Slate.GetCursorUser() ? Slate.GetPlatformCursor() : nullptr)
	{
		const FVector2D Current = Pointer->GetPosition();
		// Владелец захвата уже может видеть следующий пиксель до MouseMove.
		if (Current!=MapCursor)
		{
			MapCursor = Current;
			MapPointer = Current;
		}
	}
	if (MapPointer)
	{
		const FGeometry& Geometry = GetCachedGeometry();
		ZoneMap.Aim(Geometry.AbsoluteToLocal(*MapPointer),Geometry.GetLocalSize(),*PC,*Mode,EYardMapInput::Move);
		MapPointer.Reset();
	}
	return true;
}

FReply UYardHUD::NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	PC->BreakClickSeries();
	if (TrackingMap()) return FReply::Handled();
	const bool MapDown = Event.GetEffectingButton()==EKeys::LeftMouseButton &&
		ZoneMap.Aim(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()),Geometry.GetLocalSize(),*PC,*Mode,EYardMapInput::Press);
	if (MapDown)
	{
		PC->ClearPointerState();
		MapUser = Event.GetUserIndex();
		ReceiveMapPointer(Event);
		PC->GetViewportSize(MapViewport.X,MapViewport.Y);
		MapRole = PC->Active;
		MapArena = PC->Active->bSanta && Mode->bArena;
	}
	if (MapDown || (!Mode->bFoundation && TransferDown(Event)))
	{
		auto Reply = FReply::Handled().CaptureMouse(GetCachedWidget().ToSharedRef());
		if (auto Viewport = GetWorld()->GetGameViewport()->GetGameViewportWidget())
			Reply.SetUserFocus(Viewport.ToSharedRef(),EFocusCause::SetDirectly);
		return Reply;
	}
	return Super::NativeOnPreviewMouseButtonDown(Geometry, Event);
}

FReply UYardHUD::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (TrackingMap()) return FReply::Handled();
	for (const UWidget* Card : Cards)
	{
		if (Card->IsVisible() && (!Card->GetParent() || Card->GetParent()->IsVisible()) && Card->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition()))
		{
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(Geometry, Event);
}

int32 UYardHUD::NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
	FSlateWindowElementList& Draw, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	const int32 WorldLayer = Layer;
	Layer = Super::NativePaint(Args, Geometry, Cull, Draw, Layer+3, Style, bEnabled);
	if (!Mode || Mode->bFinished)
	{
		return Layer;
	}
	FIntPoint Size;
	PC->GetViewportSize(Size.X, Size.Y);
	if (Size.X <= 0 || Size.Y <= 0)
	{
		return Layer;
	}
	if (!Mode->bFoundation)
	{
		if (PC->Menu!=EYardScreen::None) return Layer;
		ZoneMap.Paint(Geometry,Draw,Layer+1,*PC,*Mode);
		Layer += 15;
	}
	const FVector2D Scale = FVector2D(Geometry.GetLocalSize()) / FVector2D(Size);
	const FLinearColor Mint(0.13f,1.f,.71f);
	const FLinearColor Gold(1.f,.77f,.18f);
	const auto Space = Geometry.ToPaintGeometry();
	auto Stroke = [&](const TArray<FVector2D>& Points, FLinearColor Color)
	{
		FSlateDrawElement::MakeLines(Draw, WorldLayer+1, Space, Points, ESlateDrawEffect::None, FLinearColor(.01f,.04f,.08f,.9f), true, 6);
		FSlateDrawElement::MakeLines(Draw, WorldLayer+2, Space, Points, ESlateDrawEffect::None, Color, true, 3);
	};
	auto Ring = [&](FVector2D Center, FVector2D Radius, bool bSquare, FLinearColor Color)
	{
		TArray<FVector2D> Points;
		if (bSquare)
		{
			FVector2D Diagonal(Radius.X,-Radius.Y);
			Points = {Center-Radius, Center+Diagonal, Center+Radius, Center-Diagonal, Center-Radius};
		}
		else
		{
			constexpr int32 Sides = 32;
			Points.Reserve(Sides+1);
			for (int32 I=0; I<=Sides; ++I)
			{
				const float Angle = UE_TWO_PI * I / Sides;
				Points.Add(Center + Radius * FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)));
			}
		}
		Stroke(Points, Color);
	};
	auto Outline = [&](AActor* Target, bool bHover)
	{
		if (!Target)
		{
			return;
		}
		const bool bBuilding = Target->IsA<AYardStructure>();
		FVector Feet = Target->GetActorLocation();
		const auto* Mobile = Mode->bFoundation ? nullptr : Cast<AYardCharacter>(Target);
		if (Mode->bFoundation) Feet.Z = 5;
		else if (Mobile) Feet = Mobile->DiskPlane().GetLocation();
		else Feet.Z += 5;
		FVector2D Center, Edge;
		const double Radius = (bBuilding ? Mode->Construction.CellSize * .53 : 66.) + (bHover ? 16. : 0.);
		if (PC->ProjectWorldLocationToScreen(Feet, Center) &&
			PC->ProjectWorldLocationToScreen(Feet + FVector(0,Radius,0), Edge))
		{
			if (bHover && !Mode->bFoundation)
			{
				if (const auto* Unit = Cast<AYardCharacter>(Target); Unit && !Unit->bSanta && !Unit->bHostile)
				{
					FVector2D Head;
					if (PC->ProjectWorldLocationToScreen(Unit->GetMesh()->GetSocketLocation(TEXT("head")),Head))
					{
						const FVector2D Tip = Head*Scale-FVector2D(0,20);
						Stroke({Tip-FVector2D(10,9),Tip,Tip+FVector2D(10,-9)},Gold);
					}
				}
			}
			if (Mobile && !Mobile->DiskPlane().GetRotation().IsIdentity())
			{
				const FTransform Plane = Mobile->DiskPlane();
				TArray<FVector2D> OutlinePoints;
				OutlinePoints.Reserve(33);
				for (int Index=0; Index<=32; ++Index)
				{
					const double Angle = UE_TWO_PI*Index/32.;
					const auto Point = Plane.TransformPosition(FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*Radius);
					FVector2D Screen;
					if (!PC->ProjectWorldLocationToScreen(Point,Screen)) return;
					OutlinePoints.Add(Screen*Scale);
				}
				Stroke(OutlinePoints,bHover ? Gold : Mint);
				return;
			}
			// Разрыв рамки сверху и снизу оставляет видимыми метку фасада и подпись соседней секции.
			if (bBuilding && !Mode->bFoundation)
			{
				const double R = (Edge.X-Center.X)*Scale.X;
				for (int X : {-1,1})
				for (int Y : {-1,1})
				{
					const FVector2D Corner = Center*Scale + FVector2D(X,Y*.76)*R;
					Stroke({Corner-FVector2D(X*R*.32,0),Corner,Corner-FVector2D(0,Y*R*.32)},bHover ? Gold : Mint);
				}
				return;
			}
			Ring(Center * Scale, (Edge.X-Center.X) * Scale * FVector2D(1., bBuilding ? .76 : .88), bBuilding, bHover ? Gold : Mint);
		}
	};
	if (PC->Active == Mode->Santa)
	{
		if (!Mode->Santa->Combat->IsNova()) return Layer;
		TArray<FVector2D> Points;
		for (int32 I=0; I<=48; ++I)
		{
			FVector2D Point;
			const auto Offset = FVector(Mode->Santa->Combat->NovaRadius,0,-94).RotateAngleAxis(7.5f*I,FVector::UpVector);
			if (PC->ProjectWorldLocationToScreen(Mode->Santa->GetActorLocation()+Offset,Point)) Points.Add(Point*Scale);
		}
		if (Points.Num()>1) Stroke(Points,Gold);
		return Layer+2;
	}
	// Круги, рамка и указатель приказа заканчиваются у верхнего края панели.
	if (CommandDock)
	{
		FSlateRect Field = Geometry.GetRenderBoundingRect();
		Field.Bottom = FMath::Clamp(CommandDock->GetCachedGeometry().GetRenderBoundingRect().Top,Field.Top,Field.Bottom);
		Draw.PushClip(FSlateClippingZone(Field));
	}
	for (auto& Unit : PC->SelectedUnits)
	{
		Outline(Unit.Get(), false);
	}
	for (const auto& Part : PC->SelectedBuildings)
	{
		Outline(Part.Get(),false);
	}
	Outline(PC->Hovered.Get(), true);
	if (PC->bMarquee)
	{
		const FVector2D A = PC->DragStart * Scale;
		const FVector2D B = PC->DragEnd * Scale;
		Stroke({A, {B.X,A.Y}, B, {A.X,B.Y}, A}, Mint);
	}
	const double Remaining = PC->MarkerUntil - GetWorld()->GetTimeSeconds();
	FVector2D Aim;
	if (Remaining > 0 && PC->ProjectWorldLocationToScreen(PC->MarkerLocation, Aim))
	{
		const double Radius = 10 + 20 * Remaining / Mode->MarkerSeconds;
		const FLinearColor Color = PC->MarkerKind == EYardKind::Santa ? FLinearColor(1.f,.19f,.07f) : Gold;
		Ring(Aim * Scale, FVector2D(Radius, Radius), false, Color);
		Ring(Aim * Scale, FVector2D(3,3), false, Color);
	}
	if (CommandDock) Draw.PopClip();
	return Layer+2;
}

void UYardHUD::Wall() { PC->SetTool(EYardKind::Wall); }
void UYardHUD::Gate() { PC->SetTool(EYardKind::Gate); }
void UYardHUD::Tower() { PC->SetTool(EYardKind::Tower); }
void UYardHUD::Ice() { PC->SetTool(EYardKind::IceTower); }
void UYardHUD::AddFighter()
{
	Mode->AddFighter();
	UWidgetBlueprintLibrary::SetFocusToGameViewport();
}
void UYardHUD::Revive() { Mode->Revive(); }
void UYardHUD::Toggle()
{
	if (auto* Part = PC->SingleBuilding(); Part && PC->Active == Mode->Survivor)
	{
		Part->RequestToggle();
	}
}
void UYardHUD::Siege() { Mode->ChooseSiege(); }
void UYardHUD::Reset() { PC->ResetYard(); }

#undef LOCTEXT_NAMESPACE


