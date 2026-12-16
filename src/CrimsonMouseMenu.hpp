#pragma once

#include <cstdint>

// Menu confirm and cancel binds (left/right click by default) are handed back as synthetic pad
// buttons by the accessors in CrimsonMenuInput, so every screen reacts without per-screen code.
namespace CrimsonMouseMenu {

extern bool g_showMenuRectsWindow;
extern bool g_showMenuMeshes;

// Per frame, from UpdateMouse() in Global/HooksBase.cpp.
void Update();

void InitHooks();

// Zero outside the eligible menus, OR them into the menu pad words.
uint64_t HeldMask();
uint64_t PressedMask();

uint32_t DirectionHeldMask();
uint32_t DirectionPressedMask();
uint32_t DirectionRepeatMask();

bool ImGuiMouseOpen();
bool ImGuiGetsWheel();
bool MenuInputAllowed();

// True while a game menu screen is up and listening, mouse and keyboard included.
bool MenuActive();

// Confirm edge on a fresh press, before menu eligibility, for the boot warning and opening video.
bool ConfirmPressed();

// Same edge as a pad mask, for the boot save/load prompt.
uint32_t ConfirmPressedMask();

// Confirm and cancel masks on a fresh edge, for the in-game message boxes that read the pad directly.
uint32_t TextAdvanceMask();

// Options wheel, 1 up and -1 down, a zero frame between notches.
int OptionsWheelPulse();

// From the font hook, once per drawn text segment.
void OnMenuTextSegment(int32_t startX, int32_t y, uintptr_t caller);

// From Present, draws the editor window and the overlay when those toggles are on.
void DrawDebugRects();

}
