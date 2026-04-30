// Engine/src/Core/EntryPoint.h
#pragma once
#include "SF/Core/Application.h"

extern AppInfo GetAppInfo();
extern void OnInit();
extern void OnUpdate(float deltaTime);
extern void OnPostUIUpdate(float deltaTime);
extern void OnShutdown();

#ifndef ENGINE_BUILD
int main()
{
    Application App(GetAppInfo());
    App.Run();
    return 0;
}
#endif