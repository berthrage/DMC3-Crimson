#pragma once

#include "Core/GUI.hpp"
#include <dxgi.h>
#include <vector>

namespace TAB {
enum {
    DANTE_DEVILARM,
    DANTE_GUN,
    DANTE_STYLE,
    VERGIL_DEVILARM,
    VERGIL_GUN,
    VERGIL_STYLE,
    ITEMS,
    COUNT,
};
};

namespace CrimsonGUI {
extern float scaleFactorX;
extern float scaleFactorY;
extern float scaleFactor;
extern float scaledFontSize;
extern float itemWidth;
}

extern std::vector<KeyBinding> keyBindings;
extern const char* styleNamesDanteGameplay[];
extern const char* styleNamesVergilGameplay[];
void GUI_Render(IDXGISwapChain* pSwapChain);
void GUI_Init();
void GUI_OnTitleStep(void* titleStep);
float GetScreenFadeBlackness();
