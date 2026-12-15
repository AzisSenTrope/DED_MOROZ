#pragma once

#include "CoreMinimal.h"
#include "YardRun.generated.h"

USTRUCT(BlueprintType)
struct FYardProgression
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Progression", meta=(ClampMin="0.05", Units="s"))
	double ArenaSeconds = 60;

	UPROPERTY(EditAnywhere, Category="Progression", meta=(ClampMin="0.05", Units="s"))
	double RespawnSeconds = 60;

	UPROPERTY(EditAnywhere, Category="Progression", meta=(ClampMin="0"))
	int32 ArenaXP = 3;

	UPROPERTY(EditAnywhere, Category="Progression", meta=(ClampMin="0"))
	int32 SpeakerXP = 1;

	UPROPERTY(EditAnywhere, Category="Progression", meta=(ClampMin="1"))
	int32 SiegeThreshold = 3;
};

enum class EYardResult { Playing, Santa, Totem, Exit };

struct FYardRun
{
	static EYardResult Resolve(bool bChiefDead, bool bExit, bool bTotem, double Now, double Deadline)
	{
		if (bChiefDead) return EYardResult::Santa;
		if (bTotem && Now < Deadline) return EYardResult::Totem;
		return bExit ? EYardResult::Exit : EYardResult::Playing;
	}
	FYardProgression Settings;
	int32 XP = 0;
	bool bSiege = false;
	bool bArenaReward = false;
	bool bSpeakerReward = false;
	double RespawnAt = 0;
	double FinishAt = 0;

	void Enter(double Now) { FinishAt = Now + Settings.ArenaSeconds; }

	bool Finish(double Now, bool bReached)
	{
		const bool bSuccess = bReached && Now < FinishAt;
		FinishAt = 0;
		if (bSuccess && !bArenaReward)
		{
			bArenaReward = true;
			XP += Settings.ArenaXP;
		}
		return bSuccess;
	}

	void LoseSanta(double Now)
	{
		FinishAt = 0;
		RespawnAt = Now + Settings.RespawnSeconds;
	}

	static constexpr int32 FighterLimit = 3;

	static bool CanAddFighter(bool bTestPIE, bool bFinished, int32 Count)
	{
		return bTestPIE && !bFinished && Count < FighterLimit;
	}

	bool CanRespawn(double Now) const { return RespawnAt > 0 && Now >= RespawnAt; }

	bool CanRevive(bool bTestPIE, bool bFinished, bool bAlive) const
	{
		return bTestPIE && !bFinished && !bAlive && RespawnAt > 0;
	}

	bool TakeRespawn(double Now, bool bEarlyAllowed)
	{
		if (RespawnAt <= 0 || (!bEarlyAllowed && !CanRespawn(Now)))
		{
			return false;
		}
		RespawnAt = 0;
		return true;
	}

	bool CanChoose() const { return bArenaReward && XP >= Settings.SiegeThreshold && !bSiege; }

	bool Choose()
	{
		if (!CanChoose())
		{
			return false;
		}
		bSiege = true;
		return true;
	}

	void SpeakerBroken()
	{
		if (!bSpeakerReward)
		{
			bSpeakerReward = true;
			XP += Settings.SpeakerXP;
		}
	}
};
