#include "YardHUD.h"
#include "YardController.h"
#include "YardMode.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardTheme.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"

#define LOCTEXT_NAMESPACE "YardItems"

namespace YardItems
{
	using I = EYardItem;
	using A = EYardArt;
	constexpr int Cell = 60;
	constexpr int Left = 61;
	constexpr int Top = 585;
	constexpr int Socket = 66;

	A Art(I Item) { return A(int(A::Heal)+int(Item)-1); }
	FText SlotName(int Index)
	{
		static const FText Names[] = {
			LOCTEXT("Weapon","Оружие"),LOCTEXT("CoatSlot","Одежда"),LOCTEXT("CharmSlot","Оберег"),
			LOCTEXT("HatSlot","Шапка"),LOCTEXT("GlovesSlot","Рукавицы"),LOCTEXT("BootsSlot","Сапоги"),
			LOCTEXT("BeltSlot","Пояс"),LOCTEXT("PantsSlot","Штаны"),LOCTEXT("Ring1","Кольцо I"),LOCTEXT("Ring2","Кольцо II")};
		return Names[Index];
	}
	FText Name(I Item)
	{
		static const FText Names[] = {
			LOCTEXT("Empty","Свободно"),LOCTEXT("Potion","Лечение"),LOCTEXT("Hammer","Молот"),
			LOCTEXT("Maul","Кувалда"),LOCTEXT("Coat","Куртка"),LOCTEXT("Fur","Тулуп"),
			LOCTEXT("Charm","Оберег метели"),LOCTEXT("Hat","Шапка с мехом"),LOCTEXT("Gloves","Рукавицы"),
			LOCTEXT("Boots","Сапоги следопыта"),LOCTEXT("Belt","Кожаный пояс"),LOCTEXT("Pants","Тёплые штаны"),
			LOCTEXT("Life","Кольцо жизни"),LOCTEXT("Heal","Кольцо знахаря")};
		return Names[int(Item)];
	}

	FText Effect(I Item,const FYardHeroSettings& S)
	{
		switch (Item)
		{
		case I::Heal: return FText::Format(LOCTEXT("HealValue","+{0} здоровья"),S.HealHealth);
		case I::Gloves: return FText::Format(LOCTEXT("Strike","+{0} урона по персонажу"),S.GlovesDamage);
		case I::Boots: return FText::Format(LOCTEXT("Speed","+{0}% скорости ходьбы"),S.BootsPercent);
		case I::Belt:
		case I::HealRing: return FText::Format(LOCTEXT("Recovery","+{0} к лечению"),Item==I::Belt ? S.BeltHeal : S.HealRingHeal);
		case I::Charm: return FText::Format(LOCTEXT("Dash","−{0}% времени отката рывка"),S.CharmPercent);
		case I::Hammer:
		case I::Maul: return FText::Format(LOCTEXT("Power","+{0} урона постройкам"),Item==I::Hammer ? S.HammerDamage : S.MaulDamage);
		case I::Empty: return FText::GetEmpty();
		default:
			return FText::Format(LOCTEXT("Max","+{0} к пределу здоровья"), Item==I::Coat ? S.CoatHealth :
				Item==I::Fur ? S.FurHealth : Item==I::Hat ? S.HatHealth : Item==I::Pants ? S.PantsHealth : S.LifeRingHealth);
		}
	}

	FVector2D Position(int Index)
	{
		if (Index<60) return FVector2D(Left+Cell*(Index%10),Top+Cell*(Index/10));
		static const int Order[] = {2,1,6,0,3,9,7,8,4,5};
		const int Place = Order[Index-60];
		return {Place<5 ? 48. : 607., 100.+(Place%5)*96.};
	}
}

