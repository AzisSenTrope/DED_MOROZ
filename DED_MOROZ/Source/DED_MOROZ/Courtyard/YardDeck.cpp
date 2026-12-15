#include "YardHUD.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "YardTheme.h"
#include "YardController.h"
#include "YardCharacter.h"
#include "YardMode.h"
#include "YardStructure.h"

#define LOCTEXT_NAMESPACE "YardDeck"

FSlateBrush UYardHUD::Sprite(EYardArt Kind) const
{
	const int Index = int(Kind);
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.SetResourceObject(Atlas);
	const FVector2f Start = (FVector2f(Index%8,Index/8)*128.f+FVector2f(.5f))/1024.f;
	Brush.SetUVRegion(FBox2f(Start,Start+FVector2f(127.f/1024)));
	return Brush;
}

void UYardHUD::Place(UCanvasPanel* Parent,UWidget* Child,int X,int Y,int W,int H)
{
	auto* SlotUI = Parent->AddChildToCanvas(Child);
	SlotUI->SetPosition({double(X),double(Y)});
	SlotUI->SetSize({double(W),double(H)});
}

UCanvasPanel* UYardHUD::Canvas(UCanvasPanel* Parent,int X,int Y,int W,int H,bool bBlock)
{
	auto* Panel = WidgetTree->ConstructWidget<UCanvasPanel>();
	Place(Parent,Panel,X,Y,W,H);
	Panel->SetVisibility(bBlock ? ESlateVisibility::Visible : ESlateVisibility::SelfHitTestInvisible);
	if (bBlock) Cards.Add(Panel);
	return Panel;
}

UImage* UYardHUD::Box(UCanvasPanel* Parent,int X,int Y,int W,int H,FLinearColor Color)
{
	auto* Image = WidgetTree->ConstructWidget<UImage>();
	Place(Parent,Image,X,Y,W,H);
	Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	Image->SetColorAndOpacity(Color);
	return Image;
}

UImage* UYardHUD::Icon(UCanvasPanel* Parent,EYardArt Art,int X,int Y,int W,int H)
{
	auto* Image = Box(Parent,X,Y,W,H,FLinearColor::White);
	Image->SetBrush(Sprite(Art));
	return Image;
}

void UYardHUD::Frame(UCanvasPanel* Parent,int X,int Y,int W,int H)
{
	using namespace YardTheme;
	Box(Parent,X-2,Y-2,W+4,H+6,FLinearColor(0,0,0,.60f));
	Box(Parent,X,Y,W,H,Steel);
	Box(Parent,X+2,Y+2,W-4,H-4,Ink);
	Box(Parent,X+3,Y+3,W-6,5,SlateBlue);
	for (int Offset : {0,W-28})
	{
		Box(Parent,X+Offset,Y,28,3,Gold);
		Box(Parent,X+Offset,Y+H-3,28,3,Brass);
	}
}

UTextBlock* UYardHUD::TextAt(UCanvasPanel* Parent,FName Id,int X,int Y,int W,int H,int Size,FLinearColor Color,bool bCenter)
{
	auto* T = Label(Id,Size);
	Place(Parent,T,X,Y,W,H);
	T->SetColorAndOpacity(Color);
	T->SetShadowOffset({1,2});
	T->SetShadowColorAndOpacity(FLinearColor(0,0,0,.92f));
	T->SetJustification(bCenter ? ETextJustify::Center : ETextJustify::Left);
	return T;
}

void UYardHUD::Style(UButton* Button,EYardArt Art,bool bAvailable,bool bChosen)
{
	FButtonStyle Skin;
	auto Base = Sprite(Art);
	auto Over = Base;
	auto Down = Base;
	Base.TintColor = !bAvailable ? FLinearColor(.24f,.26f,.31f) :
		bChosen ? FLinearColor(1.7f,1.35f,.45f) : FLinearColor::White;
	Over.TintColor = bAvailable ? FLinearColor(1.7f,1.65f,1.4f) : FLinearColor(.74f,.37f,.31f);
	Down.TintColor = FLinearColor(.48f,.73f,.68f);
	Skin.SetNormal(Base).SetHovered(Over).SetPressed(Down).SetDisabled(Base);
	Skin.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
	Button->SetStyle(Skin);
}

