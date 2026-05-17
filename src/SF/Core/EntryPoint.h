// Engine/src/Core/EntryPoint.h
#pragma once
#include "SF/Core/Application.h"

namespace SF {

extern AppInfo GetAppInfo();
extern void OnInit();
extern void OnPostInit();
extern void OnUpdate(float deltaTime);
extern void OnPostUIUpdate(float deltaTime);
extern void OnShutdown();

} // namespace SF


#ifndef ENGINE_BUILD
int main()
{
    SF::Application App(SF::GetAppInfo());
    App.Run();
    return 0;
}
#endif




