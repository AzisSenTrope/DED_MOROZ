#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "TimerManager.h"
#include "YardBuildComponent.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardController.h"
#include "YardHUD.h"
#include "YardMode.h"
#include "YardProgress.h"
#include "YardSnowball.h"
#include "YardStructure.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Editor.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonWriter.h"
#include "Slate/SceneViewport.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

namespace YardProbe
{
using FWriter = TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>;

FString Output(const FString& Name)
{
	return FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT(".local"), FPaths::GetCleanFilename(Name));
}

void Position(FWriter& Writer, AActor* Actor)
{
	const FVector Location = Actor->GetActorLocation();
	Writer.WriteArrayStart(TEXT("pos"));
	Writer.WriteValue(Location.X);
	Writer.WriteValue(Location.Y);
	Writer.WriteValue(Location.Z);
	Writer.WriteArrayEnd();
}

void Character(FWriter& Writer, const TCHAR* Name, AYardCharacter* Actor)
{
	Writer.WriteObjectStart(Name);
	Position(Writer, Actor);
	Writer.WriteValue(TEXT("hp"), Actor->Health);
	Writer.WriteValue(TEXT("hold"),Actor->bHolding);
	Writer.WriteValue(TEXT("wood"),Actor->Wood);
	Writer.WriteValue(TEXT("metal"),Actor->Metal);
	Writer.WriteValue(TEXT("worker"),Actor->bWorker);
	Writer.WriteValue(TEXT("waiting"),Actor->bWaitingMetal);
	if (Actor->Source.IsValid())
	{
		Writer.WriteObjectStart(TEXT("source"));
		Position(Writer,Actor->Source.Get());
		Writer.WriteObjectEnd();
	}
	Writer.WriteValue(TEXT("soldier"),Actor->bSoldier);
	Writer.WriteValue(TEXT("speed"), Actor->GetCharacterMovement()->MaxWalkSpeed);
	if (Actor->bSanta)
	{
		Writer.WriteValue(TEXT("searches"), Actor->Combat->Searches);
		if (auto* Target = Actor->Combat->Target())
		{
			Writer.WriteObjectStart(TEXT("target"));
			Position(Writer,Target);
			Writer.WriteObjectEnd();
		}
		Writer.WriteValue(TEXT("velocity"), Actor->GetVelocity().Size2D());
		if (const auto* AI = Cast<AAIController>(Actor->GetController()))
		{
			const FVector Goal = AI->GetImmediateMoveDestination();
			Writer.WriteArrayStart(TEXT("waypoint"));
			Writer.WriteValue(Goal.X);
			Writer.WriteValue(Goal.Y);
			Writer.WriteArrayEnd();
		}
	}
	Writer.WriteValue(TEXT("attack"), Actor->Combat->IsAttacking());
	Writer.WriteValue(TEXT("deferred"), Actor->Combat->HasDeferredOrder());
	Writer.WriteValue(TEXT("windup"), Actor->Combat->IsWindingUp());
	Writer.WriteValue(TEXT("pose"), StaticEnum<EYardPose>()->GetNameStringByValue(int64(Actor->Pose)));
	Writer.WriteValue(TEXT("impact"), Actor->HitReaction);
	Writer.WriteValue(TEXT("throws"), Actor->Combat->Throws);
	Writer.WriteValue(TEXT("dash"), Actor->Combat->DashRemaining());
	Writer.WriteValue(TEXT("route"), Actor->IsRouting());
	Writer.WriteObjectEnd();
}

const TCHAR* KindName(EYardKind Kind)
{
	switch (Kind)
	{
	case EYardKind::Headquarters: return TEXT("Headquarters");
	case EYardKind::Generator: return TEXT("Generator");
	case EYardKind::Barracks: return TEXT("Barracks");
	case EYardKind::Workshop: return TEXT("Workshop");
	case EYardKind::Escape: return TEXT("Escape");
	case EYardKind::Totem: return TEXT("Totem");
	case EYardKind::Store: return TEXT("Store");
	case EYardKind::Festival: return TEXT("Festival");
	case EYardKind::Loot: return TEXT("Loot");
	case EYardKind::Tree: return TEXT("Tree");
	case EYardKind::Scrap: return TEXT("Scrap");
	case EYardKind::Wall: return TEXT("Wall");
	case EYardKind::Gate: return TEXT("Gate");
	case EYardKind::Tower: return TEXT("Tower");
	case EYardKind::IceTower: return TEXT("IceTower");
	case EYardKind::Barrier: return TEXT("Barrier");
	case EYardKind::Speaker: return TEXT("Speaker");
	default: return TEXT("None");
	}
}

bool Visible(const UWidget* Widget)
{
	for (const UWidget* Current = Widget; Current; Current = Current->GetParent())
	{
		if (!Current->IsVisible())
		{
			return false;
		}
	}
	return Widget != nullptr;
}

