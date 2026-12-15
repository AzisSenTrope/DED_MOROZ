#pragma once

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"

// Сценарии проверяют именно первый двор, включая его тестовые кнопки.
class FYardFoundationScope
{
	IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("Yard.Foundation"));
	int32 Previous = Var->GetInt();
public:
	FYardFoundationScope() { Var->SetWithCurrentPriority(1); }
	~FYardFoundationScope() { Var->SetWithCurrentPriority(Previous); }
};

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FYardRestoreMode, TSharedPtr<FYardFoundationScope>, Scope);
inline bool FYardRestoreMode::Update() { Scope.Reset(); return true; }

#endif
