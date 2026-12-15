#include "YardController.h"

#include "SceneView.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "UnrealClient.h"
#include "YardBuildComponent.h"
#include "YardCharacter.h"
#include "YardCombatComponent.h"
#include "YardHUD.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "YardInputRules.h"
#include "YardMode.h"
#include "YardStructure.h"

#define LOCTEXT_NAMESPACE "YardController"

namespace YardInput
{
	bool IsMobile(AYardCharacter* Unit)
	{
		return IsValid(Unit) && !Unit->bSanta && !Unit->bHostile && Unit->Health > 0;
	}

	bool IsBuilding(AYardStructure* Building)
	{
		return IsValid(Building) && IsBuilding(Building->Kind,Building->Health);
	}

	EHit Identify(const AYardMode& Mode, AActor* Target)
	{
		if (!Target)
		{
			return EHit::Miss;
		}
		if (Target == Mode.Santa && !Mode.bArena && Mode.Santa->Health > 0)
		{
			return EHit::Santa;
		}
		if (auto* Building = Cast<AYardStructure>(Target))
		{
			if (Building == Mode.Totem.Get()) return EHit::Santa;
			if (!IsBuilding(Building))
			{
				return EHit::Unavailable;
			}
			if (!Building->bComplete)
			{
				return EHit::InProgress;
			}
			return Building->Health < Building->MaxHealth ? EHit::Damaged : EHit::Full;
		}
		return Target->IsA<AYardCharacter>() ? EHit::Unavailable : EHit::Ground;
	}

#if WITH_EDITOR
	// В PIE Esc завершает сеанс раньше Enhanced Input. Перехватываем только отмену активного режима этого двора.
	class FEscape final : public IInputProcessor
	{
	public:
		explicit FEscape(AYardController* Controller) : PC(Controller) {}
		virtual void Tick(float, FSlateApplication&, TSharedRef<ICursor>) override {}

		virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Key) override
		{
			if (Key.GetKey() != EKeys::Escape || !PC.IsValid() || !PC->HasGameFocus())
			{
				return false;
			}
			if (!Key.IsRepeat())
			{
				bConsumed = PC->TrackingMap() || PC->Command != EYardCommand::None || PC->bRally || PC->Tool != EYardKind::None || PC->Menu != EYardScreen::None;
				if (bConsumed)
				{
					PC->Escape();
				}
			}
			return bConsumed;
		}

	private:
		TWeakObjectPtr<AYardController> PC;
		bool bConsumed = false;
	};
#endif
}

AYardController::AYardController()
{
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = true;
}

void AYardController::SetupInputComponent()
{
	Super::SetupInputComponent();
	auto* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Mapping = NewObject<UInputMappingContext>(this);
	auto* Click = LoadObject<UInputAction>(nullptr,
		TEXT("/Game/TopDown/Input/Actions/IA_SetDestination_Click.IA_SetDestination_Click"));
	Mapping->MapKey(Click,EKeys::LeftMouseButton);
	Input->BindAction(Click,ETriggerEvent::Started,this,&ThisClass::Down);
	Input->BindAction(Click,ETriggerEvent::Completed,this,&ThisClass::Up);
	Input->BindAction(Click,ETriggerEvent::Canceled,this,&ThisClass::CancelGesture);
	auto BindPress = [&](FKey Key, void (ThisClass::*Callback)())
	{
		auto* Action = NewObject<UInputAction>(Mapping);
		Mapping->MapKey(Action, Key);
		Input->BindAction(Action, ETriggerEvent::Started, this, Callback);
	};
	BindPress(EKeys::RightMouseButton, &ThisClass::Right);
	BindPress(EKeys::Escape, &ThisClass::Escape);
	BindPress(EKeys::Tab, &ThisClass::Switch);
	BindPress(EKeys::I,&ThisClass::ToggleBag);
	BindPress(EKeys::F,&ThisClass::Heal);
	BindPress(EKeys::T,&ThisClass::ToggleSkills);
	int32 Index = 0;
	for (auto Key : {EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Q,EKeys::W,EKeys::E,EKeys::R})
	{
		auto* Action = NewObject<UInputAction>(Mapping);
		Mapping->MapKey(Action, Key);
		Input->BindAction(Action,ETriggerEvent::Started,this,&ThisClass::SlotKey,Index++);
	}
	BindPress(EKeys::SpaceBar, &ThisClass::CenterView);
	auto* Pan = NewObject<UInputAction>(Mapping);
	Mapping->MapKey(Pan, EKeys::MiddleMouseButton);
	Input->BindAction(Pan, ETriggerEvent::Started, this, &ThisClass::BeginPan);
	Input->BindAction(Pan, ETriggerEvent::Completed, this, &ThisClass::EndPan);
	Input->BindAction(Pan, ETriggerEvent::Canceled, this, &ThisClass::EndPan);
}

void AYardController::Connect(AYardMode* WorldMode)
{
	Mode = WorldMode;
	if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->AddMappingContext(Mapping,0);
	}
#if WITH_EDITOR
	if (GetWorld()->WorldType == EWorldType::PIE && FSlateApplication::IsInitialized())
	{
		EscapeHandler = MakeShared<YardInput::FEscape>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(EscapeHandler,0);
	}
#endif
	SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	const USpringArmComponent* Boom = Mode->Survivor->GetCameraBoom();
	const UCameraComponent* Lens = Mode->Survivor->GetTopDownCameraComponent();
	CameraFocus = Mode->Survivor->GetActorLocation();
	const FRotator Rotation = Boom->GetComponentRotation();
	CameraOffset = -Rotation.Vector() * Boom->TargetArmLength;
	auto* View = GetWorld()->SpawnActor<ACameraActor>(CameraFocus + CameraOffset, Rotation);
	View->GetCameraComponent()->SetFieldOfView(Lens->FieldOfView);
	View->GetCameraComponent()->SetConstraintAspectRatio(Lens->bConstrainAspectRatio);
	FreeView = View;
	SavedSurvivor = FVector2D(CameraFocus);
	SavedSanta = FVector2D(Mode->Santa->GetActorLocation());
	SelectedUnits.Add(Mode->Survivor.Get());
	Select(Mode->Survivor);
	Panel = CreateWidget<UYardHUD>(this,UYardHUD::StaticClass());
	Panel->AddToViewport();
}

void AYardController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (EscapeHandler && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(EscapeHandler);
		EscapeHandler.Reset();
	}
	if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->RemoveMappingContext(Mapping);
	}
	if (Panel)
	{
		Panel->RemoveFromParent();
	}
	if (IsValid(FreeView))
	{
		FreeView->Destroy();
	}
	Super::EndPlay(Reason);
}

void AYardController::Select(AYardCharacter* Unit)
{
	CancelGesture();
	Tool = EYardKind::None;
	Mode->ShowGrid(false);
	Command = EYardCommand::None;
	++ToolRevision;
	Menu = EYardScreen::None;
	Active = Unit;
	Mode->Notice = FText::GetEmpty();
	SetFocusPoint(Unit->bSanta ? SavedSanta : SavedSurvivor);
	SetViewTarget(FreeView);
	Mode->Changed();
}

FBox2D AYardController::CameraLimits() const
{
	const bool bArena = Active->bSanta && Mode->bArena;
	return bArena ? FBox2D(Mode->ArenaCameraMin,Mode->ArenaCameraMax) :
		FBox2D(Mode->CameraMin,Mode->CameraMax);
}

