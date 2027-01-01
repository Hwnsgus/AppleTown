#pragma once

#include "Misc/OutputDevice.h"

// Stands in front of the log file and keeps Steam names and numbers out of it. The engine's Steam plugins write them even
// when their log categories are turned off: one raises its own verbosity for a moment, another never asks.
class FTownLogGuard final : public FOutputDevice
{
public:
    explicit FTownLogGuard(FOutputDevice& InLog) : Log(InLog) {}

    // Has to be there before the plugins start. Nothing happens in the editor, where Steam never runs.
    static void Install();
    static void Remove();

    virtual void Serialize(const TCHAR* Line,ELogVerbosity::Type Verbosity,const FName& Category) override { Serialize(Line,Verbosity,Category,-1.); }
    virtual void Serialize(const TCHAR* Line,ELogVerbosity::Type Verbosity,const FName& Category,const double Time) override;
    virtual void Flush() override { Log.Flush(); }
    virtual void TearDown() override { Log.TearDown(); }
    virtual bool CanBeUsedOnAnyThread() const override { return Log.CanBeUsedOnAnyThread(); }
    virtual bool CanBeUsedOnMultipleThreads() const override { return Log.CanBeUsedOnMultipleThreads(); }
    virtual bool CanBeUsedOnPanicThread() const override { return Log.CanBeUsedOnPanicThread(); }

private:
    FOutputDevice& Log;
};