void Snapshot(AYardMode& Mode, AYardController& PC, FIntPoint Size)
{
	UWorld* World = PC.GetWorld();
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardSnapshot);
	static TWeakObjectPtr<UWorld> LastWorld;
	static int32 WorldNumber = 0;
	if (World != LastWorld.Get())
	{
		LastWorld = World;
		++WorldNumber;
	}
	FString Json;
	auto W = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json);
	W->WriteObjectStart();
	W->WriteValue(TEXT("world"), WorldNumber);
	W->WriteValue(TEXT("time"), World->GetTimeSeconds());
	W->WriteValue(TEXT("active"), PC.Active == Mode.Santa ? TEXT("santa") : TEXT("survivor"));
	W->WriteValue(TEXT("map_drag"),PC.TrackingMap());
	if (PC.TrackingMap())
	{
		const auto& Map = PC.Panel->PeekMap();
		W->WriteValue(TEXT("map_frame"),Map.MatchesView(PC.Panel->GetCachedGeometry().GetLocalSize(),PC,Mode));
		W->WriteValue(TEXT("map_samples"),Map.Samples);
		if (const auto Pointer = FSlateApplication::Get().GetPlatformCursor())
		{
			const FVector2D Local = PC.Panel->GetCachedGeometry().AbsoluteToLocal(Pointer->GetPosition());
			W->WriteArrayStart(TEXT("map_cursor"));
			W->WriteValue(Local.X);
			W->WriteValue(Local.Y);
			W->WriteArrayEnd();
		}
		W->WriteArrayStart(TEXT("map_sample"));
		for (double N : {Map.LastLocal.X, Map.LastLocal.Y, Map.LastGround.X, Map.LastGround.Y}) W->WriteValue(N);
		W->WriteArrayEnd();
	}
	W->WriteValue(TEXT("captured"),PC.Panel && PC.Panel->HasMouseCapture());
	W->WriteValue(TEXT("targeting"),PC.ChoosingTarget());
	W->WriteValue(TEXT("rally_mode"),PC.bRally);
	W->WriteValue(TEXT("left_down"), PC.IsInputKeyDown(EKeys::LeftMouseButton));
	W->WriteValue(TEXT("view"), PC.GetViewTarget() == Mode.Santa.Get() ? TEXT("santa") :
		PC.GetViewTarget() == PC.GetCameraTarget() ? TEXT("free") : TEXT("other"));
	const FVector Camera = PC.PlayerCameraManager->GetCameraLocation();
	W->WriteArrayStart(TEXT("eye"));
	W->WriteValue(Camera.X);
	W->WriteValue(Camera.Y);
	W->WriteValue(Camera.Z);
	W->WriteArrayEnd();
	FVector2D Landmark;
	if (PC.ProjectWorldLocationToScreen(Mode.SpeakerLocation, Landmark))
	{
		W->WriteArrayStart(TEXT("landmark"));
		W->WriteValue(Landmark.X);
		W->WriteValue(Landmark.Y);
		W->WriteArrayEnd();
	}
	FVector2D Grabbed;
	if (PC.ProjectWorldLocationToScreen(FVector(PC.PeekDragGround(),0.), Grabbed))
	{
		W->WriteArrayStart(TEXT("grab"));
		W->WriteValue(Grabbed.X);
		W->WriteValue(Grabbed.Y);
		W->WriteArrayEnd();
	}
	const FVector Focus = PC.PeekCameraFocus();
	W->WriteArrayStart(TEXT("focus"));
	W->WriteValue(Focus.X);
	W->WriteValue(Focus.Y);
	W->WriteArrayEnd();
	W->WriteValue(TEXT("app"), FSlateApplication::Get().IsActive());
	W->WriteValue(TEXT("focused"), World->GetGameViewport()->Viewport->HasFocus());
	W->WriteValue(TEXT("units"), PC.SelectedUnits.Num());
	const auto* Part = PC.SingleBuilding();
	W->WriteValue(TEXT("selected"), Part ? KindName(Part->Kind) : TEXT("None"));
	W->WriteArrayStart(TEXT("buildings"));
	for (const auto& Item : PC.SelectedBuildings)
	{
		if (Item.IsValid())
		{
			W->WriteValue(KindName(Item->Kind));
		}
	}
	W->WriteArrayEnd();
	W->WriteValue(TEXT("hover"), GetNameSafe(PC.Hovered.Get()));
	W->WriteValue(TEXT("rotation"), int32(PC.QuarterTurns));
	W->WriteValue(TEXT("tool"), KindName(PC.Tool));
	W->WriteValue(TEXT("marker"), World->GetTimeSeconds() < PC.MarkerUntil);
	W->WriteValue(TEXT("marquee"), PC.bMarquee);
	W->WriteValue(TEXT("orders"), PC.IssuedCount(Mode.Survivor));
	W->WriteValue(TEXT("hero_orders"),PC.IssuedCount(Mode.Santa));
	W->WriteValue(TEXT("revive"), Mode.CanRevive());
	W->WriteValue(TEXT("preview_cost"), Mode.Survivor->Build->PreviewCost());
	W->WriteValue(TEXT("preview_error"), Mode.Survivor->Build->PreviewReason().ToString());
	const FYardProgress Work = Mode.Survivor->Build->Progress();
	W->WriteValue(TEXT("working"), Work.Part != nullptr);
	W->WriteValue(TEXT("progress"), Work.Fraction);
	W->WriteValue(TEXT("remaining"), Work.Seconds);
	W->WriteValue(TEXT("repair"), Work.bRepair);
	W->WriteValue(TEXT("fighters"), Mode.Fighters.Num());
	W->WriteValue(TEXT("waiting"), Mode.IsWaitingForPlace());
	int32 Fallen = 0;
	for (TActorIterator<AYardCharacter> It(World); It; ++It)
	{
		if (*It != Mode.Santa && *It != Mode.Survivor && It->Health == 0)
		{
			++Fallen;
			W->WriteValue(TEXT("fallen_collision"), It->GetActorEnableCollision());
		}
	}
	W->WriteValue(TEXT("fallen"), Fallen);
	for (int32 I = 0; I < Mode.Fighters.Num(); ++I)
	{
		if (auto* Unit = Mode.Fighters[I].Get())
		{
			const FString Id = I == 0 ? TEXT("extra") : FString::Printf(TEXT("extra%d"), I+1);
			Character(*W, *Id, Unit);
			W->WriteValue(Id + TEXT("_orders"), PC.IssuedCount(Unit));
		}
	}
	W->WriteArrayStart(TEXT("viewport"));
	W->WriteValue(Size.X);
	W->WriteValue(Size.Y);
	W->WriteArrayEnd();
	const FRotator Rotation = PC.PlayerCameraManager->GetCameraRotation();
	W->WriteArrayStart(TEXT("camera"));
	W->WriteValue(Rotation.Pitch);
	W->WriteValue(Rotation.Yaw);
	W->WriteValue(Rotation.Roll);
	W->WriteValue(PC.PlayerCameraManager->GetFOVAngle());
	W->WriteArrayEnd();
	Character(*W, TEXT("santa"), Mode.Santa);
	Character(*W, TEXT("survivor"), Mode.Survivor);
	W->WriteValue(TEXT("population"),Mode.Population());
	W->WriteValue(TEXT("gold"), Mode.Stock.Gold);
	W->WriteValue(TEXT("metal"), Mode.Stock.Metal);
	W->WriteValue(TEXT("held"), Mode.Reserved().Wood);
	W->WriteValue(TEXT("materials"), Mode.Stock.Wood);
	W->WriteValue(TEXT("reserved"), Mode.Survivor->Build->Reserved());
	W->WriteValue(TEXT("build"), Mode.Survivor->Build->Status().ToString());
	W->WriteValue(TEXT("arena"), Mode.bArena);
	W->WriteValue(TEXT("finish_at"), Mode.Run.FinishAt);
	W->WriteValue(TEXT("respawn_at"), Mode.Run.RespawnAt);
	W->WriteValue(TEXT("xp"),Mode.bFoundation ? Mode.Run.XP : Mode.Hero.Experience);
	W->WriteValue(TEXT("progression"),!Mode.bFoundation);
	W->WriteValue(TEXT("result"),int32(Mode.Result));
	W->WriteValue(TEXT("exit"),Mode.ActivationEnd);
	W->WriteValue(TEXT("points"),Mode.Hero.Points());
	W->WriteArrayStart(TEXT("bar"));
	for (auto Skill : Mode.Hero.Bar) W->WriteValue(int32(Skill));
	W->WriteArrayEnd();
	W->WriteValue(TEXT("doses"),Mode.Hero.Count());
	if (!Mode.bFoundation)
	{
		W->WriteValue(TEXT("revision"),Mode.Hero.Revision);
		W->WriteValue(TEXT("preview"),PC.Panel && PC.Panel->IsPreviewOpen());
		W->WriteValue(TEXT("dragging"),PC.Panel && PC.Panel->Dragging());
		W->WriteValue(TEXT("walk"),Mode.Santa->Combat->WalkSpeed(Mode.Hero));
		W->WriteValue(TEXT("heal"),Mode.Hero.Healing());
		W->WriteValue(TEXT("strike"),Mode.Hero.StrikeBonus());
		W->WriteArrayStart(TEXT("worn"));
		for (auto Item : Mode.Hero.Worn) W->WriteValue(int32(Item));
		W->WriteArrayEnd();
		W->WriteArrayStart(TEXT("parts"));
		for (int N=0;N<10;++N) W->WriteValue(Mode.Wardrobe.PartCount(N));
		W->WriteArrayEnd();
		W->WriteArrayStart(TEXT("ids"));
		for (int N=0;N<70;++N) W->WriteValue(Mode.Hero.IdAt(N));
		W->WriteArrayEnd();
	}
	W->WriteValue(TEXT("power"),Mode.Hero.Power());
	W->WriteValue(TEXT("maxhp"),Mode.Santa->MaxHealth);
	W->WriteValue(TEXT("menu"),int32(PC.Menu));
	W->WriteArrayStart(TEXT("bag"));
	for (auto Item : Mode.Hero.Bag) W->WriteValue(int32(Item));
	W->WriteArrayEnd();
	W->WriteValue(TEXT("purse"),Mode.Hero.Gold);
	W->WriteValue(TEXT("wave"),Mode.WaveNumber);
	W->WriteValue(TEXT("kills"),Mode.Hero.Pending);
	if (!Mode.bFoundation)
	{
		W->WriteArrayStart(TEXT("places"));
		for (const auto& Place : Mode.Settlements) W->WriteValue(Place.Kills);
		W->WriteArrayEnd();
		W->WriteValue(TEXT("place"),Mode.NearbySettlement);
		W->WriteArrayStart(TEXT("citizens"));
		for (const auto& Citizen : Mode.Citizens)
		{
			if (!Citizen.IsValid() || Citizen->Health<=0) continue;
			W->WriteObjectStart();
			Position(*W,Citizen.Get());
			W->WriteValue(TEXT("place"),Citizen->Settlement);
			W->WriteValue(TEXT("hp"),Citizen->Health);
			W->WriteValue(TEXT("name"),Citizen->CitizenName.ToString());
			W->WriteObjectEnd();
		}
		W->WriteArrayEnd();
	}
	if (Mode.Guard.IsValid()) Character(*W,TEXT("guard"),Mode.Guard.Get());
	for (int32 I=0; I<Mode.Wave.Num(); ++I)
	{
		if (Mode.Wave[I].IsValid()) Character(*W,*FString::Printf(TEXT("wave%d"),I),Mode.Wave[I].Get());
	}
	W->WriteValue(TEXT("siege"), Mode.HasSiege());
	W->WriteValue(TEXT("finished"), Mode.bFinished);
	W->WriteValue(TEXT("music"), IsValid(Mode.Music.Get()) && Mode.Music->IsPlaying());
	W->WriteValue(TEXT("notice"), Mode.Notice.ToString());
	W->WriteValue(TEXT("nav_pending"), Mode.NavigationPending());
	W->WriteArrayStart(TEXT("structures"));
	for (TActorIterator<AYardStructure> It(World); It; ++It)
	{
		W->WriteObjectStart();
		Position(*W, *It);
		W->WriteValue(TEXT("kind"), KindName(It->Kind));
		W->WriteValue(TEXT("yaw"),It->GetActorRotation().Yaw);
		W->WriteValue(TEXT("hp"), It->Health);
		if (!Mode.bFoundation)
		{
			if (It->IsRecruiter())
			{
				W->WriteValue(TEXT("exit"),It->ExitStatus().ToString());
				if (It->Rally)
				{
					W->WriteValue(TEXT("flag"),KindName(It->RallyKind));
					W->WriteArrayStart(TEXT("rally"));
					W->WriteValue(It->Rally->X);
					W->WriteValue(It->Rally->Y);
					W->WriteArrayEnd();
				}
			}
			W->WriteValue(TEXT("max"),It->MaxHealth);
			W->WriteValue(TEXT("left"),It->Resource.Left);
			W->WriteValue(TEXT("factor"),It->FrostFactor());
		}
		W->WriteValue(TEXT("open"), It->bOpen);
		W->WriteValue(TEXT("complete"), It->bComplete);
		W->WriteObjectEnd();
	}
	W->WriteArrayEnd();
	int32 Balls = 0;
	for (TActorIterator<AYardSnowball> It(World); It; ++It)
	{
		++Balls;
	}
	W->WriteValue(TEXT("balls"), Balls);
	W->WriteObjectStart(TEXT("hud"));
	if (PC.Panel && PC.Panel->WidgetTree)
	{
		PC.Panel->WidgetTree->ForEachWidget([&W](UWidget* Item)
		{
			if (Item->IsA<UButton>() && Visible(Item))
			{
				W->WriteValue(Item->GetName(), Item->GetIsEnabled());
			}
			if (auto* Label = Cast<UTextBlock>(Item); Visible(Label))
			{
				W->WriteValue(Label->GetName(), Label->GetText().ToString());
			}
		});
	}
	W->WriteObjectEnd();
	W->WriteObjectEnd();
	W->Close();
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardSaveState);
	FFileHelper::SaveStringToFile(Json, *Output(TEXT("state.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

// Одинаковая последовательность событий Slate для точки мира и для центра кнопки.
void Pointer(const FString& Phase, FVector2D Cursor, const TSharedRef<SWindow>& Window)
{
	FSlateApplication& Slate = FSlateApplication::Get();
	const bool bRight = Phase.StartsWith(TEXT("right"));
	const FKey MouseButton = Phase.StartsWith(TEXT("middle")) ? EKeys::MiddleMouseButton :
		bRight ? EKeys::RightMouseButton : EKeys::LeftMouseButton;
	const bool bDouble = Phase == TEXT("double");
	const bool bDown = bDouble || Phase.EndsWith(TEXT("down"));
	const bool bUp = Phase.EndsWith(TEXT("up"));
	const TSet<FKey> Held{MouseButton};
	const TSet<FKey> Empty;
	const FPointerEvent Move(0, FSlateApplication::CursorPointerIndex, Cursor, Slate.GetCursorPos(),
		bUp || Phase.EndsWith(TEXT("hold")) ? Held : Empty, EKeys::Invalid, 0.f, FModifierKeysState());
	Slate.ProcessMouseMoveEvent(Move);
	if (Phase == TEXT("wheel"))
	{
		const FPointerEvent Wheel(0, FSlateApplication::CursorPointerIndex, Cursor, Cursor,
			Empty, EKeys::MouseWheelAxis, 1.f, FModifierKeysState());
		Slate.ProcessMouseWheelOrGestureEvent(Wheel, nullptr);
	}
	else if (bDown || bUp)
	{
		const FPointerEvent Click(0, FSlateApplication::CursorPointerIndex, Cursor, Cursor,
			bDown ? Held : Empty, MouseButton, 0.f, FModifierKeysState());
		if (bDouble)
		{
			Slate.ProcessMouseButtonDoubleClickEvent(Window->GetNativeWindow(), Click);
		}
		else if (bDown)
		{
			Slate.ProcessMouseButtonDownEvent(Window->GetNativeWindow(), Click);
		}
		else
		{
			Slate.ProcessMouseButtonUpEvent(Click);
		}
	}
}

void Run(const TArray<FString>& Args, UWorld* World)
{
	if (!World || World->WorldType != EWorldType::PIE || !World->GetMapName().EndsWith(TEXT("TestCourtyard")) || Args.IsEmpty())
	{
		return;
	}
	auto* Mode = World->GetAuthGameMode<AYardMode>();
	auto* PC = Cast<AYardController>(World->GetFirstPlayerController());
	if (Args[0] == TEXT("simulate") && GEditor && GEditor->IsSimulatingInEditor())
	{
		const auto* HUD = PC ? PC->Panel.Get() : nullptr;
		const bool bHidden = !HUD || (!Visible(HUD->GetWidgetFromName(TEXT("SquadHint"))) &&
			!Visible(HUD->GetWidgetFromName(TEXT("FighterButton"))));
		const bool bPassed = bHidden && Mode && !Mode->IsTestPIE() && !Mode->AddFighter();
		FFileHelper::SaveStringToFile(bPassed ? TEXT("PASS") : TEXT("FAIL"), *Output(TEXT("simulate.txt")),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		UE_LOG(LogTemp, Display, TEXT("YardSim %s"), bPassed ? TEXT("PASS") : TEXT("FAIL"));
		return;
	}
	auto* Client = World->GetGameViewport();
	auto* View = Client ? Client->GetGameViewport() : nullptr;
	auto Widget = View ? View->GetViewportWidget().Pin() : nullptr;
	if (!Mode || !Mode->Santa || !Mode->Survivor || !PC || !PC->PlayerCameraManager || !Widget)
	{
		return;
	}
	const FString& Action = Args[0];
	if (Action == TEXT("state"))
	{
		Snapshot(*Mode, *PC, View->GetSizeXY());
		return;
	}
	// Подготовка отдельных исходных условий в PIE. Проверяемые команды идут через Slate.
	if (!Mode->bFoundation && Action == TEXT("tie") && Mode->Activated.IsValid())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Mode,[Mode]
		{
			Mode->ActivationEnd = Mode->GetWorld()->GetTimeSeconds();
			Mode->Survivor->Hurt(Mode->Survivor->Health);
		}));
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("load") && Mode->Fighters.IsEmpty())
	{
		for (int X : {-600,-200,200,600})
		{
			for (int Y : {-750,-450})
			{
				auto* Unit = World->SpawnActor<AYardCharacter>(Mode->CharacterType,FVector(X,Y,100),FRotator::ZeroRotator);
				if (!Unit) continue;
				Unit->Prepare(false);
				Unit->bWorker = Y == -750;
				Unit->bSoldier = !Unit->bWorker;
				Mode->Fighters.Add(Unit);
			}
		}
		for (int X : {-400,0})
		{
			auto* Part = World->SpawnActor<AYardStructure>(Mode->StructureType,FVector(X,-1200,0),FRotator::ZeroRotator);
			Part->Setup(EYardKind::Workshop,true);
			Part->Produce(X ? EYardJob::Frost : EYardJob::Reinforce);
		}
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("doublehire"))
	{
		for (auto& Building : Mode->Facilities)
			if (Building.IsValid() && Building->Kind == EYardKind::Barracks) Building->Produce(EYardJob::Soldier);
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("block") && Args.Num()==4)
	{
		const FVector Point = Mode->Construction.Terrain.Ground(FVector(FCString::Atoi(*Args[2]),FCString::Atoi(*Args[3]),0));
		const EYardKind Kind = Args[1]==TEXT("gate") ? EYardKind::Gate :
			Args[1]==TEXT("tower") ? EYardKind::Tower : Args[1]==TEXT("hq") ? EYardKind::Headquarters : Args[1]==TEXT("barracks") ? EYardKind::Barracks : EYardKind::Wall;
		auto* Part = World->SpawnActor<AYardStructure>(Mode->StructureType,Point,FRotator::ZeroRotator);
		Part->Setup(Kind,true);
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && Action==TEXT("stock") && Args.Num()==4)
	{
		const FVector Point(FCString::Atoi(*Args[1]),FCString::Atoi(*Args[2]),0);
		for (auto Source : Mode->Sources)
		{
			if (!Source.IsValid() || !Source->GetActorLocation().Equals(Point)) continue;
			Source->Resource.Left = FCString::Atoi(*Args[3]);
			Source->Resource.Respawn = !Source->Resource.Left && Source->Kind==EYardKind::Scrap ?
				World->GetTimeSeconds()+Mode->ScrapSeconds : 0;
			Source->UpdateLabel();
			return;
		}
		return;
	}
	if (!Mode->bFoundation && Action==TEXT("crew"))
	{
		for (int Y : {-1200,-800,-400})
		{
			auto* Unit = World->SpawnActor<AYardCharacter>(Mode->CharacterType,FVector(400,Y,100),FRotator::ZeroRotator);
			Unit->Prepare(false);
			Unit->bWorker = Y!=-400;
			Unit->bSoldier = !Unit->bWorker;
			Mode->Fighters.Add(Unit);
		}
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("economy"))
	{
		auto Place = [&](EYardKind Kind, int X, int Y)
		{
			auto* Part = World->SpawnActor<AYardStructure>(Mode->StructureType,FVector(X,Y,0),FRotator::ZeroRotator);
			Part->Setup(Kind,true);
			return Part;
		};
		Place(EYardKind::Headquarters,200,-1000);
		Place(EYardKind::Workshop,0,-200);
		Place(EYardKind::Gate,200,-400)->Hurt(2);
		Place(EYardKind::IceTower,400,-600);
		for (int Y : {-1350,-650})
		{
			auto* Unit = World->SpawnActor<AYardCharacter>(Mode->CharacterType,FVector(600,Y,100),FRotator::ZeroRotator);
			Unit->Prepare(false);
			Unit->bWorker = true;
			Mode->Fighters.Add(Unit);
		}
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("arenahealth"))
	{
		Mode->Santa->Health = Mode->Santa->MaxHealth = 1000;
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("wallet"))
	{
		Mode->Hero.Gold = 100;
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("slow"))
	{
		Mode->Santa->Combat->Slow(.6f,4);
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("shopping"))
	{
		Mode->Hero.Gold = 40;
		Mode->Drop(EYardItem::Heal,FVector(-800,360,0));
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && PC->Active == Mode->Santa && !Mode->bFinished && Action == TEXT("fullbar"))
	{
		using S = EYardSkill;
		const S Skills[] = {S::Heavy,S::Nova,S::Test1,S::Test2,S::Dash,S::Test3,S::Test4,S::Test5};
		for (int I=0; I<8; ++I) Mode->Hero.Bar[I] = Skills[I];
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("skills"))
	{
		Mode->Hero.bArenaWon = true;
		Mode->Hero.Experience = 14;
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && !Mode->bFinished && Action == TEXT("award") && Args.Num()==2)
	{
		Mode->Hero.Grant(0,FCString::Atoi(*Args[1]));
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("crowd"))
	{
		Mode->Survivor->SetActorLocation(FVector(-400,-650,98));
		for (int32 X : {-550,-250})
		{
			auto* Unit = World->SpawnActor<AYardCharacter>(Mode->CharacterType,FVector(X,-400,100),FRotator::ZeroRotator);
			Unit->Prepare(false);
			Unit->bWorker = true;
			Unit->Health = 1;
			Mode->Fighters.Add(Unit);
		}
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("repeat"))
	{
		for (TActorIterator<AYardCharacter> It(World); It; ++It)
			if (!It->Health) It->Hurt(100,Mode->Santa.Get());
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("budget"))
	{
		Mode->Stock = {150,100,10};
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && (Action == TEXT("worker") || Action == TEXT("soldier")) && Mode->Fighters.IsEmpty())
	{
		auto* Unit = World->SpawnActor<AYardCharacter>(Mode->CharacterType,FVector(0,-920,100),FRotator::ZeroRotator);
		Unit->Prepare(false);
		Unit->bSoldier = Action == TEXT("soldier");
		Unit->bWorker = !Unit->bSoldier;
		Mode->Fighters.Add(Unit);
		Mode->Changed();
		return;
	}
	if (!Mode->bFoundation && Action == TEXT("damage") && Args.Num() == 4)
	{
		for (TActorIterator<AYardStructure> It(World); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), FVector(FCString::Atoi(*Args[1]),FCString::Atoi(*Args[2]),0)) < 1)
			{
				It->Hurt(FCString::Atoi(*Args[3]));
				return;
			}
		}
	}
	if (Action == TEXT("forts"))
	{
		auto Spawn = [&](EYardKind Kind, int X, int Y, bool bComplete = true)
		{
			auto* Part = World->SpawnActor<AYardStructure>(Mode->StructureType, FVector(X,Y,0), FRotator::ZeroRotator);
			Part->Setup(Kind,bComplete);
			return Part;
		};
		Spawn(EYardKind::Tower,200,-800);
		Spawn(EYardKind::Tower,400,-800,false);
		Spawn(EYardKind::Tower,200,1400);
		Spawn(EYardKind::Gate,200,-600);
		Spawn(EYardKind::IceTower,200,-400);
		Spawn(EYardKind::IceTower,400,-400)->Hurt(2);
		return;
	}
	if (Action == TEXT("ice"))
	{
		auto* Tower = World->SpawnActor<AYardStructure>(Mode->StructureType, FVector(400,-800,0), FRotator::ZeroRotator);
		Tower->Setup(EYardKind::IceTower,true);
		return;
	}
	if (Action == TEXT("navchange"))
	{
		Mode->NavigationChanged();
		return;
	}
	if (Action == TEXT("breakice"))
	{
		for (TActorIterator<AYardStructure> It(World); It; ++It)
		{
			if (It->Kind == EYardKind::IceTower && It->GetActorLocation().X == 400)
			{
				It->Hurt(It->Health);
				break;
			}
		}
		return;
	}
	if (Action == TEXT("remove"))
	{
		if (!Mode->Fighters.IsEmpty() && Mode->Fighters[0].IsValid())
		{
			auto* Extra = Mode->Fighters[0].Get();
			Extra->Hurt(Extra->Health);
			Extra->Destroy();
		}
		return;
	}
	if (Action == TEXT("group"))
	{
		if (auto* Extra = Mode->AddFighter())
		{
			Extra->SetActorLocation(FVector(0,-920,100));
		}
		return;
	}
	if (Action == TEXT("stoproute"))
	{
		Mode->Survivor->StopRoute();
		return;
	}
	if (Action == TEXT("add"))
	{
		Mode->AddFighter();
		return;
	}
	// Сузить доступный для появления участок двора, не меняя позиций и маршрутов.
	if (Action == TEXT("restrict") && Args.Num() == 2)
	{
		if (Args[1] == TEXT("on"))
		{
			Mode->YardNavMin = FVector(-50,-650,-120);
			Mode->YardNavMax = FVector(50,-550,300);
		}
		else
		{
			const auto* Defaults = Mode->GetClass()->GetDefaultObject<AYardMode>();
			Mode->YardNavMin = FVector(Mode->CameraMin, Defaults->YardNavMin.Z);
			Mode->YardNavMax = FVector(Mode->CameraMax, Defaults->YardNavMax.Z);
		}
		return;
	}
	if (Action == TEXT("variant") && Args.Num() == 2)
	{
		Mode->Santa->Combat->Strike.StructureDamage = FMath::Max(1, FCString::Atoi(*Args[1]));
		return;
	}
	if ((Action == TEXT("warp") && Args.Num() == 4) || (Action == TEXT("hurt") && Args.Num() == 3))
	{
		AYardCharacter* Actor = Args[1] == TEXT("santa") ? Mode->Santa.Get() : Mode->Survivor.Get();
		if (Args[1] == TEXT("extra"))
		{
			if (Mode->Fighters.IsEmpty() || !Mode->Fighters[0].IsValid())
			{
				return;
			}
			Actor = Mode->Fighters[0].Get();
		}
		if (Action == TEXT("hurt"))
		{
			Actor->Hurt(FCString::Atoi(*Args[2]));
		}
		else
		{
			Actor->StopOrder();
			Actor->SetActorLocation(Mode->Construction.Terrain.Ground(FVector(FCString::Atod(*Args[2]), FCString::Atod(*Args[3]), 0))+FVector(0,0,98),
				false, nullptr, ETeleportType::TeleportPhysics);
		}
		return;
	}
	FSlateApplication& Slate = FSlateApplication::Get();
	const auto Window = Slate.FindWidgetWindow(Widget.ToSharedRef());
	if (!Window)
	{
		return;
	}
	if (Action == TEXT("remounthud"))
	{
		PC->Panel->RemoveFromParent();
		PC->Panel->AddToViewport();
	}
	else if (Action == TEXT("resetworld")) PC->ResetYard();
	else if (Action == TEXT("uncapture"))
	{
		Slate.ReleaseAllPointerCapture(0);
	}
	else if (Action == TEXT("focus"))
	{
		Slate.SetKeyboardFocus(Widget);
	}
	else if (Action == TEXT("blur"))
	{
		Slate.ClearKeyboardFocus();
	}
	else if (Action == TEXT("resize") && Args.Num() == 3)
	{
		const FIntPoint Delta = FIntPoint(FCString::Atoi(*Args[1]), FCString::Atoi(*Args[2])) - View->GetSizeXY();
		Window->Resize(FVector2D(Window->GetClientSizeInScreen()) + FVector2D(Delta));
	}
	else if (Action == TEXT("key") && Args.Num() == 3)
	{
		const FKeyEvent Key(FKey(*Args[1]), FModifierKeysState(), 0, false, 0, 0);
		if (Args[2] == TEXT("down"))
		{
			Slate.ProcessKeyDownEvent(Key);
		}
		else
		{
			Slate.ProcessKeyUpEvent(Key);
		}
	}
	else if (Action == TEXT("capture") && Args.Num() == 2)
	{
		TArray<FColor> Pixels;
		FIntVector Size;
		if (Slate.TakeScreenshot(Widget.ToSharedRef(), Pixels, Size))
		{
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()), Png);
			FFileHelper::SaveArrayToFile(Png, *Output(Args[1] + TEXT(".png")));
		}
	}
	else if ((Action == TEXT("screen") && Args.Num() == 4) || (Action == TEXT("mouse") && Args.Num() == 5) || (Action == TEXT("button") && Args.Num() == 3))
	{
		const FGeometry& Geometry = Widget->GetCachedGeometry();
		const FVector2D Size(View->GetSizeXY());
		FVector2D Screen;
		if (Action == TEXT("screen"))
		{
			Screen = FVector2D(FCString::Atod(*Args[2]), FCString::Atod(*Args[3]));
		}
		else if (Action == TEXT("button"))
		{
			auto* Button = PC->Panel ? Cast<UButton>(PC->Panel->GetWidgetFromName(FName(*Args[2]))) : nullptr;
			if (!Visible(Button))
			{
				UE_LOG(LogTemp, Error, TEXT("Yard.Probe — кнопка %s недоступна"), *Args[2]);
				return;
			}
			const FGeometry& Bounds = Button->GetCachedGeometry();
			const FVector2D Center = Bounds.LocalToAbsolute(Bounds.GetLocalSize() * 0.5f);
			Screen = Geometry.AbsoluteToLocal(Center) / Geometry.GetLocalSize() * Size;
		}
		else
		{
			const FVector P(FCString::Atod(*Args[2]), FCString::Atod(*Args[3]), FCString::Atod(*Args[4]));
			if (!PC->ProjectWorldLocationToScreen(P, Screen))
			{
				UE_LOG(LogTemp, Error, TEXT("Yard.Probe — точка за камерой"));
				return;
			}
		}
		if (Action == TEXT("screen") && Args[1] == TEXT("outside"))
		{
			PC->SetMouseLocation(-20, -20);
			return;
		}
		if (Screen.X < 0 || Screen.Y < 0 || Screen.X >= Size.X || Screen.Y >= Size.Y)
		{
			UE_LOG(LogTemp, Error, TEXT("Yard.Probe — точка %s вне окна"), *Screen.ToString());
			return;
		}
		PC->SetMouseLocation(FMath::RoundToInt(Screen.X), FMath::RoundToInt(Screen.Y));
		if (Action == TEXT("mouse") && Args[1] == TEXT("down"))
		{
			FHitResult Hit;
			PC->GetHitResultAtScreenPosition(Screen, ECC_Visibility, false, Hit);
			UE_LOG(LogTemp, Display, TEXT("Yard.Probe ЛКМ %s → %s"), *Screen.ToString(), *GetNameSafe(Hit.GetActor()));
		}
		const FVector2D At = Geometry.LocalToAbsolute(Screen / Size * Geometry.GetLocalSize());
		if (Args[1] == TEXT("inspect"))
		{
			const auto Hit = Slate.LocateWindowUnderMouse(At, Slate.GetInteractiveTopLevelWindows());
			UE_LOG(LogTemp, Display, TEXT("YardWidget %s %s"), *Screen.ToString(), *Hit.ToString());
			return;
		}
		Pointer(Args[1], At, Window.ToSharedRef());
	}
}