void UYardHUD::MakeBag()
{
	using namespace YardTheme;
	using namespace YardItems;
	BagBoard = Canvas(Modal,379,51,1162,973);
	Inventory = BagBoard;
	Frame(BagBoard,0,0,1162,973);
	TextAt(BagBoard,NAME_None,44,21,690,55,26,Gold)->SetText(LOCTEXT("Bag","СНАРЯЖЕНИЕ"));
	Frame(BagBoard,179,73,362,487);
	Figure = Box(BagBoard,180,74,360,485,FLinearColor::White);
	for (int Index=0; Index<70; ++Index)
	{
		const auto At = Position(Index);
		const bool Bag = Index<60;
		const int Size = Bag ? Cell : Socket;
		Box(BagBoard,At.X,At.Y,Size-1,Size-1,Bag ? Steel : Brass);
		Box(BagBoard,At.X+2,At.Y+2,Size-5,Size-5,SlateBlue);
		auto* B = ActionAt(BagBoard,*FString::Printf(TEXT("%s%d"),Bag ? TEXT("Cell") : TEXT("Slot"),Bag ? Index : Index-60),
			A::Bag,At.X,At.Y,Size-1,[]{});
		B->SetRenderOpacity(.001f);
		Cells.Add(B);
		if (!Bag)
		{
			TextAt(BagBoard,NAME_None,At.X-25,At.Y-24,116,24,13,Gold,true)->SetText(SlotName(Index-60));
			Sockets.Add(Box(BagBoard,At.X+5,At.Y+5,Size-11,Size-11,FLinearColor::White));
		}
	}
	for (int Index=0; Index<60; ++Index)
	{
		Edges.Add(Box(BagBoard,0,0,Cell,Cell,Brass));
		Pads.Add(Box(BagBoard,0,0,Cell,Cell,FLinearColor(.006f,.017f,.039f)));
		Items.Add(Box(BagBoard,0,0,Cell,Cell,FLinearColor::White));
	}
	for (int Index=0; Index<70; ++Index)
	{
		const auto At = Position(Index);
		const int Size = Index<60 ? Cell : Socket;
		Targets.Add(Box(BagBoard,At.X,At.Y,Size-1,Size-1,Aqua));
	}
	Frame(BagBoard,728,77,394,300);
	Attributes = TextAt(BagBoard,NAME_None,749,99,355,260,17,Snow);
	Frame(BagBoard,728,397,394,347);
	DetailTitle = TextAt(BagBoard,NAME_None,749,416,350,45,20,Gold);
	Detail = TextAt(BagBoard,NAME_None,749,469,354,72,16,YardTheme::Ice);
	Compare = TextAt(BagBoard,NAME_None,749,554,354,75,15,Snow);
	Delta = TextAt(BagBoard,NAME_None,749,638,354,87,15,Aqua);
	for (auto* L : {Detail,Compare,Delta}) L->SetAutoWrapText(true);
	TextAt(BagBoard,NAME_None,731,760,398,91,14,YardTheme::Ice)->SetText(
		LOCTEXT("Help","ЛКМ    Перенести или выбрать\nПКМ    Надеть, снять или выпить\nEsc      Отменить перенос"));
	auto* Sort = ActionAt(BagBoard,"Sort",A::Sort,731,866,75,[this]{ Mode->SortBag(); });
	Sort->SetToolTipText(LOCTEXT("SortTip","Сначала крупные предметы"));
	TextAt(BagBoard,NAME_None,820,887,291,39,18,Gold)->SetText(LOCTEXT("Sort","Упорядочить"));
	auto* Shop = Canvas(Modal,335,54,1250,970);
	Goods = Shop;
	Frame(Shop,0,0,1250,970);
	TextAt(Shop,NAME_None,42,19,900,60,27,Gold)->SetText(LOCTEXT("Shop","ЛАВКА  /  ЗИМНИЙ РЫНОК"));
	Wallet = TextAt(Shop,NAME_None,868,26,260,50,21,Gold);
	for (int N=1; N<=13; ++N)
	{
		const auto Item = I(N);
		const int X = 43+((N-1)%2)*598, Y = 100+((N-1)/2)*119;
		Frame(Shop,X,Y,564,107);
		auto* Buy = ActionAt(Shop,*FString::Printf(TEXT("Buy%d"),N),Art(Item),X+11,Y+11,85,[this,Item]{ Mode->Buy(Item); });
		Products.Add(Buy);
		Buy->SetToolTipText(LOCTEXT("Buy","Купить один предмет"));
		TextAt(Shop,NAME_None,X+115,Y+13,328,40,19,Snow)->SetText(Name(Item));
		TextAt(Shop,NAME_None,X+115,Y+56,420,39,15,YardTheme::Ice)->SetText(Effect(Item,Mode->Hero.Settings));
		Icon(Shop,A::Gold,X+460,Y+14,36,36);
		TextAt(Shop,NAME_None,X+507,Y+15,54,36,19,Gold)->SetText(FText::AsNumber(Mode->Hero.Price(Item)));
	}
	TextAt(Shop,NAME_None,681,856,480,60,17,YardTheme::Ice)->SetText(LOCTEXT("BuyHint","Нажмите значок для покупки"));
	CloseModal = ActionAt(Modal,"Close",A::Stop,1454,64,61,[this]{ PC->Open(EYardScreen::None); });
	CloseModal->SetToolTipText(LOCTEXT("Close","Esc   Закрыть"));
}

