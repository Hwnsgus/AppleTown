#include "Modules/ModuleManager.h"
#include "Town/Session/TownLogGuard.h"

class FSubProjectModule final : public FDefaultGameModuleImpl
{
    virtual void StartupModule() override { FTownLogGuard::Install(); }
#if !IS_MONOLITHIC
    virtual void ShutdownModule() override { FTownLogGuard::Remove(); }
#endif
};

IMPLEMENT_PRIMARY_GAME_MODULE(FSubProjectModule, SubProject, "SubProject");
