#include "game.hpp"
#include "pandora.hpp"

#if defined(TARGET_PLATFORM_WEB)
#include "emscripten/web_interop.hpp"
#endif

int main()
{
    using namespace WingsOfSteel;

#if defined(TARGET_PLATFORM_WEB)
    WebInterop::RegisterFatalErrorLogTarget();
#endif

    WindowSettings windowSettings;
    windowSettings.SetSize(1440, 900);
    windowSettings.SetTitle("Apsis");

    static Game game;  // Static storage ensures Game survives async WebGPU initialization
    Initialize(
        windowSettings,
        []() { game.Initialize(); },
        [](float delta) { game.Update(delta); },
        []() { game.Shutdown(); });
}