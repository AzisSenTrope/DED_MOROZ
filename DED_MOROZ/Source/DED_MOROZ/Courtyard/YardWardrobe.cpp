#include "YardWardrobe.h"

#include "Animation/AnimSequence.h"
#include "Components/Image.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "YardCharacter.h"

namespace YardWardrobe
{
	using Item = EYardItem;
	constexpr auto Ball = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	constexpr auto Round = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	constexpr auto Block = TEXT("/Engine/BasicShapes/Cube.Cube");
	constexpr auto Snow = TEXT("/Game/Courtyard/MI_Snow.MI_Snow");
	constexpr auto Red = TEXT("/Game/Courtyard/MI_Wine.MI_Wine");
	constexpr auto Navy = TEXT("/Game/Courtyard/MI_Roof.MI_Roof");
	constexpr auto Gold = TEXT("/Game/Courtyard/MI_Gold.MI_Gold");
	constexpr auto Brown = TEXT("/Game/Courtyard/MI_Wood.MI_Wood");
	constexpr auto Jade = TEXT("/Game/Courtyard/MI_Mint.MI_Mint");
	constexpr auto Ice = TEXT("/Game/Courtyard/MI_Ice.MI_Ice");

	void Configure(UPrimitiveComponent& Part, bool bPreview)
	{
		Part.SetCanEverAffectNavigation(false);
		Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part.SetGenerateOverlapEvents(false);
		Part.SetVisibleInSceneCaptureOnly(bPreview);
		Part.SetCastShadow(!bPreview);
		Part.SetAffectDistanceFieldLighting(false);
		Part.SetVisibleInRayTracing(false);
	}

	void Tint(UMeshComponent* Mesh, FLinearColor Color)
	{
		if (auto* Material = Mesh->CreateDynamicMaterialInstance(0))
			Material->SetVectorParameterValue(TEXT("Color"),Color);
	}

	struct FTailor
	{
		USkeletalMeshComponent& Body;
		bool bPreview;
		TArray<TWeakObjectPtr<UStaticMeshComponent>>* Slot = nullptr;

		// Смещения задаются в сантиметрах относительно суставов в исходной позе.
		// Прикреплённая деталь затем следует кости без собственного Tick.
		FTransform Reference(FName Bone) const
		{
			const auto& Skeleton = Body.GetSkeletalMeshAsset()->GetRefSkeleton();
			FTransform Joint;
			for (int32 I=Body.GetBoneIndex(Bone); I!=INDEX_NONE; I=Skeleton.GetParentIndex(I))
				Joint *= Skeleton.GetRefBonePose()[I];
			return Joint * FTransform(FRotator(0,-90,0));
		}

