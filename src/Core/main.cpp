#include "Application.h"


extern AppInfo GetAppInfo();
extern void OnInit();
extern void OnUpdate(float deltaTime);
extern void OnPostUIUpdate(float deltaTime);
extern void OnShutdown();


int main() {
    Application App;
    App.Run();
    return 0;
}