// Отдельный автономный запуск с -game проверяет отрицательную ветку PS-05.
FAutoConsoleCommandWithWorldAndArgs StandaloneTest(TEXT("Yard.TestStandalone"), TEXT("Проверка ограничения кнопки PIE"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		auto* Mode = World ? World->GetAuthGameMode<AYardMode>() : nullptr;
		if (!Mode || World->WorldType != EWorldType::Game || !FApp::IsUnattended() ||
			World->GetMapName() != TEXT("TestCourtyard"))
		{
			return;
		}
		auto* PC = Cast<AYardController>(World->GetFirstPlayerController());
		auto* Button = PC && PC->Panel ? PC->Panel->GetWidgetFromName(TEXT("ReviveButton")) : nullptr;
		Mode->Santa->Hurt(Mode->Santa->Health);
		const double Deadline = Mode->Run.RespawnAt;
		Mode->Revive();
		auto* Add = PC && PC->Panel ? PC->Panel->GetWidgetFromName(TEXT("FighterButton")) : nullptr;
		auto* Hint = PC && PC->Panel ? PC->Panel->GetWidgetFromName(TEXT("SquadHint")) : nullptr;
		const bool bPassed = Hint && !Visible(Hint) && Add && !Visible(Add) && !Mode->AddFighter() && Mode->Fighters.IsEmpty() &&
			Button && !Visible(Button) && !Mode->CanRevive() &&
			!Mode->Santa->Health && Deadline > 0 && Mode->Run.RespawnAt == Deadline;
		UE_LOG(LogTemp, Display, TEXT("YardStandalone %s"), bPassed ? TEXT("PASS") : TEXT("FAIL"));
	}));

// RequestBeginPlay подсистемы редактора всегда выбирает встроенное окно.
FAutoConsoleCommand WindowTest(TEXT("Yard.TestWindow"), TEXT("Отдельное окно PIE для проверки ввода"),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		if (GEditor && FApp::IsUnattended() && !GEditor->IsPlayingSessionInEditor())
		{
			GEditor->RequestPlaySession(FRequestPlaySessionParams{});
		}
	}));

FAutoConsoleCommandWithWorldAndArgs Command(TEXT("Yard.Probe"), TEXT("Ввод и состояние тестового двора в PIE"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run));
}

#endif
