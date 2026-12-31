#pragma once

// Heavy system/third-party headers (ImGui, D3D) are now provided by the
// precompiled header (pch.hpp).
#include "Core.hpp"
#include "../Speed.hpp"
#include "../ImGuiExtra.hpp"
#include "DebugSwitch.hpp"

template <typename T> struct GetImGuiDataType {
    static constexpr ImGuiDataType value = (TypeMatch<T, int8>::value)     ? ImGuiDataType_S8
                                           : (TypeMatch<T, int16>::value)  ? ImGuiDataType_S16
                                           : (TypeMatch<T, int32>::value)  ? ImGuiDataType_S32
                                           : (TypeMatch<T, int64>::value)  ? ImGuiDataType_S64
                                           : (TypeMatch<T, uint8>::value)  ? ImGuiDataType_U8
                                           : (TypeMatch<T, uint16>::value) ? ImGuiDataType_U16
                                           : (TypeMatch<T, uint32>::value) ? ImGuiDataType_U32
                                           : (TypeMatch<T, uint64>::value) ? ImGuiDataType_U64
                                           : (TypeMatch<T, float>::value)  ? ImGuiDataType_Float
                                           : (TypeMatch<T, double>::value) ? ImGuiDataType_Double
                                           : (TypeMatch<T, bool>::value)   ? ImGuiDataType_U8
                                                                           : 0;
};

namespace GUI {
extern int id;
extern bool save;
extern float saveTimer;
extern float saveTimeout; // in ms
};                        // namespace GUI

// extern bool    GUI_hide;
// extern float   GUI_hideTimeout;

enum {
    SectionFlags_NoNewLine = 1 << 0,
};

bool GUI_Button(const char* label, const ImVec2& size = ImVec2(0, 0));

bool GUI_ResetButton(); 

bool GUI_Checkbox(const char* label, bool& var);

bool GUI_Checkbox2(const char* label, bool& var, bool& var2, bool maskVar = false);

void OptionHelpResetFrame();
void OptionHelpBeginPanel(bool active, bool pageChanged);
void OptionHelpEndPanel();
void OptionHelpApplyPending();
bool OptionHelpHasText();
const char* OptionHelpGetText();
bool OptionHelpHasHeading();
const char* OptionHelpGetHeading();
void OptionHelpRecordHover(const char* label = nullptr);
bool OptionHelpHovered();
void OptionTooltip(const char* format, ...);

inline void GUI_PushDisabled() { ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.4f); }
inline void GUI_PopDisabled()  { ImGui::PopStyleVar(); }

// @Extend
template <typename T> bool GUI_Input(const char* label, T& var, T step = 1, const char* format = 0, ImGuiInputTextFlags flags = 0) {
    UI::PushID();
    auto update =
        ImGui::InputScalar(label, GetImGuiDataType<T>::value, &var, (step == 0) ? 0 : &step, (step == 0) ? 0 : &step, format, flags);
    UI::PopID();
    OptionHelpRecordHover(label);

    if (update) {
        ::GUI::save = true;
    }

    return update;
}

inline bool GUI_SliderFloat(const char* label, float& var, const float min, const float max, const float step,
    const char* format = "%.1f");

inline bool GUI_SliderFloatDefault(const char* label, float& var, float& defaultVar, const float min, const float max,
    const float step, const char* format = "%.1f") {
    ImGui::BeginGroup();
    auto& window = *ImGui::GetCurrentWindow();
    auto& style = ImGui::GetStyle();

    auto buttonSize = ImVec2(ImGui::GetFrameHeight(), ImGui::GetFrameHeight());
    auto itemWidth = window.DC.ItemWidth;

    if (window.DC.ItemWidthStack.Size > 0) {
        window.DC.ItemWidth -= (buttonSize.x + style.ItemInnerSpacing.x);
        window.DC.ItemWidthStack.back() = window.DC.ItemWidth;
    }

    auto update = GUI_SliderFloat("", var, min, max, step, format);

    ImGui::SameLine(0, style.ItemInnerSpacing.x);
    if (GUI_Button("D", buttonSize)) {
        var = defaultVar;
        if (var < min) {
            var = min;
        } else if (var > max) {
            var = max;
        }
        update = true;
        GUI::save = true;
    }

    ImGui::SameLine(0, style.ItemInnerSpacing.x);
    ImGui::Text(label);

    if (window.DC.ItemWidthStack.Size > 0) {
        window.DC.ItemWidth = itemWidth;
        window.DC.ItemWidthStack.back() = window.DC.ItemWidth;
    }

    ImGui::EndGroup();
    OptionHelpRecordHover(label);

    return update;
}

