#include "YardHUD.h"
#include "TimerManager.h"
#include "YardController.h"
#include "YardMode.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardTheme.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"

#define LOCTEXT_NAMESPACE "YardSkillsUI"

namespace
{
	using S = EYardSkill;
	FText Key(int32 Index)
	{
		const TCHAR* Names[] = {TEXT("1"),TEXT("2"),TEXT("3"),TEXT("4"),TEXT("Q"),TEXT("W"),TEXT("E"),TEXT("R"),TEXT("I"),TEXT("II")};
		return FText::AsCultureInvariant(Names[Index]);
	}
	FText NameOf(S Node)
	{
		switch (Node)
		{
		case S::Empty: return LOCTEXT("Empty","—");
		case S::Dash: return LOCTEXT("Dash","Рывок");
		case S::Heavy: return LOCTEXT("Heavy","Тяжёлый удар");
		case S::Nova: return LOCTEXT("Nova","По площади");
		case S::Haste: return LOCTEXT("Haste","Скорость");
		case S::Ward: return LOCTEXT("Ward","Стойкость");
		case S::Siege: return LOCTEXT("Siege","Осада");
		default: return FText::Format(LOCTEXT("Test","Тест {0}"),uint8(Node)-6);
		}
	}
	using A = EYardArt;
	A SkillArt(int Id)
	{
		return Id>6 ? A(int(A::Test1)+Id-7) : A(int(A::Dash)+Id-1);
	}
	constexpr int Passive[] = {4,6,5};
}

void UYardHUD::BuildSkills()
{
	using namespace YardTheme;
	auto* Tree = Canvas(Modal,335,54,1250,970);
	SkillTree = Tree;
	Frame(Tree,0,0,1250,970);
	TextAt(Tree,NAME_None,44,21,530,55,26,Gold)->SetText(LOCTEXT("Tree","ДЕРЕВО УМЕНИЙ"));
	Caption = TextAt(Tree,"Caption",640,30,450,44,19,Snow,true);
	const FText Branches[] = {LOCTEXT("Chase","ПОГОНЯ"),LOCTEXT("Breach","ШТУРМ"),LOCTEXT("Control","КОНТРОЛЬ")};
	Nodes.SetNum(6);
	NodeEdges.SetNum(6);
	NodeLabels.SetNum(6);
	for (int Branch=0; Branch<3; ++Branch)
	{
		const int X = 154+250*Branch;
		Frame(Tree,X-115,92,230,525);
		TextAt(Tree,NAME_None,X-114,114,228,42,18,Gold,true)->SetText(Branches[Branch]);
		Links.Add(Box(Tree,X-3,310,6,130,Steel));
		Box(Tree,X-11,352,22,22,Brass)->SetRenderTransformAngle(45);
		Box(Tree,X-5,358,10,10,Gold)->SetRenderTransformAngle(45);
		for (int Id : {Branch+1,Passive[Branch]})
		{
			const int Y = Id>3 ? 397 : 160;
			const int N = Id-1;
			NodeEdges[N] = Box(Tree,X-56,Y,112,112,Steel);
			Box(Tree,X-52,Y+4,104,104,Ink);
			Nodes[N] = ActionAt(Tree,*FString::Printf(TEXT("Node%d"),Id),SkillArt(Id),X-50,Y+6,100,[]{});
			Box(Tree,X-99,Y+116,198,62,Ink);
			TextAt(Tree,NAME_None,X-115,Y+118,230,32,16,Snow,true)->SetText(NameOf(S(Id)));
			NodeLabels[N] = TextAt(Tree,NAME_None,X-115,Y+150,230,31,14,Aqua,true);
		}
	}
	Frame(Tree,799,92,411,525);
	SkillPicture = Icon(Tree,A::Dash,824,113,85,85);
	SkillTitle = TextAt(Tree,NAME_None,929,121,264,80,18,Gold);
	SkillText = TextAt(Tree,NAME_None,827,219,355,93,17,Snow);
	SkillText->SetAutoWrapText(true);
	Box(Tree,827,324,355,2,Steel);
	SkillConditions = TextAt(Tree,NAME_None,827,342,360,158,16,YardTheme::Ice);
	LearnButton = ActionAt(Tree,"Learn",A::Learn,830,513,76,[this]{ PC->Learn(CurrentNode); });
	LearnLabel = TextAt(Tree,NAME_None,925,531,264,70,16,Gold);
	TextAt(Tree,NAME_None,46,646,670,44,18,YardTheme::Ice)->SetText(LOCTEXT("Active","АКТИВНЫЕ УМЕНИЯ"));
	TextAt(Tree,NAME_None,960,646,280,44,18,Gold)->SetText(LOCTEXT("Passive","ПАССИВНЫЕ"));
	Box(Tree,938,651,2,172,Steel);
	for (int I=0; I<10; ++I)
	{
		const int X = 49+111*I+(I>=8 ? 35 : 0);
		SlotEdges.Add(Box(Tree,X,695,96,96,I>=8 ? Brass : Steel));
		Box(Tree,X+4,699,88,88,FLinearColor(.004f,.01f,.025f));
		SlotsUI.Add(ActionAt(Tree,*FString::Printf(TEXT("Bind%d"),I),A::Dash,X+5,700,86,[]{}));
		TargetMarks.Add(TextAt(Tree,NAME_None,X,715,96,70,29,Snow,true));
		TextAt(Tree,NAME_None,X,795,96,40,17,Gold,true)->SetText(Key(I));
	}
	Box(Tree,41,847,1168,2,Steel);
	TextAt(Tree,NAME_None,44,870,1162,87,16,Snow,true)->SetText(LOCTEXT("Hint",
		"ЛКМ    Перетащите умение на место или выберите узел и нажмите на место\n"
		"Снять    Нажмите на место без выбора узла     ·     Esc    Отменить перенос"));
}