		UStaticMeshComponent* Piece(FName Bone, const TCHAR* Shape, const TCHAR* Color, FVector Offset, FVector Size,
			FRotator Angle = FRotator::ZeroRotator)
		{
			const FTransform Joint = Reference(Bone);
			const FTransform Pose(Angle,Joint.GetLocation()+Offset,Size/100.);
			auto* Part = NewObject<UStaticMeshComponent>(Body.GetOwner());
			Configure(*Part,bPreview);
			Part->SetupAttachment(&Body,Bone);
			Part->SetRelativeTransform(Pose.GetRelativeTransform(Joint));
			Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Shape));
			Part->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Color));
			Part->RegisterComponent();
			if (Slot) Slot->Add(Part);
			return Part;
		}

		void Limb(FName From, FName To, const TCHAR* Color, double Start, double End, double Diameter)
		{
			const FVector Axis = Reference(To).GetLocation()-Reference(From).GetLocation();
			Piece(From,Round,Color,Axis*((Start+End)*.5),{Diameter,Diameter,Axis.Size()*(End-Start)},
				FRotationMatrix::MakeFromZ(Axis).Rotator());
		}

		void Base()
		{
			// Скелет ведёт анимацию, детали кроя закрывают механический манекен.
			Body.SetVisibility(false,false);
			Body.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Piece("spine_03",Ball,Navy,{0,0,8},{32,46,56});
			Piece("pelvis",Round,Navy,{0,0,0},{33,45,24});
			for (const int Height : {0,8,16})
				Piece("spine_03",Ball,Gold,{16,0,double(Height)},{4,4,4});

			const FName Head(TEXT("head"));
			Piece(Head,Ball,Red,{-3,0,11},{32,31,34});
			Tint(Piece(Head,Ball,Snow,{8,0,11},{23,24,24}),FLinearColor(.81f,.38f,.19f));
			Piece(Head,Ball,Snow,{11,0,-1},{21,30,25});
			Piece(Head,Ball,Snow,{15,0,-8},{15,20,19},{-60,0,0});
			for (int Side : {-1,1})
			{
				const FName Arm(Side>0 ? TEXT("upperarm_r") : TEXT("upperarm_l"));
				const FName Elbow(Side>0 ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
				const FName Hand(Side>0 ? TEXT("hand_r") : TEXT("hand_l"));
				const FName Thigh(Side>0 ? TEXT("thigh_r") : TEXT("thigh_l"));
				const FName Knee(Side>0 ? TEXT("calf_r") : TEXT("calf_l"));
				const FName Foot(Side>0 ? TEXT("foot_r") : TEXT("foot_l"));
				Piece(Arm,Ball,Navy,{0,0,0},{19,19,19});
				Limb(Arm,Elbow,Navy,0,1,16);
				Piece(Elbow,Ball,Navy,{0,0,0},{16,16,16});
				Limb(Elbow,Hand,Navy,0,1,14);
				Piece(Hand,Ball,Brown,{3,Side*4.,-4},{14,14,18});
				Limb(Thigh,Knee,Navy,0,1,17);
				Piece(Knee,Ball,Navy,{0,0,0},{17,17,17});
				Limb(Knee,Foot,Navy,0,1,15);
				Piece(Foot,Ball,Navy,{6,0,-3},{29,17,17});

				Piece(Head,Ball,Navy,{18,4.7*Side,13},{3,3,4});
				Piece(Head,Ball,Snow,{18,5.*Side,16},{3,9,2.4},{0,0,-Side*12.});
				Piece(Head,Ball,Snow,{21,5.*Side,5},{6,14,6},{0,0,-Side*21.});
			}
			Tint(Piece(Head,Ball,Snow,{20,0,8},{6,7,6}),FLinearColor(.87f,.21f,.1f));
			Piece("neck_01",Ball,Red,{0,0,0},{39,46,16});
		}

		void Garment(Item What, int32 Index)
		{
			switch (What)
			{
			case Item::Hammer:
			case Item::Maul:
			{
				const bool Heavy = What==Item::Maul;
				const FName Hand(TEXT("hand_r"));
				const FRotator Tilt(20,0,26);
				auto Along = [&](double Height){ return Tilt.RotateVector({0,0,Height})+FVector(8,3,-4); };
				Piece(Hand,Round,Brown,Along(14),{7,7,74},Tilt);
				Piece(Hand,Round,Gold,Along(-21),{11,11,7},Tilt);
				Piece(Hand,Block,Heavy ? Navy : Ice,Along(41),Heavy ? FVector(21,30,22) : FVector(17,26,17),Tilt);
				Piece(Hand,Block,Heavy ? Red : Gold,Along(41),Heavy ? FVector(23,10,24) : FVector(19,8,19),Tilt);
				for (int Side : {-1,1})
					Piece(Hand,Block,Heavy ? Gold : Snow,Along(41)+Tilt.RotateVector({0,(Heavy ? 16. : 14.)*Side,0}),
						Heavy ? FVector(25,6,26) : FVector(21,5,21),Tilt);
				break;
			}
			case Item::Coat:
			case Item::Fur:
			{
				const auto Cloth = What==Item::Fur ? Red : Jade;
				Piece("spine_03",Ball,Cloth,{1,0,5},{39,52,61});
				Piece("pelvis",Round,Cloth,{0,0,-1},{37,52,32});
				Piece("pelvis",Round,Snow,{0,0,-16},{39,54,6});
				Piece("spine_03",Block,Gold,{20,0,3},{4,4,35});
				for (int Side : {-1,1})
				{
					const FName Arm(Side>0 ? TEXT("upperarm_r") : TEXT("upperarm_l"));
					const FName Elbow(Side>0 ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
					Limb(Arm,Elbow,Cloth,0,1.08,20);
					Limb(Elbow,Side>0 ? TEXT("hand_r") : TEXT("hand_l"),Cloth,-.06,.55,17);
					Piece(Arm,Ball,What==Item::Fur ? Snow : Navy,{0,0,1},{26,25,26});
				}
				break;
			}
			case Item::Charm:
				Piece("spine_04",Block,Gold,{24,0,12},{7,15,15},{0,0,45});
				Piece("spine_04",Block,Jade,{28,0,12},{5,10,10},{0,0,45});
				Piece("spine_04",Block,Jade,{-20,0,0},{7,19,19},{0,0,45});
				break;
			case Item::Hat:
				Piece("head",Ball,Red,{0,0,29},{37,38,27});
				Piece("head",Round,Snow,{0,0,22},{42,42,10});
				Piece("head",Ball,Snow,{-4,-5,43},{15,15,15});
				Piece("head",Block,Gold,{21,0,22},{5,9,9},{0,0,45});
				break;
			case Item::Gloves:
				for (int Side : {-1,1})
				{
					const FName Hand(Side>0 ? TEXT("hand_r") : TEXT("hand_l"));
					Limb(Side>0 ? TEXT("lowerarm_r") : TEXT("lowerarm_l"),Hand,Snow,.55,.72,18);
					Piece(Hand,Ball,Red,{3,Side*5.,-6},{20,19,23});
				}
				break;
			case Item::Boots:
				for (int Side : {-1,1})
				{
					const FName Foot(Side>0 ? TEXT("foot_r") : TEXT("foot_l"));
					const FName Leg(Side>0 ? TEXT("calf_r") : TEXT("calf_l"));
					Limb(Leg,Foot,Brown,.34,1.08,19);
					Limb(Leg,Foot,Snow,.26,.42,22);
					Piece(Foot,Ball,Brown,{7,0,-2},{36,21,19});
					Piece(Foot,Block,Navy,{7,0,-7},{34,18,5});
					Piece(Foot,Block,Gold,{11,0,6},{5,8,8},{0,0,45});
				}
				break;
			case Item::Belt:
				Piece("pelvis",Round,Brown,{0,0,8},{43,55,13});
				Piece("pelvis",Block,Gold,{22,0,8},{6,17,14});
				Piece("pelvis",Block,Navy,{25,0,8},{3,10,8});
				Piece("pelvis",Block,Gold,{-21,0,8},{6,19,11});
				break;
			case Item::Pants:
				Piece("pelvis",Ball,Navy,{0,0,-2},{35,46,32});
				Limb("thigh_r","calf_r",Navy,0,1.04,23);
				Limb("thigh_l","calf_l",Navy,0,1.04,23);
				Limb("thigh_r","calf_r",Gold,.78,.88,24);
				Limb("thigh_l","calf_l",Gold,.78,.88,24);
				break;
			case Item::LifeRing:
			case Item::HealRing:
			{
				const bool Right = Index==FYardBag::SecondRing;
				const FName Wrist(Right ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
				const FName Hand(Right ? TEXT("hand_r") : TEXT("hand_l"));
				Limb(Wrist,Hand,Gold,.66,1.04,24);
				Limb(Wrist,Hand,What==Item::LifeRing ? Red : Jade,.74,.96,25);
				Piece(Hand,Ball,Gold,{10,Right ? 2. : -2.,7},{16,16,16});
				Piece(Hand,Ball,What==Item::LifeRing ? Red : Jade,{14,Right ? 2. : -2.,7},{13,13,13});
				break;
			}
			default: break;
			}
		}
	};
}

bool FYardWardrobe::Apply(USkeletalMeshComponent& Body, const FYardHero& Hero, bool bPreview)
{
	YardWardrobe::FTailor Tailor{Body,bPreview};
	const bool First = Model.Get()!=&Body;
	if (First)
	{
		Model = &Body;
		Tailor.Base();
	}
	bool Changed = First;
	for (int32 Index=0; Index<FYardBag::EquipmentCount; ++Index)
	{
		const auto Item = Hero.Worn[Index];
		if (!First && Shown[Index]==Item) continue;
		for (auto& Part : Pieces[Index])
			if (Part.IsValid()) Part->DestroyComponent();
		Pieces[Index].Reset();
		Tailor.Slot = &Pieces[Index];
		Tailor.Garment(Item,Index);
		Shown[Index] = Item;
		Changed = true;
	}
	return Changed;
}

void FYardWardrobe::Dress(AYardCharacter& Santa,const FYardHero& Hero)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(YardDress);
	Apply(*Santa.GetMesh(),Hero,false);
}

