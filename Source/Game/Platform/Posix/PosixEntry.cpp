// The process entry on the Win32Posix platforms (macOS, Linux): main. WinMain's client path, with
// real arguments; the server's entry is Redivivus/Server/ServerApi.cpp. See Source/Game/Platform.h.
// Built only for the POSIX targets (the Windows build has Platform/Win32).

#include "Source/Game/Main.h"
#include "Source/Game/Platform.h"
#include "Source/Game/GameConfig.h"
#include "Source/D2Headers/d2_platform.h"
#if D2_OS_LINUX && D2_RENDERER_OPENGL && D2_TARGET_CLIENT
#include "Source/D2OpenGL/Src/oglSdl.h"
#endif

namespace Game::Platform {

void BeforeConfig(int32_t *, char ***, D2Config::ArgList *) {
    // Nothing: no launcher event, no relaunch, no service.
}

int RunFromLine(const char * szLine) {
    D2Config::ArgList tArgs;
    Game::Config::SplitLine(szLine, "d2server", &tArgs);
    Game::Main::PreInitApplication(tArgs.argc, tArgs.argv);
    return 0;
}

bool PreferOpenGL() {
#if D2_OS_LINUX && D2_RENDERER_OPENGL && D2_TARGET_CLIENT
    return D2OpenGL::oglMac::OGL_SdlPreferOpenGL(0) != 0;
#else
    return false;
#endif
}

}  // namespace Game::Platform

#if D2_TARGET_CLIENT
int main(int argc, char ** argv) {
    if (!POSIX_LocateGameData()) {
      return 0;
    }
    Game::Main::PreInitApplication(argc, argv);
    return 0;
}
#endif