void AYardController::SetFocusPoint(FVector2D Point)
{
	FVector2D& Saved = Active->bSanta ? SavedSanta : SavedSurvivor;
	Saved = CameraLimits().GetClosestPointTo(Point);
	CameraFocus = FVector(Saved,CameraFocus.Z);
	FreeView->SetActorLocation(CameraFocus + CameraOffset);
}

void AYardController::StartMapMotion(double PixelsPerCm)
{
	MapMotion = FYardMapMotion{CameraCenter(),CameraCenter(),PixelsPerCm};
	// Длинный кадр с перехватом сам по себе не даёт движку кадра без отсрочки.
	MapCollection.BeginDrag(GFrameCounter - LastMapDelayFrame > 1);
}

void AYardController::MoveOnMap(FVector2D Target)
{
	if (MapMotion) MapMotion->Target = CameraLimits().GetClosestPointTo(Target);
}

void AYardController::StopMapMotion()
{
	MapMotion.Reset();
	bMapJustEnded = true;
}

FVector2D FYardMapMotion::Advance(FVector2D Current, const FBox2D& Limits, double Seconds, FVector2D SpeedRange, double LagSeconds)
{
	bool bAtEdge[2] = {};
	bool bEdgeTransition = false;
	for (int Axis=0; Axis<2; ++Axis)
	{
		// Погрешность обратной проекции не должна превращать паузу в шаг.
		if (Target[Axis]<=Limits.Min[Axis]+UE_KINDA_SMALL_NUMBER) Target[Axis] = Limits.Min[Axis];
		else if (Target[Axis]>=Limits.Max[Axis]-UE_KINDA_SMALL_NUMBER) Target[Axis] = Limits.Max[Axis];
		else continue;

		bAtEdge[Axis] = true;
		// Отделяем диагональный вход от движения вдоль края. Дальше
		// сохраняем историю свободной оси, в том числе кадры без ввода.
		bEdgeTransition |= Target[Axis]!=Previous[Axis] || LastStep[Axis]!=0;
	}
	const bool bHadLag = !Current.Equals(Previous);
	const FVector2D Step = Target - Previous;
	Previous = Target;
	if (Seconds<=0 || PixelsPerCm<=0) return Target;
	const FVector2D Delta = Step*PixelsPerCm;
	const double Pixels = Delta.Size();
	constexpr double Jump = 20;
	constexpr double PixelTolerance = .01;
	if (SpeedRange.X>=SpeedRange.Y || LagSeconds<=0 || Pixels>=Jump-PixelTolerance)
	{
		*this = {Target,Target,PixelsPerCm};
		return Target;
	}
	const bool bTurn = LastStep.Dot(Delta)<0;
	if (!Step.IsZero() && (bTurn || bEdgeTransition))
		*this = {Target,Target,PixelsPerCm};

	// Учитываем время между отсчётами. Темп не должен скачком меняться
	// из-за целочисленного округления курсора или пачки событий.
	constexpr double AverageSeconds = .08;
	constexpr double SpeedTolerance = 20;
	const double Speed = ResponseSpeed;
	const double Interval = IdleSeconds+Seconds;
	AverageSpeed = LastStep.IsZero() ? Pixels/Interval :
		FMath::Lerp(AverageSpeed,Pixels/Seconds,FMath::Min(1.,Seconds/AverageSeconds));
	ResponseSpeed = FMath::Clamp(ResponseSpeed,AverageSpeed-SpeedTolerance,AverageSpeed+SpeedTolerance);

	// Одиночный пик от пропуска отличается от начала быстрого хода
	// по пройденному пути. Новый быстрый ход всегда начинаем сразу.
	const bool bFast = Pixels>=SpeedRange.Y*Seconds;
	const double PriorFastSpeed = LastFastSpeed;
	LastFastSpeed = bFast ? Pixels/Seconds : 0.;
	if (!bFast)
	{
		if (bMeasured) PeakPixels = FastPixels>Jump ? 0. : FMath::Max(PeakPixels,FastPixels);
		bMeasured = !LastStep.IsZero();
	}
	FastPixels = bFast ? FastPixels+Pixels : 0;
	ElapsedSeconds += Seconds;
	if (Step.IsZero())
	{
		IdleSeconds += Seconds;
		if (FinishSeconds<=Seconds) return Target;
		const double Alpha = Seconds/FinishSeconds;
		FinishSeconds -= Seconds;
		// В начале паузы закрываем зазор быстрее. Квадрат
		// оставшейся доли времени плавно замедляет вид до остановки.
		return FMath::Lerp(Current,Target,Alpha*(2.-Alpha));
	}
	// При редких отсчётах закрываем остаток за ожидаемую паузу.
	// Пока координата не меняется, срок достижения не продлевается.
	constexpr double StopSeconds = .033;
	// На медленной диагонали пиксели X и Y приходят по очереди.
	// Каждую ось измеряем с её прошлого шага, сначала от начала жеста.
	// Шум при пересчёте дробной геометрии не сбрасывает отсчёт.
	bool bFirstAxisStep = false;
	FVector2D AxisSpeed = FVector2D::ZeroVector;
	for (int Axis=0; Axis<2; ++Axis)
	{
		if (FMath::Abs(Delta[Axis])<=UE_KINDA_SMALL_NUMBER) continue;
		bFirstAxisStep |= AxisTime[Axis]==0.;
		AxisSpeed[Axis] = Delta[Axis]/(ElapsedSeconds-AxisTime[Axis]+Seconds);
		AxisTime[Axis] = ElapsedSeconds;
	}
	const double PriorPixels = LastStep.Size();
	FinishSeconds = FMath::Min(StopSeconds,IdleSeconds);
	IdleSeconds = 0;
	LastStep = Delta;
	constexpr double DirectSpeed = 600.;
	const FVector2D Remaining = Target-Current;
	if (bFast && (FastPixels>PeakPixels+PixelTolerance || Pixels>=DirectSpeed*Seconds-UE_KINDA_SMALL_NUMBER))
	{
		// Только при продолжающемся быстром ходе делим выброс между
		// обновлениями. Увеличение шага из-за длинного кадра и одинаковые
		// шаги курсора не считаем выбросом. После паузы начинаем заново.
		if (!PriorFastSpeed) return Target;
		const double Expected = FMath::Max(PriorPixels,PriorFastSpeed*Seconds);
		const double Travel = Remaining.Size()*PixelsPerCm;
		constexpr double FastLagSeconds = .008;
		const double Response = FMath::Min(FastLagSeconds,LagSeconds);
		const double Limit = FMath::Min3(PriorFastSpeed,LastFastSpeed,DirectSpeed)*Response;
		// Допуск на дробную координату и плавное ускорение в пикселях/с².
		constexpr double Acceleration = 1000.;
		const double Tolerance = FMath::Max(.25,Acceleration*Seconds*Seconds);
		// При резком разгоне сохраняем небольшую часть шага. С ростом
		// среднего темпа можно сильнее сгладить неровность отсчётов.
		const double Fraction = .25*FMath::Square(FMath::Min(1.,Speed/DirectSpeed));
		const double PeakLimit = Fraction*LastFastSpeed*FMath::Min(Response,Seconds);
		const double Peak = FMath::Min((Travel-Expected-Tolerance)*.5,PeakLimit);
		// Возвращаем остаток постепенно, в зависимости от времени кадра.
		const double Retained = (Travel-Pixels)*FMath::Max(0.,1.-Seconds/(2.*Response));
		const double Lag = FMath::Clamp(FMath::Max(Retained,Peak),0.,Limit);
		return Target - Remaining.GetSafeNormal()*(Lag/PixelsPerCm);
	}

	// В основном сглаживаем превышение шага над движением с прежним темпом.
	// Для малых шагов оставляем часть пикселя до следующего обновления.
	// При ускорении запас уменьшается до нуля, а при редких событиях
	// ограничен ещё и по времени с запасом на фазу опроса мыши.
	const double Weight = 1.-FMath::SmoothStep(SpeedRange.X,SpeedRange.Y,Speed);
	constexpr double StartLimit = .20;
	constexpr double DelayBudget = .026;
	constexpr double PeakLag = .24;
	const double Excess = FMath::Max(0.,Pixels-Speed*Seconds);
	constexpr double SlowLag = .42;
	const double Budget = FMath::Lerp(SlowLag,PeakLag,FMath::SmoothStep(.5*SpeedRange.X,SpeedRange.X,Speed));
	// Пик нужен для распознавания повторной пачки, но на мелком шаге
	// давняя пачка не должна навсегда сводить зазор почти к нулю.
	const double Peak = FMath::Min(PeakPixels,2.*Pixels);
	const double Limit = Budget*Pixels/FMath::Max3(Pixels,Peak,2.*Speed*Seconds);
	// Если кадр короче времени отклика, оставляем больше движения
	// на следующий кадр даже при шаге чуть короче ожидаемого.
	const double Share = FMath::Lerp(StartLimit,.02,FMath::Min(1.,Seconds/LagSeconds));
	// На выходе из медленного хода убираем эту долю раньше основного
	// сглаживания, чтобы не усиливать неровность округлённых шагов.
	const double Reserve = Excess*.9+Share*FMath::SmoothStep(.5,1.,Weight)*FMath::Min(Pixels,1.);
	double LagPixels = Weight*FMath::Min(Limit,Reserve);
	// Ограничение относится к новому шагу. Добавление старого остатка
	// здесь замедляло начало ровной дробной серии.
	LagPixels = FMath::Min(LagPixels,Pixels*FMath::Min(.5,LagSeconds/Seconds));
	LagPixels = FMath::Min(LagPixels,AxisSpeed.Size()*DelayBudget);
	if (bTurn && bHadLag) LagPixels = 0;
	if (bFirstAxisStep) LagPixels = FMath::Min(LagPixels,StartLimit);
	FVector2D Next = Target - Remaining.GetSafeNormal() * FMath::Min(LagPixels/PixelsPerCm,Remaining.Size()*.5);
	for (int Axis=0; Axis<2; ++Axis)
	{
		// Разворот внутри зазора не должен проталкивать вид в прежнюю сторону.
		if (Step[Axis]*Remaining[Axis]<0) Next[Axis] = Current[Axis];
		if (bAtEdge[Axis]) Next[Axis] = Target[Axis];
	}
	return Next;
}

