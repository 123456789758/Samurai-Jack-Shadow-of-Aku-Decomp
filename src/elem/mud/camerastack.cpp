#line 2 "c:/ad/jack/src/elem/mud/camerastack.cpp"
// The stack of active cameras (elem/mud/camerastack.h).
#include "elem/macros.h"
#include <new>
#include <algorithm>
#include "elem/mud/camerastack.h"
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

// 0x800F67EC
CameraStack::CameraStack()
{
}

// 0x800F6010
CameraStack::~CameraStack()
{
    ELEM_ASSERT(37, activeCameras.empty());
}

// 0x800F60D0
void CameraStack::push(StackCamera* camera)
{
    if (camera) {
        StackCamera* previous = 0;
        if (activeCameras.size()) {
            previous = activeCameras.back();
        }
        std::vector<StackCamera*>::iterator iter =
            std::find(activeCameras.begin(), activeCameras.end(), camera);
        if (iter != activeCameras.end()) {
            activeCameras.erase(iter);
        }
        activeCameras.push_back(camera);
        camera->mOnStack = 1;
        camera->fn_vF0(previous);
    }
}

// 0x800F62BC
void CameraStack::remove(StackCamera* camera)
{
    if (camera && camera->mOnStack) {
        camera->mOnStack = 0;
        std::vector<StackCamera*>::iterator iter =
            std::find(activeCameras.begin(), activeCameras.end(), camera);
        ELEM_ASSERT(66, iter != activeCameras.end());
        if (camera == activeCameras.back()) {
            activeCameras.pop_back();
            StackCamera* newTop = top();
            if (newTop) {
                newTop->fn_vF0(camera);
            }
        } else {
            activeCameras.erase(iter);
        }
    }
}

// 0x800F681C
StackCamera* CameraStack::top()
{
    if (activeCameras.empty()) {
        return 0;
    }
    return activeCameras.back();
}

// 0x800F6838
int CameraStack::topIsUsable()
{
    if (activeCameras.empty()) {
        return 0;
    }
    return activeCameras.back()->fn_vD0();
}

// 0x800F63D8
int CameraStack::activateUsable()
{
    if (topIsUsable()) {
        return 1;
    }
    for (int i = activeCameras.size() - 2; i >= 0; i--) {
        StackCamera* camera = activeCameras[i];
        if (camera->fn_vD0()) {
            push(camera);
            return 1;
        }
    }
    return 0;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