void UYardHUD::ShowNode(int32 Id)
{
	using namespace YardTheme;
	const auto& Hero = Mode->Hero;
	const auto& Balance = Hero.Settings;
	const auto& Combat = *Mode->Santa->Combat;
	const FText Rules[] = {
		FText::Format(LOCTEXT("D","Рывок к курсору на {0} см."),Combat.DashDistance),
		FText::Format(LOCTEXT("H","Удар по зданию под курсором. Урон +{0}."),Balance.HeavyDamage),
		FText::Format(LOCTEXT("N","Удар по противникам в радиусе {0} см."),Combat.NovaRadius),
		FText::Format(LOCTEXT("A","После рывка +{0}% скорости на {1} с."),Balance.HastePercent,Balance.SprintSeconds),
		FText::Format(LOCTEXT("B","Длительность замедления от башни −{0}%."),Balance.WardPercent),
		FText::Format(LOCTEXT("C","По зданиям +{0} к урону обычного и тяжёлого ударов."),Balance.SiegeDamage)};
	const int Visible = Id ? Id : 1;
	const S Node = S(Visible);
	const bool Learned = Hero.Learned.Contains(Node);
	const bool CanLearn = Hero.CanLearn(Node);
	SkillPicture->SetBrush(Sprite(SkillArt(Visible)));
	SkillTitle->SetText(FText::Format(LOCTEXT("Title","{0}\n{1}"),NameOf(Node),
		Visible>3 ? LOCTEXT("PassiveType","Пассивное") : LOCTEXT("ActiveType","Активное")));
	SkillText->SetText(Rules[Visible-1]);
	const S Parent = Node==S::Siege ? S::Heavy : Node==S::Ward ? S::Nova : S::Dash;
	const int Level = Visible==1 ? 1 : Visible<=3 ? 2 : 3;
	const auto Check = [](bool Met) { return Met ? LOCTEXT("Plus","+") : LOCTEXT("Cross","×"); };
	FText Requirements = FText::Format(LOCTEXT("Level","{0}   Уровень {1}"),Check(Hero.Level()>=Level),Level);
	if (Visible>3)
		Requirements = FText::Format(LOCTEXT("Parent","{0}\n{1}   Изучить «{2}»"),Requirements,Check(Hero.Learned.Contains(Parent)),NameOf(Parent));
	if (Node==S::Siege)
		Requirements = FText::Format(LOCTEXT("Arena","{0}\n{1}   Победа на арене"),Requirements,Check(Hero.bArenaWon));
	if (!Learned)
		Requirements = FText::Format(LOCTEXT("Cost","{0}\n{1}   Нужно 1 очко"),Requirements,Check(Hero.Points()>0));
	SkillConditions->SetText(Requirements);
	SkillConditions->SetColorAndOpacity(Learned || CanLearn ? Aqua : Coral);
	Style(LearnButton,Learned || CanLearn ? A::Learn : A::Lock,CanLearn && CurrentNode==Visible);
	LearnLabel->SetText(!CurrentNode || CurrentNode!=Visible ? LOCTEXT("Choose","Выберите узел") :
		Learned ? LOCTEXT("Known","Уже изучено") : CanLearn ? LOCTEXT("Study","Изучить  ·  1 очко") : LOCTEXT("Locked","Недоступно"));
}