void AYardController::CenterSanta()
{
	SavedSanta = FVector2D(Mode->Santa->GetActorLocation());
	if (Active == Mode->Santa)
	{
		CancelGesture();
		SetFocusPoint(SavedSanta);
	}
}

void AYardController::CenterView()
{
	if (TrackingMap()) return;
	if (Mode && Menu == EYardScreen::None && !Mode->bFinished && HasGameFocus() && !bPanning && !bDragging)
	{
		SetFocusPoint(FVector2D(Active->GetActorLocation()));
	}
}

void AYardController::BeginPan()
{
	if (TrackingMap()) return;
	FVector2D Screen;
	FVector Ground;
	if (Mode && Menu == EYardScreen::None && !Mode->bFinished && !bDragging && Pointer(Screen) && !Panel->BlocksWorldInput() &&
		GroundUnderPointer(Ground))
	{
		BreakClickSeries();
		DragGround = FVector2D(Ground);
		bFollowing = false;
		bPanning = true;
	}
}

void AYardController::EndPan()
{
	bPanning = false;
}

void AYardController::Open(EYardScreen Screen)
{
	if (!Mode || Mode->bFoundation) return;
	if (Screen != EYardScreen::None && (!Mode->CanUseHero() ||
		(Screen == EYardScreen::Shop && !Mode->CanShop()))) return;
	CancelGesture();
	Menu = Screen;
	Mode->Notice = FText::GetEmpty();
	UWidgetBlueprintLibrary::SetFocusToGameViewport();
	Mode->Changed();
}

void AYardController::ToggleBag()
{
	Open(Menu == EYardScreen::Bag ? EYardScreen::None : EYardScreen::Bag);
}

void AYardController::Heal()
{
	if (TrackingMap()) return;
	if (Mode && !Mode->bFoundation && Menu == EYardScreen::None) Mode->Heal();
}

void AYardController::Switch()
{
	if (Menu != EYardScreen::None) Open(EYardScreen::None);
	if (Mode && !Mode->bFinished && Mode->Santa->Health > 0)
	{
		Select(Active == Mode->Santa ? Mode->Survivor : Mode->Santa);
	}
}

bool AYardController::HasBuilder() const
{
	return Mode && !Mode->bFinished && Active == Mode->Survivor &&
		SelectedUnits.Num() == 1 && Mode->CanBuild(SelectedUnits[0].Get());
}

void AYardController::SetCommand(EYardCommand Choice, EYardKind Kind)
{
	CancelGesture();
	++ToolRevision;
	Command = Choice;
	Tool = Kind;
	Mode->ShowGrid(Tool!=EYardKind::None);
	QuarterTurns = 0;
	if (!Mode->bFoundation) Mode->Notice = FText::GetEmpty();
	Mode->Changed();
}

int32 AYardController::WorkerCount(bool LoadedOnly) const
{
	int32 Count = 0;
	for (const auto& Item : SelectedUnits)
		if (Item.IsValid() && Item->bWorker && Item->Health>0 && (!LoadedOnly || Item->HasLoad())) ++Count;
	return Count;
}

void AYardController::Choose(EYardCommand Choice)
{
	if (Mode->bFoundation || Mode->bFinished || Active->bSanta || SelectedUnits.IsEmpty()) return;
	if ((Choice == EYardCommand::Build || Choice == EYardCommand::Repair) && !HasBuilder()) return;
	if (Choice == EYardCommand::Gather || Choice == EYardCommand::Deliver)
	{
		if (!WorkerCount()) return;
		if (Choice == EYardCommand::Deliver && !WorkerCount(true))
		{
			Mode->Refuse(LOCTEXT("EmptyLoad","Нет груза для сдачи"));
			return;
		}
		if (!Mode->Headquarters())
		{
			Mode->Refuse(LOCTEXT("NeedHQ","Требуется готовый штаб"));
			return;
		}
	}
	SetCommand(Choice);
}

void AYardController::SetTool(EYardKind Choice)
{
	if (Choice != EYardKind::None && (!HasBuilder() || !IsYardBuilding(Choice)))
	{
		return;
	}
	if (!Mode->bFoundation && Choice != EYardKind::None && Command != EYardCommand::Build) return;
	SetCommand(Choice == EYardKind::None ? EYardCommand::None : Command,Choice);
}

void AYardController::RotatePlan()
{
	if (!Mode->bFoundation && !Mode->bFinished && IsYardBuilding(Tool) && HasBuilder())
	{
		QuarterTurns = (QuarterTurns+1)%4;
	}
}