inline bool GUI_Slider2FloatDefault(const char* label, float& var, float& var2, float& defaultVar, const float min, const float max,
    const float step, const char* format = "%.1f") {
    auto update = GUI_SliderFloatDefault(label, var2, defaultVar, min, max, step, format);

    if (update) {
        var = var2;
    }

    return update;
}

inline bool GUI_SliderFloat(const char* label, float& var, const float min, const float max, const float step,
    const char* format) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImGuiIO& io = ImGui::GetIO();

    UI::PushID();
    auto update = ImGui::SliderScalar(label, ImGuiDataType_Float, &var, &min, &max, format);

    if (ImGui::IsItemHovered()) {
        window->Flags |= ImGuiWindowFlags_NoScrollbar;
        window->Flags |= ImGuiWindowFlags_NoScrollWithMouse;

        const float sliderStep = (step > 0.0f) ? step : 1.0f;

        if (io.MouseWheel < 0) {
            if (var > min) {
                var -= sliderStep;
                update = true;
            }
        } else if (io.MouseWheel > 0) {
            if (var < max) {
                var += sliderStep;
                update = true;
            }
        }
    }
    UI::PopID();
    OptionHelpRecordHover(label);

    if (update) {
        const float sliderStep = (step > 0.0f) ? step : 1.0f;

        var = min + std::round((var - min) / sliderStep) * sliderStep;
        if (var < min) {
            var = min;
        } else if (var > max) {
            var = max;
        }
        GUI::save = true;
    }

    return update;
}

inline bool GUI_Slider2Float(const char* label, float& var, float& var2, const float min, const float max, const float step,
    const char* format = "%.1f") {
    auto update = GUI_SliderFloat(label, var2, min, max, step, format);

    if (update) {
        var = var2;
    }

    return update;
}

// @Extend
template <typename T>
bool GUI_Input2(const char* label, T& var, T& var2, T step = 1, const char* format = 0, ImGuiInputTextFlags flags = 0) {
    auto update = GUI_Input(label, var2, step, format, flags);

    if (update) {
        var = var2;
    }

    return update;
}

template <typename T>
bool GUI_InputDefault(const char* label, T& var, T& defaultVar, const T step = 1, const char* format = 0, ImGuiInputTextFlags flags = 0) {
    ImGui::BeginGroup();
    auto& window = *ImGui::GetCurrentWindow();
    auto& style  = ImGui::GetStyle();

    auto buttonSize = ImVec2(ImGui::GetFrameHeight(), ImGui::GetFrameHeight());

    auto itemWidth = window.DC.ItemWidth;

    if (window.DC.ItemWidthStack.Size > 0) {
        window.DC.ItemWidth -= (buttonSize.x + style.ItemInnerSpacing.x);
        window.DC.ItemWidthStack.back() = window.DC.ItemWidth;
    }

    UI::PushID();
    auto update = ImGui::InputScalar("", GetImGuiDataType<T>::value, &var, (step == 0) ? 0 : &step, (step == 0) ? 0 : &step, format, flags);
    UI::PopID();

    ImGui::SameLine(0, style.ItemInnerSpacing.x);
    if (GUI_Button("D", buttonSize)) {
        update = true;
        var    = defaultVar;
    }

    ImGui::SameLine(0, style.ItemInnerSpacing.x);
    ImGui::Text(label);

    if (window.DC.ItemWidthStack.Size > 0) {
        window.DC.ItemWidth             = itemWidth;
        window.DC.ItemWidthStack.back() = window.DC.ItemWidth;
    }

    ImGui::EndGroup();
    OptionHelpRecordHover(label);

    if (update) {
        ::GUI::save = true;
    }

    return update;
}