void UYardHUD::UpdateInventory()
{
	const bool Open = PC->Active->bSanta && !Mode->bFinished && PC->Menu!=EYardScreen::None;
	const bool Bag = Open && PC->Menu==EYardScreen::Bag;
	const bool Shop = Open && PC->Menu==EYardScreen::Shop;
	if (PC->Menu!=LastMenu || (!Open && Gesture.Source>=0))
	{
		CancelTransfer();
		LastMenu = PC->Menu;
		CastChecked<UCanvasPanelSlot>(CloseModal->Slot)->SetPosition({Bag ? 1454. : 1498.,64.});
	}
	Bar->SetVisibility(!Open && !Mode->bFinished && PC->Active->bSanta ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Modal->SetVisibility(Open ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Inventory->SetVisibility(Bag ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Goods->SetVisibility(Shop ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Preview.Sync(*Figure,*Mode->Santa,Mode->Hero,Bag);
	UpdateSkills();
	if (Shop)
	{
		for (int Index=0;Index<Products.Num();++Index)
			Style(Products[Index],YardItems::Art(EYardItem(Index+1)),Mode->Hero.Gold>=Mode->Hero.Price(EYardItem(Index+1)));
		Wallet->SetText(FText::Format(LOCTEXT("Wallet","Золото   {0}"),Mode->Hero.Gold));
	}
	if (Bag) UpdateBag();
}

void UYardHUD::UpdateBag()
{
	using namespace YardItems;
	const auto& H = Mode->Hero;
	if (SelectedItem.Revision!=H.Revision) SelectedItem = {};
	if (Gesture.Source>=0 && Gesture.Revision!=H.Revision) CancelTransfer();
	for (int N=0; N<60; ++N)
	{
		const auto Kind = H.Bag[N];
		auto* Image = Items[N];
		int Inset = 0;
		for (auto* Layer : {Edges[N],Pads[N],Image})
		{
			Layer->SetVisibility(Kind==I::Empty ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
			if (Kind==I::Empty) continue;
			const FIntPoint CellsSize = H.Size(Kind);
			auto* Area = CastChecked<UCanvasPanelSlot>(Layer->Slot);
			Area->SetPosition(Position(N)+FVector2D(Inset));
			Area->SetSize(FVector2D(CellsSize.X*Cell,CellsSize.Y*Cell)-FVector2D(1+2*Inset));
			Inset+=2;
		}
		if (Kind!=I::Empty) Image->SetBrush(Sprite(Art(Kind)));
	}
	for (int N=0; N<10; ++N)
	{
		const auto Kind = H.Worn[N];
		Sockets[N]->SetVisibility(Kind==I::Empty ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		if (Kind!=I::Empty) Sockets[N]->SetBrush(Sprite(Art(Kind)));
	}
	Attributes->SetText(FText::Format(LOCTEXT("Stats","КЛАУС      /      Ур. {0}\nЗолото   {1}\nЗдоровье   {2} / {3}\nСкорость   {4} см/с\nУрон постройкам   +{5}\nУрон персонажам   +{6}\nЛечение   {7}\nСокращение отката   {8}%"),
		H.Level(),H.Gold,Mode->Santa->Health,Mode->Santa->MaxHealth,Mode->Santa->Combat->WalkSpeed(H),
		H.Power(),H.StrikeBonus(),H.Healing(),FMath::RoundToInt(100*(1-H.DashFactor()))));
	HoverItem(FVector2D(-1,-1));
}

void UYardHUD::InspectItem(int32 Index)
{
	using namespace YardItems;
	const auto& H = Mode->Hero;
	const auto Kind = H.ItemAt(Index);
	DetailTitle->SetText(Kind==I::Empty ? LOCTEXT("Select","Сравнение") : Name(Kind));
	Detail->SetText(Kind==I::Empty ? LOCTEXT("Hover","Наведите на предмет") :
		FText::Format(LOCTEXT("Size","{0} × {1}   ·   {2}"),H.Size(Kind).X,H.Size(Kind).Y,Effect(Kind,H.Settings)));
	Compare->SetText(FText::GetEmpty());
	Delta->SetText(FText::GetEmpty());
	Delta->SetColorAndOpacity(YardTheme::Aqua);
	if (Kind==I::Empty || Kind==I::Heal) return;
	auto CompareSlot = [&](int Place)
	{
		const int Worn = Place+60;
		auto After = H;
		const bool Removing = Worn==Index;
		After.Worn[Place] = Removing ? I::Empty : Kind;
		const auto Change = [&](double Value) { return FText::Format(LOCTEXT("Change","{0}{1}"),Value>0 ? LOCTEXT("Plus","+") : FText::GetEmpty(),Value); };
		const auto* Combat = Mode->Santa->Combat.Get();
		const FText EffectDelta = Place==0 ? FText::Format(LOCTEXT("AttackDelta","По зданиям  {0}"),Change(After.Power()-H.Power())) :
			Place==2 ? FText::Format(LOCTEXT("DelayDelta","Откат  {0}%"),Change(FMath::RoundToInt(100*(After.DashFactor()-H.DashFactor())))) :
			Place==4 ? FText::Format(LOCTEXT("HitDelta","По персонажам  {0}"),Change(After.StrikeBonus()-H.StrikeBonus())) :
			Place==5 ? FText::Format(LOCTEXT("WalkDelta","Скорость  {0} см/с"),Change(Combat->WalkSpeed(After)-Combat->WalkSpeed(H))) :
			(Place==6 || Place>=8) ? FText::Format(LOCTEXT("PairDelta","Здоровье {0}   Лечение {1}"),
				Change(After.Vitality()-H.Vitality()),Change(After.Healing()-H.Healing())) :
			FText::Format(LOCTEXT("HealthDelta","Здоровье  {0}"),Change(After.Vitality()-H.Vitality()));
		return FText::Format(LOCTEXT("CompareSlot","{0}  ·  {1}\n{2}"),SlotName(Place),Name(H.Worn[Place]),EffectDelta);
	};
	int SlotIndex = Index>=60 ? Index-60 : H.Slot(Kind);
	if (SlotIndex==8 && Index<60)
	{
		if (HoverSocket>=8) SlotIndex=HoverSocket;
		else Delta->SetText(CompareSlot(9));
	}
	Compare->SetText(CompareSlot(SlotIndex));
}

bool UYardHUD::CancelTransfer()
{
	const bool WasCaptured = Gesture.Source>=0;
	const bool Tree = PC->Menu==EYardScreen::Skills && Gesture.Source>=0;
	Gesture = {};
	SelectedItem = {};
	if (Ghost) Ghost->SetVisibility(ESlateVisibility::Collapsed);
	for (auto* Area : Targets) Area->SetVisibility(ESlateVisibility::Collapsed);
	if (Tree) UpdateSkills();
	return WasCaptured;
}

int32 UYardHUD::ItemHit(FVector2D Point) const
{
	for (int32 Index = 0; Index<Cells.Num(); ++Index)
		if (Cells[Index]->GetCachedGeometry().IsUnderLocation(Point)) return Index;
	return INDEX_NONE;
}

int32 UYardHUD::Destination(int32 Index) const
{
	if (Index<0 || Index>=60 || !Gesture.bDragging) return Index;
	const int X = Index%10-int(Gesture.Offset.X/YardItems::Cell);
	const int Y = Index/10-int(Gesture.Offset.Y/YardItems::Cell);
	return X>=0 && Y>=0 ? X+Y*10 : INDEX_NONE;
}

void UYardHUD::HoverItem(FVector2D Point)
{
	using namespace YardItems;
	const auto& H = Mode->Hero;
	const int Hit = ItemHit(Point);
	const int From = Gesture.bDragging ? Gesture.Source : SelectedItem.Source;
	const int To = Destination(Hit);
	HoverSocket = Hit>=60 ? Hit-60 : INDEX_NONE;
	InspectItem(From>=0 ? From : H.Origin(Hit));
	for (auto* Area : Targets) Area->SetVisibility(ESlateVisibility::Collapsed);
	const auto Highlight = [&](int At,FLinearColor Color)
	{
		auto* Area = Targets[At];
		Area->SetVisibility(ESlateVisibility::HitTestInvisible);
		Area->SetColorAndOpacity(Color);
	};
	if (From<0) return;
	const auto Kind = H.ItemAt(From);
	const auto Extent = H.Size(Kind);
	for (int N=0; N<10; ++N)
		if (H.FitsSlot(Kind,N)) Highlight(60+N,FLinearColor(.07f,.8f,.55f,.29f));
	for (int Y=0;Y<(From>=60 ? 1 : Extent.Y);++Y)
		for (int X=0;X<(From>=60 ? 1 : Extent.X);++X)
			Highlight(From+Y*10+X,FLinearColor(1,.63f,.08f,.37f));
	if (Hit<0 || To==From) return;
	const bool Allowed = To>=0 && H.CanTransfer(From,To);
	const FLinearColor Color = Allowed ? FLinearColor(.04f,1,.48f,.44f) : FLinearColor(1,.06f,.04f,.5f);
	if (To>=60 || To<0) Highlight(Hit,Color);
	else
		for (int Y=0;Y<Extent.Y && Y+To/10<6;++Y)
			for (int X=0;X<Extent.X && X+To%10<10;++X)
				Highlight(To+Y*10+X,Color);
	Delta->SetColorAndOpacity(Allowed ? YardTheme::Aqua : YardTheme::Coral);
	Delta->SetText(Allowed ? LOCTEXT("Valid","+  Можно поместить") : LOCTEXT("Invalid","×  Не подходит"));
}

void UYardHUD::ItemDown(FVector2D Point,int32 Index,bool bRight)
{
	using namespace YardItems;
	auto& H = Mode->Hero;
	const int Source = H.Origin(Index);
	Gesture = {};
	if (bRight)
	{
		SelectedItem = {};
		if (Source>=0) Mode->MoveItem(Source,INDEX_NONE,H.IdAt(Source),H.Revision);
		return;
	}
	if (SelectedItem.Source>=0)
	{
		const auto Previous = SelectedItem;
		SelectedItem = {};
		if (Index!=Previous.Source)
			Mode->MoveItem(Previous.Source,Index,Previous.Id,Previous.Revision);
		HoverItem(Point);
		return;
	}
	if (Source<0) return;
	Gesture.Source = Source;
	Gesture.Revision = H.Revision;
	Gesture.Id = H.IdAt(Source);
	Gesture.Start = Point;
	Gesture.Offset = Cells[Index]->GetCachedGeometry().AbsoluteToLocal(Point);
	if (Source<60) Gesture.Offset += Position(Index)-Position(Source);
	else Gesture.Offset *= double(Cell)/Socket;
}

void UYardHUD::ItemUp(FVector2D Point)
{
	if (Gesture.Source<0) return;
	if (Gesture.bDragging)
	{
		const int To = Destination(ItemHit(Point));
		const auto Move = Gesture;
		CancelTransfer();
		if (To>=0 && To!=Move.Source)
			Mode->MoveItem(Move.Source,To,Move.Id,Move.Revision);
	}
	else if (Mode->Hero.Origin(ItemHit(Point))==Gesture.Source)
	{
		SelectedItem = Gesture;
	}
	Gesture = {};
	HoverItem(Point);
}

bool UYardHUD::TransferDown(const FPointerEvent& Event)
{
	const bool Skills = PC->Menu==EYardScreen::Skills;
	if ((!Skills && PC->Menu!=EYardScreen::Bag) || Mode->bFinished) return false;
	const auto Button = Event.GetEffectingButton();
	if (Button!=EKeys::RightMouseButton && Button!=EKeys::LeftMouseButton) return false;
	if (Gesture.Source>=0)
	{
		if (Button==EKeys::RightMouseButton) CancelTransfer();
		return true;
	}
	const FVector2D Point = Event.GetScreenSpacePosition();
	const int Index = Skills ? SkillHit(Point) : ItemHit(Point);
	if (Index<0)
	{
		CancelTransfer();
		return false;
	}
	if (Skills)
	{
		if (Button==EKeys::LeftMouseButton) SkillDown(Point,Index);
	}
	else ItemDown(Point,Index,Button==EKeys::RightMouseButton);
	return true;
}

FReply UYardHUD::NativeOnMouseMove(const FGeometry& Geometry,const FPointerEvent& Event)
{
	if (TrackingMap())
	{
		if (Event.GetUserIndex()==MapUser && CheckMapDrag())
		{
			ReceiveMapPointer(Event);
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
			++ZoneMap.Samples;
#endif
		}
		return FReply::Handled();
	}
	using namespace YardItems;
	const FVector2D Point = Event.GetScreenSpacePosition();
	if (PC->Menu==EYardScreen::Skills && !Mode->bFinished)
	{
		SkillMove(Point,Geometry.AbsoluteToLocal(Point));
		return FReply::Handled();
	}
	if (PC->Menu!=EYardScreen::Bag || Mode->bFinished) return Super::NativeOnMouseMove(Geometry,Event);
	if (Gesture.Source>=0 && (Gesture.bDragging || FVector2D::Distance(Point,Gesture.Start)>=Mode->DragThreshold))
	{
		Gesture.bDragging = true;
		const auto Kind = Mode->Hero.ItemAt(Gesture.Source);
		const auto Size = FYardHero::Size(Kind);
		Ghost->SetVisibility(ESlateVisibility::HitTestInvisible);
		Ghost->SetBrush(Sprite(Art(Kind)));
		Ghost->SetRenderOpacity(.83f);
		auto* Area = CastChecked<UCanvasPanelSlot>(Ghost->Slot);
		Area->SetPosition(Geometry.AbsoluteToLocal(Point)-Gesture.Offset);
		Area->SetSize(FVector2D(Size.X*Cell,Size.Y*Cell));
	}
	HoverItem(Point);
	return Gesture.bDragging ? FReply::Handled() : Super::NativeOnMouseMove(Geometry,Event);
}

FReply UYardHUD::NativeOnMouseButtonUp(const FGeometry& Geometry,const FPointerEvent& Event)
{
	if (TrackingMap())
	{
		if (Event.GetEffectingButton()==EKeys::LeftMouseButton)
		{
			if (CheckMapDrag())
				ZoneMap.Aim(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()),Geometry.GetLocalSize(),*PC,*Mode,EYardMapInput::Release);
			EndMapDrag();
		}
		return FReply::Handled();
	}
	if (HasMouseCapture())
	{
		if (Event.GetEffectingButton()!=EKeys::LeftMouseButton || Mode->bFinished || !PC->HasGameFocus())
			CancelTransfer();
		else if (PC->Menu==EYardScreen::Bag) ItemUp(Event.GetScreenSpacePosition());
		else if (PC->Menu==EYardScreen::Skills) SkillUp(Event.GetScreenSpacePosition());
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(Geometry,Event);
}

void UYardHUD::NativeOnMouseCaptureLost(const FCaptureLostEvent& Event)
{
	EndMapDrag();
	if (Gesture.Source>=0) CancelTransfer();
	Super::NativeOnMouseCaptureLost(Event);
}

#undef LOCTEXT_NAMESPACE