int32 FYardWardrobe::PartCount(int32 Slot) const
{
	if (Slot<0 || Slot>=FYardBag::EquipmentCount) return 0;
	int32 Count = 0;
	for (const auto& Piece : Pieces[Slot])
		if (Piece.IsValid() && Piece->IsRegistered() && !Piece->CanEverAffectNavigation()
			&& Piece->GetCollisionEnabled()==ECollisionEnabled::NoCollision) ++Count;
	return Count;
}

void FYardPreview::Sync(UImage& Image, AYardCharacter& Santa, const FYardHero& Hero, bool bOpen)
{
	if (!bOpen)
	{
		if (Stage.IsValid() || View.IsValid()) Close();
		return;
	}
	if (!Stage.IsValid() || View.Get()!=&Image ||
		!Figure.IsValid() || Figure->GetSkeletalMeshAsset()!=Santa.GetMesh()->GetSkeletalMeshAsset())
	{
		Close();
		CSV_SCOPED_TIMING_STAT_GLOBAL(YardPreviewOpen);
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		AActor* Studio = Santa.GetWorld()->SpawnActor<AActor>(Params);
		if (!Studio) return;
		Stage = Studio;
		View = &Image;
		const FVector Origin(0,0,3200);
		auto* Model = NewObject<USkeletalMeshComponent>(Studio);
		Figure = Model;
		Studio->SetRootComponent(Model);
		YardWardrobe::Configure(*Model,true);
		Model->SetWorldLocationAndRotation(Origin,FRotator(0,90,0));
		Model->SetSkeletalMesh(Santa.GetMesh()->GetSkeletalMeshAsset());
		Model->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Model->RegisterComponent();
		Model->SetAnimation(LoadObject<UAnimSequence>(nullptr,
			TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle")));
		Model->SetPosition(.28f,false);
		Model->TickAnimation(0.f,false);
		Model->RefreshBoneTransforms();
		Model->SetComponentTickEnabled(false);

		using namespace YardWardrobe;
		FTailor StageParts{*Model,true};
		Tint(StageParts.Piece("root",Block,Navy,{-165,0,85},{5,570,570}),FLinearColor(.01f,.023f,.048f));
		StageParts.Piece("root",Round,Navy,{0,0,-6},{107,107,10});
		StageParts.Piece("root",Round,Gold,{0,0,-4},{108,108,2});
		StageParts.Piece("root",Round,Ice,{0,0,-1},{96,96,2});
		auto* Fill = NewObject<UPointLightComponent>(Studio);
		Fill->SetMobility(EComponentMobility::Movable);
		Fill->SetWorldLocation(Origin+FVector(-182,64,78));
		Fill->SetCastShadows(false);
		Fill->SetUseInverseSquaredFalloff(false);
		Fill->SetLightFalloffExponent(2);
		Fill->SetIntensity(2.5f);
		Fill->SetAttenuationRadius(560);
		Fill->SetLightColor(FLinearColor(.74f,.85f,1));
		Fill->RegisterComponent();
		auto* Target = NewObject<UTextureRenderTarget2D>(Studio);
		Target->RenderTargetFormat = RTF_RGBA8_SRGB;
		Target->InitAutoFormat(540,728);
		Target->UpdateResourceImmediate();

		auto* Capture = NewObject<USceneCaptureComponent2D>(Studio);
		Camera = Capture;
		Capture->TextureTarget = Target;
		Capture->bCaptureEveryFrame = false;
		Capture->bCaptureOnMovement = false;
		Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		Capture->ShowOnlyActors.Add(Studio);
		// В восьмибитном канале глубина дальше сантиметра даёт непрозрачный пиксель для UMG.
		Capture->CaptureSource = SCS_SceneColorSceneDepth;
		Capture->ShowFlags.SetAtmosphere(false);
		Capture->ShowFlags.SetFog(false);
		Capture->ShowFlags.SetMotionBlur(false);
		Capture->ShowFlags.SetDynamicShadows(false);
		Capture->FOVAngle = 27.5f;
		const FVector Eye(-385,-62,142);
		Capture->SetWorldLocationAndRotation(Origin+Eye,(FVector(0,0,101)-Eye).Rotation());
		Capture->RegisterComponent();

		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.SetResourceObject(Target);
		Image.SetBrush(Brush);
	}
	if (Wardrobe.Apply(*Figure.Get(),Hero,true))
	{
		CSV_SCOPED_TIMING_STAT_GLOBAL(YardPreviewCapture);
		Camera->CaptureSceneDeferred();
	}
}

void FYardPreview::Close()
{
	if (View.IsValid()) View->SetBrush(FSlateBrush());
	UTextureRenderTarget2D* Target = Camera.IsValid() ? Camera->TextureTarget.Get() : nullptr;
	if (Camera.IsValid()) Camera->TextureTarget = nullptr;
	if (Stage.IsValid()) Stage->Destroy();
	// При частом открытии сумки память видеокарты освобождается до следующего прохода GC.
	if (IsValid(Target)) UKismetRenderingLibrary::ReleaseRenderTarget2D(Target);
	Stage.Reset();
	Camera.Reset();
	View.Reset();
	Figure.Reset();
	Wardrobe = {};
}
