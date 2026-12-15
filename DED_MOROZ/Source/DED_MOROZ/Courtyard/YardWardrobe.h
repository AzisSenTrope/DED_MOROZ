#pragma once

#include "CoreMinimal.h"
#include "YardHero.h"

class AYardCharacter;
class UImage;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UStaticMeshComponent;

struct FYardWardrobe
{
	void Dress(AYardCharacter& Santa, const FYardHero& Hero);
	int32 PartCount(int32 Slot) const;

private:
	friend struct FYardPreview;
	bool Apply(USkeletalMeshComponent& Body, const FYardHero& Hero, bool bPreview);
	TWeakObjectPtr<USkeletalMeshComponent> Model;
	EYardItem Shown[FYardBag::EquipmentCount]{};
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Pieces[FYardBag::EquipmentCount];
};

struct FYardPreview
{
	void Sync(UImage& Image, AYardCharacter& Santa, const FYardHero& Hero, bool bOpen);
	void Close();
	bool IsOpen() const { return Stage.IsValid(); }

private:
	FYardWardrobe Wardrobe;
	TWeakObjectPtr<AActor> Stage;
	TWeakObjectPtr<UImage> View;
	TWeakObjectPtr<USceneCaptureComponent2D> Camera;
	TWeakObjectPtr<USkeletalMeshComponent> Figure;
};