void AYardController::Escape()
{
	if (TrackingMap())
	{
		Panel->EndMapDrag();
		return;
	}
	if (bRally)
	{
		bRally = false;
		Mode->Changed();
		return;
	}
	if (Menu != EYardScreen::None)
	{
		if (Panel->CancelTransfer()) return;
		Open(EYardScreen::None);
		return;
	}
	if (Tool != EYardKind::None || Command != EYardCommand::None)
	{
		DiscardPendingCommand();
		SetCommand(Tool != EYardKind::None ? Command : EYardCommand::None);
	}
}

void AYardController::DiscardPendingCommand()
{
	// До пересчёта навигации подтверждённого резерва ещё нет.
	Pending.RemoveAll([this](const FRequest& Order)
	{
		return Order.ToolVersion == ToolRevision &&
			(Order.Action != EYardCommand::None || (Tool != EYardKind::None && Order.Kind == Tool));
	});
}

bool AYardController::TrackingMap() const
{
	return Panel && Panel->TrackingMap();
}

void AYardController::CancelGesture()
{
	if (Panel) Panel->EndMapDrag();
	bRally = false;
	ClearPointerState();
}

// Общий сброс временного ввода без снятия флага, цели команды или контура.
void AYardController::ClearPointerState()
{
	BreakClickSeries();
	EndPan();
	bDragging = bMarquee = bKeepRow = false;
	PressedTarget.Reset();
	Hovered.Reset();
	bFollowing = false;
	if (Mode)
	{
		if (SelectedUnits.Num() == 1 && SelectedUnits[0].IsValid()) SelectedUnits[0]->Build->ClearPreview();
		if (Mode->bFinished)
		{
			Menu = EYardScreen::None;
			Pending.Reset();
			Command = EYardCommand::None;
			Tool = EYardKind::None;
			Mode->ShowGrid(false);
			MarkerUntil = 0;
			PruneSelection();
		}
	}
}

void AYardController::ForgetUnit(AYardCharacter* Unit)
{
	Unit->Build->ClearPreview();
	if (Mode->bFoundation && SelectedUnits.Contains(Unit) && Tool != EYardKind::None) SetTool(EYardKind::None);
	Pending.RemoveAll([Unit](const FRequest& Order){ return Order.Unit == Unit || Order.Target == Unit; });
	PruneSelection();
}

void AYardController::PruneSelection()
{
	const int32 Removed = SelectedUnits.RemoveAll([](const auto& Item){ return !YardInput::IsMobile(Item.Get()); });
	const int32 Lost = SelectedBuildings.RemoveAll([](const auto& Item){ return !YardInput::IsBuilding(Item.Get()); });
	if (Removed || Lost)
	{
		// После Tab режим жителей уже сброшен. Их выбор хранится и при управлении Клаусом.
		if (!Mode->bFoundation && Active == Mode->Survivor)
		{
			SetCommand(EYardCommand::None);
		}
		else
		{
			if (Lost) bRally = false;
			Mode->Changed();
		}
	}
}

bool AYardController::HasGameFocus() const
{
	const UGameViewportClient* Client = GetWorld()->GetGameViewport();
	return Client && Client->Viewport && Client->Viewport->HasFocus() &&
		FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive();
}

bool AYardController::Pointer(FVector2D& Screen) const
{
	FIntPoint Size;
	GetViewportSize(Size.X,Size.Y);
	return HasGameFocus() && GetMousePosition(Screen.X,Screen.Y) &&
		Screen.X >= 0 && Screen.Y >= 0 && Screen.X < Size.X && Screen.Y < Size.Y;
}

bool AYardController::GroundUnderPointer(FVector& Ground) const
{
	FVector Origin,Ray;
	if (!DeprojectMousePositionToWorld(Origin,Ray) || Ray.Z >= -UE_SMALL_NUMBER)
	{
		return false;
	}
	Ground = Mode->Construction.Terrain.UnderRay(Origin,Ray);
	return true;
}

bool AYardController::Cursor(FVector& Ground, AActor*& Target) const
{
	Target = nullptr;
	if (!GroundUnderPointer(Ground))
	{
		return false;
	}
	FHitResult Hit;
	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility),false,Hit))
	{
		Target = Hit.GetActor();
	}
	return Target != nullptr;
}

void AYardController::Dash()
{
	FVector Ground;
	FVector2D Screen;
	AActor* Target;
	if (Menu == EYardScreen::None && Active && Active->bSanta && Pointer(Screen) && !Panel->BlocksWorldInput() && Cursor(Ground,Target))
	{
		if (Active->Combat->Dash(Ground))
		{
			bFollowing = false;
		}
	}
}

void AYardController::Down()
{
	if (TrackingMap()) return;
	if (!Mode || Menu != EYardScreen::None || Mode->bFinished || bPanning || !Pointer(DragStart) || Panel->BlocksWorldInput())
	{
		return;
	}
	AActor* Target;
	const bool bHit = Cursor(Anchor,Target);
	if (bRally)
	{
		PlaceRally(Anchor,Target);
		return;
	}
	if (Active->bSanta)
	{
		bFollowing = false;
		if (auto* Part = Cast<AYardStructure>(Target); bHit && Part && !Mode->bFoundation)
		{
			if (Part->Kind == EYardKind::Store)
			{
				if (Mode->CanShop()) Open(EYardScreen::Shop);
				else Mode->Refuse(LOCTEXT("Closer","Подойдите к лавке"));
				return;
			}
			if (Part->Kind == EYardKind::Loot)
			{
				Mode->Collect(Part);
				return;
			}
		}
		if (bHit && YardInput::Identify(*Mode,Target) == YardInput::EHit::Ground)
		{
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
			++Issued.FindOrAdd(Mode->Santa.Get());
#endif
			const bool bEnter = !Mode->bArena && Mode->IsAtEntrance(Anchor);
			bFollowing = Active->Move(bEnter ? Mode->Entrance : Anchor,
				bEnter ? EYardMove::Enter : EYardMove::Point) && !bEnter;
			NextFollowAt = GetWorld()->GetTimeSeconds() + Mode->FollowInterval;
			LastFollowPoint = Anchor;
		}
		else if (bHit)
		{
			Active->Combat->Attack(Target);
		}
		return;
	}
	if (Tool != EYardKind::None && !bHit)
	{
		return;
	}
	bKeepRow = false;
	bDragging = true;
	DragEnd = DragStart;
	bShift = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
	PressedTarget = Tool == EYardKind::None && !ChoosingTarget() ? SelectionTarget(DragStart,Target) : Target;
}

void AYardController::FollowGround()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bFollowing || Now < NextFollowAt)
	{
		return;
	}
	FVector Point;
	AActor* Target;
	if (!Cursor(Point, Target) || YardInput::Identify(*Mode,Target) != YardInput::EHit::Ground ||
		(!Mode->bArena && Mode->IsAtEntrance(Point)) ||
		FVector::DistSquared2D(Point,LastFollowPoint) < FMath::Square(Mode->FollowDistance))
	{
		return;
	}
	// Отказ тоже ограничен по частоте. Недоступная точка не меняет принятый путь.
	NextFollowAt = Now + Mode->FollowInterval;
	LastFollowPoint = Point;
	CSV_CUSTOM_STAT_GLOBAL(YardFollowUpdates, 1, ECsvCustomStatOp::Accumulate);
	Active->Move(Point, EYardMove::Follow);
}