template <typename T>
bool GUI_InputDefault2(
    const char* label, T& var, T& var2, T& defaultVar, const T step = 1, const char* format = 0, ImGuiInputTextFlags flags = 0) {
    auto update = GUI_InputDefault(label, var2, defaultVar, step, format, flags);

    if (update) {
        var = var2;
    }

    return update;
}


template <typename T>
bool GUI_InputDefault2SpeedCalc(
	const char* label, T& var, T& var2, T& defaultVar, const T step = 1, const char* format = 0, ImGuiInputTextFlags flags = 0) {
	auto update = GUI_InputDefault2(label, var, var2, defaultVar, step, format, flags);

	if (update) {
		Speed::Toggle(true);
	}

	return update;
}

template <typename T>
bool GUI_InputDefault2Speed(
	const char* label, T& var, T& var2, T& defaultVar, const T step = 1, const char* format = 0, ImGuiInputTextFlags flags = 0) {
	auto update = GUI_InputDefault2(label, var, var2, defaultVar, step, format, flags);

	if (update) {
		Speed::Toggle(true);
	}

	return update;
}


template <typename T> bool GUI_Slider(const char* label, T& var, const T min, const T max) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImGuiIO& io         = ImGui::GetIO();

    UI::PushID();
    auto update = ImGui::SliderScalar(label, GetImGuiDataType<T>::value, &var, &min, &max, "%u");
    if (ImGui::IsItemHovered()) {
        window->Flags |= ImGuiWindowFlags_NoScrollbar;
        window->Flags |= ImGuiWindowFlags_NoScrollWithMouse;
        if (io.MouseWheel < 0) {
            if (var > min) {
                var--;
                update = true;
            }
        } else if (io.MouseWheel > 0) {
            if (var < max) {
                var++;
                update = true;
            }
        }
    }
    UI::PopID();
    OptionHelpRecordHover(label);

    if (update) {
        ::GUI::save = true;
    }

    return update;
}

template <typename T> bool GUI_Slider2(const char* label, T& var, T& var2, const T min, const T max) {
    auto update = GUI_Slider(label, var2, min, max);

    if (update) {
        var = var2;
    }

    return update;
}

inline void GUI_SectionStart(const char* label) {
    ImGui::Text(label);
    ImGui::Text("");
}

inline void GUI_PushDisable(bool condition) {
    if (condition) {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
    }
}

inline void GUI_SectionEnd(byte64 flags = 0) {
    if (!(flags & SectionFlags_NoNewLine)) {
        ImGui::Text("");
    }

    ImGui::Separator();
}

inline void GUI_PopDisable(bool condition) {
    if (condition) {
        ImGui::PopStyleVar();
        ImGui::PopItemFlag();
    }
}

ImVec4 ConvertColorFromUint8ToVec4(uint8(&var)[4]);

bool GUI_ColorEdit4(const char* label, uint8 (&var)[4], ImGuiColorEditFlags flags = 0);

bool GUI_Color(const char* label, uint8 (&var)[4]);

bool GUI_Color2(const char* label, uint8 (&var)[4], uint8 (&var2)[4]);

#pragma region SiyCodeAdapted
static const std::vector<std::pair<uint16_t, const char*>> buttonPairs = {
    {0x0000, "Nothing"},
    {0x0001, "Left Trigger"},
	{0x0002, "Right Trigger"},
    {0x0004, "Left Shoulder"},
    {0x0008, "Right Shoulder"},
    {0x0010, "Y"},
    {0x0020, "B"},
    {0x0040, "A"},
	{0x0080, "X"},
    {0x0100, "Back"},
    {0x0200, "Left Thumb"},
    {0x0400, "Right Thumb"},
    {0x0800, "Start"},
    {0x1000, "Up"},
    {0x2000, "Right"},
	{0x4000, "Down"},
    {0x8000, "Left"}
};

std::pair<uint16_t, const char*> getButtonInfo(uint16_t buttonNum);

bool GUI_ButtonCombo(const char* label, uint16_t& currentButton);

bool GUI_ButtonCombo2(const char* label, uint16_t& currentButton, uint16_t& currentButton2);
#pragma endregion

