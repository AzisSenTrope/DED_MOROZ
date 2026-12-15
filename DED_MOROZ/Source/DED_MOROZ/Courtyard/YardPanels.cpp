#include "YardHUD.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "YardTheme.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/HorizontalBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "TimerManager.h"
#include "YardBuildComponent.h"
#include "YardCharacter.h"
#include "YardController.h"
#include "YardCombatComponent.h"
#include "YardMode.h"
#include "YardStructure.h"

#define LOCTEXT_NAMESPACE "YardPanels"

namespace YardPanels
{
	void Show(UWidget* W, bool bVisible)
	{
		W->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	void Title(UButton* B, FText Text) { B->SetToolTipText(Text); }
	EYardArt Building(EYardKind Kind)
	{
		switch (Kind)
		{
		case EYardKind::Headquarters: return EYardArt::Headquarters;
		case EYardKind::Barracks: return EYardArt::Barracks;
		case EYardKind::Generator: return EYardArt::Generator;
		case EYardKind::Workshop: return EYardArt::Workshop;
		case EYardKind::Escape: return EYardArt::Escape;
		case EYardKind::Gate: return EYardArt::Gate;
		case EYardKind::Tower: return EYardArt::Tower;
		case EYardKind::IceTower: return EYardArt::IceTower;
		default: return EYardArt::Wall;
		}
	}
	EYardArt UnitArt(const AYardCharacter& Unit)
	{
		return Unit.bWorker ? EYardArt::Worker : Unit.bSoldier ? EYardArt::Soldier : EYardArt::Survivor;
	}
}

UTextBlock* UYardHUD::Label(FName Id, int32 Size)
{
	auto* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Id);
	auto Font = Text->GetFont();
	Font.Size = Size;
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FLinearColor::White);
	Text->SetVisibility(ESlateVisibility::HitTestInvisible);
	return Text;
}

