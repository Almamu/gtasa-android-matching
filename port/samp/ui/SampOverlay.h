#pragma once

#include <stdint.h>

// Platform-independent SA-MP 2D Overlay (Dear ImGui + OpenGL ES 2.0).
// Renders live SA-MP chat (with {RRGGBB} color parsing), interactive SA-MP dialogs
// (all 6 styles: MSGBOX, INPUT, LIST, PASSWORD, TABLIST, TABLIST_HEADERS),
// and a compact live sync status HUD.

struct SampOverlayStats {
    bool connected = false;
    bool spawned = false;
    char hostName[128] = {};
    uint16_t localPlayerId = 0;
    int remotePlayers = 0;
    int vehicles = 0;
    int objects = 0;
    float posX = 0.0f;
    float posY = 0.0f;
    float posZ = 0.0f;
};

struct SampDialogData {
    bool active = false;
    int16_t dialogId = -1;
    uint8_t style = 0;
    char title[128] = {};
    char button1[64] = {};
    char button2[64] = {};
    char info[4096] = {};
};

using SampDialogResponseFn = void (*)(int16_t dialogId, uint8_t response, int16_t listItem, const char *inputText);
using SampChatSubmitFn = void (*)(const char *text);

namespace SampOverlay {

void Init();
void Shutdown();

void SetCallbacks(SampDialogResponseFn onDialogResponse, SampChatSubmitFn onChatSubmit);

void AddChatMessage(uint32_t rgbaColor, const char *text);
void ShowDialog(int16_t dialogId, uint8_t style, const char *title,
                const char *button1, const char *button2, const char *info);
void CloseDialog();
bool IsDialogActive();

void UpdateStats(const SampOverlayStats &stats);

// Called from SampHook_OnRender2D (inside RenderWare's 2D pass, valid GLES2 context).
void Render(int screenWidth, int screenHeight);

// Called from SampHook_OnTouchEvent (type: 1=up, 2=down, 3=move, 4=cancel).
// Returns true if the overlay consumed the touch event.
bool OnTouch(int actionType, int pointerId, int x, int y);

} // namespace SampOverlay
