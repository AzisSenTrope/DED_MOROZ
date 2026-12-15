#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "YardTypes.h"
#include "YardController.generated.h"

class AYardCharacter;
class AYardMode;
class AYardStructure;
class UYardHUD;
class UInputMappingContext;
class IInputProcessor;

struct FYardMapMotion
{
	FVector2D Previous;
	FVector2D Target;
	double PixelsPerCm;
	double IdleSeconds = 0;
	double ElapsedSeconds = 0;
	FVector2D AxisTime = FVector2D::ZeroVector;
	double AverageSpeed = 0;
	double ResponseSpeed = 0;
	FVector2D LastStep = FVector2D::ZeroVector;
	double FinishSeconds = 0;
	double FastPixels = 0;
	double LastFastSpeed = 0;
	double PeakPixels = 0;
	bool bMeasured = false;

	FVector2D Advance(FVector2D Current, const FBox2D& Limits, double Seconds, FVector2D SpeedRange, double LagSeconds);
};

struct FYardMapCollectionWindow
{
	bool ShouldDelay(double Now, bool bMoved);
	void BeginDrag(bool bHadFreeFrame = true) { bCheckBreak = bHadFreeFrame; }

private:
	double Start = -1.;
	double LastMove = -1.;
	double LastRequest = -1.;
	double ResumeAt = 0.;
	bool bCheckBreak = false;
};

UCLASS()
class AYardController : public APlayerController
{
	GENERATED_BODY()

public:
	AYardController();

	UPROPERTY()
	TObjectPtr<AYardCharacter> Active;
	UPROPERTY()
	TObjectPtr<UYardHUD> Panel;

	TArray<TWeakObjectPtr<AYardCharacter>> SelectedUnits;
	TArray<TWeakObjectPtr<AYardStructure>> SelectedBuildings;
	AYardStructure* SingleBuilding() const;
	EYardScreen Menu = EYardScreen::None;
	void Open(EYardScreen Screen);
	void ToggleBag();
	void ToggleSkills();
	void SlotKey(int32 Index);
	void Learn(int32 Index);
	void Assign(int32 Index,int32 Destination);
	void Heal();
	void Halt(bool bHold);
	EYardCommand Command = EYardCommand::None;
	bool ChoosingTarget() const { return Command != EYardCommand::None && Command != EYardCommand::Build; }
	void Choose(EYardCommand Choice);
	void PickUnit(int32 Index);
	bool bRally = false;
	void PlaceRally(FVector Point,AActor* Target);
	void BreakClickSeries() { LastClick.Reset(); }
	TWeakObjectPtr<AActor> Hovered;
	bool bMarquee = false;
	FVector2D DragStart = FVector2D::ZeroVector;
	FVector2D DragEnd = FVector2D::ZeroVector;
	FVector MarkerLocation = FVector::ZeroVector;
	double MarkerUntil = 0;
	EYardKind MarkerKind = EYardKind::None;
	EYardKind Tool = EYardKind::None;

	void Connect(AYardMode* WorldMode);
	void CenterSanta();
	void SetFocusPoint(FVector2D Point);
	void StartMapMotion(double PixelsPerCm);
	void MoveOnMap(FVector2D Target);
	void StopMapMotion();
	FVector2D CameraCenter() const { return FVector2D(CameraFocus); }
	void Select(AYardCharacter* Unit);
	bool HasBuilder() const;
	int32 WorkerCount(bool LoadedOnly=false) const;
	void SetTool(EYardKind Choice);
	void RotatePlan();
	uint8 QuarterTurns = 0;
	void Escape();
	void ResetYard();
	void CancelGesture();
	void ClearPointerState();
	bool TrackingMap() const;
	void ForgetUnit(AYardCharacter* Unit);
	bool HasGameFocus() const;

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	AActor* GetCameraTarget() const { return FreeView.Get(); }
	FVector2D PeekDragGround() const { return DragGround; }
	FVector PeekCameraFocus() const { return CameraFocus; }
	int32 IssuedCount(AYardCharacter* Unit) const;
#endif

protected:
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY()
	TObjectPtr<AYardMode> Mode;
	UPROPERTY()
	TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY()
	TObjectPtr<AActor> FreeView;

	FVector2D SavedSurvivor;
	FVector2D SavedSanta;
	TOptional<FYardMapMotion> MapMotion;
	FYardMapCollectionWindow MapCollection;
	uint64 LastMapDelayFrame = 0;
	bool bMapJustEnded = false;
	FBox2D CameraLimits() const;
	FVector CameraFocus;
	bool bPanning = false;
	FVector2D DragGround = FVector2D::ZeroVector;
	void BeginPan();
	void EndPan();
	void CenterView();
	bool GroundUnderPointer(FVector& Ground) const;
	FVector CameraOffset;
	TSharedPtr<IInputProcessor> EscapeHandler;

	struct FRequest
	{
		TWeakObjectPtr<AYardCharacter> Unit;
		EYardKind Kind;
		FVector Start;
		FVector Ground;
		TWeakObjectPtr<AActor> Target;
		uint32 ToolVersion = 0;
		EYardCommand Action = EYardCommand::None;
		uint8 Rotation = 0;
	};
	TArray<FRequest> Pending;
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
	TMap<TWeakObjectPtr<AYardCharacter>, int32> Issued;
#endif
	TArray<TWeakObjectPtr<AYardCharacter>> Groups[4];
	void Number(int32 Index);
	bool bFollowing = false;
	FVector LastFollowPoint = FVector::ZeroVector;
	double NextFollowAt = 0;
	void FollowGround();
	bool bDragging = false;
	bool bShift = false;
	bool bKeepRow = false;
	FVector Anchor;
	uint32 ToolRevision = 0;
	TWeakObjectPtr<AActor> PressedTarget;
	TWeakObjectPtr<AYardStructure> LastClick;
	double LastClickTime = 0;
	FVector2D LastClickPoint = FVector2D::ZeroVector;
	void CollectBuildings(const FBox2D* Bounds, EYardKind Kind);

	void Request(FRequest Order);
	void SetCommand(EYardCommand Choice, EYardKind Kind = EYardKind::None);
	void DiscardPendingCommand();
	void ConfirmCommand();
	bool SendWorkers(AYardStructure* Target, EYardCommand Action, bool FromPanel);
	void Issue(const FRequest& Order);
	void Switch();
	void Dash();
	void Down();
	void Up();
	void Right();
	void UpdateMarquee(FVector2D Screen);
	void ConfirmSelection();
	AYardCharacter* PickMobile(const FBox2D& Rect, bool bCollect);
	AActor* SelectionTarget(FVector2D Point, AActor* Hit);
	void PruneSelection();
	bool Pointer(FVector2D& Screen) const;
	bool Cursor(FVector& Ground, AActor*& Target) const;
};