template <uint8 count> bool GUI_ColorPalette(const char* label, uint8 (&vars)[count][4], float (&vars2)[count][4]) {
    bool update = false;
    auto& style = ImGui::GetStyle();

    old_for_all(uint8, index, count) {
        if (GUI_ColorEdit4("", vars[index], vars2[index],
                ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaPreview)) {
            update = true;
        }

        ImGui::SameLine(0, style.ItemInnerSpacing.x);
    }

    ImGui::Text(label);

    return update;
}

template <uint8 count>
bool GUI_ColorPalette2(const char* label, uint8 (&vars)[count][4], uint8 (&vars2)[count][4], float (&vars3)[count][4]) {
    auto update = GUI_ColorPalette(label, vars2, vars3);

    if (update) {
        memcpy(vars, vars2, sizeof(vars2));

        if constexpr (debug) {
            Log("GUI_ColorPalette memcpy size %u", sizeof(vars2));
        }
    }

    return update;
}

// @Todo: Create RadioButton2.
template <typename varType> bool GUI_RadioButton(const char* label, varType& var, varType value) {
    bool update = false;

    UI::PushID();

    bool selected = (var == value);

    if (ImGui::RadioButton(label, selected)) {
        update = true;
        var = value;
    }

    UI::PopID();

    return update;
}

bool GUI_TitleCheckbox2(const char* title, bool& var1, bool& var2, bool ccsRequired = false,  
    bool legacyTag = false, bool wipTag = false, const char* tooltip = "", 
    float separatorSize = UI::g_UIContext.DefaultFontSize * 23.35f);

void GUI_Title(const char* title, bool ccsRequired = false, bool legacyTag = false, bool wipTag = false,
    const char* tooltip = "", float separatorSize = UI::g_UIContext.DefaultFontSize * 23.35f);

bool GUI_RequiredForGameModeButton(bool gameModeOption);

bool GUI_RequiredForGameModeStringButton(std::string gameModeOption);

bool GUI_CCSRequirementButton();

bool GUI_LegacyButton();

bool GUI_WIPButton();

bool GUI_CloseX(bool crimsonColor = false);

bool GUI_Color(const char* label, float (&var)[4], ImGuiColorEditFlags flags = 0);

bool GUI_Color2(const char* label, float (&var)[4], float (&var2)[4], ImGuiColorEditFlags flags = 0);

template <typename varType>
bool GUI_ComboVectorString2(const char* label, std::vector<std::string>(&names), varType& var, varType& var2,
    bool maskVar = false, ImGuiComboFlags flags = 0) {

	auto update = UI::ComboVectorString2(label, names, var, var2, flags);
	OptionHelpRecordHover(label);

	if (maskVar) {
        ImGui::SameLine();
        GUI_RequiredForGameModeStringButton(names[var]);
	}

	return update;
}

ID3D11ShaderResourceView* CreateTexture(const char* filename, ID3D11Device* device);

void TooltipHelper(const char* description, float x = 2048.0f);

void WarningTooltip(const char* description, float x = 2048.0f);

void DescriptionHelper(const char* description, float width = 500.0f);

void CenterCursorX(float width);

void CenterText(const char* name);

bool CenterButton(const char* name);

bool ScrollbarY();

#pragma region Key Bindings

struct KeyBinding {
    struct Data {
        bool run = false;

        char buffer[512] = {};
        offset_t pos     = 0;

        uint32 lastKeys32 = 0;
    };


    const char* name = "";

    Data mainInfo  = {};
    Data popup = {};

    bool showPopup = false;

    KeyData popupKeyData = {};

    KeyData& activeKeyData;
    KeyData& queuedKeyData;
    KeyData& defaultKeyData;

    bool executes[3]    = {};
    bool executes2[256] = {};
    bool executes3[1]   = {};

    byte32 flags = 0;

    typedef void (*func_t)();

    func_t func = 0;

    KeyBinding(
        const char* _name, KeyData& _activeKeyData, KeyData& _queuedKeyData, KeyData& _defaultKeyData, func_t _func = 0, byte32 _flags = 0);

    void UpdateBuffer(Data& data, KeyData& keyData);

    void Main();

    void Popup();

    void UpdateKeyData(byte8* state);

    void Check(byte8* state);
};

#pragma endregion