void AYardController::UpdateMarquee(FVector2D Screen)
{
	DragEnd = Screen;
	bMarquee |= YardInput::IsMarquee(DragStart, DragEnd, Mode->DragThreshold);
}

AYardStructure* AYardController::SingleBuilding() const
{
	auto* Part = SelectedBuildings.Num() == 1 ? SelectedBuildings[0].Get() : nullptr;
	return YardInput::IsBuilding(Part) ? Part : nullptr;
}

void AYardController::CollectBuildings(const FBox2D* Bounds, EYardKind Kind)
{
	FIntPoint Size;
	GetViewportSize(Size.X,Size.Y);
	for (TActorIterator<AYardStructure> It(GetWorld()); It; ++It)
	{
		FVector2D Center;
		if (YardInput::IsBuilding(*It) && (Kind == EYardKind::None || It->Kind == Kind) &&
			ProjectWorldLocationToScreen(It->GetActorLocation(),Center) && YardInput::InViewport(Center,Size) &&
			(!Bounds || Bounds->IsInsideOrOn(Center)))
		{
			SelectedBuildings.Add(*It);
		}
	}
}

namespace YardInput
{
	// Плоскость диска пересекается с четырьмя лучами рамки. Для клика все лучи совпадают.
	struct FArea
	{
		FBox2D Rect;
		FVector2D Corners[4];
		FVector Origin[4], Ray[4];

		FArea(const FBox2D& R,const FIntRect& View,const FMatrix& Inverse)
			: Rect(R), Corners{R.Min,{R.Min.X,R.Max.Y},R.Max,{R.Max.X,R.Min.Y}}
		{
			for (int I=0; I<4; ++I)
			{
				FSceneView::DeprojectScreenToWorld(Corners[I],View,Inverse,Origin[I],Ray[I]);
			}
		}

		bool Disk(const FTransform& Plane, FVector2D Center) const
		{
			if (Rect.IsInsideOrOn(Center)) return true;
			FVector2D Points[4];
			for (int I=0; I<4; ++I)
			{
				const FVector Start = Plane.InverseTransformPositionNoScale(Origin[I]);
				const FVector Direction = Plane.InverseTransformVectorNoScale(Ray[I]);
				if (FMath::IsNearlyZero(Direction.Z)) return false;
				Points[I] = FVector2D(Start-Direction*(Start.Z/Direction.Z));
			}
			for (int I=0; I<4; ++I)
				if (TouchesDisk(FVector2D::ZeroVector,AYardCharacter::DiskRadius,Points[I],Points[(I+1)%4])) return true;
			return false;
		}

		bool Limb(FVector2D A,FVector2D B,double Radius) const
		{
			if ((Rect.GetClosestPointTo(A)-A).SizeSquared()<=Radius*Radius ||
				(Rect.GetClosestPointTo(B)-B).SizeSquared()<=Radius*Radius) return true;
			// Если ось пересекает рамку, ближайшая точка может быть в середине стороны.
			for (int Axis=0; Axis<2; ++Axis)
			{
				if (B[Axis]==A[Axis]) continue;
				for (double Edge : {Rect.Min[Axis],Rect.Max[Axis]})
				{
					double T=(Edge-A[Axis])/(B[Axis]-A[Axis]);
					if (T>=0 && T<=1 && FMath::IsWithinInclusive((A+(B-A)*T)[1-Axis],Rect.Min[1-Axis],Rect.Max[1-Axis])) return true;
				}
			}
			for (auto Corner : Corners)
				if (TouchesDisk(Corner,Radius,A,B)) return true;
			return false;
		}
	};
}

