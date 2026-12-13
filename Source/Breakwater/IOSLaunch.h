#pragma once
// Editor-only shortcut for the same BuildCookRun pipeline used by Project Launcher.
// A launch request names exactly one physical phone, and is consumed before building.
#if WITH_EDITOR && PLATFORM_MAC
#include "IUATHelperModule.h"
#include "Containers/Ticker.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

class FBreakwaterModule : public FDefaultGameModuleImpl {
public:
    virtual void StartupModule() override {
        FDefaultGameModuleImpl::StartupModule();
        // Repackage the current iOS cook for a generic device without needing
        // the paired phone online. Never consume a pending launch in this mode.
        const FString Rebuild = FPaths::ProjectSavedDir() / TEXT("BuildIOSOnce");
        const bool Fresh=IFileManager::Get().FileExists(*Rebuild);
        const FString Offline = Fresh ? Rebuild : FPaths::ProjectSavedDir() / TEXT("PackageIOSOnce");
        const bool PackageOnly=IFileManager::Get().FileExists(*Offline);
        const FString Request = PackageOnly ? Offline : FPaths::ProjectSavedDir() / TEXT("LaunchIOSOnce");
        if(!IFileManager::Get().FileExists(*Request)) return;
        Ticket=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
            [Request,PackageOnly,Fresh](float) {
                if(!GIsEditor || IsRunningCommandlet()) return false;
                FString Phone;
                if(!PackageOnly){
                    if(!FFileHelper::LoadFileToString(Phone,*Request)) return false;
                    Phone.TrimStartAndEndInline();
                    if(Phone.Len()!=25 || Phone[8]!='-') return false;
                    for(int i=0;i<Phone.Len();++i) if(i!=8 && !FChar::IsHexDigit(Phone[i])) return false;
                }
                if(!IFileManager::Get().Delete(*Request)) return false;
                const FString Project=FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath());
                FString Task=FString::Printf(
                    TEXT("-ScriptsForProject=\"%s\" BuildCookRun -project=\"%s\" -target=Breakwater ")
                    TEXT("-noP4 -utf8output -installed -nocompileeditor -skipbuildeditor -platform=IOS ")
                    TEXT("-clientconfig=Development -clientcmdline=/Engine/Maps/Entry -stage -pak -package "),
                    *Project,*Project);
                if(Fresh) Task+=TEXT("-build -cook");
                else if(PackageOnly) Task+=TEXT("-skipcook");
                else Task+=FString::Printf(TEXT("-build -cook -device=IOS@%s -deploy -run"),*Phone);
                UE_LOG(LogTemp,Display,TEXT("Breakwater: starting iOS development build"));
                const auto Name=FText::FromString(TEXT("Breakwater iPhone"));
                IUATHelperModule::Get().CreateUatTask(Task,FText::FromString(TEXT("iOS")),Name,Name,nullptr);
                return false;
            }),6.f);
    }
    virtual void ShutdownModule() override {
        FTSTicker::GetCoreTicker().RemoveTicker(Ticket);
        FDefaultGameModuleImpl::ShutdownModule();
    }
private:
    FTSTicker::FDelegateHandle Ticket;
};
#else
using FBreakwaterModule=FDefaultGameModuleImpl;
#endif
