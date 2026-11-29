#line 2 "c:/ad/jack/src/elem/mud/camerastack.cpp"
// The stack of active cameras. All names are placeholders (see CLAUDE.md).
#include <new>
#include <algorithm>
#include "elem/mud/camerastack.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);

Class_800F67EC::Class_800F67EC()
{
}

Class_800F67EC::~Class_800F67EC()
{
#line 37
    ELEM_ASSERT(activeCameras.empty());
}

void Class_800F67EC::fn_800F60D0(Class_800F60D0_Camera* cam)
{
    if (cam) {
        Class_800F60D0_Camera* prev = 0;
        if (activeCameras.size()) {
            prev = activeCameras.back();
        }
        std::vector<Class_800F60D0_Camera*>::iterator iter =
            std::find(activeCameras.begin(), activeCameras.end(), cam);
        if (iter != activeCameras.end()) {
            activeCameras.erase(iter);
        }
        activeCameras.push_back(cam);
        cam->unkB0 = 1;
        cam->fn_vF0(prev);
    }
}

void Class_800F67EC::fn_800F62BC(Class_800F60D0_Camera* cam)
{
    if (cam && cam->unkB0) {
        cam->unkB0 = 0;
        std::vector<Class_800F60D0_Camera*>::iterator iter =
            std::find(activeCameras.begin(), activeCameras.end(), cam);
#line 66
        ELEM_ASSERT(iter != activeCameras.end());
        if (cam == activeCameras.back()) {
            activeCameras.pop_back();
            Class_800F60D0_Camera* top = fn_800F681C();
            if (top) {
                top->fn_vF0(cam);
            }
        } else {
            activeCameras.erase(iter);
        }
    }
}

Class_800F60D0_Camera* Class_800F67EC::fn_800F681C()
{
    if (activeCameras.empty()) {
        return 0;
    }
    return activeCameras.back();
}

int Class_800F67EC::fn_800F6838()
{
    if (activeCameras.empty()) {
        return 0;
    }
    return activeCameras.back()->fn_vD0();
}

int Class_800F67EC::fn_800F63D8()
{
    if (fn_800F6838()) {
        return 1;
    }
    for (int i = activeCameras.size() - 2; i >= 0; i--) {
        Class_800F60D0_Camera* cam = activeCameras[i];
        if (cam->fn_vD0()) {
            fn_800F60D0(cam);
            return 1;
        }
    }
    return 0;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