AYardCharacter* AYardController::PickMobile(const FBox2D& Rect, bool bCollect)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardPickMobile);
	const ULocalPlayer* Local = GetLocalPlayer();
	FSceneViewProjectionData Data;
	if (!Local || !Local->ViewportClient || !Local->GetProjectionData(Local->ViewportClient->Viewport,Data)) return nullptr;
	const auto& View = Data.GetConstrainedViewRect();
	const FMatrix Matrix = Data.ComputeViewProjectionMatrix();
	const FMatrix Inverse = Matrix.Inverse();
	TArray<YardInput::FArea,TInlineAllocator<4>> Areas;
	if (bCollect)
	{
		for (auto R : Panel->VisibleAreas(Rect)) Areas.Emplace(R,View,Inverse);
	}
	else Areas.Emplace(Rect,View,Inverse);

	AYardCharacter* Best = nullptr;
	double BestDistance=0, BestDepth=0;
	auto Consider = [&](AYardCharacter* Unit)
	{
		if (!YardInput::IsMobile(Unit)) return;
		const FTransform Plane = Unit->DiskPlane();
		const FVector Feet = Plane.GetLocation();
		FVector2D Center;
		if (!FSceneView::ProjectWorldToScreen(Feet,View,Matrix,Center)) return;
		const double Depth = Matrix.TransformFVector4(FVector4(Feet,1)).W;
		const double Distance = (Rect.Min-Center).SizeSquared();
		if (Best && (Distance>BestDistance || (Distance==BestDistance && Depth>=BestDepth))) return;
		auto Touches = [&](const YardInput::FArea& Area)
		{
			if (Area.Disk(Plane,Center)) return true;
			// С запасом отсеиваем далёкие модели до чтения текущей позы.
			const double PixelsPerCm = .5*View.Width()*Data.ProjectionMatrix.M[0][0]/Depth;
			if ((Area.Rect.GetClosestPointTo(Center)-Center).SizeSquared()>FMath::Square(400.*PixelsPerCm)) return false;
			const auto* Mesh = Unit->GetMesh();
			auto Project = [&](FVector World)
			{
				FVector2D P;
				FSceneView::ProjectWorldToScreen(World,View,Matrix,P);
				return P;
			};
			const FVector2D Hat=Project(Mesh->GetSocketTransform(TEXT("head")).TransformPosition(FVector(14,0,0)));
			const FVector2D Hips=Project(Mesh->GetSocketLocation(TEXT("pelvis")));
			// Капсулы в проекции с запасом на толщину модели и перспективу.
			const double Scale=PixelsPerCm*1.25;
			if (Area.Limb(Hips,Hat,18*Scale)) return true;
			struct FLimb { FName Root, Joint, End; };
			static const FLimb Limbs[]={
				{TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l")},
				{TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r")},
				{TEXT("thigh_l"),TEXT("calf_l"),TEXT("ball_l")},
				{TEXT("thigh_r"),TEXT("calf_r"),TEXT("ball_r")}};
			for (const auto& L : Limbs)
			{
				const auto Joint=Project(Mesh->GetSocketLocation(L.Joint));
				if (Area.Limb(Project(Mesh->GetSocketLocation(L.Root)),Joint,11*Scale) ||
					Area.Limb(Joint,Project(Mesh->GetSocketLocation(L.End)),13*Scale)) return true;
			}
			return false;
		};
		if (!Areas.ContainsByPredicate(Touches)) return;
		if (bCollect) SelectedUnits.Add(Unit);
		else
		{
			Best=Unit;
			BestDistance=Distance;
			BestDepth=Depth;
		}
	};
	Consider(Mode->Survivor);
	for (const auto& Unit : Mode->Fighters) Consider(Unit.Get());
	return Best;
}

AActor* AYardController::SelectionTarget(FVector2D Point, AActor* Hit)
{
	if (Mode->bFoundation) return Hit;
	if (auto* Unit=PickMobile(FBox2D(Point,Point),false)) return Unit;
	return YardInput::IsMobile(Cast<AYardCharacter>(Hit)) ? nullptr : Hit;
}

void AYardController::ConfirmSelection()
{
	CSV_CUSTOM_STAT_GLOBAL(YardSelectionUpdates, 1, ECsvCustomStatOp::Accumulate);
	const auto Previous = LastClick;
	BreakClickSeries();
	if (Command!=EYardCommand::None)
	{
		Command=EYardCommand::None;
		++ToolRevision;
		Mode->Notice=FText::GetEmpty();
	}
	auto* Unit = Cast<AYardCharacter>(PressedTarget.Get());
	auto* Building = Cast<AYardStructure>(PressedTarget.Get());
	if (bMarquee)
	{
		SelectedUnits.Reset();
		SelectedBuildings.Reset();
		FBox2D Rect(ForceInit);
		Rect += DragStart;
		Rect += DragEnd;
		if (!Mode->bFoundation) PickMobile(Rect,true);
		else for (TActorIterator<AYardCharacter> It(GetWorld()); It; ++It)
		{
			FVector2D Center;
			if (YardInput::IsMobile(*It) && ProjectWorldLocationToScreen(It->GetActorLocation(),Center)
				&& Rect.IsInsideOrOn(Center))
			{
				SelectedUnits.Add(*It);
			}
		}
		if (SelectedUnits.IsEmpty())
		{
			if (Mode->bFoundation) CollectBuildings(&Rect, EYardKind::None);
			else for (const auto& Area : Panel->VisibleAreas(Rect)) CollectBuildings(&Area,EYardKind::None);
		}
	}
	else if (YardInput::IsMobile(Unit))
	{
		SelectedBuildings.Reset();
		if (!bShift)
		{
			SelectedUnits.Reset();
		}
		if (!SelectedUnits.RemoveSingle(Unit))
		{
			SelectedUnits.Add(Unit);
		}
	}
	else if (YardInput::IsBuilding(Building))
	{
		SelectedUnits.Reset();
		const double Now = FPlatformTime::Seconds();
		if (bShift)
		{
			if (!SelectedBuildings.RemoveSingle(Building))
			{
				SelectedBuildings.Add(Building);
			}
		}
		else if (Previous.Get() == Building && YardInput::IsDoubleClick(LastClickTime,LastClickPoint,
			Now,DragEnd,Mode->DoubleClickSeconds,Mode->DoubleClickPixels))
		{
			SelectedBuildings.Reset();
			CollectBuildings(nullptr, Building->Kind);
		}
		else
		{
			SelectedBuildings.Reset();
			SelectedBuildings.Add(Building);
			LastClick = Building;
			LastClickTime = Now;
			LastClickPoint = DragEnd;
		}
	}
	else if (!bShift)
	{
		SelectedUnits.Reset();
		SelectedBuildings.Reset();
	}
	Mode->Changed();
}

void AYardController::Up()
{
	if (TrackingMap()) return;
	bFollowing = false;
	if (bPanning)
	{
		return;
	}
	FVector2D Screen = FVector2D::ZeroVector;
	const bool bWorldRelease = bDragging && !Mode->bFinished && Pointer(Screen);
	if (bWorldRelease && ChoosingTarget() && !Panel->BlocksWorldInput())
	{
		bDragging = false;
		ConfirmCommand();
		PressedTarget.Reset();
		return;
	}
	if (bWorldRelease && !Mode->bFoundation && !ChoosingTarget() && Tool == EYardKind::None)
	{
		UpdateMarquee(Screen);
	}
	if (bWorldRelease && (!Panel->BlocksWorldInput() || (!Mode->bFoundation && bMarquee)))
	{
		if (Tool == EYardKind::None)
		{
			if (Mode->bFoundation) UpdateMarquee(Screen);
			ConfirmSelection();
			bDragging = bMarquee = false;
			PressedTarget.Reset();
			return;
		}
		else
		{
			FVector Ground;
			AActor* Target;
			if (HasBuilder() && Cursor(Ground,Target))
			{
				// При отказе оставляем цену и причину у всего ряда до движения указателя.
				bDragging = false;
				bKeepRow = true;
				DragEnd = Screen;
				Request({SelectedUnits[0],Tool,Anchor,Ground,nullptr,ToolRevision,EYardCommand::None,QuarterTurns});
				return;
			}
		}
	}
	CancelGesture();
}

void AYardController::ToggleSkills()
{
	Open(Menu == EYardScreen::Skills ? EYardScreen::None : EYardScreen::Skills);
}

void AYardController::SlotKey(int32 Index)
{
	if (TrackingMap()) return;
	if (!Mode || Mode->bFinished || Menu!=EYardScreen::None || !HasGameFocus()) return;
	if (Mode->bFoundation)
	{
		if (Index==4) Dash();
		return;
	}
	if (!Active->bSanta)
	{
		if (Index<4) Number(Index);
		else if (Index==7) RotatePlan();
		return;
	}
	FVector Point = Active->GetActorLocation();
	AActor* Target = nullptr;
	if (!Panel->BlocksWorldInput()) Cursor(Point,Target);
	if (Active->Combat->Use(Mode->Hero.Bar[Index],Point,Target)) bFollowing = false;
}

void AYardController::Learn(int32 Index)
{
	if (Menu != EYardScreen::Skills || !Mode->CanUseHero()) return;
	if (!Mode->Hero.Learn(EYardSkill(Index))) Mode->Refuse(LOCTEXT("Locked","Уже изучено или не выполнены условия"));
	else Mode->Refuse(LOCTEXT("Learned","Изучено · выберите место"));
}

void AYardController::Assign(int32 Index,int32 Destination)
{
	if (Menu != EYardScreen::Skills || !Mode->CanUseHero()) return;
	if (!Mode->Hero.Assign(EYardSkill(Index),Destination)) Mode->Refuse(LOCTEXT("Type","Проверьте тип и изучение"));
	else Mode->Refuse(LOCTEXT("Assigned","Раскладка изменена"));
}

void AYardController::Number(int32 Index)
{
	if (!Mode || Mode->bFinished || Mode->bFoundation || Active->bSanta) return;
	PruneSelection();
	if (IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl))
	{
		Groups[Index] = SelectedUnits;
		Mode->Refuse(FText::Format(LOCTEXT("Saved","Группа {0} сохранена"),Index+1));
		return;
	}
	SetTool(EYardKind::None);
	SelectedBuildings.Reset();
	SelectedUnits = Groups[Index];
	PruneSelection();
	Mode->Changed();
}

void AYardController::PickUnit(int32 Index)
{
	if (Mode->bFinished || Active->bSanta || !SelectedUnits.IsValidIndex(Index)) return;
	auto Unit = SelectedUnits[Index];
	if (!YardInput::IsMobile(Unit.Get())) return;
	SetTool(EYardKind::None);
	SelectedUnits = {Unit};
	Mode->Changed();
}

void AYardController::Halt(bool bHold)
{
	if (Mode->bFinished || Active->bSanta) return;
	SetTool(EYardKind::None);
	Pending.RemoveAll([this](const FRequest& Order){ return SelectedUnits.Contains(Order.Unit); });
	for (auto& Unit : SelectedUnits)
	{
		if (!YardInput::IsMobile(Unit.Get())) continue;
		Unit->StopOrder();
		Unit->bHolding = bHold;
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
		++Issued.FindOrAdd(Unit);
#endif
	}
	Mode->Changed();
}