void UYardHUD::CreatePanels(UOverlay* Screen)
{
	using namespace YardPanels;
	using namespace YardTheme;
	using A = EYardArt;
	Atlas = LoadObject<UTexture2D>(nullptr,TEXT("/Game/Courtyard/YardAtlas.YardAtlas"));
	Layout = WidgetTree->ConstructWidget<UCanvasPanel>();
	Layout->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	auto* Layer = Screen->AddChildToOverlay(Layout);
	Layer->SetHorizontalAlignment(HAlign_Fill);
	Layer->SetVerticalAlignment(VAlign_Fill);
	CommandDeck = Canvas(Layout,0,0,1920,1080);
	auto* Top = Canvas(CommandDeck,12,16,867,90,true);
	Frame(Top,0,0,867,90);
	Icon(Top,A::Wood,12,10,42,42);
	Stats = TextAt(Top,"Stats",66,15,780,38,19,Aqua);
	Header = TextAt(Top,"Header",66,54,777,30,14,YardTheme::Ice);
	auto* Dock = Canvas(CommandDeck,0,798,1920,282,true);
	CommandDock = Dock;
	Box(Dock,0,0,1920,282,Ink);
	Box(Dock,0,0,1920,4,Steel);
	Box(Dock,0,6,1920,2,Brass);
	Frame(Dock,291,14,909,249);
	Frame(Dock,1211,14,249,249);
	Frame(Dock,1471,14,434,249);
	PortraitFrame = Box(Dock,1221,24,229,229,SlateBlue);
	Portrait = Icon(Dock,A::Survivor,1223,26,225,225);
	Selection = TextAt(Dock,"Selection",319,33,860,48,23,Gold);
	Box(Dock,319,81,848,6,SlateBlue);
	HealthBar = Box(Dock,319,81,848,6,Aqua);
	Status = TextAt(Dock,"Status",319,91,853,43,17,Snow);
	Hint = TextAt(Dock,"Hint",319,216,860,38,14,YardTheme::Ice);
	JobBar = Box(Dock,319,124,848,5,Gold);
	for (int I=0; I<15; ++I)
	{
		int X=1489+82*(I%5), Y=24+78*(I/5);
		Box(Dock,X,Y,72,72,Steel);
		Box(Dock,X+2,Y+2,68,68,SlateBlue);
	}
	auto* Side = Canvas(Dock,1489,24,405,232);
	Commands = Side;
	ChosenFrame = Box(Side,0,0,78,78,Gold);
	Actions = Canvas(Side,0,0,405,232);
	Tools = Canvas(Side,0,0,405,232);
	int Index = 0;
	auto Plan = [&](FName Id, EYardKind Kind)
	{
		auto* B = ActionAt(CastChecked<UCanvasPanel>(Tools),Id,Building(Kind),82*(Index%5),78*(Index/5),72,[this,Kind]{ PC->SetTool(Kind); });
		Plans.Add(B,Kind);
		++Index;
	};
	Plan("HeadquartersButton", EYardKind::Headquarters);
	Plan("GeneratorButton", EYardKind::Generator);
	Plan("BarracksButton", EYardKind::Barracks);
	Plan("WorkshopButton", EYardKind::Workshop);
	Plan("EscapeButton", EYardKind::Escape);
	Plan("WallButton", EYardKind::Wall);
	Plan("GateButton", EYardKind::Gate);
	Plan("TowerButton", EYardKind::Tower);
	Plan("IceButton", EYardKind::IceTower);

	ToggleButton = ActionAt(Side,"ToggleButton",A::Open,0,0,72,[this]{ Toggle(); });
	using C = EYardCommand;
	auto Order = [&](FName Id,A Art,int X,int Y,C Choice,FText Name)
	{
		auto* B = ActionAt(Actions,Id,Art,X,Y,72,[this,Choice]{ PC->Choose(Choice); });
		Title(B,Name);
		return B;
	};
	MoveButton = Order("MoveButton",A::Dash,0,0,C::Move,LOCTEXT("Walk","Идти · укажите точку"));
	AttackButton = Order("AttackButton",A::Attack,82,0,C::Attack,LOCTEXT("Strike","Атаковать · укажите противника"));
	StopButton = ActionAt(Actions,"StopButton",A::Stop,164,0,72,[this]{ PC->Halt(false); });
	Title(StopButton,LOCTEXT("Stop","Стоп · отменить приказ"));
	HoldButton = ActionAt(Actions,"HoldButton",A::Hold,246,0,72,[this]{ PC->Halt(true); });
	Title(HoldButton,LOCTEXT("Hold","Держать позицию"));
	RepairButton = Order("RepairButton",A::Repair,0,78,C::Repair,LOCTEXT("Repair","Ремонт"));
	GatherButton = Order("GatherButton",A::Wood,82,78,C::Gather,LOCTEXT("GatherAction","Добывать · укажите дерево или металл"));
	DeliverButton = Order("DeliverButton",A::Headquarters,164,78,C::Deliver,LOCTEXT("Deliver","Сдать груз"));
	// Одна широкая кнопка занимает две ячейки. Значок и надпись пропускают к ней нажатия.
	auto SwitchPage = [&](UCanvasPanel* Parent,FName Id,C Choice,A Art,FText Name)
	{
		auto* B = ActionAt(Parent,Id,Art,246,156,72,[this,Choice]{ PC->Choose(Choice); });
		CastChecked<UCanvasPanelSlot>(B->Slot)->SetSize({154,72});
		FButtonStyle Skin;
		Skin.SetNormal(FSlateColorBrush(Ink)).SetHovered(FSlateColorBrush(Teal)).SetPressed(FSlateColorBrush(Brass));
		B->SetStyle(Skin);
		Title(B,Name);
		auto* Image = Icon(Parent,Art,249,163,58,58);
		if (Choice==C::None) Image->SetRenderScale({-1,1});
		TextAt(Parent,NAME_None,306,178,93,33,14,Gold,true)->SetText(Name);
		Box(Parent,246,156,154,3,Gold);
		Box(Parent,246,226,154,2,Brass);
		return B;
	};
	BuildEntry = Canvas(Actions,0,0,405,232);
	SwitchPage(BuildEntry,"BuildButton",C::Build,A::Hammer,LOCTEXT("Plans","Строить"));
	SwitchPage(CastChecked<UCanvasPanel>(Tools),"BackButton",C::None,A::Dash,LOCTEXT("Back","Назад"));
	RotateEntry = Canvas(CastChecked<UCanvasPanel>(Tools),0,156,228,72);
	auto* Turn = ActionAt(RotateEntry,"RotateButton",A::Dash,0,0,72,[this]{ PC->RotatePlan(); });
	CastChecked<UCanvasPanelSlot>(Turn->Slot)->SetSize({228,72});
	FButtonStyle TurnSkin;
	TurnSkin.SetNormal(FSlateColorBrush(Teal)).SetHovered(FSlateColorBrush(Brass)).SetPressed(FSlateColorBrush(Ink));
	Turn->SetStyle(TurnSkin);
	Title(Turn,LOCTEXT("RotateHelp","R   Повернуть на 90° по часовой стрелке"));
	TextAt(RotateEntry,NAME_None,4,19,220,36,17,Gold,true)->SetText(LOCTEXT("Turn","R   Повернуть 90°"));
	Box(RotateEntry,0,0,228,3,Gold);
	Box(RotateEntry,0,70,228,2,Brass);
	ExitButton = ActionAt(Side,"Activate",A::Activate,0,0,72,[this]{ Mode->ActivateExit(); });
	Title(ExitButton, FText::Format(LOCTEXT("Activate","Активировать Выход · {0} с"),Mode->ActivationSeconds));
	HireButton = ActionAt(Side,"HireButton",A::Worker,0,0,72,[this]
	{
		if (auto* Part = PC->SingleBuilding())
			Part->Produce(Part->Kind == EYardKind::Headquarters ? EYardJob::Worker : EYardJob::Soldier);
	});
	RallyButton = ActionAt(Side,"Rally",A::Rally,82,0,72,[this]{ PC->bRally = !PC->bRally; Mode->Changed(); });
	ClearRally = ActionAt(Side,"ClearRally",A::ClearRally,164,0,72,[this]
	{
		PC->bRally = false;
		for (auto Selected : PC->SelectedBuildings)
			if (Selected.IsValid()) Selected->SetRally({});
		Mode->Notice = FText::GetEmpty();
		Mode->Changed();
	});
	Title(RallyButton,LOCTEXT("Place","Точка сбора"));
	Title(ClearRally,LOCTEXT("Clear","Сбросить сбор"));
	Strength = ActionAt(Side,"Strength",A::Fortify,0,0,72,[this]{ if (auto* P = PC->SingleBuilding()) P->Produce(EYardJob::Reinforce); });
	Frost = ActionAt(Side,"Frost",A::Frost,82,0,72,[this]{ if (auto* P = PC->SingleBuilding()) P->Produce(EYardJob::Frost); });
	for (int32 I=0; I<Mode->PopulationLimit; ++I)
	{
		QueueButtons.Add(ActionAt(Dock,*FString::Printf(TEXT("Cancel%d"),I),A::Worker,319+89*I,136,68,[this,I]
		{
			if (auto* Part = PC->SingleBuilding()) Part->CancelJob(I);
		}));
	}
	Tiles = Canvas(Dock,319,130,850,84);
	auto* Row = CastChecked<UCanvasPanel>(Tiles);
	for (int I=0; I<=Mode->PopulationLimit; ++I)
	{
		Portraits.Add(ActionAt(Row,*FString::Printf(TEXT("Portrait%d"),I),A::Worker,90*I,2,64,[this,I]{ PC->PickUnit(I); }));
		TileHealth.Add(TextAt(Row,NAME_None,90*I-6,64,76,23,12,Aqua,true));
	}
	MakeHeroDeck();
	Modal = Canvas(Layout,0,0,1920,1080,true);
	Box(Modal,0,0,1920,1080,FLinearColor(.001f,.005f,.016f,.65f));
	BuildSkills();
	MakeBag();
	auto* Alerts = WidgetTree->ConstructWidget<UCanvasPanel>();
	Alerts->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	auto* AlertsLayer = Screen->AddChildToOverlay(Alerts);
	AlertsLayer->SetHorizontalAlignment(HAlign_Fill);
	AlertsLayer->SetVerticalAlignment(VAlign_Fill);
	NoticeFrame = Canvas(Alerts,902,26,904,66);
	Frame(NoticeFrame,0,0,904,66);
	Notice = TextAt(Alerts,"Notice",452,112,1016,55,20,Gold,true);
	Ghost = Icon(Alerts,A::Coat,0,0,64,64);
	Ghost->SetVisibility(ESlateVisibility::Collapsed);
	ResetAction = ActionAt(Alerts,"ResetButton",A::Reset,1519,18,65,[this]{ Reset(); });
	ResetAction->SetToolTipText(LOCTEXT("Reset","Сброс двора"));
	Cards.Add(ResetAction);
}

