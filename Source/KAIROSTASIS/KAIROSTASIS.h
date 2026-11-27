// Copyright KAIROSTASIS Studio. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogKAIROSTASIS, Log, All);

/**
 * Primary runtime module for KAIROSTASIS: The Weight of a Second (100% Pure C++).
 */
class FKAIROSTASISModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
