// Copyright KAIROSTASIS Studio. All Rights Reserved.

#include "KAIROSTASIS.h"

DEFINE_LOG_CATEGORY(LogKAIROSTASIS);

void FKAIROSTASISModule::StartupModule()
{
	UE_LOG(LogKAIROSTASIS, Log, TEXT("KAIROSTASIS pure C++ module initialized."));
}

void FKAIROSTASISModule::ShutdownModule()
{
	UE_LOG(LogKAIROSTASIS, Log, TEXT("KAIROSTASIS pure C++ module shutdown."));
}

IMPLEMENT_PRIMARY_GAME_MODULE(FKAIROSTASISModule, KAIROSTASIS, "KAIROSTASIS");