void UYardHUD::UpdatePanels()
{
	using namespace YardPanels;
	const bool Hero = PC->Active->bSanta;
	const bool RTS = !Hero && !Mode->bFinished;
	CastChecked<UCanvasPanelSlot>(ResetAction->Slot)->SetPosition({Hero && PC->Menu==EYardScreen::None ? 1536. : 1830.,18});
	CommandDeck->SetVisibility(RTS ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	RefreshDeck();
	// Отдельная строка справа от запасов не перекрывает метки под шапкой и пропускает ввод.
	NoticeFrame->SetVisibility(RTS && !Mode->Notice.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	auto* AlertSlot = CastChecked<UCanvasPanelSlot>(Notice->Slot);
	AlertSlot->SetPosition(RTS ? FVector2D(914,42) : FVector2D(452,PC->Menu==EYardScreen::None ? 112. : 3.));
	AlertSlot->SetSize({RTS ? 880. : 1016.,55});
	const bool Builder = RTS && PC->HasBuilder();
	auto* Part = PC->SingleBuilding();
	const bool Gate = RTS && Part && Part->Kind == EYardKind::Gate && Part->bComplete;
	const bool Mobile = RTS && !PC->SelectedUnits.IsEmpty();
	const bool Hiring = RTS && Part && Part->IsRecruiter() && Part->bComplete;
	const bool RallyGroup = RTS && !PC->SelectedBuildings.IsEmpty() &&
		!PC->SelectedBuildings.ContainsByPredicate([](const auto& Ref){ return !Ref.IsValid() || !Ref->IsRecruiter() || !Ref->bComplete; });
	const bool Workshop = RTS && Part && Part->Kind==EYardKind::Workshop && Part->bComplete;
	const bool Exit = RTS && Part && Part->Kind==EYardKind::Escape && Part->bComplete;
	Show(ExitButton,Exit);
	Show(Commands,Mobile || Gate || RallyGroup || Workshop || Exit);
	Show(Strength,Workshop);
	Show(Frost,Workshop);
	if (Workshop)
	{
		auto Research = [this](UButton* B, EYardJob Job, FText Name)
		{
			const bool Queued = Mode->Facilities.ContainsByPredicate([Job](const auto& Facility)
			{
				return Facility.IsValid() && Facility->Queue.Jobs.ContainsByPredicate([Job](const auto& Order){ return Order.Type==Job; });
			});
			const auto Balance = Mode->Stock-Mode->ResearchCost;
			const FText Why = Mode->Research.Contains(Job) ? LOCTEXT("Done","Изучено") : Queued ?
				LOCTEXT("Queued","Уже заказано") : Balance.Enough() ? FText::GetEmpty() : Balance.Deficit();
			Style(B,Job==EYardJob::Reinforce ? EYardArt::Fortify : EYardArt::Frost,Why.IsEmpty());
			Title(B,FText::Format(LOCTEXT("Study","{0}   {1}   {2} с   {3}"),Name,Mode->ResearchCost.Label(),Mode->ResearchSeconds,Why));
		};
		Research(Strength,EYardJob::Reinforce,LOCTEXT("Str","Прочность"));
		Research(Frost,EYardJob::Frost,LOCTEXT("Frost","Ледяные заряды"));
	}
	using C = EYardCommand;
	using A = EYardArt;
	const C Choice=PC->Command;
	const bool PlansOpen=Builder && Choice==C::Build;
	const int32 Workers = Mobile ? PC->WorkerCount() : 0;
	const bool WorkerSelected = Workers>0;
	Show(Actions,Mobile && !PlansOpen);
	Show(Tools,PlansOpen);
	RotateEntry->SetVisibility(PlansOpen && IsYardBuilding(PC->Tool) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	BuildEntry->SetVisibility(Builder ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Show(RepairButton,Builder);
	Show(GatherButton,WorkerSelected);
	Show(DeliverButton,WorkerSelected);
	ChosenFrame->SetVisibility(ESlateVisibility::Collapsed);
	auto Highlight = [this](UButton* B)
	{
		auto* FrameSlot = CastChecked<UCanvasPanelSlot>(ChosenFrame->Slot);
		FrameSlot->SetPosition(CastChecked<UCanvasPanelSlot>(B->Slot)->GetPosition()-FVector2D(3,3));
		ChosenFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
	};
	if (Mobile && !PlansOpen)
	{
		const bool Holding = !PC->SelectedUnits.ContainsByPredicate([](const auto& Unit){ return !Unit.IsValid() || !Unit->bHolding; });
		Style(HoldButton,A::Hold,true,Holding);
		if (Choice==C::Move) Highlight(MoveButton);
		else if (Choice==C::Attack) Highlight(AttackButton);
		else if (Choice==C::Repair) Highlight(RepairButton);
		else if (Choice==C::Gather) Highlight(GatherButton);
		else if (Choice==C::Deliver) Highlight(DeliverButton);
		else if (Holding) Highlight(HoldButton);
		if (Builder)
		{
			auto* Build=PC->SelectedUnits[0]->Build.Get();
			const auto Price=Mode->Cost(EYardKind::Repair);
			const auto Balance=Mode->Stock+Build->Held()-Price;
			Style(RepairButton,A::Repair,Balance.Enough());
			Title(RepairButton,FText::Format(LOCTEXT("Fix","Ремонт   {0}   {1} с   {2}"),Price.Label(),Build->Duration(EYardKind::Repair),
				Balance.Enough() ? FText::GetEmpty() : Balance.Deficit()));
		}
		if (WorkerSelected)
		{
			const int32 Loaded = PC->WorkerCount(true);
			const bool HasHQ = Mode->Headquarters()!=nullptr;
			const FText Missing = LOCTEXT("NeedHQ","Требуется готовый штаб");
			Style(DeliverButton,A::Headquarters,Loaded && HasHQ);
			Title(DeliverButton,FText::Format(LOCTEXT("Drop","Сдать груз · с грузом {0} · {1}"),Loaded,
				!Loaded ? LOCTEXT("Empty","Нет груза") : HasHQ ? LOCTEXT("Point","укажите штаб") : Missing));
			Style(GatherButton,A::Wood,HasHQ);
			Title(GatherButton,FText::Format(LOCTEXT("Collect","Добывать · рабочих {0} · {1}"),Workers,
				!HasHQ ? Missing : Loaded ? LOCTEXT("Unload","сначала сдадут груз") : LOCTEXT("Tree","укажите дерево или металл")));
		}
	}
	Show(HireButton,Hiring);
	Show(RallyButton,RallyGroup);
	Show(ClearRally,RallyGroup && PC->SelectedBuildings.ContainsByPredicate([](const auto& Ref){ return Ref->Rally.IsSet(); }));
	if (RallyGroup)
	{
		if (PC->bRally) Highlight(RallyButton);
		Style(RallyButton,EYardArt::Rally,true,PC->bRally);
	}
	if (Hiring)
	{
		const bool Worker = Part->Kind == EYardKind::Headquarters;
		const auto Balance = Mode->Stock-(Worker ? Mode->WorkerCost : Mode->SoldierCost);
		const FText Why = Mode->Population()>=Mode->PopulationLimit ? LOCTEXT("Limit","Достигнут лимит отряда") :
			Balance.Enough() ? FText::GetEmpty() : Balance.Deficit();
		Style(HireButton,Worker ? EYardArt::Worker : EYardArt::Soldier, Why.IsEmpty());
		Title(HireButton,FText::Format(LOCTEXT("Hire","{0}   {1}   {2} с   {3}"),
			Worker ? LOCTEXT("HireWorker","Нанять рабочего") : LOCTEXT("HireSoldier","Нанять солдата"),
			(Worker ? Mode->WorkerCost : Mode->SoldierCost).Label(), Worker ? Mode->WorkerSeconds : Mode->SoldierSeconds,Why));
	}
	for (int32 I=0; I<QueueButtons.Num(); ++I)
	{
		const bool Job = (Hiring || Workshop) && Part->Queue.Jobs.IsValidIndex(I);
		Show(QueueButtons[I], Job);
		if (Job)
		{
			const auto Action = Part->Queue.Jobs[I].Type;
			Style(QueueButtons[I],Action==EYardJob::Worker ? EYardArt::Worker : Action==EYardJob::Soldier ? EYardArt::Soldier :
				Action==EYardJob::Reinforce ? EYardArt::Fortify : EYardArt::Frost,true,I==0);
		}
		if (Job) Title(QueueButtons[I],FText::Format(LOCTEXT("Cancel","×  Отмена   {0}   №{1}"),
			Workshop ? (Part->Queue.Jobs[I].Type == EYardJob::Reinforce ? LOCTEXT("Str","Прочность") : LOCTEXT("Frost","Ледяные заряды")) :
			Part->Kind == EYardKind::Headquarters ? LOCTEXT("Worker","Рабочий") : LOCTEXT("Guard","Солдат"), I+1));
	}
	Show(Tiles,Mobile && PC->SelectedUnits.Num()>1);
	for (int32 I=0; I<Portraits.Num(); ++I)
	{
		auto* Unit = PC->SelectedUnits.IsValidIndex(I) ? PC->SelectedUnits[I].Get() : nullptr;
		Show(Portraits[I],Unit != nullptr);
		Show(TileHealth[I],Unit!=nullptr);
		if (Unit)
		{
			Style(Portraits[I],UnitArt(*Unit));
			TileHealth[I]->SetText(FText::Format(LOCTEXT("TileHP","{0}/{1}"),Unit->Health,Unit->MaxHealth));
		}
		if (Unit) Title(Portraits[I], FText::Format(LOCTEXT("Tile","{0}\n{1}/{2}"),
			Unit==Mode->Survivor ? LOCTEXT("Leader","Главный") : Unit->bWorker ? LOCTEXT("Worker","Рабочий") : LOCTEXT("Guard","Солдат"),
			Unit->Health,Unit->MaxHealth));
	}
	Show(ToggleButton,Gate);
	if (Gate) Style(ToggleButton,Part->bOpen ? EYardArt::Close : EYardArt::Open);
	if (Gate) Title(ToggleButton,Part->bOpen ? LOCTEXT("Close","Закрыть") : LOCTEXT("Open","Открыть"));
	const auto Stock = Mode->Stock;
	Stats->SetText(Hero ? FText::Format(LOCTEXT("Hero","КЛАУС   {0}/{1}   Золото {2}   Ур. {4}   Опыт {3}   До уровня {5}   Очки {6}"),
		PC->Active->Health,PC->Active->MaxHealth,Mode->Hero.Gold,Mode->Hero.Experience,Mode->Hero.Level(),Mode->Hero.Next(),Mode->Hero.Points()) :
		FText::Format(LOCTEXT("Stock","Дерево  {0}    Золото  {1}    Металл  {2}    Отряд  {3}/{4}"),
			Stock.Wood,Stock.Gold,Stock.Metal,Mode->Population(),Mode->PopulationLimit));
	const auto Quest = Mode->bArena ? LOCTEXT("ArenaGoal","Победите две волны до истечения времени") :
		Mode->NearbySettlement!=INDEX_NONE ? FText::Format(LOCTEXT("LocalGoal","{0}   ·   Победите горожан   {1}/3"),
			Mode->Settlements[Mode->NearbySettlement].Name,Mode->Settlements[Mode->NearbySettlement].Kills) :
		!Mode->Hero.Claimed.Contains(EYardReward::Speaker) ? LOCTEXT("Music","Отключите громкоговоритель слева") :
		!Mode->Hero.Claimed.Contains(EYardReward::Festival) ? LOCTEXT("Festival","Разрушьте праздничную башню справа") :
		LOCTEXT("DoneQuests","Задания центра выполнены");
	Objective->SetText(Quest);
	if (Hero)
	{
		for (int I=0; I<Mode->SettlementCount; ++I)
		{
			const auto& Place = Mode->Settlements[I];
			const bool Complete = Mode->Hero.Claimed.Contains(Place.Reward);
			const bool Local = Mode->NearbySettlement==I;
			auto* Row = SettlementRows[I];
			Row->SetColorAndOpacity(Complete ? YardTheme::Aqua : Local ? YardTheme::Gold : YardTheme::Snow);
			Row->SetText(FText::Format(Complete ? LOCTEXT("FinishedPlace","{0}    3/3   ·   Готово") :
				LOCTEXT("Place","{0}    {1}/3"), Place.Name,Place.Kills));
		}
	}
	Header->SetText(Hero ? Quest :
		FText::Format(LOCTEXT("Reserved","Резерв   {0}"), Mode->Reserved().Label()));
	Notice->SetText(Mode->bFinished ? Mode->Result==EYardResult::Santa ? LOCTEXT("Lost","КЛАУС ПОБЕДИЛ") :
		Mode->Result==EYardResult::Exit ? LOCTEXT("Escape","ЖИТЕЛИ ПОБЕДИЛИ · Выход открыт") :
		LOCTEXT("Totem","ЖИТЕЛИ ПОБЕДИЛИ · Тотем разрушен") : Mode->Notice);
	Show(Notice,Mode->bFinished || !Mode->Notice.IsEmpty());
	FText Selected;
	if (Part) Selected = FText::Format(LOCTEXT("Building","{0}   {1}/{2}"),YardBuild::Name(Part->Kind),
		Part->Health,Part->MaxHealth);
	else if (PC->SelectedBuildings.Num()>1)
		Selected = FText::Format(LOCTEXT("Parts","Зданий   {0}"),PC->SelectedBuildings.Num());
	else if (PC->SelectedUnits.Num() == 1 && PC->SelectedUnits[0].IsValid())
	{
		const auto* Unit = PC->SelectedUnits[0].Get();
		const auto Name = Unit == Mode->Survivor ? LOCTEXT("Chief","Главный житель") :
			Unit->bWorker ? LOCTEXT("Worker","Рабочий") : LOCTEXT("Guard","Солдат");
		Selected = FText::Format(LOCTEXT("Unit","{0}   {1}/{2}"),Name,Unit->Health,Unit->MaxHealth);
	}
	if (PC->SelectedUnits.Num()>1) Selected = FText::Format(LOCTEXT("Squad","Отряд   ·   {0}"),PC->SelectedUnits.Num());
	const auto* One = PC->SelectedUnits.Num()==1 ? PC->SelectedUnits[0].Get() : nullptr;
	Show(Portrait,!Selected.IsEmpty());
	Portrait->SetBrush(Sprite(Part ? Building(Part->Kind) : One ? UnitArt(*One) : EYardArt::Group));
	const float Fraction = Part ? float(Part->Health)/Part->MaxHealth : One ? float(One->Health)/One->MaxHealth : 0;
	CastChecked<UCanvasPanelSlot>(HealthBar->Slot)->SetSize({848.*Fraction,6});
	Selection->SetText(Selected.IsEmpty() ? LOCTEXT("None","Нет выделения") : Selected);
	if (PlansOpen)
	{
		auto* Build = PC->SelectedUnits[0]->Build.Get();
		for (auto& Pair : Plans)
		{
			const auto Kind = Pair.Value;
			const auto Price = Mode->Cost(Kind);
			const auto Balance = Mode->Stock+Build->Held()-Price;
			const bool Taken = (Kind==EYardKind::Headquarters && Mode->Headquarters()) ||
				(Kind==EYardKind::Generator && Mode->Facilities.ContainsByPredicate([](const auto& Facility)
				{ return Facility.IsValid() && Facility->Kind==EYardKind::Generator; })) || Mode->UniqueSites.Contains(Kind);
			const FText Why = Taken ? LOCTEXT("Taken","Уже заказано или построено") : Balance.Enough() ? FText::GetEmpty() : Balance.Deficit();
			if (PC->Tool==Kind) Highlight(Pair.Key);
			Style(Pair.Key,Building(Kind),Why.IsEmpty(),PC->Tool==Kind);
			Title(Pair.Key,FText::Format(LOCTEXT("Plan","{0}   {1}   {2} с   {3}"),YardBuild::Name(Kind),Price.Label(),Build->Duration(Kind),Why));
		}
	}
	FText Help;
	switch (Choice)
	{
	case C::Move: Help=LOCTEXT("WalkTo","Идти · ЛКМ на земле"); break;
	case C::Attack: Help=LOCTEXT("AttackWho","Атаковать · ЛКМ по противнику"); break;
	case C::Repair: Help=LOCTEXT("FixWhat","Ремонт · ЛКМ по повреждённой постройке"); break;
	case C::Gather: Help=LOCTEXT("MineWhat","Добывать · ЛКМ по дереву или металлу"); break;
	case C::Deliver: Help=LOCTEXT("DropWhere","Сдать груз · ЛКМ по штабу"); break;
	case C::Build:
		Help=PC->Tool==EYardKind::None ? LOCTEXT("ChoosePlan","Выберите постройку    Esc  Назад    ПКМ  Приказ") :
			FText::Format(LOCTEXT("PlacePlan","{0} · R  Поворот    ЛКМ  Поставить    ПКМ / Esc  Отмена"),YardBuild::Name(PC->Tool));
		break;
	default:
		Help=PC->bRally ? LOCTEXT("ChooseFlag","ЛКМ на земле или по ресурсу для штаба    Esc  Отмена") : Hiring ? (Part->Rally ?
			Part->RallyKind==EYardKind::Tree ? LOCTEXT("WoodFlag","Сбор · Дерево    ПКМ  Сменить") :
			Part->RallyKind==EYardKind::Scrap ? LOCTEXT("MetalFlag","Сбор · Металл    ПКМ  Сменить") :
			LOCTEXT("Rally","Сбор · Земля    ПКМ  Сменить") : Part->Kind==EYardKind::Headquarters ?
			LOCTEXT("AssignFlag","ПКМ  Сбор на земле, дереве или металле") : LOCTEXT("RallyHow","ПКМ   Назначить точку сбора")) :
			Mobile ? LOCTEXT("Moves","ЛКМ  Выбор    ПКМ  Приказ    Tab  Клаус") : LOCTEXT("Tab","Tab   Смена роли");
	}
	Hint->SetText(PC->ChoosingTarget() ? FText::Format(LOCTEXT("CancelTarget","{0}    ПКМ или Esc  Отмена"),Help) : Help);
	UpdateInventory();
	auto& Timers = GetWorld()->GetTimerManager();
	UpdateProgress();
	if (!Mode->bFinished && !Timers.IsTimerActive(Clock)) Timers.SetTimer(Clock,this,&ThisClass::ShowTime,.2f,true);
	if (Mode->bFinished) Timers.ClearTimer(Clock);
}

void UYardHUD::UpdateProgress()
{
	FText State;
	const auto* Facility = PC->SingleBuilding();
	const bool Working = Facility && !Facility->Queue.Jobs.IsEmpty();
	YardPanels::Show(JobBar,Working);
	if (Working)
	{
		const auto& Queue = Facility->Queue;
		const double Left = Queue.Due-GetWorld()->GetTimeSeconds();
		const double Progress = FMath::Clamp(1.-Left/Queue.Jobs[0].Seconds,0.,1.);
		CastChecked<UCanvasPanelSlot>(JobBar->Slot)->SetSize({848*Progress,5});
	}
	if (PC->HasBuilder()) State = PC->SelectedUnits[0]->Build->Status();
	if (!PC->Active->bSanta)
	{
		if (const auto* Part = PC->SingleBuilding(); Part && (Part->bSealed || !Part->Queue.Jobs.IsEmpty()))
		{
			State = (Part->bSealed || Part->bBlocked) ? Part->ExitStatus() :
				FText::Format(LOCTEXT("Due","Готовность через {0} с"),
					FMath::Max(0,FMath::CeilToInt(Part->Queue.Due-GetWorld()->GetTimeSeconds())));
		}
		if (PC->SelectedUnits.Num()==1 && PC->SelectedUnits[0].IsValid())
		{
			auto* Unit = PC->SelectedUnits[0].Get();
			if (Unit->bNoPath) State = LOCTEXT("Path","Нет пути");
			else if (Unit->bWaitingMetal) State = LOCTEXT("WaitMetal","Ждёт металл");
			else if (Unit->ChopAt) State = LOCTEXT("Chop","Рубит дерево");
			else if (Unit->Source.IsValid() && !Unit->HasLoad()) State = LOCTEXT("Gather","Идёт за ресурсом");
			if (Unit->HasLoad()) State = FText::Format(LOCTEXT("Load","{0}    {1}    {2}д {3}м"),State,
				Unit->Delivery.IsValid() ? LOCTEXT("Delivery","Доставка") : LOCTEXT("Carry","Груз"),Unit->Wood,Unit->Metal);
			if (State.IsEmpty()) State = Unit->bHolding ? LOCTEXT("Held","Держит позицию") :
				Unit->Combat->IsAttacking() ? LOCTEXT("Attacking","Атакует") :
				Unit->IsRouting() ? LOCTEXT("Move","В пути") : LOCTEXT("Idle","Ждёт приказа");
		}
	}
	if (PC->HasBuilder() && IsYardBuilding(PC->Tool))
	{
		const auto& Estimate = PC->SelectedUnits[0]->Build->Estimate();
		State = Estimate.IsEmpty() ? FText::Format(LOCTEXT("OneCost","{0}   {1}"),
			YardBuild::Name(PC->Tool),Mode->Cost(PC->Tool).Label()) : Estimate;
	}
	if (PC->Active->bSanta)
	{
		auto* Target = PC->Active->Combat->Target();
		Cooldowns();
		const double Left = Mode->Hero.HealReady - GetWorld()->GetTimeSeconds();
		DoseValue->SetText(FText::Format(LOCTEXT("Potion","F  ·  {0}   {1}"),Mode->Hero.Count(),
			Left > 0 ? FText::Format(LOCTEXT("Sec","{0} с"),FMath::CeilToInt(Left)) : FText::GetEmpty()));
		if (auto* Unit = Cast<AYardCharacter>(Target); Unit && Unit->Health>0)
		{
			State = FText::Format(LOCTEXT("Enemy","{0}   {1}/{2}"),Unit->Settlement!=INDEX_NONE ? Unit->CitizenName : Unit->bHostile ?
				(Unit->bMelee ? LOCTEXT("GuardCity","Страж") : LOCTEXT("Archer","Стрелок")) :
				Unit == Mode->Survivor ? LOCTEXT("Chief","Главный житель") :
				Unit->bWorker ? LOCTEXT("Worker","Рабочий") : LOCTEXT("Guard","Солдат"),Unit->Health,Unit->MaxHealth);
		}
		if (auto* Building = Cast<AYardStructure>(Target); Building && Building->Health>0)
		{
			State = FText::Format(LOCTEXT("Part","{0}   {1}/{2}"),
				Building->Kind == EYardKind::Festival ? LOCTEXT("Fest","Праздничная башня") :
				Building->Kind == EYardKind::Speaker ? LOCTEXT("Speaker","Громкоговоритель") :
				YardBuild::Name(Building->Kind),Building->Health,Building->MaxHealth);
		}
		ArenaInfo->SetText(Mode->bArena ? FText::Format(LOCTEXT("Wave","Волна {0}/2   Врагов {1}   Время {2} с"),
			 Mode->WaveNumber,Mode->Wave.Num(),FMath::CeilToInt(Mode->Run.FinishAt-GetWorld()->GetTimeSeconds())) :
			FText::Format(LOCTEXT("Arena","Жёлтая стрелка   Арена · 2 волны за {0} с · {1} зол. и молот{2}"),Mode->Progression.ArenaSeconds,
				4*Mode->Hero.Settings.KillGold,Mode->Hero.bArenaWon ? FText::GetEmpty() :
				FText::Format(LOCTEXT("First"," · впервые ещё {0} зол. и {1} опыта"),Mode->Hero.Settings.FirstGold,Mode->Hero.Settings.FirstXP)));
	}
	else if (Mode->IsWaitingForPlace())
	{
		State = FText::Format(LOCTEXT("Return","Клаус ждёт свободного места   {0}"),State);
	}
	else if (Mode->Run.RespawnAt)
	{
		State = FText::Format(LOCTEXT("Revive","Тотем · ПКМ   Клаус вернётся через {0} с   {1}"),
			FMath::CeilToInt(Mode->Run.RespawnAt-GetWorld()->GetTimeSeconds()),State);
	}
	if (Mode->ActivationEnd)
	{
		State = FText::Format(LOCTEXT("Count","Выход через {0} с   {1}"),
			FMath::CeilToInt(Mode->ActivationEnd-GetWorld()->GetTimeSeconds()),State);
	}
	if (Mode->bFinished)
	{
		Selection->SetText(FText::GetEmpty());
		Hint->SetText(LOCTEXT("ResetHint","Для новой игры нажмите «Сброс двора»"));
		State = FText::GetEmpty();
	}
	TargetInfo->SetText(State);
	Status->SetText(State);
	YardPanels::Show(Status,!State.IsEmpty());
}

#undef LOCTEXT_NAMESPACE