void AYardController::PlaceRally(FVector Point,AActor* Target)
{
	bRally = false;
	auto* Structure = Cast<AYardStructure>(Target);
	auto* Resource = Structure && Structure->IsSource() ? Structure : nullptr;
	if (!Resource && ((Structure && !Structure->bOpen) || !Mode->CanRally(Point)))
	{
		Mode->Refuse(LOCTEXT("InvalidRally","Здесь нельзя поставить флаг"));
		return;
	}
	bool Rejected = false;
	for (auto& Selected : SelectedBuildings)
	{
		if (!Selected.IsValid() || !Selected->IsRecruiter() || !Selected->bComplete) continue;
		if (Resource && Selected->Kind!=EYardKind::Headquarters) Rejected = true;
		else Selected->SetRally(Point,Resource);
	}
	if (Rejected) Mode->Refuse(LOCTEXT("OnlyHQ","Казарма · укажите землю"));
	else
	{
		Mode->Notice = FText::GetEmpty();
		Mode->Changed();
	}
}

bool AYardController::SendWorkers(AYardStructure* Target,EYardCommand Action,bool FromPanel)
{
	const bool Deliver = Action==EYardCommand::Deliver;
	if (!IsValid(Target) || !Target->bComplete || Target->Health<=0 ||
		(Deliver ? Target->Kind!=EYardKind::Headquarters : !Target->IsSource()) || !WorkerCount(Deliver))
		return false;

	// Версия одна для всего отряда. Успех соседа не должен стереть причину частичного отказа.
	const uint32 Revision = FromPanel ? ToolRevision : 0;
	if (!Mode->Notice.IsEmpty())
	{
		Mode->Notice = FText::GetEmpty();
		Mode->Changed();
	}
	for (auto Unit : SelectedUnits)
	{
		if (!YardInput::IsMobile(Unit.Get()) || !Unit->bWorker || (Deliver && !Unit->HasLoad())) continue;
		Request({Unit,EYardKind::None,{},Target->GetActorLocation(),Target,Revision,Action});
	}
	return true;
}

void AYardController::ConfirmCommand()
{
	using namespace YardInput;
	auto* Target = PressedTarget.Get();
	auto* Part = Cast<AYardStructure>(Target);
	const EHit Hit = Identify(*Mode,Target);
	const auto Action = Command;
	auto Invalid = [this]{ Mode->Refuse(LOCTEXT("WrongTarget","Неподходящая цель")); };
	switch (Action)
	{
	case EYardCommand::Move:
		if (Hit!=EHit::Ground) return Invalid();
		break;
	case EYardCommand::Attack:
		if (Hit!=EHit::Santa || !SelectedUnits.ContainsByPredicate([Target](const auto& Unit)
			{ return Unit.IsValid() && Unit->Combat->CanAttack(Target); }))
			return Invalid();
		break;
	case EYardCommand::Repair:
		if (!HasBuilder() || Hit!=EHit::Damaged)
		{
			Mode->Refuse(Hit==EHit::Full ? LOCTEXT("Full","Ремонт не нужен") :
				LOCTEXT("NeedRepair","Укажите повреждённую готовую постройку"));
			return;
		}
		break;
	case EYardCommand::Gather:
	case EYardCommand::Deliver:
		if (!SendWorkers(Part,Action,true)) Invalid();
		return;
	default:
		return;
	}
	const uint32 Revision=ToolRevision;
	for (auto Unit : SelectedUnits)
	{
		if (!IsMobile(Unit.Get()) || (Action==EYardCommand::Attack && !Unit->Combat->CanAttack(Target))) continue;
		Request({Unit,Action==EYardCommand::Repair ? EYardKind::Repair : EYardKind::None,
			Anchor,Anchor,Action==EYardCommand::Move ? nullptr : Target,Revision,Action});
	}
}

void AYardController::Right()
{
	if (TrackingMap()) return;
	BreakClickSeries();
	using namespace YardInput;
	FVector2D Screen;
	if (!Mode || Mode->bFinished || Active->bSanta || bPanning || !Pointer(Screen))
	{
		return;
	}
	PruneSelection();
	const bool bHud = Panel->BlocksWorldInput();
	if (!bHud && ChoosingTarget())
	{
		Escape();
		return;
	}
	const bool bPlacement = Tool != EYardKind::None;
	AActor* Target = nullptr;
	FVector Ground = FVector::ZeroVector;
	if (!bHud && !bPlacement && !Mode->bFoundation && !SelectedBuildings.IsEmpty() &&
		SelectedBuildings.ContainsByPredicate([](const auto& Item){ return Item.IsValid() && Item->IsRecruiter() && Item->bComplete; }))
	{
		if (bRally) Escape();
		else if (Cursor(Ground,Target)) PlaceRally(Ground,Target);
		else Mode->Refuse(LOCTEXT("Outside","Здесь нельзя поставить флаг"));
		return;
	}
	if (!bHud && !bPlacement && !SelectedUnits.IsEmpty())
	{
		Cursor(Ground,Target);
	}
	if (!Mode->bFoundation && !bPlacement && !bHud)
	{
		auto* Part = Cast<AYardStructure>(Target);
		if (Part && SendWorkers(Part,Part->IsSource() ? EYardCommand::Gather : EYardCommand::Deliver,false)) return;
	}
	const EOrder ClickOrder = RightClick(bHud,bPlacement,!SelectedUnits.IsEmpty(),HasBuilder(),Identify(*Mode,Target));
	switch (ClickOrder)
	{
	case EOrder::CancelPlacement:
		Escape();
		break;
	case EOrder::Move:
	case EOrder::Attack:
		for (auto& Item : SelectedUnits)
		{
			Request({Item,EYardKind::None,Ground,Ground,ClickOrder == EOrder::Attack ? Target : nullptr});
		}
		break;
	case EOrder::Repair:
		Request({SelectedUnits[0],EYardKind::Repair,Ground,Ground,Target});
		break;
	case EOrder::NeedBuilder:
		Mode->Refuse(LOCTEXT("NeedBuilder", "Выберите одного строителя"));
		break;
	case EOrder::Building:
		Mode->Refuse(LOCTEXT("Building", "Укрепление ещё строится"));
		break;
	case EOrder::NoRepair:
		Mode->Refuse(LOCTEXT("Full", "Ремонт не нужен"));
		break;
	case EOrder::Invalid:
		Mode->Refuse(LOCTEXT("Unavailable", "Цель недоступна"));
		break;
	default:
		break;
	}
}

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
int32 AYardController::IssuedCount(AYardCharacter* Unit) const
{
	return Issued.FindRef(Unit);
}
#endif

void AYardController::Request(FRequest Order)
{
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	++Issued.FindOrAdd(Order.Unit);
#endif
	Pending.RemoveAll([&](const FRequest& R){ return R.Unit == Order.Unit; });
	if (!Order.Unit->bSanta && Mode->NavigationPending())
	{
		Pending.Add(Order);
	}
	else
	{
		Issue(Order);
	}
}

