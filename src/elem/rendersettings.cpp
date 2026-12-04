#line 2 "c:/ad/jack/src/elem/rendersettings.cpp"
// The file name is made up (the original's isn't known).
// Render settings.
#include <new>
#include "elem/settings.h"

SettingHandle g_displayMainCharacter("display main character", 1, 0, 2, 0, 0);
SettingHandle g_renderWireframe("render/wireframe", 0, 0, 2, 0);
SettingHandle g_renderFog("render/fog", 1, 0, 2, 0);

// Two unreferenced words follow the settings in .sbss
static int lbl_803C0308;
static int lbl_803C030C;
