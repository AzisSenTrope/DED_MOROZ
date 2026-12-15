#include "YardBuildVisual.h"

#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

UStaticMeshComponent* YardVisual::Block(AActor& Owner, USceneComponent* Parent, FVector Center, FVector Size, const TCHAR* Material)
{
	auto* Part = NewObject<UStaticMeshComponent>(&Owner);
	Part->SetCanEverAffectNavigation(false);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Parent)
	{
		Part->SetupAttachment(Parent);
	}
	Part->SetRelativeLocation(Center);
	Part->SetRelativeScale3D(Size / 100.);
	Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Part->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, Material));
	Part->RegisterComponent();
	return Part;
}

void YardVisual::FWorkGauge::Update(float Fraction, int32 NewSeconds)
{
	Bar->SetPercent(TOptional<float>(Fraction));
	if (Seconds != NewSeconds)
	{
		Seconds = NewSeconds;
		Countdown->SetText(FText::Format(NSLOCTEXT("YardWork", "Time", "   {0} с"), Seconds));
	}
}

UWidgetComponent* YardVisual::Label(AActor& Owner, USceneComponent* Parent, FVector At, const FText& Text,
	FLinearColor Color, FWorkGauge* Gauge)
{
	auto* Tag = NewObject<UWidgetComponent>(&Owner);
	Tag->SetCanEverAffectNavigation(false);
	Tag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Parent)
	{
		Tag->SetupAttachment(Parent);
	}
	Tag->SetRelativeLocation(At);
	Tag->SetWidgetSpace(EWidgetSpace::Screen);
	Tag->SetDrawAtDesiredSize(true);
	const auto Font = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Gauge ? 14 : 12);
	TSharedRef<SWidget> Content = SNew(STextBlock)
		.Font(Font)
		.ColorAndOpacity(Color)
		.Justification(ETextJustify::Center)
		.Text(Text);
	if (Gauge)
	{
		Gauge->Seconds = INDEX_NONE;
		Content = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Content]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SAssignNew(Gauge->Countdown, STextBlock).Font(Font).ColorAndOpacity(FLinearColor::White)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 4)
			[
				SNew(SBox).HeightOverride(9).MinDesiredWidth(148)
				[
					SAssignNew(Gauge->Bar, SProgressBar)
					.FillImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
					.FillColorAndOpacity(Color)
				]
			];
	}
	Tag->SetSlateWidget(
		SNew(SBorder)
		.Visibility(EVisibility::HitTestInvisible)
		.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
		.BorderBackgroundColor(FLinearColor(0.01f, 0.03f, 0.065f, 0.9f))
		.Padding(FMargin(7.f, 2.f))
		[
			Content
		]);
	Tag->RegisterComponent();
	return Tag;
}