void AYardController::Issue(const FRequest& Order)
{
	AYardCharacter* Unit = Order.Unit.Get();
	if (!Unit || Unit->Health <= 0 || Mode->bFinished || Order.Target.IsStale())
	{
		return;
	}
	AActor* Target = Order.Target.Get();
	auto* Structure = Cast<AYardStructure>(Target);
	EYardKind Kind = Order.Kind;
	const bool ResourceOrder = Order.Action==EYardCommand::Gather || Order.Action==EYardCommand::Deliver;
	if (ResourceOrder)
	{
		if (!Structure || (Order.Action==EYardCommand::Deliver && !Unit->HasLoad()) || !Unit->Gather(Structure)) return;
	}
	else if (Kind != EYardKind::None)
	{
		if (!Unit->Build->Order(Kind,Order.Start,Order.Ground,Structure,Order.Rotation))
		{
			return;
		}
		// Завершение отложенной проверки не должно закрыть уже другой контур.
		if (Kind != EYardKind::Repair && ToolRevision == Order.ToolVersion)
		{
			SetTool(EYardKind::None);
		}
	}
	else if (Target)
	{
		if (!Unit->Combat->Attack(Target))
		{
			return;
		}
		Kind = EYardKind::Santa;
	}
	else if (!Unit->Move(Order.Ground))
	{
		return;
	}
	if (Order.Action!=EYardCommand::None && ToolRevision==Order.ToolVersion && ChoosingTarget())
	{
		const FText Failure = Mode->Notice;
		SetCommand(EYardCommand::None);
		if (ResourceOrder && !Failure.IsEmpty()) Mode->Refuse(Failure);
	}
	if (!ResourceOrder && !Mode->Notice.IsEmpty())
	{
		Mode->Notice = FText::GetEmpty();
		Mode->Changed();
	}
	MarkerKind = Kind;
	MarkerLocation = Target ? Target->GetActorLocation() : Order.Ground;
	MarkerUntil = GetWorld()->GetTimeSeconds() + Mode->MarkerSeconds;
}

bool FYardMapCollectionWindow::ShouldDelay(double Now, bool bMoved)
{
	constexpr double RestSeconds = .5;
	constexpr double MaxSeconds = 4.;
	// При удержании без движения запросы продолжаются до полусекунды.
	// Перерыв между захватами считаем от последнего запроса.
	if (bCheckBreak && Now - LastRequest >= RestSeconds) Start = -1.;
	bCheckBreak = false;
	if (Now < ResumeAt) return false;
	if (Start >= 0. && Now - Start >= MaxSeconds)
	{
		// Даже при пропуске кадров даём движку полный интервал для сборки.
		Start = -1.;
		ResumeAt = Now + RestSeconds;
		return false;
	}
	if (bMoved)
	{
		if (Start < 0.) Start = Now;
		LastMove = Now;
	}
	else if (Now - LastMove >= RestSeconds)
	{
		// Только неподвижный кадр на границе покоя прерывает серию запросов.
		Start = -1.;
	}
	if (Start < 0.) return false;
	LastRequest = Now;
	return true;
}

void AYardController::PlayerTick(float DeltaSeconds)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardPlayerTick);
	Super::PlayerTick(DeltaSeconds);
	// При 720p часть карты внутри полосы прокрутки. Сначала показываем точку отпускания или отмены.
	const bool bAllowEdgeScroll = !bMapJustEnded;
	bMapJustEnded = false;
	if (!Mode || Mode->bFinished)
	{
		return;
	}
	if (Menu == EYardScreen::Shop && !Mode->CanShop()) Open(EYardScreen::None);
	if (Menu != EYardScreen::None)
	{
		if (!HasGameFocus()) Panel->CancelTransfer();
		return;
	}
	PruneSelection();
	if (!Pending.IsEmpty() && !Mode->NavigationPending())
	{
		for (const FRequest& Order : Pending)
		{
			Issue(Order);
		}
		Pending.Reset();
	}
	Hovered.Reset();
	if (TrackingMap())
	{
		if (Panel->UpdateMapDrag() && MapMotion)
		{
			const FVector2D Next = MapMotion->Advance(CameraCenter(),CameraLimits(),DeltaSeconds,Mode->MapSpeedRange,Mode->MapLagSeconds);
			const bool bMoved = Next != CameraCenter();
			if (bMoved) SetFocusPoint(Next);
			// Плановая сборка может занять целый кадр. Пока ведут карту, просим отсрочку на один кадр.
			if (!Mode->bFoundation && GEngine && MapCollection.ShouldDelay(FPlatformTime::Seconds(), bMoved))
			{
				GEngine->DelayGarbageCollection();
				LastMapDelayFrame = GFrameCounter;
			}
		}
		return;
	}
	FVector2D Screen;
	if (!Pointer(Screen))
	{
		if (!HasGameFocus() && !Mode->bFoundation && (Command!=EYardCommand::None || bRally)) SetCommand(EYardCommand::None);
		else CancelGesture();
		return;
	}
	if (bPanning)
	{
		FVector Ground;
		if (GroundUnderPointer(Ground))
		{
			// Смещение на плоскости двора, в том числе у границ, где часть смещения отброшена.
			const FVector2D Old(CameraFocus);
			SetFocusPoint(Old + DragGround - FVector2D(Ground));
			DragGround = FVector2D(Ground) + FVector2D(CameraFocus) - Old;
		}
		return;
	}
	FIntPoint Size;
	GetViewportSize(Size.X,Size.Y);
	const FVector2D Next = YardInput::Scroll(FVector2D(CameraFocus),Screen,FVector2D(Size),Mode->EdgePixels,
		Mode->ScrollSpeed * DeltaSeconds, CameraLimits(), bAllowEdgeScroll && !bDragging);
	if (Next != FVector2D(CameraFocus))
	{
		SetFocusPoint(Next);
	}
	// Постоянный HUD перехватывает приказы, но сохраняет прокрутку у края.
	if (Panel->BlocksWorldInput())
	{
		if (!Mode->bFoundation && !ChoosingTarget() && bDragging && Tool == EYardKind::None) UpdateMarquee(Screen);
		if (Tool != EYardKind::None)
		{
			if (HasBuilder()) SelectedUnits[0]->Build->ClearPreview();
		}
		return;
	}
	if (Active->bSanta)
	{
		FollowGround();
		return;
	}

	if (bDragging && Tool == EYardKind::None)
	{
		if (!ChoosingTarget()) UpdateMarquee(Screen);
		return;
	}
	FVector Ground;
	AActor* Target;
	Cursor(Ground,Target);
	if (Tool == EYardKind::None && !ChoosingTarget() && !bRally)
	{
		Target = SelectionTarget(Screen,Target);
	}
	if (Target)
	{
		if (Tool != EYardKind::None)
		{
			bKeepRow &= Screen == DragEnd;
			if (HasBuilder()) SelectedUnits[0]->Build->Preview(Tool,(bDragging || bKeepRow) ? Anchor : Ground,Ground,QuarterTurns);
		}
		else if (Target->IsA<AYardCharacter>() || Target->IsA<AYardStructure>())
		{
			Hovered = Target;
		}
	}
	else if (Tool != EYardKind::None)
	{
		if (HasBuilder()) SelectedUnits[0]->Build->ClearPreview();
	}
}

void AYardController::ResetYard()
{
	UGameplayStatics::OpenLevel(this,TEXT("/Game/Maps/TestCourtyard"),true,
		Mode->bFoundation ? TEXT("YardRun=1") : TEXT("YardRun=2"));
}

#undef LOCTEXT_NAMESPACE