UYardButton* UYardHUD::ActionAt(UCanvasPanel* Parent,FName Id,EYardArt Art,int X,int Y,int Size,TFunction<void()> Action)
{
	auto* B = WidgetTree->ConstructWidget<UYardButton>(UYardButton::StaticClass(),Id);
	B->Action = MoveTemp(Action);
	B->OnClicked.AddDynamic(B,&UYardButton::Invoke);
	Place(Parent,B,X,Y,Size,Size);
	Style(B,Art);
	return B;
}

void UYardHUD::FillOrb(UImage* Image,EYardArt Type,float Fraction)
{
	auto Brush = Sprite(Type);
	const float Skip = (110-92*FMath::Clamp(Fraction,0.f,1.f))/128;
	FBox2f UV = Brush.GetUVRegion();
	UV.Min.Y = FMath::Lerp(UV.Min.Y,UV.Max.Y,Skip);
	Brush.SetUVRegion(UV);
	Image->SetBrush(Brush);
	auto* Area = CastChecked<UCanvasPanelSlot>(Image->Slot);
	const double X = Area->GetPosition().X;
	Area->SetPosition({X,12+180.*Skip});
	Area->SetSize({180,180.*(1-Skip)});
	Image->SetVisibility(Fraction>0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UYardHUD::MakeHeroDeck()
{
	using namespace YardTheme;
	using A = EYardArt;
	HeroDeck = Canvas(Layout,0,0,0,0);
	CastChecked<UCanvasPanelSlot>(HeroDeck->Slot)->SetAnchors(FAnchors(0,0,1,1));
	auto* Top = Canvas(HeroDeck,14,16,450,148,true);
	Frame(Top,0,0,450,148);
	Icon(Top,A::Santa,8,9,130,130);
	Box(Top,91,102,47,37,Brass);
	HeroRank = TextAt(Top,"HeroRank",92,100,45,38,21,Gold,true);
	HeroStats = TextAt(Top,NAME_None,153,13,297,69,16,Snow);
	auto* BagAction = ActionAt(Top,"Bag",A::Bag,155,78,59,[this]{ PC->ToggleBag(); });
	BagAction->SetToolTipText(LOCTEXT("Bag","I  ·  Сумка и снаряжение"));
	ActionAt(Top,"Skills",A::Skills,247,78,59,[this]{ PC->ToggleSkills(); })->SetToolTipText(LOCTEXT("Skills","T  ·  Дерево умений"));
	ActionAt(Top,"Shop",A::Store,340,78,59,[this]
	{
		if (Mode->CanShop()) PC->Open(EYardScreen::Shop);
		else Mode->Refuse(LOCTEXT("Closer","Подойдите к лавке"));
	})->SetToolTipText(LOCTEXT("Shop","Лавка"));
	TextAt(Top,NAME_None,214,105,24,28,15,Gold,true)->SetText(LOCTEXT("I","I"));
	TextAt(Top,NAME_None,306,105,24,28,15,Gold,true)->SetText(LOCTEXT("T","T"));
	// Рисуем карту в правом верхнем углу HUD при любом размере окна.
	auto* MapArea = Canvas(HeroDeck,-44-246,22,246,246,true);
	CastChecked<UCanvasPanelSlot>(MapArea->Slot)->SetAnchors(FAnchors(1,0));
	auto* Task = Canvas(HeroDeck,-14-396,285,396,347,true);
	CastChecked<UCanvasPanelSlot>(Task->Slot)->SetAnchors(FAnchors(1,0));
	Frame(Task,0,0,396,347);
	TextAt(Task,NAME_None,19,12,351,26,13,Gold)->SetText(LOCTEXT("Tasks","ЗАДАНИЯ И АРЕНА"));
	Objective = TextAt(Task,"Objective",19,43,360,60,15,Snow);
	Objective->SetAutoWrapText(true);
	ArenaInfo = TextAt(Task,NAME_None,19,105,360,70,13,YardTheme::Ice);
	ArenaInfo->SetAutoWrapText(true);
	Box(Task,18,181,360,2,Steel);
	TextAt(Task,NAME_None,19,188,353,33,13,Gold)->SetText(LOCTEXT("Places","ГОРОЖАНЕ    ·    по желанию"));
	for (int I=0; I<3; ++I)
	{
		auto& Row = SettlementRows[I];
		Row = TextAt(Task,*FString::Printf(TEXT("Settlement%d"),I),19,222+I*38,358,37,15,Snow);
	}
	TargetInfo = TextAt(HeroDeck,"TargetInfo",595,28,730,45,19,Snow,true);

	RewardFrame = Canvas(HeroDeck,14,174,450,58);
	Frame(RewardFrame,0,0,450,58);
	XPBonus = TextAt(RewardFrame,"XPBonus",6,10,438,44,17,Gold,true);

	auto* Bottom = Canvas(HeroDeck,322,876,1276,204,true);
	Bar = Bottom;
	Frame(Bottom,116,58,1044,136);
	for (int X : {0,1096}) Icon(Bottom,A::OrbEmpty,X,12,180,180);
	OrbHealth = Icon(Bottom,A::OrbHealth,0,12,180,180);
	OrbExperience = Icon(Bottom,A::OrbXP,1096,12,180,180);
	HealthValue = TextAt(Bottom,NAME_None,10,78,160,40,18,Snow,true);
	XPValue = TextAt(Bottom,"XPValue",1106,78,160,40,18,Snow,true);
	TextAt(Bottom,NAME_None,10,115,160,28,12,Snow,true)->SetText(LOCTEXT("HP","ЗДОРОВЬЕ"));
	TextAt(Bottom,NAME_None,1106,115,160,28,12,Snow,true)->SetText(LOCTEXT("Xp","ОПЫТ"));
	Icon(Bottom,A::Attack,194,71,78,78);
	TextAt(Bottom,"Attack",173,153,120,31,13,Gold,true)->SetText(LOCTEXT("Attack","ЛКМ"));
	Potion = ActionAt(Bottom,"Potion",A::Heal,1004,71,78,[this]{ PC->Heal(); });
	Potion->SetToolTipText(LOCTEXT("Heal","F  ·  Лечение"));
	DoseValue = TextAt(Bottom,NAME_None,984,150,118,32,14,Gold,true);
	for (int I=0; I<8; ++I)
	{
		const int X = 292+I*87;
		Box(Bottom,X-2,70,80,80,Steel);
		Box(Bottom,X,72,76,76,SlateBlue);
		SkillImages.Add(Icon(Bottom,A::Dash,X,72,76,76));
		Box(Bottom,X+21,118,34,30,FLinearColor(.004f,.01f,.025f,.95f));
		TextAt(Bottom,NAME_None,X,118,76,30,15,Snow,true)->SetText(
			FText::AsCultureInvariant(FString::Chr(TEXT("1234QWER")[I])));
		Keys.Add(TextAt(Bottom,*FString::Printf(TEXT("Key%d"),I),X-4,154,84,29,12,YardTheme::Ice,true));
	}
	Hotbar = Bottom;
}

void UYardHUD::RefreshDeck()
{
	HeroDeck->SetVisibility(PC->Active->bSanta && !Mode->bFinished && PC->Menu==EYardScreen::None ?
		ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (!PC->Active->bSanta) return;
	const auto& Hero = Mode->Hero;
	const int Level = Hero.Level();
	const int32 Total = Hero.CombatXP + Hero.BonusXP;
	RewardFrame->SetVisibility(Total ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Total)
	{
		XPBonus->SetText(Hero.BonusXP && Hero.CombatXP ?
			FText::Format(LOCTEXT("Combined","+{0} опыта    ·    Бой +{1}    Бонус +{2}"),Total,Hero.CombatXP,Hero.BonusXP) :
			FText::Format(Hero.BonusXP ? LOCTEXT("Bonus","Бонус    +{0} опыта") : LOCTEXT("Combat","Бой    +{0} опыта"),Total));
	}
	HeroRank->SetText(FText::AsNumber(Level));
	HeroStats->SetText(FText::Format(LOCTEXT("Stats","КЛАУС   ·   Ур. {0}\nЗолото  {1}    Очки  {2}"),Level,Hero.Gold,Hero.Points()));
	HealthValue->SetText(FText::Format(LOCTEXT("Health","{0} / {1}"),PC->Active->Health,PC->Active->MaxHealth));
	FillOrb(OrbHealth,EYardArt::OrbHealth,float(PC->Active->Health)/PC->Active->MaxHealth);
	const int Before = Level>1 ? Hero.Settings.Thresholds[Level-2] : 0;
	const int Progress = Hero.Experience-Before;
	const int Goal = Progress+Hero.Next();
	XPValue->SetText(Hero.Next() ? FText::Format(LOCTEXT("Progress","{0} / {1}"), Progress, Goal) : LOCTEXT("Max","МАКС."));
	FillOrb(OrbExperience,EYardArt::OrbXP,Hero.Next() ? float(Progress)/Goal : 1);
}

#undef LOCTEXT_NAMESPACE