void UYardHUD::UpdateSkills()
{
	using namespace YardTheme;
	const bool Open = PC->Menu==EYardScreen::Skills && !Mode->bFinished && PC->Active->bSanta;
	SkillTree->SetVisibility(Open ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Hotbar->SetVisibility(Bar->GetVisibility());
	if (!Open)
	{
		CurrentNode = HoverNode = 0;
		return;
	}
	const auto& Hero = Mode->Hero;
	Caption->SetText(FText::Format(LOCTEXT("Info","Уровень   {0}     /     Очки   {1}"),Hero.Level(),Hero.Points()));
	for (int I=0;I<3;++I) Links[I]->SetColorAndOpacity(Hero.Learned.Contains(S(I+1)) ? Gold : Steel);
	for (int I=0;I<6;++I)
	{
		const auto Node = S(I+1);
		const bool Known = Hero.Learned.Contains(Node);
		const bool Available = Hero.CanLearn(Node);
		const bool Chosen = I+1==CurrentNode;
		Style(Nodes[I],SkillArt(I+1),Known || Available,Chosen);
		NodeEdges[I]->SetColorAndOpacity(Chosen ? Gold : Known ? Aqua : Available ? Brass : Steel);
		auto* State = NodeLabels[I];
		State->SetColorAndOpacity(Known ? Aqua : Available ? Gold : YardTheme::Ice);
		State->SetText(Known ? LOCTEXT("Studied","Изучено") : Available ? LOCTEXT("Available","Доступно") : LOCTEXT("Unavailable","Закрыто"));
		for (int J=0;J<10;++J)
			if (Hero.Bar[J]==Node) State->SetText(FText::Format(LOCTEXT("Assigned","Назначено   {0}"),Key(J)));
	}
	for (int I=0;I<10;++I)
	{
		const int Id = int(Hero.Bar[I]);
		if (Id) Style(SlotsUI[I],SkillArt(Id));
		SlotsUI[I]->SetRenderOpacity(Id ? 1.f : .001f);
		SlotEdges[I]->SetColorAndOpacity(I>=8 ? Brass : Steel);
		TargetMarks[I]->SetText(FText::GetEmpty());
	}
	ShowNode(HoverNode ? HoverNode : CurrentNode);
}

int32 UYardHUD::SkillHit(FVector2D Point) const
{
	for (int I=0;I<Nodes.Num();++I)
		if (Nodes[I]->GetCachedGeometry().IsUnderLocation(Point)) return I;
	for (int I=0;I<SlotsUI.Num();++I)
		if (SlotsUI[I]->GetCachedGeometry().IsUnderLocation(Point)) return I+6;
	return INDEX_NONE;
}

void UYardHUD::SkillDown(FVector2D Point,int32 Index)
{
	Gesture = {};
	Gesture.Source = Index;
	Gesture.Id = Index<6 ? Index+1 : int(Mode->Hero.Bar[Index-6]);
	Gesture.Start = Point;
}

void UYardHUD::SkillMove(FVector2D Point,FVector2D Local)
{
	using namespace YardTheme;
	const auto& Hero = Mode->Hero;
	const int Hit = SkillHit(Point);
	if (Gesture.Source>=0 && (Gesture.bDragging || FVector2D::Distance(Point,Gesture.Start)>=Mode->DragThreshold))
	{
		const S Node = S(Gesture.Id);
		if (!Hero.Learned.Contains(Node))
		{
			if (Gesture.Id>=1 && Gesture.Id<=6) ShowNode(Gesture.Id);
			return;
		}
		Gesture.bDragging = true;
		Ghost->SetVisibility(ESlateVisibility::HitTestInvisible);
		Ghost->SetBrush(Sprite(SkillArt(Gesture.Id)));
		Ghost->SetRenderOpacity(.79f);
		auto* Area = CastChecked<UCanvasPanelSlot>(Ghost->Slot);
		Area->SetPosition(Local-FVector2D(38));
		Area->SetSize(FVector2D(76));
		for (int I=0;I<10;++I)
		{
			const bool Allowed = Hero.CanAssign(Node,I);
			SlotEdges[I]->SetColorAndOpacity(Allowed ? Hit==I+6 ? Gold : Aqua : Coral);
			TargetMarks[I]->SetText(Allowed ? LOCTEXT("Plus","+") : LOCTEXT("Cross","×"));
		}
		return;
	}
	const int Id = Hit<0 ? 0 : Hit<6 ? Hit+1 : int(Hero.Bar[Hit-6]);
	const int Hover = Id<=6 ? Id : 0;
	if (Hover!=HoverNode)
	{
		HoverNode = Hover;
		ShowNode(Hover ? Hover : CurrentNode);
	}
}

void UYardHUD::SkillUp(FVector2D Point)
{
	if (Gesture.Source<0) return;
	const auto Move = Gesture;
	const int Hit = SkillHit(Point);
	CancelTransfer();
	if (Move.bDragging)
	{
		if (Hit>=6 && (Move.Source<6 || int(Mode->Hero.Bar[Move.Source-6])==Move.Id))
			PC->Assign(Move.Id,Hit-6);
	}
	else if (Hit==Move.Source)
	{
		if (Hit<6)
		{
			CurrentNode = CurrentNode==Hit+1 ? 0 : Hit+1;
			HoverNode = 0;
			UpdateSkills();
		}
		else PC->Assign(CurrentNode,Hit-6);
	}
}

void UYardHUD::Cooldowns()
{
	const auto& Hero = Mode->Hero;
	const double Now = GetWorld()->GetTimeSeconds();
	double Next = DBL_MAX;
	for (int32 I=0; I<8; ++I)
	{
		const auto Node = Hero.Bar[I];
		const double Left = Node==S::Dash ? Mode->Santa->Combat->DashRemaining() : Hero.Ready[uint8(Node)]-Now;
		if (Left>0) Next = FMath::Min(Next,Left);
		const FText StatusText = Node==S::Empty ? FText::GetEmpty() : Left>0 ?
			FText::Format(LOCTEXT("Delay","{0} с"),FMath::CeilToInt(Left)) :
			Mode->bArena && Node==S::Heavy ? LOCTEXT("NoTarget","Арена") : LOCTEXT("Ready","Готово");
		auto* Image = SkillImages[I];
		Image->SetVisibility(Node==S::Empty ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		if (Node!=S::Empty)
		{
			const int Art = uint8(Node)>6 ? int(EYardArt::Test1)+uint8(Node)-7 : int(EYardArt::Dash)+uint8(Node)-1;
			Image->SetBrush(Sprite(EYardArt(Art)));
			Image->SetColorAndOpacity(Left>0 || (Mode->bArena && Node==S::Heavy) ? FLinearColor(.29f,.29f,.29f) : FLinearColor::White);
		}
		Keys[I]->SetText(StatusText);
	}
	auto& Timers = GetWorld()->GetTimerManager();
	if (Next<DBL_MAX && !Mode->bFinished)
		Timers.SetTimer(CooldownEnd,this,&ThisClass::Cooldowns,FMath::Max(.001f,float(Next)));
	else Timers.ClearTimer(CooldownEnd);
}

#undef LOCTEXT_NAMESPACE
