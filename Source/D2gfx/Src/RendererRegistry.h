// Renderer registry: the one place that knows which video backends this build has, what each is
// called, and what each can do. Hand-written; D2GFX_Initialize, the on-screen statistics and the
// command line all ask it instead of keeping their own tables and magic comparisons.
//
// The ids are the eD2RendererMode values the rest of the game indexes by, so they must not change.
#pragma once

#include <stdint.h>
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/d2_enums.h"

struct D2RendererFunctionsStrc;

namespace D2gfx::Registry {

// What a backend can do. These are properties of the id, not of whether this build links it.
enum : unsigned {
    CAP_ACCELERATED = 1u << 0,  // 3D hardware path: perspective, blended shadows, gamma ramps
    CAP_WINDOWED    = 1u << 1,  // can present in a desktop window
};

struct Descriptor {
    eD2RendererMode id;
    const char* name;            // command-line / ini name ("gdi", "d3d", ...)
    const char* displayName;     // on-screen statistics
    const char* initName;        // "A critical error has occurred while initializing <initName>."
    int initErrorCode;           // the "Error NN" shown with it; 0 for none
    unsigned caps;
    D2RendererFunctionsStrc* fns;  // null when this build does not link the backend
};

// Number of ids the registry knows (0 .. COUNT-1). Valid for every build.
constexpr int32_t COUNT = kRendererCount;

// null when eId is outside 0..COUNT-1.
const Descriptor* Find(eD2RendererMode eId);
// Case-insensitive; null when no backend has that name.
const Descriptor* FindByName(const char* szName);
// True when this build links the backend for eId.
bool IsAvailable(eD2RendererMode eId);
// True when every bit of uCaps is set for eId. False for an unknown id.
bool HasCap(eD2RendererMode eId, unsigned uCaps);
// "Unknown" for an id the registry does not know.
const char* DisplayName(eD2RendererMode eId);

}  // namespace D2gfx::Registry
