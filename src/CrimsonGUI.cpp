// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "UI\WeaponWheel.hpp"
#include <algorithm>

#include "CrimsonEfk.hpp"
#include "../ThirdParty/SDL3/SDL_gamepad.h"
#include "../ThirdParty/glm/glm.hpp"
#include "CrimsonGUI.hpp"
#include "CrimsonLicense.hpp"
#include "Core/Core.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonRevive.hpp"
#include "Camera.hpp"
#include <shellapi.h>
#include "Core/GUI.hpp"
#include "Core/Core_ImGui.hpp"
#include "Global/GlobalBase.hpp"
#include "Global/GUIBase.hpp"
#include "Global/HooksBase.hpp"
#include "CrimsonResolution.hpp"
#include "CrimsonUltrawide.hpp"
#include "CrimsonButtonPrompts.hpp"
#include "CrimsonTitleScreen.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonShootingStar.hpp"
#include "CrimsonAerialTweaks.hpp"
#include "CrimsonCollisionDebug.hpp"
#include "CrimsonUtil.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonMusicSwitcher.hpp"
#include "MusicSwitcherLoudness.hpp"
#include "CrimsonOnboarding.hpp"
#include "CrimsonInput.hpp"
#include "CrimsonMouseCamera.hpp"
#include "CrimsonMultiplayerBars.hpp"
#include "CrimsonVersion.hpp"
#include "DMC3Input.hpp"
#include "File.hpp"
#include "ImGuiExtra.hpp"
#include "Patreon.hpp"
#include "FMOD.hpp"
#include "Graphics.hpp"
#include "Internal.hpp"
#include "Actor.hpp"
#include "ActorBase.hpp"
#include "Arcade.hpp"
#include "Config.hpp"
#include "Event.hpp"
#include "CrimsonProgression.hpp"
#include "Global.hpp"
#include "HUD.hpp"
#include "Scene.hpp"
#include "Sound.hpp"
#include "Speed.hpp"
#include "Training.hpp"
#include "Window.hpp"
#include "WebAPICalls.hpp"

#include <cmath>
#include <array>
#include <format>
#include <memory>
#include <tuple>

#include <shellapi.h>

#include <windows.h>
#include <dxgi.h>
#include <d3d11.h>
#include <thread>

#undef VOID

#include <stdio.h>
#include <intrin.h>
#include <string>
#include <sstream>
#include <iostream>
#include <format>
#include <thread>
#include <chrono>
#include "Vars.hpp"

#include "Core/Macros.h"

#include "Core/DebugSwitch.hpp"
#include "../ThirdParty/SDL3/SDL_joystick.h"
#include "CrimsonTimers.hpp"
#include "CrimsonOnTick.hpp"
#include "CrimsonGameModeCodes.hpp"
#include "CrimsonGameModes.hpp"
#include "CrimsonVisualStyle.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonPatches.hpp"
#include "CrimsonDetours.hpp"
#include "UI\Texture2DD3D11.hpp"
#include "UI\EmbeddedImages.hpp"
#include "CrimsonCameraController.hpp"
#include "NvApiReflex.hpp"
#include "CrimsonBetterArkham2.hpp"
#include "CrimsonSplitscreen.hpp"

#include "DebugDrawDX11.hpp"

#include "ImGui/imgui.h"
#include "CrimsonHUD.hpp"
#include "CrimsonFX.hpp"
#include "CrimsonMenuAnimation.hpp"
#include "CrimsonMouseMenu.hpp"
#include "CrimsonReversedCalls.hpp"

#define SDL_FUNCTION_DECLRATION(X) decltype(X)* fn_##X
#define LOAD_SDL_FUNCTION(X) fn_##X = GetSDLFunction<decltype(X)*>(#X)


namespace CrimsonGUI {
float scaleFactorX;
float scaleFactorY;
float scaleFactor;
float scaledFontSize;
float itemWidth;
}

using namespace CrimsonGUI;

namespace {

enum class GameModeNameAction {
	None,
	SaveCurrent,
	SavePreview,
	Rename,
};

struct GameModeCodeUiState {
	CrimsonGameModeCodes::DecodeResult pasteResult;
	CrimsonGameModeCodes::DecodeResult savedPreview;
	std::string pasteCode;
	bool openPastePopup = false;
	bool openNamePopup = false;
	char nameBuffer[CrimsonGameModes::MAX_CUSTOM_NAME_LENGTH + 1] = {};
	std::string nameError;
	std::string actionError;
	std::string actionFeedback;
	double actionFeedbackUntil = 0.0;
	GameModeNameAction nameAction = GameModeNameAction::None;
	int renameSlot = -1;
};

GameModeCodeUiState s_gameModeCodeUi;

void ClearGameModeActionFeedback() {
	s_gameModeCodeUi.actionFeedback.clear();
	s_gameModeCodeUi.actionFeedbackUntil = 0.0;
}

}

void DrawMainContent(ID3D11Device* pDevice, UI::UIContext& context);

namespace UI {
WebAPIResult versionCheckResult = WebAPIResult::Awaiting;
WebAPIResult patronsQueueResult = WebAPIResult::Awaiting;

void DrawCrimson(IDXGISwapChain* pSwapChain, const char* title, bool* pIsOpened) {
	if (pIsOpened != nullptr && *pIsOpened == false)
		return;

	ID3D11Device* pDevice = nullptr;

	pSwapChain->GetDevice(IID_PPV_ARGS(&pDevice));

	// Todo: move to context
	static bool uiElementsInitialized = false;
	if (!uiElementsInitialized) {
		g_Image_CrimsonHeaderLogo.ResizeByRatioW(size_t(g_UIContext.DefaultFontSize * 13.23f));

		uiElementsInitialized = true;
	}

	
	// Default font
	ImGui::PushFont(g_ImGuiFont_Roboto[g_UIContext.DefaultFontSize]);
	// 6 tab buttons + a bit more for the update when there is new version
	ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, { g_UIContext.DefaultFontSize * 9.38f * 6.0f + g_UIContext.DefaultFontSize * 3.0f, g_UIContext.DefaultFontSize * 35.0f });
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 0.0f, 0.0f });
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 5.0f * scaleFactorY);
	ImGui::PushStyleColor(ImGuiCol_Button, SwapColorEndianness(0xDA1B53FF));
	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowSize(ImVec2(displaySize.x * (1774.0f / 1920.0f), displaySize.y * (962.0f / 1080.0f)), ImGuiCond_FirstUseEver);
	ImGui::Begin(title, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);
	float scaleFactorY = displaySize.y / 1080;
	ImGui::SetWindowFontScale(scaleFactorY);
	float scaledFontSize = g_UIContext.DefaultFontSize * scaleFactorY;
	ImGui::PopStyleVar(4);

	ImVec2 customSpacing(10.0f * scaleFactorY, 7.0f * scaleFactorY); // Horizontal and vertical spacing
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, customSpacing);
	// Scale style variables
	ImGuiStyle& style = ImGui::GetStyle();

	float scaleFactorUltrawideY = g_uiSize.y / 610;
	style.WindowPadding = ImVec2(6.0f * scaleFactorUltrawideY, 3.0f * scaleFactorUltrawideY);
	style.WindowRounding = 0.0f * scaleFactorY;
	style.WindowBorderSize = 1.0f * scaleFactorUltrawideY;
	style.WindowMinSize = ImVec2(32.0f * scaleFactorUltrawideY, 32.0f * scaleFactorUltrawideY);
	style.WindowTitleAlign = ImVec2(0.5f, 0.5f); // Alignment values are typically not scaled
	style.WindowMenuButtonPosition = ImGuiDir_Left; // Enum values are not scaled
	style.ChildRounding = 0.0f * scaleFactorY;
	style.ChildBorderSize = 1.0f * scaleFactorUltrawideY;
	style.PopupRounding = 0.0f * scaleFactorY;
	style.PopupBorderSize = 1.0f * scaleFactorUltrawideY;
	style.FramePadding = ImVec2(5.0f * scaleFactorY, 1.0f * scaleFactorY);
	style.FrameRounding = 3.0f * scaleFactorY;
	style.FrameBorderSize = 1.0f * scaleFactorUltrawideY;
	style.ItemSpacing = ImVec2(8.0f * scaleFactorUltrawideY, 4.0f * scaleFactorUltrawideY);
	style.ItemInnerSpacing = ImVec2(4.0f * scaleFactorUltrawideY, 4.0f * scaleFactorUltrawideY);
	style.CellPadding = ImVec2(4.0f * scaleFactorUltrawideY, 2.0f * scaleFactorUltrawideY);
	style.IndentSpacing = 21.0f * scaleFactorUltrawideY;
	style.ColumnsMinSpacing = 6.0f * scaleFactorUltrawideY;
	style.ScrollbarSize = 13.0f * scaleFactorY;
	style.ScrollbarRounding = 16.0f * scaleFactorY;
	style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.10f, 0.05f, 0.05f, 0.50f);
	style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.588f, 0.094f, 0.235f, 1.00f);
	style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.729f, 0.122f, 0.294f, 1.00f);
	style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.439f, 0.071f, 0.176f, 1.00f);
	style.GrabMinSize = 20.0f * scaleFactorY;
	style.GrabRounding = 2.0f * scaleFactorY;
	style.TabRounding = 4.0f * scaleFactorY;
	style.TabBorderSize = 1.0f * scaleFactorUltrawideY;
	style.TabMinWidthForCloseButton = 0.0f * scaleFactorUltrawideY;
	style.ColorButtonPosition = ImGuiDir_Right; // Enum values are not scaled
	style.ButtonTextAlign = ImVec2(0.5f, 0.5f); // Alignment values are typically not scaled
	style.SelectableTextAlign = ImVec2(0.0f, 0.0f); // Alignment values are typically
	{
		ImGuiWindow* window = ImGui::GetCurrentWindow();
		ImRect wndRect = window->Rect();
		ImGuiStyle& style = ImGui::GetStyle();
		
		queuedCrimsonConfig.System.windowSizeX = window->Size.x;
		queuedCrimsonConfig.System.windowSizeY = window->Size.y;
		queuedCrimsonConfig.System.windowPosX = window->Pos.x;
		queuedCrimsonConfig.System.windowPosY = window->Pos.y;
		window->ContentRegionRect = ImRect{ window->ContentRegionRect.Min, window->ContentRegionRect.Max - ImVec2{ 0.0f, 70.0f } };

		float contentMinHeightOffsetFromTop;
		float contentMaxHeightOffsetFromBottom;

		// Draw the main window header graphic
		{
			// DMC3Crimson Logo
			static const Texture2DD3D11 logo(g_Image_CrimsonHeaderLogo.GetRGBAData(), g_Image_CrimsonHeaderLogo.GetWidth(), g_Image_CrimsonHeaderLogo.GetHeight(), pDevice);

			auto logoWidth = logo.GetWidth() * scaleFactorY;
			auto logoHeight = logo.GetHeight() * scaleFactorY;

			ImVec2 logoPos = { (wndRect.Max.x + wndRect.Min.x) * 0.5f - logoWidth * 0.5f, wndRect.Min.y + logoHeight * 0.3f };

			window->DrawList->AddLine({ wndRect.Min.x + scaledFontSize * 1.7f, logoPos.y + logoHeight * 0.5f },
				{ logoPos.x - scaledFontSize * 0.52f, logoPos.y + logoHeight * 0.5f }, SwapColorEndianness(0xE01D42FF));

			window->DrawList->AddLine({ logoPos.x + logoWidth + scaledFontSize * 0.52f, logoPos.y + logoHeight * 0.5f },
				{ wndRect.Max.x - scaledFontSize * 1.7f, logoPos.y + logoHeight * 0.5f }, SwapColorEndianness(0xE01D42FF));

			auto logoSize = ImVec2(logoPos.x + logoWidth, logoPos.y + logoHeight);

			window->DrawList->AddImage(logo, logoPos, logoSize);

			// BETA Notice 
			const char *text = "BETA";
			ImGui::PushFont(g_ImGuiFont_Benguiat[g_UIContext.DefaultFontSize * 0.8f]);
			ImVec2 textSize = ImGui::CalcTextSize(text);
			float padding = scaledFontSize * 0.2f;
			ImVec2 buttonSize = { textSize.x + padding, textSize.y + padding};

			ImVec2 buttonPos = {
				logoPos.x + logoWidth * 0.5f - buttonSize.x * 0.5f,
				logoPos.y + logoHeight + scaledFontSize * -0.3f // spacing below logo
			};
			ImVec2 buttonMax = buttonPos + buttonSize;

			ImVec2 textPos = {
				buttonPos.x + (buttonSize.x - textSize.x) * 0.5f,
				buttonPos.y + (buttonSize.y - textSize.y) * 0.5f
			};
			window->DrawList->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, IM_COL32(255, 255, 255, 255), text);

			ImGui::PopFont();
		}

		// Draw the close button
		{
			if (pIsOpened != nullptr) {
				const auto cursorBackUp = ImGui::GetCursorScreenPos();
				ImGui::SetCursorScreenPos({ wndRect.Max.x - scaledFontSize * 1.17f - 10.0f, wndRect.Min.y + scaledFontSize * 0.45f });

				if (CloseButton("#Close", { scaledFontSize * 1.17f, scaledFontSize * 1.17f })) {
					*pIsOpened = false;
				}

				ImGui::SetCursorScreenPos(cursorBackUp);
			}
		}

		// Selected game mode text
		{
			const ImVec2 pos = wndRect.Min + ImVec2{ scaledFontSize * 1.33f, scaledFontSize * 2.66f };

			window->DrawList->AddText(g_ImGuiFont_Roboto[scaledFontSize], scaledFontSize, pos, SwapColorEndianness(0xFFFFFFFF), "Selected Game Mode: ");

			const float modeTextWidth = ImGui::CalcTextSize("Selected Game Mode: ").x;

			const char* gameModeString = nullptr;
			ImU32 gameModeStringColor = 0;
			std::string customModeDisplay;

			switch (g_UIContext.SelectedGameMode) {
			case UIContext::GameModes::Vanilla:
				gameModeString = "VANILLA MODE";
				gameModeStringColor = 0xFFFFFFFF;
				break;

			case UIContext::GameModes::StyleSwitcher:
				gameModeString = "STYLE SWITCHER MODE";
				gameModeStringColor = SwapColorEndianness(0xE8BA18FF);
				break;

			case UIContext::GameModes::Crimson:
				gameModeString = "CRIMSON MODE";
				gameModeStringColor = SwapColorEndianness(0xDA1B53FF);
				break;

			case UIContext::GameModes::Custom:
				customModeDisplay = CrimsonGameModes::GetActiveCustomDisplayName();
				gameModeString = customModeDisplay.c_str();
				gameModeStringColor = SwapColorEndianness(0x4050FFFF);
				break;

			default:
				gameModeString = "Unknown";
				break;
			}

			const float gameModeStringWidth = ImGui::CalcTextSize(gameModeString).x;

			const char* ccsRestartString = "Restart mission required to update CCS.";
			auto ccsRestartStringColor = SwapColorEndianness(0x1DD6FFFF);

			window->DrawList->AddText(g_ImGuiFont_Benguiat[scaledFontSize], scaledFontSize, pos + ImVec2{ modeTextWidth, 0.0f }, 
				gameModeStringColor, gameModeString);

			if (activeConfig.Actor.enable != queuedConfig.Actor.enable && g_scene == SCENE::GAME) {
				window->DrawList->AddText(g_ImGuiFont_Roboto[scaledFontSize], scaledFontSize * 0.9f, ImVec2(pos.x + (250.0f * scaleFactorY), pos.y - (35.0f * scaleFactorY)), ccsRestartStringColor, ccsRestartString);
			}
		}

		// Version text
		{
			const char* versionStr = CrimsonVersion::Text();
			std::string latestUpdateStr{};
			std::string newVersionText{};

			if (g_UIContext.LatestVersion.PatchLetter == 0) {
				newVersionText = std::format("NEW VERSION AVAILABLE (v{}.{})", g_UIContext.LatestVersion.Major, g_UIContext.LatestVersion.Minor);
			}
			else {
				newVersionText = std::format("NEW VERSION AVAILABLE (v{}.{}{})", g_UIContext.LatestVersion.Major, g_UIContext.LatestVersion.Minor, g_UIContext.LatestVersion.PatchLetter);
			}

			switch (UI::versionCheckResult) {
			case WebAPIResult::Success:
				latestUpdateStr = std::format("Latest Update: {}/{}/{}", g_UIContext.LatestUpdateDate.Day, g_UIContext.LatestUpdateDate.Month, g_UIContext.LatestUpdateDate.Year);
				break;

			case WebAPIResult::Awaiting:
				latestUpdateStr = "Latest Update...";
				break;

			default:
				latestUpdateStr = "";
				break;
			}

			const float latestUpdateTextWidth = ImGui::CalcTextSize(latestUpdateStr.c_str()).x;
			const float newVersionTextWidth = g_UIContext.NewVersionAvailable ? ImGui::CalcTextSize(newVersionText.c_str()).x : 0.0f;
			const float maxLenthUpdateSection = latestUpdateTextWidth > newVersionTextWidth ? latestUpdateTextWidth : newVersionTextWidth;

			const float versionButtonFontSize = size_t(g_UIContext.DefaultFontSize * 1.45f);

			ImGui::PushFont(g_ImGuiFont_Benguiat[versionButtonFontSize * 0.8f]);

			const float versionButtonWidth = ImGui::CalcTextSize(versionStr).x + style.FramePadding.x * 2.0f;

			ImGui::PopFont();

			const ImVec2 pos = ImVec2{ wndRect.Max.x - maxLenthUpdateSection - versionButtonWidth - scaledFontSize * 2.0f,
										wndRect.Min.y + scaledFontSize * 2.66f };

			// Two lines of text without space in between each with the default font size
			float dateTextAndButtonHeightSum = scaledFontSize * 2.0f;

			window->DrawList->AddText(g_ImGuiFont_Roboto[scaledFontSize * 0.9f], scaledFontSize,
				g_UIContext.NewVersionAvailable ? pos + ImVec2{
					0.0f,
					g_UIContext.DefaultFontSize * 0.5f - dateTextAndButtonHeightSum * 0.5f } : pos, SwapColorEndianness(0xFFFFFFFF), latestUpdateStr.c_str());

			auto cursorBackUp = ImGui::GetCursorScreenPos();
			ImGui::SetCursorScreenPos(pos + ImVec2{ maxLenthUpdateSection + scaledFontSize * 0.3f,
													style.FramePadding.y + scaledFontSize * 0.5f - scaledFontSize * 0.65f });

			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.5f * scaleFactorY);
			ImGui::PushFont(g_ImGuiFont_Benguiat[g_UIContext.DefaultFontSize * 1.0f]);

			if (InfoButton(versionStr)) {
				// Todo: Redirect to patch notes
			}

			ImGui::PopFont();
			ImGui::PopStyleVar();

			if (g_UIContext.NewVersionAvailable) {
				ImGui::SetCursorScreenPos(pos + ImVec2{ 0.0f, scaledFontSize * 0.5f });

				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, { 5.0f, 0.0f });
				ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);

				ImGui::PushFont(g_ImGuiFont_Roboto[g_UIContext.DefaultFontSize * 0.9f]);

				std::string latestVersionURL = UI::g_UIContext.LatestVersionURL.empty() ? 
					"https://github.com/berthrage/Devil-May-Cry-3-Crimson/releases/latest" : UI::g_UIContext.LatestVersionURL;

				// NEW VERSION AVAILABLE
 				if (InfoButton(newVersionText.c_str())) {
 					ShellExecute(0, 0, latestVersionURL.c_str(), 0, 0, SW_SHOW);
 				}

				ImGui::PopFont();

				ImGui::PopStyleVar(2);
			}

			ImGui::SetCursorScreenPos(cursorBackUp);
		}

		// Draw main tabs / sub tabs
		{
			const ImVec2 tabBtnSize = { scaledFontSize * 9.38f, scaledFontSize * 2.4f };
			const ImVec2 subTabBtnSize = { tabBtnSize.x * 0.8f, tabBtnSize.y * 0.8f };

			// The black strip behind tab buttons
			window->DrawList->AddRectFilled(
				{ wndRect.Min.x, wndRect.Min.y + 2.0f * tabBtnSize.y },
				{ wndRect.Max.x, wndRect.Min.y + 2.0f * tabBtnSize.y + tabBtnSize.y },
				SwapColorEndianness(0x000000FF)
			);

			ImGui::PushFont(g_ImGuiFont_Benguiat[g_UIContext.DefaultFontSize * 0.9f]);

			contentMinHeightOffsetFromTop = 2.0f * tabBtnSize.y + tabBtnSize.y;

			// Sub tabs
			if (g_UIContext.SelectedTab == UIContext::MainTabs::Options || g_UIContext.SelectedTab == UIContext::MainTabs::CheatsAndDebug) {
				contentMinHeightOffsetFromTop += subTabBtnSize.y;

				// Grey strip behind the subtabs
				window->DrawList->AddRectFilled(
					{ wndRect.Min.x, wndRect.Min.y + 2.0f * tabBtnSize.y + tabBtnSize.y },
					{ wndRect.Max.x, wndRect.Min.y + 2.0f * tabBtnSize.y + tabBtnSize.y + subTabBtnSize.y },
					SwapColorEndianness(0x00000050)
				);

				switch (g_UIContext.SelectedTab) {
				case UIContext::MainTabs::Options:
				{
					const float tabBarWidth = wndRect.GetSize().x;
					const float tabButtonsGap = (tabBarWidth - float(UIContext::OptionsSubTabs::Size) * subTabBtnSize.x) /
						float((size_t)UIContext::OptionsSubTabs::Size + 1);

					auto cursorPosBackup = ImGui::GetCursorScreenPos();
					ImGui::SetCursorScreenPos({ wndRect.Min.x, wndRect.Min.y + 2.0f * tabBtnSize.y + tabBtnSize.y });

					ImGui::SetCursorPosX(ImGui::GetCursorPosX() + tabButtonsGap);
					if (TabButton("GAMEPLAY", g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Gameplay, true, false, subTabBtnSize)) {
						g_UIContext.SelectedOptionsSubTab = UIContext::OptionsSubTabs::Gameplay;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("CAMERA", g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Camera, true, false, subTabBtnSize)) {
						g_UIContext.SelectedOptionsSubTab = UIContext::OptionsSubTabs::Camera;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("HOTKEYS", g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Hotkeys, true, false, subTabBtnSize)) {
						g_UIContext.SelectedOptionsSubTab = UIContext::OptionsSubTabs::Hotkeys;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("INTERFACE", g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Interface, true, false, subTabBtnSize)) {
						g_UIContext.SelectedOptionsSubTab = UIContext::OptionsSubTabs::Interface;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("SOUND", g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Sound, true, false, subTabBtnSize)) {
						g_UIContext.SelectedOptionsSubTab = UIContext::OptionsSubTabs::Sound;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("VISUAL", g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Visual, true, false, subTabBtnSize)) {
						g_UIContext.SelectedOptionsSubTab = UIContext::OptionsSubTabs::Visual;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("SYSTEM", g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::System, true, false, subTabBtnSize)) {
						g_UIContext.SelectedOptionsSubTab = UIContext::OptionsSubTabs::System;
						CrimsonButtonPrompts::Scan();
					}

					ImGui::SetCursorScreenPos(cursorPosBackup);
				}
				break;

				case UIContext::MainTabs::CheatsAndDebug:
				{
					const float tabBarWidth = wndRect.GetSize().x;
					const float tabButtonsGap = (tabBarWidth - float(UIContext::CheatsAndDebugSubTabs::Size) * subTabBtnSize.x) /
						float((size_t)UIContext::CheatsAndDebugSubTabs::Size + 1);

					auto cursorPosBackup = ImGui::GetCursorScreenPos();
					ImGui::SetCursorScreenPos({ wndRect.Min.x, wndRect.Min.y + 2.0f * tabBtnSize.y + tabBtnSize.y });

					ImGui::SetCursorPosX(ImGui::GetCursorPosX() + tabButtonsGap);
					if (TabButton("COMMON CHEATS", g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::CommonCheats, true, false, subTabBtnSize)) {
						g_UIContext.SelectedCheatsAndDebugSubTab = UIContext::CheatsAndDebugSubTabs::CommonCheats;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					ImGui::PushFont(g_ImGuiFont_Benguiat[g_UIContext.DefaultFontSize * 0.83f]);
					if (TabButton("CHARACTER CHEATS", g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::CharacterCheats, true, false, subTabBtnSize)) {
						g_UIContext.SelectedCheatsAndDebugSubTab = UIContext::CheatsAndDebugSubTabs::CharacterCheats;
					}
					ImGui::PopFont();

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("TELEPORTER", g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::Teleporter, true, false, subTabBtnSize)) {
						g_UIContext.SelectedCheatsAndDebugSubTab = UIContext::CheatsAndDebugSubTabs::Teleporter;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("ENEMY SPAWNER", g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::EnemySpawner, true, false, subTabBtnSize)) {
						g_UIContext.SelectedCheatsAndDebugSubTab = UIContext::CheatsAndDebugSubTabs::EnemySpawner;
					}

					ImGui::SameLine(0.0f, tabButtonsGap);
					if (TabButton("FMOD JUKEBOX", g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::FMODJukebox, true, false, subTabBtnSize)) {
						g_UIContext.SelectedCheatsAndDebugSubTab = UIContext::CheatsAndDebugSubTabs::FMODJukebox;
					}

#ifndef NDEBUG
					ImGui::SameLine(0.0f, tabButtonsGap);
					ImGui::PushFont(g_ImGuiFont_Benguiat[g_UIContext.DefaultFontSize * 0.83f]);
					if (TabButton("MEMLIMIT INCREASE", g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::MemlimitIncrease, true, false, subTabBtnSize)) {
						g_UIContext.SelectedCheatsAndDebugSubTab = UIContext::CheatsAndDebugSubTabs::MemlimitIncrease;
					}
					ImGui::PopFont();
#endif

					ImGui::SetCursorScreenPos(cursorPosBackup);
				}
				break;

				default:
					break;
				}

			}

			ImGui::PopFont();

			ImGui::PushFont(g_ImGuiFont_Benguiat[size_t(g_UIContext.DefaultFontSize * 1.15f)]);

			// Draw main tabs
			{
				const float tabBarWidth = wndRect.GetSize().x;
				const float tabButtonsGap = (tabBarWidth - float(UIContext::MainTabs::Size) * tabBtnSize.x) /
					float((size_t)UIContext::MainTabs::Size + 2);

				auto cursorPosBackup = ImGui::GetCursorScreenPos();
				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.0f * tabBtnSize.y);

				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + tabButtonsGap);
				if (TabButton("GAME MODE", g_UIContext.SelectedTab == UIContext::MainTabs::GameMode, true, false, tabBtnSize)) {
					g_UIContext.SelectedTab = UIContext::MainTabs::GameMode;
				}

				ImGui::SameLine(0.0f, tabButtonsGap);
				if (TabButton("PLAYER", g_UIContext.SelectedTab == UIContext::MainTabs::Player, true, false, tabBtnSize)) {
					g_UIContext.SelectedTab = UIContext::MainTabs::Player;
				}

				ImGui::SameLine(0.0f, tabButtonsGap);
				if (TabButton("QUICKPLAY", g_UIContext.SelectedTab == UIContext::MainTabs::Quickplay, true, false, tabBtnSize)) {
					g_UIContext.SelectedTab = UIContext::MainTabs::Quickplay;
				}

				ImGui::SameLine(0.0f, tabButtonsGap);
				if (TabButton("MUSIC SWITCHER", g_UIContext.SelectedTab == UIContext::MainTabs::MusicSwitcher, true, false, tabBtnSize)) {
					g_UIContext.SelectedTab = UIContext::MainTabs::MusicSwitcher;
				}

				ImGui::SameLine(0.0f, tabButtonsGap);
				if (TabButton("OPTIONS", g_UIContext.SelectedTab == UIContext::MainTabs::Options, true, true, tabBtnSize)) {
					g_UIContext.SelectedTab = UIContext::MainTabs::Options;
				}

				ImGui::SameLine(0.0f, tabButtonsGap);
				if (TabButton("CHEATS & DEBUG", g_UIContext.SelectedTab == UIContext::MainTabs::CheatsAndDebug, true, true, tabBtnSize)) {
					g_UIContext.SelectedTab = UIContext::MainTabs::CheatsAndDebug;
				}

				ImGui::SetCursorScreenPos(cursorPosBackup);
			}

			ImGui::PopFont();

			// Background faded window name text
			{
				ImVec2 pos{ wndRect.Min.x + g_UIContext.DefaultFontSize * 0.1f,
							wndRect.Min.y + (2.0f * tabBtnSize.y)/*Header Space*/ + scaledFontSize * 1.3f };

				switch (g_UIContext.SelectedTab) {
				case UIContext::MainTabs::GameMode:
				{
					window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
						SwapColorEndianness(0xFFFFFF10), "Game Mode");
				}
				break;

				case UIContext::MainTabs::Player:
				{
					window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
						SwapColorEndianness(0xFFFFFF10), "Player");
				}
				break;

				case UIContext::MainTabs::Quickplay:
				{
					window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
						SwapColorEndianness(0xFFFFFF10), "Quickplay");
				}
				break;

				case UIContext::MainTabs::MusicSwitcher:
				{
					window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
						SwapColorEndianness(0xFFFFFF10), "Music Switcher");
				}
				break;

				case UIContext::MainTabs::Options:
				{
					// Has subtab buttons
					pos += ImVec2{ 0.0f, subTabBtnSize.y };

					if (g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Gameplay) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Gameplay");
					}
					else if (g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Camera) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Camera");
					}
					else if (g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Hotkeys) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Hotkeys");
					}
					else if (g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Interface) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Interface");
					}
					else if (g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Sound) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Sound");
					}
					else if (g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::Visual) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Visual");
					}
					else if (g_UIContext.SelectedOptionsSubTab == UIContext::OptionsSubTabs::System) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "System");
					}


				}
				break;

				case UIContext::MainTabs::CheatsAndDebug:
				{
					// Has subtab buttons
					pos += ImVec2{ 0.0f, subTabBtnSize.y + g_UIContext.DefaultFontSize * 0.3f };


					if (g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::CommonCheats) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Common Cheats");
					}
					else if (g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::CharacterCheats) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Character Cheats");
					}
					else if (g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::Teleporter) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Teleporter");
					}
					else if (g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::EnemySpawner) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Enemy Spawner");
					}
					else if (g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::FMODJukebox) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "FMOD Jukebox");
					}
#ifndef NDEBUG
					else if (g_UIContext.SelectedCheatsAndDebugSubTab == UIContext::CheatsAndDebugSubTabs::MemlimitIncrease) {
						window->DrawList->AddText(g_ImGuiFont_Benguiat256, scaledFontSize * 9.6f, pos,
							SwapColorEndianness(0xFFFFFF10), "Memlimit Increase");
					}
#endif
				}
				break;

				default:
					break;
				}
			}
		}

		// Footer of the window
		{
			// Footer background
			window->DrawList->AddRectFilled({ wndRect.Min.x, wndRect.Max.y - scaledFontSize * 2.24f }, { wndRect.Max.x, wndRect.Max.y },
				SwapColorEndianness(0x1F1718FF), window->WindowRounding, ImDrawCornerFlags_Bot);

			contentMaxHeightOffsetFromBottom = scaledFontSize * 2.24f;

			ImVec2 footerInfoBtnSize{ 0.0f, scaledFontSize * 1.7f };

			// Left footer section
			{
				constexpr auto PATREON_BUTTON_TEXT = "PATREON";

				float aboutButtonWidth = ImGui::CalcTextSize(PATREON_BUTTON_TEXT).x + style.FramePadding.x * 2.0f;

				ImVec2 pos{ wndRect.Min.x + scaledFontSize * 1.0f, wndRect.Max.y - scaledFontSize * 1.68f };

				auto cursorPosBackup = ImGui::GetCursorScreenPos();

				ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
				ImGui::PushFont(g_ImGuiFont_Benguiat[g_UIContext.DefaultFontSize]);

				ImGui::SetCursorScreenPos(pos + ImVec2{ 0.0f, scaledFontSize * 0.5f - footerInfoBtnSize.y * 0.5f });
				if (InfoButton(PATREON_BUTTON_TEXT, footerInfoBtnSize)) {
					ShellExecute(0, 0, "https://www.patreon.com/berthrage", 0, 0, SW_SHOW);
				}

				ImGui::PopFont();
				ImGui::PopStyleVar();

				ImGui::SetCursorScreenPos(cursorPosBackup);
			}

			// Middle footer section
			{
				constexpr auto BACKGROUND_FADED_TEXT = u8"C•Team";
				constexpr auto CREDIT_TEXT = u8"Berthrage • SSSiyan • deepdarkkapustka • Darkness • Charlie • The Hitchhiker • RaccMoon • Lenam • Airdragon • ZippoIG • Vainiuss1 ";
				constexpr auto ABOUT_BUTTON_TEXT = "ABOUT";

				ImGui::PushFont(g_ImGuiFont_Roboto[g_UIContext.DefaultFontSize * 0.85f]);

				float creditTextWidth = ImGui::CalcTextSize((const char*)CREDIT_TEXT).x;
				float aboutButtonWidth = ImGui::CalcTextSize(ABOUT_BUTTON_TEXT).x + style.FramePadding.x * 2.0f;

				ImVec2 pos{ (wndRect.Min.x + wndRect.Max.x) * 0.5f - (creditTextWidth + aboutButtonWidth) * 0.5f, wndRect.Max.y - scaledFontSize * 1.68f };

				// Background faded text
				ImVec2 bgFadedTextSize = ImGui::CalcTextSize((const char*)BACKGROUND_FADED_TEXT);
				window->DrawList->AddText(g_ImGuiFont_RussoOne256, scaledFontSize * 4.8f,
					{ pos.x - scaledFontSize * 5.8f,
					pos.y - scaledFontSize * 4.8f * 0.5f },
					SwapColorEndianness(0xFFFFFF10), (const char*)BACKGROUND_FADED_TEXT);

				window->DrawList->AddText(pos, SwapColorEndianness(0xFFFFFFFF), (const char*)CREDIT_TEXT);

				ImGui::PopFont();

				auto cursorPosBackup = ImGui::GetCursorScreenPos();

				ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
				ImGui::PushFont(g_ImGuiFont_Benguiat[g_UIContext.DefaultFontSize]);

				ImGui::SetCursorScreenPos(pos + ImVec2{ creditTextWidth, scaledFontSize * 0.5f - footerInfoBtnSize.y * 0.5f });
				if (InfoButton(ABOUT_BUTTON_TEXT, footerInfoBtnSize)) {
					g_UIContext.SelectedTab = UIContext::MainTabs::None;
				}

				ImGui::PopFont();
				ImGui::PopStyleVar();

				ImGui::SetCursorScreenPos(cursorPosBackup);
			}

			// Right footer section
			{
				constexpr auto CREDIT_TEXT = "Based on serpentiem's ";
				constexpr auto DDMK_BUTTON_TEXT = "DDMK";

				ImGui::PushFont(g_ImGuiFont_Roboto[g_UIContext.DefaultFontSize]);

				float creditTextWidth = ImGui::CalcTextSize(CREDIT_TEXT).x;
				float aboutBtnWidth = ImGui::CalcTextSize(DDMK_BUTTON_TEXT).x + style.FramePadding.x * 2.0f;

				ImVec2 pos{ wndRect.Max.x - creditTextWidth - aboutBtnWidth - scaledFontSize, wndRect.Max.y - scaledFontSize * 1.68f };

				window->DrawList->AddText(pos, SwapColorEndianness(0xFFFFFFFF), CREDIT_TEXT);

				ImGui::PopFont();

				auto cursorPosBackup = ImGui::GetCursorScreenPos();

				ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
				ImGui::PushFont(g_ImGuiFont_Benguiat[g_UIContext.DefaultFontSize]);

				ImGui::SetCursorScreenPos(pos + ImVec2{ creditTextWidth, scaledFontSize * 0.5f - footerInfoBtnSize.y * 0.5f });
				if (InfoButton(DDMK_BUTTON_TEXT, footerInfoBtnSize)) {
					ShellExecute(0, 0, "https://github.com/serpentiem/ddmk/", 0, 0, SW_SHOW);
				}

				ImGui::PopFont();
				ImGui::PopStyleVar();

				ImGui::SetCursorScreenPos(cursorPosBackup);
			}
		}

		// Actual content
		{
			ImVec2 contentMin = { wndRect.Min.x + scaledFontSize * 0.3f,
								  wndRect.Min.y + contentMinHeightOffsetFromTop + scaledFontSize * 0.3f };

			ImGui::SetNextWindowPos(contentMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Content Window", window->GetID("Content Window"),
				window->Size - ImVec2{ scaledFontSize * 0.3f * 2.0f, (contentMinHeightOffsetFromTop + scaledFontSize * 0.3f + contentMaxHeightOffsetFromBottom) }, false, 0);
			ImGui::SetWindowFontScale(scaleFactorY);
			DrawMainContent(pDevice, g_UIContext);
			ImGui::EndChild();
		}
	}
	ImGui::PopStyleColor();
	ImGui::PopStyleVar();
	ImGui::End();
	ImGui::PopFont();
}
}

bool visibleMain = false;
bool lastVisibleMain = false;

bool visibleShop = false;
bool lastVisibleShop = false;

bool updateWeaponWheel = false;

#pragma region Common

const char* saveNamesDante[] = {
	"Dante 0000",
	"Dante 0001",
	"Dante 0002",
	"Dante 0003",
	"Dante 0004",
	"Dante 0005",
	"Dante 0006",
	"Dante 0007",
	"Dante 0008",
	"Dante 0009",
};


const char* saveNamesVergil[] = {
	"Vergil 0000",
	"Vergil 0001",
	"Vergil 0002",
	"Vergil 0003",
	"Vergil 0004",
	"Vergil 0005",
	"Vergil 0006",
	"Vergil 0007",
	"Vergil 0008",
	"Vergil 0009",
};


const char* indexNames[] = {
	"0000",
	"0001",
	"0002",
	"0003",
	"0004",
	"0005",
	"0006",
	"0007",
	"0008",
	"0009",
	"0010",
	"0011",
	"0012",
	"0013",
	"0014",
	"0015",
	"0016",
	"0017",
	"0018",
	"0019",
	"0020",
	"0021",
	"0022",
	"0023",
	"0024",
	"0025",
	"0026",
	"0027",
	"0028",
	"0029",
	"0030",
	"0031",
	"0032",
	"0033",
	"0034",
	"0035",
	"0036",
	"0037",
	"0038",
	"0039",
	"0040",
	"0041",
	"0042",
	"0043",
	"0044",
	"0045",
	"0046",
	"0047",
	"0048",
	"0049",
	"0050",
	"0051",
	"0052",
	"0053",
	"0054",
	"0055",
	"0056",
	"0057",
	"0058",
	"0059",
	"0060",
	"0061",
	"0062",
	"0063",
	"0064",
	"0065",
	"0066",
	"0067",
	"0068",
	"0069",
	"0070",
	"0071",
	"0072",
	"0073",
	"0074",
	"0075",
	"0076",
	"0077",
	"0078",
	"0079",
	"0080",
	"0081",
	"0082",
	"0083",
	"0084",
	"0085",
	"0086",
	"0087",
	"0088",
	"0089",
	"0090",
	"0091",
	"0092",
	"0093",
	"0094",
	"0095",
	"0096",
	"0097",
	"0098",
	"0099",
};


const char* buttonIndexNames[] = {
	"Button 1",
	"Button 2",
	"Button 3",
	"Button 4",
};

const char* dataNames[] = {
	"Data 0",
	"Data 1",
	"Data 2",
	"Data 3",
	"Data 4",
	"Data 5",
	"Data 6",
	"Data 7",
};

const char* buttonNames[] = {
	"Nothing",
	"Left Trigger",
	"Right Trigger",
	"Left Shoulder",
	"Right Shoulder",
	"Y",
	"B",
	"A",
	"X",
	"Back",
	"Left Stick",
	"Right Stick",
	"Left + Right Stick",
	"Start",
	"Up",
	"Right",
	"Down",
	"Left",
};
const int buttonNamesCount = IM_ARRAYSIZE(buttonNames);

constexpr byte16 buttons[] = {
	0,
	GAMEPAD::LEFT_TRIGGER,
	GAMEPAD::RIGHT_TRIGGER,
	GAMEPAD::LEFT_SHOULDER,
	GAMEPAD::RIGHT_SHOULDER,
	GAMEPAD::Y,
	GAMEPAD::B,
	GAMEPAD::A,
	GAMEPAD::X,
	GAMEPAD::BACK,
	GAMEPAD::LEFT_STICK_CLICK,
	GAMEPAD::RIGHT_STICK_CLICK,
	GAMEPAD::LEFT_PLUS_RIGHT_STICK_CLICK,
	GAMEPAD::START,
	GAMEPAD::UP,
	GAMEPAD::RIGHT,
	GAMEPAD::DOWN,
	GAMEPAD::LEFT,
};

const char* directionNames[] = {
	"Up",
	"Right",
	"Down",
	"Left",
};

const char* playerIndexNames[] = {
	"1P",
	"2P",
	"3P",
	"4P",
};


const char* characterIndexNames[] = {
	"Character 1",
	"Character 2",
	"Character 3",
};

const char* loadoutIndexNames[] = {
	"LOADOUT 1",
	"LOADOUT 2",
	"LOADOUT 3",
};

const char* entityNames[] = {
	"Main",
	"Clone",
};

const char* entityEnumNames[] = {
	"ENTITY::MAIN",
	"ENTITY::CLONE",
};

const char* ddmkCharacter2PNames[] = {
	"Dante",
	"Bob",
	"Lady",
	"Vergil",
};


const char* costumeRespectsProgressionNames[] = {
	"Off",
	"Vanilla",
	"Crimson",
};

const char* danteAmuletNames[] = {
	"Off",
	"On",
	"Permanent",
};

const char* cameraFollowUpSpeedNames[] = {
	"Low (Vanilla Default)",
	"Medium",
	"High",
};

const char* cameraDistanceNames[] = {
	"Far (Vanilla Default)",
	"Closer",
	"Dynamic",
};

const char* cameraLockOnDistanceNames[] = {
	"Closer (Vanilla Default)",
	"Far",
	"Dynamic",
};


const char* cameraTiltNames[] = {
	"Original (Vanilla Default)",
	"Closer to Ground",
};

const char* cameraOrbitModeNames[] = {
	"Locked Off",
	"Full Orbit",
	"Off (Vanilla)",
};

const char* cameraSmoothingNames[] = {
	"Highest",
	"High (Vanilla Default)",
	"Medium",
	"Low",
};

const char* GUITransparencyNames[] = {
	"Off",
	"Static",
	"Dynamic",
};


const char* ddmkCharacterNames[] = {
	"Dante",
	"BoB Vergil",
	"Lady",
	"Vergil",
	"Boss Lady",
	"Boss Vergil",
};

constexpr uint8 ddmkCharactersMap[] = {
	CHARACTER::DANTE,
	CHARACTER::BOB,
	CHARACTER::LADY,
	CHARACTER::VERGIL,
	CHARACTER::BOSS_LADY,
	CHARACTER::BOSS_VERGIL,
};

const char* crimsonCharacterNames[] = {
	"Dante",
	"Vergil",
};

const char* crimsonProfileNames[] = {
	"Dante",
	"Vergil",
};

const char* hotswapTypeNames[] = {
	"Off",
	"Character Switching",
	"Loadout Switching",
};

constexpr uint8 hotswapTypes[] = {
	HOTSWAPTYPE::OFF,
	HOTSWAPTYPE::CHARACTER,
	HOTSWAPTYPE::LOADOUT,
};

constexpr uint8 crimsonCharacterMap[] = {
	CHARACTER::DANTE,
	CHARACTER::VERGIL,
};

const char* collisionGroupNames[] = { "Player", "Enemy" };

constexpr uint8 collisionGroups[] = {
	COLLISION_GROUP::PLAYER,
	COLLISION_GROUP::ENEMY,
};

const char* styleNamesDante[] = {
	"Swordmaster",
	"Gunslinger",
	"Trickster",
	"Royalguard",
	"Quicksilver",
	"Doppelganger",
};

const char* styleNamesFX[] = {
	"Trick",
	"Sword",
	"Gun",
	"Royal",
	"Quick",
	"Dopp",
	"DT",
	"DTE",
	"Ready!"
};

const char* styleNamesFlux[] = {
	"Trick",
	"Sword",
	"Gun",
	"Royal",
	"Quick",
	"Dopp",
	"Dark",
};

constexpr uint8 stylesDante[] = {
	STYLE::SWORDMASTER,
	STYLE::GUNSLINGER,
	STYLE::TRICKSTER,
	STYLE::ROYALGUARD,
	STYLE::QUICKSILVER,
	STYLE::DOPPELGANGER,
};

const char* styleNamesVergil[] = {
	"Dark Slayer",
	"Doppelganger",
	"Quicksilver",
};

const char* styleNamesDanteGameplay[] = {
	"SWORDMASTER",
	"GUNSLINGER",
	"TRICKSTER",
	"ROYALGUARD",
	"QUICKSILVER",
	"DOPPELGANGER",
};

const char* styleNamesVergilGameplay[] = {
	"PLACEHOLDER",
	"PLACEHOLDER",
	"DARK SLAYER",
	"PLACEHOLDER",
	"QUICKSILVER",
	"DOPPELGANGER",
};

constexpr uint8 stylesVergil[] = {
	STYLE::DARK_SLAYER,
	STYLE::DOPPELGANGER,
	STYLE::QUICKSILVER,
};

const char* meleeWeaponNamesDante[] = {
	"Rebellion",
	"Cerberus",
	"Agni & Rudra",
	"Nevan",
	"Beowulf",
};

constexpr uint8 meleeWeaponsDante[] = {
	WEAPON::REBELLION,
	WEAPON::CERBERUS,
	WEAPON::AGNI_RUDRA,
	WEAPON::NEVAN,
	WEAPON::BEOWULF_DANTE,
};

const char* meleeWeaponNamesVergil[] = {
	"Yamato",
	"Beowulf",
	"Force Edge",
};

constexpr uint8 meleeWeaponsVergil[] = {
	WEAPON::YAMATO_VERGIL,
	WEAPON::BEOWULF_VERGIL,
	WEAPON::YAMATO_FORCE_EDGE,
};

const char* rangedWeaponNamesDante[] = {
	"Ebony & Ivory",
	"Shotgun",
	"Artemis",
	"Spiral",
	"Kalina Ann",
};

constexpr uint8 rangedWeaponsDante[] = {
	WEAPON::EBONY_IVORY,
	WEAPON::SHOTGUN,
	WEAPON::ARTEMIS,
	WEAPON::SPIRAL,
	WEAPON::KALINA_ANN,
};

const char* costumeNamesDante[] = {
	"DMC3",
	"DMC3 Coatless",
	"DMC3 Torn",
	"DMC1",
	"DMC1 Coatless",
	"Sparda",
	"Super Dante",
	"Super DMC1 Dante",
};

const char* costumeNamesVergil[] = {
	"DMC3",
	"DMC3 Coatless",
	"Super Vergil",
	"Corrupted Vergil",
	"Super Corrupted Vergil",
};

const char* costumeNamesLady[] = {
	"DMC3",
	"Ridersuit",
};

const char* weaponSwitchTypeNames[] = {
	"Linear",
	"Arbitrary",
};

const char* stickNames[] = {
	"Right Stick",
	"Left Stick",
};

const char* rightStickCenterCamNames[] = {
	"Off",
	"To Nearest Side",
	"On",
};

uint8 rightStickCenterCamMap[] = {
	0,
	1,
	2,
};

const char* cameraShakeNames[] = {
	"Off",
	"Only in Single Player Cam",
	"Always On",
};

uint8 cameraShakeMap[] = {
	0,
	1,
	2,
};

const char* multiplayerCameraNames[] = {
	"Splitscreen",
	"Shared Camera",
	"Single Player Camera",
};

const char* multiplayerCameraPopUpTexts[] = {
	"Switched to Splitscreen Camera",
	"Switched to Shared Camera",
	"Switched to Single Player Camera",
};

const char* styleSwitchTypeNames[] = {
	"Crimson",
	"DMC3 Switch",
};

uint8 styleSwitchTypeMap[] = {
	0,
	1,
};

const char* styleRankNames[] = {
	"None",
	"Dope",
	"Crazy",
	"Blast",
	"Alright",
	"Sweet",
	"Showtime",
	"Stylish",
};

const char* missionNames[] = {
	"Movie",
	"Mission 1",
	"Mission 2",
	"Mission 3",
	"Mission 4",
	"Mission 5",
	"Mission 6",
	"Mission 7",
	"Mission 8",
	"Mission 9",
	"Mission 10",
	"Mission 11",
	"Mission 12",
	"Mission 13",
	"Mission 14",
	"Mission 15",
	"Mission 16",
	"Mission 17",
	"Mission 18",
	"Mission 19",
	"Mission 20",
	"Bloody Palace",
};

const char* modeNames[] = {
	"Easy",
	"Normal",
	"Hard",
	"Very Hard",
	"Dante Must Die",
	"Heaven or Hell",
};

constexpr uint32 modes[] = {
	DIFFICULTY_MODE::EASY,
	DIFFICULTY_MODE::NORMAL,
	DIFFICULTY_MODE::HARD,
	DIFFICULTY_MODE::VERY_HARD,
	DIFFICULTY_MODE::DANTE_MUST_DIE,
	DIFFICULTY_MODE::HEAVEN_OR_HELL,
};

const char* floorNames[] = {
	"Floor 1",
	"Floor 2",
	"Floor 3",
	"Floor 4",
	"Floor 5",
	"Floor 6",
	"Floor 7",
	"Floor 8",
	"Floor 9",
	"Floor 10",
	"Cerberus",
	"Gigapede",
	"Agni & Rudra",
	"Nevan",
	"Beowulf",
	"Geryon",
	"Doppelganger",
	"Leviathan",
	"Damned Chessmen",
	"Vergil 1",
	"Vergil 2",
	"Vergil 3",
	"Lady",
	"Arkham",
	"Jester 1",
	"Jester 2",
	"Jester 3",
};

const char* sceneNames[] = {
	"SCENE::BOOT",
	"SCENE::INTRO",
	"SCENE::MAIN",
	"SCENE::MISSION_SELECT",
	"SCENE::LOAD",
	"SCENE::GAME",
	"SCENE::CUTSCENE",
	"SCENE::MISSION_START",
	"SCENE::MISSION_RESULT",
	"SCENE::GAME_OVER",
};

const char* eventNames[] = {
	"EVENT::INIT",
	"EVENT::MAIN",
	"EVENT::TELEPORT",
	"EVENT::PAUSE",
	"EVENT::STATUS",
	"EVENT::OPTIONS",
	"EVENT::DEATH",
	"EVENT::ITEM",
	"EVENT::MESSAGE",
	"EVENT::CUSTOMIZE",
	"EVENT::SAVE",
	"EVENT::DELETE",
	"EVENT::END",
};

const char* trackFilenames[] = {
	"Battle_00.ogg",
	"Battle_01.ogg",
	"Battle_01b.ogg",
	"Battle_02.ogg",
	"Battle_03.ogg",
	"Battle_04.ogg",
	"Battle_05.ogg",
	"Battle_06.ogg",
	"Battle_07.ogg",
	"Battle_08.ogg",
	"Battle_0a.ogg",
	"Boss_01.ogg",
	"Boss_01b.ogg",
	"Boss_02.ogg",
	"Boss_02b.ogg",
	"Boss_03.ogg",
	"Boss_03b.ogg",
	"Boss_04.ogg",
	"Boss_04b.ogg",
	"Boss_05.ogg",
	"Boss_05b.ogg",
	"Boss_06.ogg",
	"Boss_06b.ogg",
	"Boss_07.ogg",
	"Boss_08.ogg",
	"Boss_08b.ogg",
	"Boss_09.ogg",
	"Continue.ogg",
	"dummy.ogg",
	"Hine_01.ogg",
	"Hine_02.ogg",
	"Jester.ogg",
	"Jikushinzou.ogg",
	"Kaze_01.ogg",
	"Kaze_02.ogg",
	"Kaze_03.ogg",
	"Kaze_04.ogg",
	"Kaze_05.ogg",
	"Kaze_06.ogg",
	"Lady.ogg",
	"m01_c00.ogg",
	"m01_v00.ogg",
	"m01_v01.ogg",
	"m01_v02.ogg",
	"m01_v03.ogg",
	"m01_v04.ogg",
	"m01_v05.ogg",
	"m01_v06.ogg",
	"m01_v07.ogg",
	"m01_v08.ogg",
	"m01_v09.ogg",
	"m02_c01.ogg",
	"m02_s00.ogg",
	"m03_b00.ogg",
	"m03_b01.ogg",
	"m03_c00.ogg",
	"m03_s00.ogg",
	"m03_s01.ogg",
	"m04_c00.ogg",
	"m04_s00.ogg",
	"m05_b00.ogg",
	"m05_c00.ogg",
	"m05_s00.ogg",
	"m06_c00.ogg",
	"m07_b00.ogg",
	"m07_s00.ogg",
	"m08_c00.ogg",
	"m09_b00.ogg",
	"m09_b01.ogg",
	"m09_c00.ogg",
	"m10_c00.ogg",
	"m10_s00.ogg",
	"m11_b00.ogg",
	"m11_b01.ogg",
	"m11_c00.ogg",
	"m11_s00.ogg",
	"m12_b00.ogg",
	"m12_b01.ogg",
	"m12_b02.ogg",
	"m12_c00.ogg",
	"m12_s00.ogg",
	"m13_b00.ogg",
	"m13_s00.ogg",
	"m14_s01.ogg",
	"m15_c00.ogg",
	"m15_s00.ogg",
	"m16_b00.ogg",
	"m16_c00.ogg",
	"m16_s00.ogg",
	"m17_b00.ogg",
	"m17_c00.ogg",
	"m17_s00.ogg",
	"m18_c00.ogg",
	"m18_s00.ogg",
	"m19_b00.ogg",
	"m19_b01.ogg",
	"m19_s00.ogg",
	"m20_b00.ogg",
	"m20_c00.ogg",
	"m20_s00.ogg",
	"m99_c00.ogg",
	"m99_c01.ogg",
	"m99_c03.ogg",
	"Maguma.ogg",
	"Mizu_01.ogg",
	"Mizu_02.ogg",
	"M_clear.ogg",
	"m_demo_02_001.ogg",
	"m_demo_04_004.ogg",
	"m_demo_04_004v.ogg",
	"m_demo_04_014.ogg",
	"m_demo_06_007.ogg",
	"m_demo_06_011.ogg",
	"m_demo_06_012.ogg",
	"m_demo_09_003.ogg",
	"m_demo_09_003v.ogg",
	"m_demo_10_002.ogg",
	"m_demo_10_002v.ogg",
	"m_demo_10_004.ogg",
	"m_demo_10_005.ogg",
	"m_demo_12_004.ogg",
	"m_demo_12_005.ogg",
	"m_demo_15_001.ogg",
	"m_demo_15_001v.ogg",
	"m_demo_19_001.ogg",
	"m_demo_19_016.ogg",
	"M_start.ogg",
	"M_start2.ogg",
	"Nausica.ogg",
	"Option.ogg",
	"Result.ogg",
	"Room_01.ogg",
	"Sm_clear.ogg",
	"Sm_failure.ogg",
	"Staffroll.ogg",
	"Stage_01.ogg",
	"Stage_02.ogg",
	"Stage_02b.ogg",
	"Stage_03.ogg",
	"Stage_04.ogg",
	"Stage_04b.ogg",
	"Stage_05.ogg",
	"Stage_05b.ogg",
	"Stage_06.ogg",
	"Stage_07.ogg",
	"Stage_08.ogg",
	"Stage_09.ogg",
	"Torocco.ogg",
	"T_boss.ogg",
	"T_bossb.ogg",
	"Versil_01.ogg",
	"Versil_02.ogg",
	"Versil_03.ogg",
	"ZZZ.ogg",
};

const char* trackNames[] = {
	"Battle_00",
	"Battle_01",
	"Battle_01b",
	"Battle_02",
	"Battle_03",
	"Battle_04",
	"Battle_05",
	"Battle_06",
	"Battle_07",
	"Battle_08",
	"Battle_0a",
	"Boss_01",
	"Boss_01b",
	"Boss_02",
	"Boss_02b",
	"Boss_03",
	"Boss_03b",
	"Boss_04",
	"Boss_04b",
	"Boss_05",
	"Boss_05b",
	"Boss_06",
	"Boss_06b",
	"Boss_07",
	"Boss_08",
	"Boss_08b",
	"Boss_09",
	"Continue",
	"dummy",
	"Hine_01",
	"Hine_02",
	"Jester",
	"Jikushinzou",
	"Kaze_01",
	"Kaze_02",
	"Kaze_03",
	"Kaze_04",
	"Kaze_05",
	"Kaze_06",
	"Lady",
	"m01_c00",
	"m01_v00",
	"m01_v01",
	"m01_v02",
	"m01_v03",
	"m01_v04",
	"m01_v05",
	"m01_v06",
	"m01_v07",
	"m01_v08",
	"m01_v09",
	"m02_c01",
	"m02_s00",
	"m03_b00",
	"m03_b01",
	"m03_c00",
	"m03_s00",
	"m03_s01",
	"m04_c00",
	"m04_s00",
	"m05_b00",
	"m05_c00",
	"m05_s00",
	"m06_c00",
	"m07_b00",
	"m07_s00",
	"m08_c00",
	"m09_b00",
	"m09_b01",
	"m09_c00",
	"m10_c00",
	"m10_s00",
	"m11_b00",
	"m11_b01",
	"m11_c00",
	"m11_s00",
	"m12_b00",
	"m12_b01",
	"m12_b02",
	"m12_c00",
	"m12_s00",
	"m13_b00",
	"m13_s00",
	"m14_s01",
	"m15_c00",
	"m15_s00",
	"m16_b00",
	"m16_c00",
	"m16_s00",
	"m17_b00",
	"m17_c00",
	"m17_s00",
	"m18_c00",
	"m18_s00",
	"m19_b00",
	"m19_b01",
	"m19_s00",
	"m20_b00",
	"m20_c00",
	"m20_s00",
	"m99_c00",
	"m99_c01",
	"m99_c03",
	"Maguma",
	"Mizu_01",
	"Mizu_02",
	"M_clear",
	"m_demo_02_001",
	"m_demo_04_004",
	"m_demo_04_004v",
	"m_demo_04_014",
	"m_demo_06_007",
	"m_demo_06_011",
	"m_demo_06_012",
	"m_demo_09_003",
	"m_demo_09_003v",
	"m_demo_10_002",
	"m_demo_10_002v",
	"m_demo_10_004",
	"m_demo_10_005",
	"m_demo_12_004",
	"m_demo_12_005",
	"m_demo_15_001",
	"m_demo_15_001v",
	"m_demo_19_001",
	"m_demo_19_016",
	"M_start",
	"M_start2",
	"Nausica",
	"Option",
	"Result",
	"Room_01",
	"Sm_clear",
	"Sm_failure",
	"Staffroll",
	"Stage_01",
	"Stage_02",
	"Stage_02b",
	"Stage_03",
	"Stage_04",
	"Stage_04b",
	"Stage_05",
	"Stage_05b",
	"Stage_06",
	"Stage_07",
	"Stage_08",
	"Stage_09",
	"Torocco",
	"T_boss",
	"T_bossb",
	"Versil_01",
	"Versil_02",
	"Versil_03",
	"ZZZ",
};

std::vector<std::string> SwordFormationShortcutNames = {
	"Off",
	"On",
	"Inverted",
};

std::vector<std::string> ConsecutiveDirectionalMovesNames = {
	"Off",
	"Alternating",
	"Full",
};

std::vector<std::string> weaponWheelThemeNames = {
	"Crimson HUD 2.0",
	"Crimson",
	"Crimson Early Beta",
	"DMC3 Switch",
};

const char* hudElementScaleStateNames[] = {
	"Small",
	"Big",
};

constexpr uint8 hudElementScaleStateMap[2] = {
	HUDELEMENTSCALESTATE::SMALL,
	HUDELEMENTSCALESTATE::BIG,
};

const char* hudScaleNames[] = {
	"Default",
	"Smaller",
};

constexpr uint8 hudScaleMap[2] = {
	HUDSCALE::DEFAULT,
	HUDSCALE::SMALLER,
};

const char* hudAnchoringNames[] = {
	"16:9 Centered",
	"Screen Corners",
};

constexpr uint8 hudAnchoringMap[2] = {
	HUDANCHORING::CENTERED_16_9,
	HUDANCHORING::SCREEN_CORNERS,
};

const char* hudElementShowStateNames[] = {
	"Off",
	"Only in Multiplayer",
	"Always",
};

constexpr uint8 hudElementShowStateMap[3] = {
	HUDELEMENTSHOWSTATE::OFF,
	HUDELEMENTSHOWSTATE::ONLY_IN_MP,
	HUDELEMENTSHOWSTATE::ALWAYS,
};

const char* splitscreenWheelsNames[] = {
	"Normal (Fades Out)",
	"Persistent",
};

constexpr uint8 splitscreenWheelsMap[2] = {
	SPLITSCREENWHEELS::NORMAL,
	SPLITSCREENWHEELS::PERSISTENT,
};

const char* stylesDisplayStateNames[] = {
	"Off",
	"With Broken Glass",
	"No Broken Glass",
};

constexpr uint8 stylesDisplayStateMap[3] = {
	STYLESDISPLAY::OFF,
	STYLESDISPLAY::WITH_BROKEN_GLASS,
	STYLESDISPLAY::NO_BROKEN_GLASS,
};

const char* stylesDisplayHUD2StateNames[] = {
	"Off",
	"On",
};

constexpr uint8 stylesDisplayHUD2StateMap[2] = {
	STYLESDISPLAY::OFF,
	STYLESDISPLAY::WITH_BROKEN_GLASS,
};

const char* styleNamesTextureSetNames[] = {
	"Crimson",
	"DMC3 Switch",
};

constexpr uint8 styleNamesTextureSetMap[2] = {
	STYLENAMESSET::CRIMSON,
	STYLENAMESSET::DMC3_SWITCH,
};

const char* missionTimerDisplayStateNames[] = {
	"Off",
	"Only in BP",
	"Always",
};

constexpr uint8 missionTimerDisplayStateMap[3] = {
	MISSIONTIMERDISPLAY::OFF,
	MISSIONTIMERDISPLAY::ONLY_IN_BP,
	MISSIONTIMERDISPLAY::ALWAYS,
};

const char* stunDisplacementNumericHudModeNames[] = {
	"Off",
	"World Space",
	"Static",
};

constexpr int stunDisplacementNumericHudModeMap[3] = {
	0,
	1,
	2,
};

const char* ldkModeNames[] = {
	"Off",
	"LDK",
	"Super LDK",
	"Super LDK + Bosses",
};

constexpr uint8 ldkModes[] = {
	LDKMODE::OFF,
	LDKMODE::LDK,
	LDKMODE::SUPER_LDK,
	LDKMODE::SUPER_LDK_BOSSES,
};

const char* enemyDTModeNames[] = {
	"Default",
	"Instant Enemy DT",
	"No Enemy DT",
};

constexpr uint8 enemyDTModes[] = {
	ENEMYDTMODE::DEFAULT,
	ENEMYDTMODE::INSTANT_DT,
	ENEMYDTMODE::NO_ENEMY_DT,
};

const char* forceDifficultyNames[] = {
	"Off",
	"Easy",
	"Normal",
	"Hard",
	"Very Hard",
	"Dante Must Die",
	"Heaven or Hell",
};

constexpr uint32 forceDifficultyModes[] = {
	DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF,
	DIFFICULTY_MODE::EASY,
	DIFFICULTY_MODE::NORMAL,
	DIFFICULTY_MODE::HARD,
	DIFFICULTY_MODE::VERY_HARD,
	DIFFICULTY_MODE::DANTE_MUST_DIE,
	DIFFICULTY_MODE::HEAVEN_OR_HELL,
};

constexpr uint8 delayedComboSFXMap[] = {
	DELAYEDCOMBOSFX::TYPE_A,
	DELAYEDCOMBOSFX::TYPE_B,
};

const char* delayedComboSFXNames[] = {
	"Type A",
	"Type B",
};


static_assert(countof(trackFilenames) == countof(trackNames));

#pragma endregion

float GetFadeToBlackProgress(float targetTotal = 60.0f) {
	auto transitionAmount = *reinterpret_cast<float*>(appBaseAddr + 0x5CFAA4);
	auto transitionTotal = *reinterpret_cast<float*>(appBaseAddr + 0x5CFAA8);
	if (transitionTotal != targetTotal)
		return 0.0f;
	auto percentage = (transitionAmount / transitionTotal);
	percentage = (std::max)(0.0f, percentage);
	percentage = (std::min)(1.0f, percentage);
	return percentage;
}
ImVec4 LerpFadeToBlack(ImVec4 color, float target) {
	return ImLerp(color, ImVec4(0, 0, 0, color.w), GetFadeToBlackProgress(target)); // default is white
}
ImVec4 LerpFadeToBlack(ImVec4 color) {
	return ImLerp(color, ImVec4(0, 0, 0, color.w), GetFadeToBlackProgress()); // default is white
}

// Follows the game's live screen fade, any length and both directions
float GetScreenFadeBlackness() {
	const auto& fade = *reinterpret_cast<CFadeControl*>(appBaseAddr + 0x5CFA90);
	return (std::min)(1.0f, static_cast<float>(fade.colour >> 24) / 128.0f);
}
ImVec4 LerpScreenFade(ImVec4 color) {
	return ImLerp(color, ImVec4(0, 0, 0, color.w), GetScreenFadeBlackness());
}

// Fed by the CSceneStartMenu_TitleStep_sub_1402431B0 detour, so the overlay only shows on CUIDTitle.
static std::chrono::steady_clock::time_point s_titleStepTime{};
static bool s_titleShown = false;
static bool s_titleLeaving = false;

void GUI_OnTitleStep(void* titleStep) {
	const auto bytes = static_cast<uint8*>(titleStep);
	const uint32 step = *reinterpret_cast<uint32*>(bytes + 0x18);
	const auto title = *reinterpret_cast<uint8**>(bytes + 0x20);
	// step 2 is the title running, CUIDTitle +0x4561 gets set when the demo timeout kicks in
	s_titleStepTime = std::chrono::steady_clock::now();
	s_titleShown = step == 2 && title && title[0x4561] == 0;
}

static bool TitleScreenShown() {
	if (s_titleShown && (std::chrono::steady_clock::now() - s_titleStepTime) < std::chrono::milliseconds(100)) {
		s_titleLeaving = true;
		return true;
	}
	if (!s_titleLeaving) {
		return false;
	}
	// Leaving the title starts the game's fade the same frame, so hold on until it reaches black
	const auto& fade = *reinterpret_cast<CFadeControl*>(appBaseAddr + 0x5CFA90);
	if (!fade.done && (fade.targetColour >> 24) > (fade.colour >> 24)) {
		return true;
	}
	s_titleLeaving = false;
	return false;
}

void PauseWhenGUIOpened() {
	if (activeCrimsonConfig.GUI.pauseWhenOpened) {
		if (g_show) {
			CrimsonPatches::PauseGameTime(true);
			auto pool_C90E10 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
			if (!pool_C90E10 || !pool_C90E10[5]) {
				return;
			}
			auto& cSceneGameMain = *reinterpret_cast<CSceneGameMain*>(pool_C90E10[5]);
			if (cSceneGameMain.event == EVENT::MAIN) {
				g_inGUIPause = true;
			}
		} else {
			CrimsonPatches::PauseGameTime(false);
			g_inGUIPause = false;
		}
	} else {
		CrimsonPatches::PauseGameTime(false);
		g_inGUIPause = false;
	}
}

std::unique_ptr<WW::WeaponWheel> meleeWeaponWheel[PLAYER_COUNT];
std::unique_ptr<WW::WeaponWheel> rangedWeaponWheel[PLAYER_COUNT];
std::unique_ptr<WW::WeaponWheel>  meleeWorldSpaceWeaponWheel[PLAYER_COUNT];
std::unique_ptr<WW::WeaponWheel>  rangedWorldSpaceWeaponWheel[PLAYER_COUNT];
bool multiplayerWheelsLoaded = false;

// On screen wheels (not the world space ones): splitscreen has its own setting, the other layouts use "Wheel Always Show".
bool ScreenWheelsAlwaysShow() {
	const auto& config = activeCrimsonConfig.WeaponWheel;
	if (CrimsonSplitscreen::Enabled()) {
		return config.splitscreenWheels == SPLITSCREENWHEELS::PERSISTENT;
	}
	return (config.alwaysShow == HUDELEMENTSHOWSTATE::ONLY_IN_MP && activeConfig.Actor.playerCount > 1) ||
		config.alwaysShow == HUDELEMENTSHOWSTATE::ALWAYS;
}

#pragma endregion

#pragma region Weapon Wheel Controllers

void UpdateMeleeWeaponIDs(PlayerActorData& actorData, std::vector<WW::WeaponIDs>(&currentWeapons)[CHARACTER_COUNT], size_t charIdx) {
	auto playerIndex = actorData.newPlayerIndex;
	auto playerData = GetPlayerData(playerIndex);
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	for (size_t i = 0; i < currentWeapons[charIdx].size(); i++) {
		auto& characterData = playerData.characterData[charIdx][ENTITY::MAIN];

		if (characterData.character == CHARACTER::DANTE) {
			switch (characterData.meleeWeapons[i]) {

			case WEAPON::REBELLION:
				if (!characterData.sparda) {
					if (sessionData.unlockDevilTrigger)
						currentWeapons[charIdx][i] = WW::WeaponIDs::RebellionAwakened;
					else
						currentWeapons[charIdx][i] = WW::WeaponIDs::RebellionDormant;
				}
				else {
					currentWeapons[charIdx][i] = WW::WeaponIDs::ForceEdge;
				}

				break;

			case WEAPON::CERBERUS:
				currentWeapons[charIdx][i] = WW::WeaponIDs::Cerberus;
				break;

			case WEAPON::BEOWULF_DANTE:
				currentWeapons[charIdx][i] = WW::WeaponIDs::Beowulf;
				break;

			case WEAPON::AGNI_RUDRA:
				currentWeapons[charIdx][i] = WW::WeaponIDs::AgniRudra;
				break;

			case WEAPON::NEVAN:
				currentWeapons[charIdx][i] = WW::WeaponIDs::Nevan;
				break;
			}
		}
		else if (characterData.character == CHARACTER::VERGIL) {
			switch (characterData.meleeWeapons[i]) {

			case WEAPON::YAMATO_VERGIL:
				currentWeapons[charIdx][i] = WW::WeaponIDs::Yamato;
				break;

			case WEAPON::BEOWULF_VERGIL:
				currentWeapons[charIdx][i] = WW::WeaponIDs::Beowulf;
				break;

			case WEAPON::YAMATO_FORCE_EDGE:
				currentWeapons[charIdx][i] = WW::WeaponIDs::ForceEdgeYamato;
				break;

			}
		}
	}
}

void UpdateRangedWeaponIDs(PlayerActorData& actorData, std::vector<WW::WeaponIDs>(&currentWeapons)[CHARACTER_COUNT], size_t charIdx) {
	auto playerIndex = actorData.newPlayerIndex;
	auto playerData = GetPlayerData(playerIndex);

	for (size_t i = 0; i < currentWeapons[charIdx].size(); i++) {
		auto& characterData = playerData.characterData[charIdx][ENTITY::MAIN];

		if (characterData.character == CHARACTER::DANTE) {
			switch (characterData.rangedWeapons[i]) {

			case WEAPON::EBONY_IVORY:
				currentWeapons[charIdx][i] = WW::WeaponIDs::EbonyIvory;
				break;

			case WEAPON::SHOTGUN:
				currentWeapons[charIdx][i] = WW::WeaponIDs::Shotgun;
				break;

			case WEAPON::ARTEMIS:
				currentWeapons[charIdx][i] = WW::WeaponIDs::Artemis;
				break;

			case WEAPON::SPIRAL:
				currentWeapons[charIdx][i] = WW::WeaponIDs::Spiral;
				break;

			case WEAPON::KALINA_ANN:
				currentWeapons[charIdx][i] = WW::WeaponIDs::KalinaAnn;
				break;
			}
		}
	}
}

static WW::WheelThemes ResolveWeaponWheelTheme(const std::string& theme, WW::WheelThemes charTheme) {
	if (theme == "Crimson") {
		return charTheme;
	}
	if (theme == "Crimson Early Beta") {
		return charTheme == WW::WheelThemes::Dante ? WW::WheelThemes::BetaDante : WW::WheelThemes::BetaVergil;
	}
	if (theme == "Crimson HUD 2.0") {
		return charTheme == WW::WheelThemes::Dante ? WW::WheelThemes::Hud2Dante : WW::WheelThemes::Hud2Vergil;
	}
	return WW::WheelThemes::Neutral;
}

struct WeaponWheelState {
	int oldWeaponIndex = -1;
	int oldCharIndex = -1;
	WW::WheelThemes charTheme = WW::WheelThemes::Neutral;
	std::string oldTheme = activeCrimsonConfig.WeaponWheel.theme;
	std::vector<WW::WeaponIDs> currentWeapons[CHARACTER_COUNT];
	std::array<std::array<uint8_t, 5>, CHARACTER_COUNT> oldCharWeapons;
	std::array<uint8_t, CHARACTER_COUNT> oldPlayerDataChars;
	std::array<uint8_t, CHARACTER_COUNT> oldCharCostumes;
	bool oldUnlockedDevilTrigger = false;
	bool initializedOld = false;
	uint32 loadoutSwapSerial = 0;
	double startTime = ImGui::GetTime();
};

bool WeaponWheelController(PlayerActorData& actorData, IDXGISwapChain* pSwapChain, std::unique_ptr<WW::WeaponWheel>& pWeaponWheel, 
	const char* windowName, bool cornerPositioning, ImVec2 windowPos, ImVec2 wheelSize, float basePairSeparationX,
	bool alwaysShow, bool isMelee, WeaponWheelState& state,
	float deltaTimeGameSpeed, float deltaTime, bool worldSpace = false) {

	if (!InGame()) {
		return false;
	}
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	auto playerIndex = actorData.newPlayerIndex;
	auto playerData = GetPlayerData(playerIndex);
	auto& characterData = GetCharacterData(actorData);

	auto& gamepad = GetGamepad(actorData.newGamepad);

	if (InCutscene() || InCredits() || !activeConfig.Actor.enable || g_inGameCutscene ||
		!((characterData.character == CHARACTER::DANTE) || (characterData.character == CHARACTER::VERGIL))) {
		return false;
	}

	if (!HUD_WeaponWheelEnabled()) {
		if (pWeaponWheel) {
			if (pWeaponWheel->GetAnalogSwitchingMode()) {
				pWeaponWheel->ToggleAnalogSwitchingUI(false, true);
			}
			if (pWeaponWheel->GetAlwaysVisible()) {
				pWeaponWheel->ToggleAlwaysVisible(false);
			}
			pWeaponWheel->UpdateSwitchButtonHeldEnough(false, 500);
		}
		return false;
	}

	auto& charIndex = actorData.newCharacterIndex;
	auto& weaponIndex = isMelee ? characterData.meleeWeaponIndex : characterData.rangedWeaponIndex;
	auto& weaponCount = isMelee ? playerData.characterData[charIndex][ENTITY::MAIN].meleeWeaponCount : playerData.characterData[charIndex][ENTITY::MAIN].rangedWeaponCount;
	auto activeGameSpeed = GetCurrentGameSpeed();

	auto weapons = isMelee ? playerData.characterData[charIndex][ENTITY::MAIN].meleeWeapons : playerData.characterData[charIndex][ENTITY::MAIN].rangedWeapons;

	// Feed old arrays for comparisons. -- only once during runtime.
	if (!state.initializedOld) {
		for (size_t charIdx = 0; charIdx < CHARACTER_COUNT; ++charIdx) {
			for (size_t j = 0; j < 5; ++j) {
				state.oldCharWeapons[charIdx][j] = weapons[j];
			}
			state.oldPlayerDataChars[charIdx] = playerData.characterData[charIdx][0].character;
			state.oldCharCostumes[charIdx] = playerData.characterData[charIdx][0].costume;
		}
		state.oldUnlockedDevilTrigger = false;
		state.loadoutSwapSerial = (playerIndex < PLAYER_COUNT) ? g_loadoutSwapSerial[playerIndex] : 0;
		state.initializedOld = true;
	}

	// Set character theme based on actor's character.
	switch (actorData.character) {
	case CHARACTER::DANTE:
		state.charTheme = WW::WheelThemes::Dante;
		break;
	case CHARACTER::VERGIL:
		state.charTheme = WW::WheelThemes::Vergil;
		break;
	default:
		state.charTheme = WW::WheelThemes::Neutral;
		break;
	}

	// Create and feed current arrays for comparisons.
	std::array<std::array<uint8_t, 5>, CHARACTER_COUNT> currentCharWeapons;
	std::array<uint8, 3> currentPlayerDataChars;
	std::array<uint8, 3> currentCharCostumes;
	for (size_t charIdx = 0; charIdx < CHARACTER_COUNT; ++charIdx) {
		for (size_t j = 0; j < 5; ++j) {
			currentCharWeapons[charIdx][j] = weapons[j];
		}
		currentPlayerDataChars[charIdx] = playerData.characterData[charIdx][0].character;
		currentCharCostumes[charIdx] = playerData.characterData[charIdx][0].costume;
	}

	if (!g_allActorsSpawned) {
		return false;
	}

	// Vergil has no guns, an empty wheel has nothing to draw or animate.
	if (weaponCount == 0 || (!isMelee && characterData.character == CHARACTER::VERGIL)) {
		return false;
	}

	// Reload the Wheel if Character Settings/Loadouts have changed to update all weapon sprites.
	if (state.currentWeapons[charIndex].size() != weaponCount
		|| state.oldCharWeapons[charIndex] != currentCharWeapons[charIndex]
		|| state.oldUnlockedDevilTrigger != sessionData.unlockDevilTrigger
			|| state.oldPlayerDataChars[charIndex] != currentPlayerDataChars[charIndex]
			|| state.oldCharCostumes[charIndex] != currentCharCostumes[charIndex]) {

		state.currentWeapons[charIndex].resize(weaponCount);

		if (isMelee) {
			UpdateMeleeWeaponIDs(actorData, state.currentWeapons, charIndex);
		} else {
			UpdateRangedWeaponIDs(actorData, state.currentWeapons, charIndex);
		}

		state.oldCharWeapons[charIndex] = currentCharWeapons[charIndex];
		state.oldPlayerDataChars[charIndex] = currentPlayerDataChars[charIndex];
		state.oldCharCostumes[charIndex] = currentCharCostumes[charIndex];

		if (pWeaponWheel)
			pWeaponWheel->SetWeapons(state.currentWeapons[charIndex]);
	}

	// Instancing the Wheel class.
	if (!pWeaponWheel) {
		ID3D11DeviceContext* pDeviceContext = nullptr;

		ID3D11Device* pD3D11Device = nullptr;

		pSwapChain->GetDevice(IID_PPV_ARGS(&pD3D11Device));

		pD3D11Device->GetImmediateContext(&pDeviceContext);

		auto initialTheme = ResolveWeaponWheelTheme(activeCrimsonConfig.WeaponWheel.theme, state.charTheme);

		pWeaponWheel = std::make_unique<WW::WeaponWheel>(pD3D11Device, pDeviceContext, wheelSize.x, wheelSize.y,
			state.currentWeapons[charIndex], initialTheme);

		if (pWeaponWheel) {
			pWeaponWheel->ToggleAlwaysVisible(alwaysShow);
			pWeaponWheel->ToggleAnalogSwitchingUI(false);
		}

		state.oldWeaponIndex = weaponIndex;
	}

	if (!pWeaponWheel) {
		return false;
	}

	// The wheel is built up front; follow the UI size if the window or resolution changed since.
	pWeaponWheel->MatchTargetSize((UINT)(g_uiSize.y * 0.45f), (UINT)(g_uiSize.y * 0.45f));
	pWeaponWheel->SetLinearMode(activeCrimsonConfig.WeaponWheel.linear, state.charTheme == WW::WheelThemes::Vergil, !isMelee);

	// Switching Characters
	if (state.oldWeaponIndex != (int)weaponIndex || state.oldCharIndex != (int)charIndex) {// If changed set it
		if (isMelee) {
			UpdateMeleeWeaponIDs(actorData, state.currentWeapons, actorData.newCharacterIndex);
		} else {
			UpdateRangedWeaponIDs(actorData, state.currentWeapons, actorData.newCharacterIndex);
		}

		auto newTheme = ResolveWeaponWheelTheme(activeCrimsonConfig.WeaponWheel.theme, state.charTheme);
		pWeaponWheel->SetWheelTheme(newTheme);
		pWeaponWheel->SetWeapons(state.currentWeapons[charIndex]);
		pWeaponWheel->SetActiveSlot((int)weaponIndex);
	}

	// Switching Themes
	if (state.oldTheme != activeCrimsonConfig.WeaponWheel.theme) {
		auto switchTheme = ResolveWeaponWheelTheme(activeCrimsonConfig.WeaponWheel.theme, state.charTheme);
		pWeaponWheel->SetWheelTheme(switchTheme);
		pWeaponWheel->SetWeapons(state.currentWeapons[charIndex]);
		pWeaponWheel->SetActiveSlot((int)weaponIndex);
	}

	state.oldTheme = activeCrimsonConfig.WeaponWheel.theme;
	state.oldWeaponIndex = (int)weaponIndex;
	state.oldCharIndex = (int)charIndex;
	state.oldUnlockedDevilTrigger = sessionData.unlockDevilTrigger;

	// Loadout hotswap, follow the weapon the swap selected.
	if (playerIndex < PLAYER_COUNT && state.loadoutSwapSerial != g_loadoutSwapSerial[playerIndex]) {
		state.loadoutSwapSerial = g_loadoutSwapSerial[playerIndex];
		pWeaponWheel->SetActiveSlot((int)weaponIndex);
	}

	// Draw the wheel
	static bool isOpen = true;

	auto analogSwitchingAllowed = playerIndex < PLAYER_COUNT ? activeCrimsonInput.weaponWheelAnalogSwitching[playerIndex] : true;

	const ImVec2 windowSize(g_uiSize.x, g_uiSize.y);
	ImVec2 cornerPos = isMelee ? windowSize - wheelSize : ImVec2(0, windowSize.y - wheelSize.y);
	const float cornerInset = cornerPositioning ? HUD_EdgeInset(g_uiSize.x, g_uiSize.y) : 0.0f;
	if (cornerPositioning)
		cornerPos.x += isMelee ? -cornerInset : cornerInset;
	const float pairSeparationX = cornerPositioning
		? windowSize.x - wheelSize.x - 2.0f * cornerInset
		: basePairSeparationX;
	const float stripSizeMultiplier = cornerPositioning && !worldSpace && activeCrimsonConfig.WeaponWheel.scale == HUDELEMENTSCALESTATE::SMALL
		? WW::GetLinearWheelTuning().smallSizePercent / 100.0f : 1.0f;
	float stripOffsetX = 0.0f;
	if (activeCrimsonConfig.WeaponWheel.linear && wheelSize.x > 0.0f) {
		const bool sharedCamMpScreen = activeConfig.Actor.playerCount > 1 && !CrimsonSplitscreen::Enabled() && !worldSpace;
		const auto& tuning = WW::GetLinearWheelTuning();
		const float spacing = (sharedCamMpScreen ? tuning.sharedCamSpacingPercent : tuning.spacingPercent) / 100.0f;
		const float shiftPx = pairSeparationX * (spacing - 1.0f) * 0.5f * (isMelee ? 1.0f : -1.0f);
		stripOffsetX = shiftPx / wheelSize.x;
	}
	const auto layout = pWeaponWheel->GetDisplayLayout(stripOffsetX, stripSizeMultiplier);
	const ImVec2 displaySize(wheelSize.x * layout.scale, wheelSize.y * layout.scale);
	const ImVec2 basePos = cornerPositioning ? cornerPos : windowPos;
	const ImVec2 displayPos(
		basePos.x + wheelSize.x * (layout.centerOffset.x + (1.0f - layout.scale) * 0.5f),
		basePos.y + wheelSize.y * (layout.centerOffset.y + (1.0f - layout.scale) * 0.5f));
	ImGui::SetNextWindowSize(displaySize);
	ImGui::SetNextWindowPos(displayPos);

	pWeaponWheel->OnUpdate(deltaTimeGameSpeed);

	bool isSwitchingButtonDown = actorData.buttons[1] & GetBinding(isMelee ? BINDING::CHANGE_DEVIL_ARMS : BINDING::CHANGE_GUN);
	if (isMelee && characterData.character == CHARACTER::VERGIL) {
		isSwitchingButtonDown = isSwitchingButtonDown || (actorData.buttons[1] & GetBinding(BINDING::CHANGE_GUN));
	}
	bool isSwitchButtonDown = IsControllerSwitchPressed(actorData, BINDING::SWITCH_BUTTON,
		static_cast<uint16>(actorData.buttons[0] | actorData.buttons[2]), CONTROLLER_SWITCH_HELD_OR_PRESSED);

	bool suppressWheel = isSwitchButtonDown && isSwitchingButtonDown;

	if (suppressWheel) {
		if (pWeaponWheel->GetAnalogSwitchingMode()) {
			pWeaponWheel->ToggleAnalogSwitchingUI(false);
		}
		if (pWeaponWheel->GetAlwaysVisible()) {
			pWeaponWheel->ToggleAlwaysVisible(false);
		}
		isSwitchingButtonDown = false;
	}

	const double holdDelayMs = activeCrimsonConfig.WeaponWheel.linear
		? WW::GetLinearWheelTuning().holdDelayMs
		: 500.0;
	pWeaponWheel->UpdateSwitchButtonHeldEnough(isSwitchingButtonDown, holdDelayMs);

	if (!analogSwitchingAllowed) {
		if (pWeaponWheel->GetAnalogSwitchingMode()) {
			pWeaponWheel->ToggleAnalogSwitchingUI(false);
		}
	} else {
		bool leftStick = (playerIndex < PLAYER_COUNT) && (activeCrimsonInput.weaponWheelStick[playerIndex] == LEFT_STICK);
		auto radius = (leftStick) ? gamepad.leftStickRadius : gamepad.rightStickRadius;
		bool stickUsed = radius > RIGHT_STICK_DEADZONE;

		if (!pWeaponWheel->GetAnalogSwitchingMode()) {
			if (isSwitchingButtonDown && pWeaponWheel->GetSwitchButtonHeldEnough()) {
				pWeaponWheel->ToggleAnalogSwitchingUI(true);
			}

			if ((isSwitchingButtonDown && stickUsed)) {
				pWeaponWheel->ToggleAnalogSwitchingUI(true, true);
			}
		} else {
			if (!isSwitchingButtonDown) {
				pWeaponWheel->ToggleAnalogSwitchingUI(false);
			}
		}
	}
	
	// Kept visible by the setting or while the switch button is held; otherwise it fades out.
	const bool keepVisible = alwaysShow || isSwitchingButtonDown;
	if (pWeaponWheel->GetAlwaysVisible() != keepVisible) {
		pWeaponWheel->ToggleAlwaysVisible(keepVisible);
	}

	state.startTime = ImGui::GetTime();

	pWeaponWheel->OnDraw(stripOffsetX, stripSizeMultiplier);

	if (suppressWheel) {
		return false;
	}

	if (ImGui::Begin(windowName, &isOpen, ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoBackground)) {
		ImGui::Image(pWeaponWheel->GetSRV(), displaySize);

		ImGui::End();
		return true;
	} 
	
	return false;
}

// Builds any wheel the current settings can show, so wheels never spawn the first time they're needed. All of them draw
// with the one shared texture array, so this only costs their render targets and buffers.
static void PreloadWeaponWheels(IDXGISwapChain* pSwapChain) {
	size_t players = (size_t)activeConfig.Actor.playerCount;

	if (players < 1)
		players = 1;
	if (players > PLAYER_COUNT)
		players = PLAYER_COUNT;

	const bool worldSpace = activeCrimsonConfig.WeaponWheel.worldSpaceWheels != HUDELEMENTSHOWSTATE::OFF;

	bool ready = true;
	for (size_t player = 0; player < players; player++) {
		ready = ready && meleeWeaponWheel[player] && rangedWeaponWheel[player];

		if (worldSpace)
			ready = ready && meleeWorldSpaceWeaponWheel[player] && rangedWorldSpaceWeaponWheel[player];
	}
	if (ready)
		return;

	// Same size the controllers create wheels with before any multiplayer layout settles.
	const UINT size = (UINT)(g_uiSize.y * 0.45f);

	if (!size)
		return;

	ID3D11Device* pD3D11Device = nullptr;

	if (FAILED(pSwapChain->GetDevice(IID_PPV_ARGS(&pD3D11Device))) || !pD3D11Device)
		return;

	ID3D11DeviceContext* pD3D11DeviceContext = nullptr;
	pD3D11Device->GetImmediateContext(&pD3D11DeviceContext);

	if (pD3D11DeviceContext) {
		const std::vector<WW::WeaponIDs> noWeapons;

		auto create = [&](std::unique_ptr<WW::WeaponWheel>& wheel) {
			if (!wheel)
				wheel = std::make_unique<WW::WeaponWheel>(pD3D11Device, pD3D11DeviceContext, size, size,
					noWeapons, WW::WheelThemes::Neutral);
		};

		for (size_t player = 0; player < players; player++) {
			create(meleeWeaponWheel[player]);
			create(rangedWeaponWheel[player]);

			if (worldSpace) {
				create(meleeWorldSpaceWeaponWheel[player]);
				create(rangedWorldSpaceWeaponWheel[player]);
			}
		}

		pD3D11DeviceContext->Release();
	}

	pD3D11Device->Release();
}

// The sprite atlases and HUD 2.0 objects are built here, while the game is still in the menus, instead of when a stage
// first draws them.
static void PreloadSpriteTextures(IDXGISwapChain* pSwapChain) {
	static bool done = false;

	if (done)
		return;

	ID3D11Device* pD3D11Device = nullptr;

	if (FAILED(pSwapChain->GetDevice(IID_PPV_ARGS(&pD3D11Device))) || !pD3D11Device)
		return;

	WW::WeaponWheel::PreloadTextures(pD3D11Device);

	if (CrimsonFiles::IsCrimsonHUD2(activeCrimsonConfig.HudOptions.selectedHUD)) {
		ID3D11DeviceContext* pD3D11DeviceContext = nullptr;
		pD3D11Device->GetImmediateContext(&pD3D11DeviceContext);

		CrimsonHUD::PreloadHUD2Textures(pD3D11Device, pD3D11DeviceContext);

		if (pD3D11DeviceContext)
			pD3D11DeviceContext->Release();
	}

	pD3D11Device->Release();
	done = true;
}

void WeaponWheels1PController(IDXGISwapChain* pSwapChain) {
	static WeaponWheelState stateMelee;
	static WeaponWheelState stateRanged;
	static bool initialized = false;

	auto pool_1431 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_1431 || !pool_1431[3]) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_1431[3]);
	auto playerIndex = actorData.newPlayerIndex;
	auto& playerScreenPosition = crimsonPlayer[playerIndex].playerScreenPosition;
	auto distanceClamped = crimsonPlayer[playerIndex].cameraPlayerDistanceClamped;

	const float deltaTimeMs = g_deltaTime * 1000.0f;

	auto& scale = activeCrimsonConfig.WeaponWheel.scale;
	ImVec2 normalPos = ImVec2(g_uiSize.x - g_uiSize.y * 0.45f, g_uiSize.y - g_uiSize.y * 0.45f);
	ImVec2 normalSize = initialized ? scale == HUDELEMENTSCALESTATE::BIG ? ImVec2(g_uiSize.y * 0.45f, g_uiSize.y * 0.45f) :
		ImVec2(g_uiSize.y * 0.35f, g_uiSize.y * 0.35f) :
		ImVec2(g_uiSize.y * 0.45f, g_uiSize.y * 0.45f);

	// Splitscreen / multiplayer layouts (HUD.cpp) have their own placement and one size; only single player uses the scale option.
	float meleeX = 0.0f, meleeY = 0.0f, rangedX = 0.0f, rangedY = 0.0f, wheelSizePx = 0.0f, ignoredSize = 0.0f;
	const bool force1P = activeCrimsonConfig.WeaponWheel.force1PMultiplayerPosScale;
	const bool inMultiplayer = HUD_WheelPlacement(0, true, force1P, g_uiSize.x, g_uiSize.y, meleeX, meleeY, wheelSizePx)
		&& HUD_WheelPlacement(0, false, force1P, g_uiSize.x, g_uiSize.y, rangedX, rangedY, ignoredSize);

	ImVec2 multiplayerPosMelee = ImVec2(meleeX, meleeY);
	ImVec2 multiplayerPosRanged = ImVec2(rangedX, rangedY);
	ImVec2 multiplayerSize = initialized ? ImVec2(wheelSizePx, wheelSizePx) : normalSize;
	const float pairSeparationX = inMultiplayer ? meleeX - rangedX : 0.0f;
	// We need to initialize with the bigger size first to avoid the wheel from displaying on a lower quality if the user changes the setting at runtime. -- Berth

	// Adjusts size dynamically based on the distance between Camera and Player

	bool alwaysShow = ScreenWheelsAlwaysShow();

	if (WeaponWheelController(actorData, pSwapChain, meleeWeaponWheel[0], "MeleeWheel1P",
		!inMultiplayer,
		inMultiplayer ? multiplayerPosMelee : normalPos, inMultiplayer ? multiplayerSize : normalSize,
		pairSeparationX,
		alwaysShow, true, stateMelee, deltaTimeMs, deltaTimeMs)) {

		initialized = true;
	}

	WeaponWheelController(actorData, pSwapChain, rangedWeaponWheel[0], "RangedWheel1P",
		!inMultiplayer,
		inMultiplayer ? multiplayerPosRanged : normalPos, inMultiplayer ? multiplayerSize : normalSize,
		pairSeparationX,
		alwaysShow, false, stateRanged, deltaTimeMs, deltaTimeMs);
}

void WeaponWheelsMultiplayerController(IDXGISwapChain* pSwapChain) {
	static WeaponWheelState stateMelee[PLAYER_COUNT];
	static bool initializedMelee[PLAYER_COUNT] = { false };

	static WeaponWheelState stateRanged[PLAYER_COUNT];
	static bool initializedRanged[PLAYER_COUNT] = { false };

	float deltaTime = ImGui::GetIO().DeltaTime;
	const float deltaTimeMs = g_deltaTime * 1000.0f;

	for (uint8 playerIndex = 1; playerIndex < activeConfig.Actor.playerCount; ++playerIndex) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& characterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
		auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);

		if (!newActorData.baseAddr) {
			return;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

		auto& playerScreenPosition = crimsonPlayer[playerIndex].playerScreenPosition;
		auto distanceClamped = crimsonPlayer[playerIndex].cameraPlayerDistanceClamped;
		auto activeGameSpeed = GetCurrentGameSpeed();

		ImVec2 normalSize = ImVec2(g_uiSize.y * 0.45f, g_uiSize.y * 0.45f);

		// Splitscreen: bottom corners of the player's view; otherwise the per player positions of the Multiplayer HUD window.
		float meleeX = 0.0f, meleeY = 0.0f, rangedX = 0.0f, rangedY = 0.0f, wheelSizePx = 0.0f, ignoredSize = 0.0f;
		if (!HUD_WheelPlacement(playerIndex, true, false, g_uiSize.x, g_uiSize.y, meleeX, meleeY, wheelSizePx) ||
			!HUD_WheelPlacement(playerIndex, false, false, g_uiSize.x, g_uiSize.y, rangedX, rangedY, ignoredSize)) {
			continue;
		}

		ImVec2 baseMultiplayerSize = ImVec2(wheelSizePx, wheelSizePx);
		ImVec2 multiplayerSize = initializedMelee[playerIndex] ? baseMultiplayerSize : normalSize;

		auto& meleeWheel = meleeWeaponWheel[playerIndex];
		auto& rangedWheel = rangedWeaponWheel[playerIndex];

		ImVec2 multiplayerPosMelee = ImVec2(meleeX, meleeY);
		ImVec2 multiplayerPosRanged = ImVec2(rangedX, rangedY);
		const float pairSeparationX = meleeX - rangedX;

		std::string meleeWheelName = "MeleeWheel " + std::to_string(playerIndex + 1);
		std::string rangedWheelName = "RangedWheel " + std::to_string(playerIndex + 1);

		bool alwaysShow = ScreenWheelsAlwaysShow();

		if (WeaponWheelController(actorData, pSwapChain, meleeWheel, meleeWheelName.c_str(),
			false,
			multiplayerPosMelee, multiplayerSize,
			pairSeparationX,
			alwaysShow, true, stateMelee[playerIndex], deltaTimeMs, deltaTimeMs)) {

			initializedMelee[playerIndex] = true;
		}

		WeaponWheelController(actorData, pSwapChain, rangedWheel, rangedWheelName.c_str(),
			false,
			multiplayerPosRanged, multiplayerSize,
			pairSeparationX,
			alwaysShow, false, stateRanged[playerIndex], deltaTimeMs, deltaTimeMs);
	}

	multiplayerWheelsLoaded = true; 
}

void WorldSpaceWeaponWheels1PController(IDXGISwapChain* pSwapChain) {
	static WeaponWheelState stateMelee;
	static bool initialized = false;

	static WeaponWheelState stateRanged;

	if (!multiplayerWheelsLoaded) return;
	if (activeCrimsonConfig.WeaponWheel.worldSpaceWheels == HUDELEMENTSHOWSTATE::OFF ||
		(activeCrimsonConfig.WeaponWheel.worldSpaceWheels == HUDELEMENTSHOWSTATE::ONLY_IN_MP
			&& activeConfig.Actor.playerCount <= 1)) return;

	const float deltaTimeMs = g_deltaTime * 1000.0f;

	auto pool_1431 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_1431 || !pool_1431[3]) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_1431[3]);

	auto& playerScreenPosition = crimsonPlayer[0].playerScreenPosition;
	auto distanceClamped = crimsonPlayer[0].cameraPlayerDistanceClamped;

	ImVec2 normalSize = ImVec2(g_uiSize.y * 0.45f, g_uiSize.y * 0.45f);
	ImVec2 baseMultiplayerSize = ImVec2(g_uiSize.y * 0.17f, g_uiSize.y * 0.17f);
	ImVec2 sizeDistance = { (baseMultiplayerSize.x * (1.0f / ((float)distanceClamped / 20))),
							(baseMultiplayerSize.y * (1.0f / ((float)distanceClamped / 20))) };
	ImVec2 multiplayerSize = initialized ? sizeDistance : normalSize;
	ImVec2 worldSpaceMultiplayerPos = ImVec2(playerScreenPosition.x - (sizeDistance.x / 2.0f), playerScreenPosition.y - (sizeDistance.y * CrimsonMultiplayerBars::GetWorldSpaceWheelHeight()));

	auto& meleeWheel = meleeWorldSpaceWeaponWheel[0];
	auto& rangedWheel = rangedWorldSpaceWeaponWheel[0];

	//const float baseSpacing = 170.0f;
	const float baseSpacing = 400.0f;
	float scaleFactor = multiplayerSize.x / normalSize.x;
	float scaleFactorY = ImGui::GetIO().DisplaySize.y / 1080;
	float adjustedSpacing = baseSpacing * scaleFactorY * scaleFactor;

	ImVec2 meleeWheelPos = ImVec2(worldSpaceMultiplayerPos.x + adjustedSpacing, worldSpaceMultiplayerPos.y);
	ImVec2 rangedWheelPos = ImVec2(worldSpaceMultiplayerPos.x - adjustedSpacing, worldSpaceMultiplayerPos.y);
	const float pairSeparationX = meleeWheelPos.x - rangedWheelPos.x;

	std::string meleeWheelName = "MeleeWheelWorldSpace " + std::to_string(0);
	std::string rangedWheelName = "RangedWheelWorldSpace " + std::to_string(0);

	bool alwaysShow = (activeCrimsonConfig.WeaponWheel.worldSpaceAlwaysShow == HUDELEMENTSHOWSTATE::ONLY_IN_MP 
		&& activeConfig.Actor.playerCount > 1) || activeCrimsonConfig.WeaponWheel.worldSpaceAlwaysShow == HUDELEMENTSHOWSTATE::ALWAYS ? true : false;

	if (WeaponWheelController(actorData, pSwapChain, meleeWheel, meleeWheelName.c_str(),
		false,
		meleeWheelPos, multiplayerSize,
		pairSeparationX,
		alwaysShow, true,
		stateMelee, deltaTimeMs, deltaTimeMs, true)) {
		initialized = true;
	}

	WeaponWheelController(actorData, pSwapChain, rangedWheel, rangedWheelName.c_str(),
		false,
		rangedWheelPos, multiplayerSize,
		pairSeparationX,
		alwaysShow, false,
		stateRanged, deltaTimeMs, deltaTimeMs, true);

}

void WorldSpaceWeaponWheelsController(IDXGISwapChain* pSwapChain) {
	static WeaponWheelState stateMelee[PLAYER_COUNT];
	static bool initializedMelee[PLAYER_COUNT] = { false };

	static WeaponWheelState stateRanged[PLAYER_COUNT];
	static bool initializedRanged[PLAYER_COUNT] = { false };

	if (!multiplayerWheelsLoaded) return;
	if (activeCrimsonConfig.WeaponWheel.worldSpaceWheels == HUDELEMENTSHOWSTATE::OFF ||
		(activeCrimsonConfig.WeaponWheel.worldSpaceWheels == HUDELEMENTSHOWSTATE::ONLY_IN_MP
			&& activeConfig.Actor.playerCount <= 1)) return;

	const float deltaTimeMs = g_deltaTime * 1000.0f;

	for (int playerIndex = 1; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
		auto& playerData = GetPlayerData((uint8)playerIndex);
		auto& characterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
		auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);

		if (!newActorData.baseAddr) {
			return;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

		auto& playerScreenPosition = crimsonPlayer[playerIndex].playerScreenPosition;
		auto distanceClamped = crimsonPlayer[playerIndex].cameraPlayerDistanceClamped;

		ImVec2 normalSize = ImVec2(g_uiSize.y * 0.45f, g_uiSize.y * 0.45f);
		ImVec2 baseMultiplayerSize = ImVec2(g_uiSize.y * 0.17f, g_uiSize.y * 0.17f);
		ImVec2 sizeDistance = { (baseMultiplayerSize.x * (1.0f / ((float)distanceClamped / 20))),
								(baseMultiplayerSize.y * (1.0f / ((float)distanceClamped / 20))) };
		ImVec2 multiplayerSize = initializedMelee[playerIndex] ? sizeDistance : normalSize;
		ImVec2 worldSpaceMultiplayerPos = ImVec2(playerScreenPosition.x - (sizeDistance.x / 2.0f), playerScreenPosition.y - (sizeDistance.y * CrimsonMultiplayerBars::GetWorldSpaceWheelHeight()));

		auto& meleeWheel = meleeWorldSpaceWeaponWheel[playerIndex];
		auto& rangedWheel = rangedWorldSpaceWeaponWheel[playerIndex];

		//const float baseSpacing = 170.0f;
		const float baseSpacing = 400.0f;
		float scaleFactor = multiplayerSize.x / normalSize.x;
		float scaleFactorY = ImGui::GetIO().DisplaySize.y / 1080;
		float adjustedSpacing = baseSpacing * scaleFactorY * scaleFactor;

		ImVec2 meleeWheelPos = ImVec2(worldSpaceMultiplayerPos.x + adjustedSpacing, worldSpaceMultiplayerPos.y);
		ImVec2 rangedWheelPos = ImVec2(worldSpaceMultiplayerPos.x - adjustedSpacing, worldSpaceMultiplayerPos.y);
		const float pairSeparationX = meleeWheelPos.x - rangedWheelPos.x;

		std::string meleeWheelName = "MeleeWheelWorldSpace " + std::to_string(playerIndex + 1);
		std::string rangedWheelName = "RangedWheelWorldSpace " + std::to_string(playerIndex + 1);

		bool alwaysShow = (activeCrimsonConfig.WeaponWheel.worldSpaceAlwaysShow == HUDELEMENTSHOWSTATE::ONLY_IN_MP
			&& activeConfig.Actor.playerCount > 1) || activeCrimsonConfig.WeaponWheel.worldSpaceAlwaysShow == HUDELEMENTSHOWSTATE::ALWAYS ? true : false;

		if (WeaponWheelController(actorData, pSwapChain, meleeWheel, meleeWheelName.c_str(),
			false,
			meleeWheelPos, multiplayerSize,
			pairSeparationX,
			alwaysShow, true,
			stateMelee[playerIndex], deltaTimeMs, deltaTimeMs, true)) {
			initializedMelee[playerIndex] = true;
		}
	
		WeaponWheelController(actorData, pSwapChain, rangedWheel, rangedWheelName.c_str(),
			false,
			rangedWheelPos, multiplayerSize,
			pairSeparationX,
			alwaysShow, false,
			stateRanged[playerIndex], deltaTimeMs, deltaTimeMs, true);
	}
}


#pragma endregion

#pragma region Actor

uint8 Actor_buttonIndices[PLAYER_COUNT] = {};

uint8 Actor_collisionGroupIndices[PLAYER_COUNT] = {};

uint8 Actor_newCharacterIndices[PLAYER_COUNT][CHARACTER_COUNT][ENTITY_COUNT] = {};

uint8 Actor_styleButtonIndices[PLAYER_COUNT][CHARACTER_COUNT][ENTITY_COUNT][STYLE_COUNT] = {};
uint8 Actor_styleIndices[PLAYER_COUNT][CHARACTER_COUNT][ENTITY_COUNT][STYLE_COUNT][2] = {};

uint8 Actor_meleeWeaponIndices[PLAYER_COUNT][CHARACTER_COUNT][ENTITY_COUNT][MELEE_WEAPON_COUNT] = {};
uint8 Actor_rangedWeaponIndices[PLAYER_COUNT][CHARACTER_COUNT][ENTITY_COUNT][RANGED_WEAPON_COUNT] = {};

uint8 Actor_removeBusyFlagButtonIndices[PLAYER_COUNT][4] = {};


void Actor_UpdateIndices() {
	old_for_all(uint8, playerIndex, PLAYER_COUNT) {
		auto& activePlayerData = GetActivePlayerData(playerIndex);
		auto& queuedPlayerData = GetQueuedPlayerData(playerIndex);


		UpdateMapIndex(collisionGroups, Actor_collisionGroupIndices[playerIndex], queuedPlayerData.collisionGroup);

		byte16 switchBinding = GetBinding(BINDING::SWITCH_BUTTON);
		UpdateMapIndex(buttons, Actor_buttonIndices[playerIndex], switchBinding);
 
		old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
			old_for_all(uint8, entityIndex, ENTITY_COUNT) {
				auto& activeCharacterData = GetActiveCharacterData(playerIndex, characterIndex, entityIndex);
				auto& queuedCharacterData = GetQueuedCharacterData(playerIndex, characterIndex, entityIndex);


				UpdateMapIndex(
					ddmkCharactersMap, Actor_newCharacterIndices[playerIndex][characterIndex][entityIndex], queuedCharacterData.character);


				old_for_all(uint8, styleIndex, STYLE_COUNT) {
					UpdateMapIndex(buttons, Actor_styleButtonIndices[playerIndex][characterIndex][entityIndex][styleIndex],
						queuedCharacterData.styleButtons[styleIndex]);

					switch (queuedCharacterData.character) {
					case CHARACTER::DANTE:
					{
						UpdateMapIndex(stylesDante, Actor_styleIndices[playerIndex][characterIndex][entityIndex][styleIndex][0],
							queuedCharacterData.styles[styleIndex][0]);
						UpdateMapIndex(stylesDante, Actor_styleIndices[playerIndex][characterIndex][entityIndex][styleIndex][1],
							queuedCharacterData.styles[styleIndex][1]);

						break;
					}
					case CHARACTER::VERGIL:
					{
						UpdateMapIndex(stylesVergil, Actor_styleIndices[playerIndex][characterIndex][entityIndex][styleIndex][0],
							queuedCharacterData.styles[styleIndex][0]);
						UpdateMapIndex(stylesVergil, Actor_styleIndices[playerIndex][characterIndex][entityIndex][styleIndex][1],
							queuedCharacterData.styles[styleIndex][1]);

						break;
					}
					}
				}

				if (queuedCharacterData.character != CHARACTER::DANTE) {
					continue;
				}

				old_for_all(uint8, meleeWeaponIndex, MELEE_WEAPON_COUNT_DANTE) {
					UpdateMapIndex(meleeWeaponsDante, Actor_meleeWeaponIndices[playerIndex][characterIndex][entityIndex][meleeWeaponIndex],
						queuedCharacterData.meleeWeapons[meleeWeaponIndex]);
				}

				old_for_all(uint8, rangedWeaponIndex, RANGED_WEAPON_COUNT_DANTE) {
					UpdateMapIndex(rangedWeaponsDante,
						Actor_rangedWeaponIndices[playerIndex][characterIndex][entityIndex][rangedWeaponIndex],
						queuedCharacterData.rangedWeapons[rangedWeaponIndex]);
				}
			}
		}


		old_for_all(uint8, buttonIndex, 4) {
			UpdateMapIndex(
				buttons, Actor_removeBusyFlagButtonIndices[playerIndex][buttonIndex], activePlayerData.removeBusyFlagButtons[buttonIndex]);
		}
	}
}

void BackgroundPlayerText(uint8 playerIndex) {
	const char* playerIndexNames[PLAYER_COUNT] = { "1P", "2P", "3P", "4P" };
	std::string playerBackgroundText = std::string(playerIndexNames[playerIndex]) + " - " + activeCrimsonConfig.PlayerProperties.playerName[playerIndex];
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	ImRect wndRect = window->Rect();
	const ImVec2 tabBtnSize = { scaledFontSize * 9.38f, scaledFontSize * 2.4f };

	ImVec2 pos{ wndRect.Min.x + scaledFontSize * 0.1f,
							wndRect.Min.y + (2.8f * tabBtnSize.y)/*Header Space*/ + scaledFontSize * 1.3f };


	window->DrawList->AddText(UI::g_ImGuiFont_Benguiat256, scaledFontSize * 4.6f, pos,
		UI::SwapColorEndianness(0xFFFFFF10), playerBackgroundText.c_str());
}

void BackgroundSPMPText(const char* SPMPText) {
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	ImRect wndRect = window->Rect();
	const ImVec2 tabBtnSize = { scaledFontSize * 9.38f, scaledFontSize * 2.4f };

	ImVec2 pos{ wndRect.Min.x + scaledFontSize * 0.1f,
							wndRect.Min.y + (6.9f * tabBtnSize.y)/*Header Space*/ + scaledFontSize * 1.3f };


	window->DrawList->AddText(UI::g_ImGuiFont_Benguiat256, scaledFontSize * 4.6f, pos,
		UI::SwapColorEndianness(0xFFFFFF10), SPMPText);

}

void CheckDanteUnlockedWeapons(CharacterData& queuedCharacterData, CharacterData& activeCharacterData) {
	auto lastMaxMeleeWeaponCount = 5;//queuedCrimsonConfig.CachedSettings.lastMaxMeleeWeaponCount[playerIndex][characterIndex];
	auto lastMaxRangedWeaponCount = 5;//queuedCrimsonConfig.CachedSettings.lastMaxRangedWeaponCount[playerIndex][characterIndex];

	if (queuedCharacterData.character == CHARACTER::DANTE) {
		if (lastMaxMeleeWeaponCount > weaponProgression.rangedWeaponIds.size()) {
			lastMaxMeleeWeaponCount = weaponProgression.rangedWeaponIds.size();
			queuedCharacterData.meleeWeaponCount = lastMaxMeleeWeaponCount;
			activeCharacterData.meleeWeaponCount = lastMaxMeleeWeaponCount;
		}

		if (lastMaxRangedWeaponCount > weaponProgression.rangedWeaponIds.size()) {
			lastMaxRangedWeaponCount = weaponProgression.rangedWeaponIds.size();
			queuedCharacterData.rangedWeaponCount = lastMaxRangedWeaponCount;
			activeCharacterData.rangedWeaponCount = lastMaxRangedWeaponCount;
		}

		for (uint8 slotEquipped = 0; slotEquipped < 5; slotEquipped++) {
			auto& weaponId = queuedCharacterData.meleeWeapons[slotEquipped];

			// Check if weaponId exists in weaponProgression.meleeWeaponIds
			bool found = false;
			for (const auto& validId : weaponProgression.meleeWeaponIds) {
				if (weaponId == validId) {
					found = true;
					break;
				}
			}

			// If not found, replace with the natural ID for this slot
			if (!found) {
				weaponId = weaponProgression.meleeWeaponNaturalIds[slotEquipped];
			}
		}


		for (uint8 slotEquipped = 0; slotEquipped < 5; slotEquipped++) {
			auto& weaponId = queuedCharacterData.rangedWeapons[slotEquipped];
			// Check if weaponId exists in weaponProgression.rangedWeaponIds
			bool found = false;
			for (const auto& validId : weaponProgression.rangedWeaponIds) {
				if (weaponId == validId) {
					found = true;
					break;
				}
			}
			// If not found, replace with the natural ID for this slot
			if (!found) {
				weaponId = weaponProgression.rangedWeaponNaturalIds[slotEquipped];
			}
		}
	}
	else if (queuedCharacterData.character == CHARACTER::VERGIL) {
		for (uint8 slotEquipped = 0; slotEquipped < 5; slotEquipped++) {
			auto& weaponId = queuedCharacterData.meleeWeapons[slotEquipped];

			// Check if weaponId exists in weaponProgression.meleeWeaponNaturalIdsVergil
			// since all Vergil's melee weapons are natural IDs aka unlocked already
			bool found = false;
			for (const auto& validId : weaponProgression.meleeWeaponNaturalIdsVergil) {
				if (weaponId == validId) {
					found = true;
					break;
				}
			}

			// If not found, replace with the natural ID for this slot
			if (!found) {
				weaponId = weaponProgression.meleeWeaponNaturalIds[slotEquipped];
			}
		}
	}
}

/// <summary>
/// Responsible for applying default character data when updating character select combo box.
/// </summary>
/// <param name="activeCharacterData"></param>
/// <param name="queuedCharacterData"></param>
/// <param name="queuedCharacterDataClone">doppelganger</param>
void OnChangeCharacterData(CharacterData& activeCharacterData, CharacterData& queuedCharacterData, CharacterData& queuedCharacterDataClone) {
	ApplyDefaultCharacterData(queuedCharacterData, queuedCharacterData.character);

	if (queuedCharacterData.character == CHARACTER::DANTE || queuedCharacterData.character == CHARACTER::VERGIL) {
		queuedCharacterDataClone.character = queuedCharacterData.character;
		ApplyDefaultCharacterData(queuedCharacterDataClone, queuedCharacterDataClone.character);
	}

	CheckDanteUnlockedWeapons(queuedCharacterData, activeCharacterData);

	Actor_UpdateIndices();
};


/// <summary>
/// Draws combo box + slider for updating queued loadout. This is menu only
/// </summary>
/// <typeparam name="mapItemCount">max # of weapons determined by array</typeparam>
/// <param name="queuedWeaponCount">pass QueuedCharacterData.XXXWeaponCount</param>
/// <param name="maxWeapons"># weapons unlocked</param>
/// <param name="weaponIds">ids of weapons unlocked</param>
/// <param name="queuedWeapons">pass QueuedCharacterData.XXXWeapons</param>
/// <param name="cloneWeapons">pass QueuedDoppelCharacterData.XXXWeapons</param>
template <uint8_t mapItemCount>
void QueuedLoadoutUpdate(
	uint8& queuedWeaponCount,
	uint8& cloneWeaponCount,
	uint8 maxWeapons,
	std::vector<uint8> weaponIds,
	uint8(&queuedWeapons)[mapItemCount],
	uint8(&cloneWeapons)[mapItemCount]) {
	std::vector<std::string> weaponNames;
	for (uint8 id : weaponIds) {
		weaponNames.push_back(CrimsonUtil::GetWeaponNameById(id));
	}
	
	GUI_Slider<uint8>("", queuedWeaponCount, 1, maxWeapons);
	cloneWeaponCount = queuedWeaponCount;
	old_for_all(uint8, weaponIndex, maxWeapons) {
		bool condition = (weaponIndex >= queuedWeaponCount);

		GUI_PushDisable(condition);

		// Check if the queuedCharacter matches the activeCharacter for realTime WeaponSwitching
		UI::ComboMapVector("", weaponNames, weaponIds,
			queuedWeapons[weaponIndex]);

		// Doppelganger will now have same weapons equipped as Dante - Mia.
		cloneWeapons[weaponIndex] = queuedWeapons[weaponIndex];

		GUI_PopDisable(condition);
	}
}

//Same pickers without a live side, for the extra loadouts in the profile editor.
template <uint8_t mapItemCount>
void QueuedLoadoutUpdate(uint8& queuedWeaponCount, uint8 maxWeapons, std::vector<uint8> weaponIds, uint8(&queuedWeapons)[mapItemCount]) {
	uint8 unusedCloneWeaponCount = 0;
	uint8 unusedCloneWeapons[mapItemCount] = {};

	QueuedLoadoutUpdate(queuedWeaponCount, unusedCloneWeaponCount, maxWeapons, weaponIds, queuedWeapons, unusedCloneWeapons);
}

/// <summary>
/// Draws Combo Box + Slider for updating weapon loadouts. Used to update the characters loadout mid-mission.
/// </summary>
/// <typeparam name="mapItemCount">max # of weapons determined by array</typeparam>
/// <param name="activeWeaponCount">pass ActiveCharacterData.XXXWeaponCount</param>
/// <param name="queuedWeaponCount">pass QueuedCharacterData.XXXWeaponCount</param>
/// <param name="maxWeapons"># weapons unlocked</param>
/// <param name="weaponIds">ids of weapons unlocked</param>
/// <param name="activeWeapons">pass ActiveCharacterData.XXXWeapons</param>
/// <param name="queuedWeapons">pass QueuedCharacterData.XXXWeapons</param>
/// <param name="cloneWeapons">pass QueuedDoppelCharacterData.XXXWeapons</param>
/// <returns>returns -1 if no weapons updated, or the index of the updated weapon. </returns>
template <uint8_t mapItemCount>
int LiveLoadoutUpdate(uint8& activeWeaponCount,
	uint8& queuedWeaponCount, 
	uint8& cloneWeaponCount,
	uint8& activeCloneWeaponCount,
	uint8 maxWeapons, 
	std::vector<uint8> weaponIds, 
	uint8(&activeWeapons)[mapItemCount],
	uint8(&queuedWeapons)[mapItemCount],
	uint8(&cloneWeapons)[mapItemCount],
	uint8(&activeCloneWeapons)[mapItemCount]) {

	int newactorweaponindex = -1;
	
	std::vector<std::string> weaponNames;
	for (uint8 id : weaponIds) {
		weaponNames.push_back(CrimsonUtil::GetWeaponNameById(id));
	}

	GUI_Slider2<uint8>("", activeWeaponCount, queuedWeaponCount, 1, maxWeapons);
	cloneWeaponCount = queuedWeaponCount;
	activeCloneWeaponCount = activeWeaponCount;


	old_for_all(uint8, weaponIndex, maxWeapons) {
		bool condition = (weaponIndex >= queuedWeaponCount);

		GUI_PushDisable(condition);

		// Check if the queuedCharacter matches the activeCharacter for realTime WeaponSwitching

		if (UI::ComboMapVector2("", weaponNames, weaponIds,
			activeWeapons[weaponIndex], queuedWeapons[weaponIndex])) {
			newactorweaponindex = queuedWeapons[weaponIndex];
		}
		

		// Doppelganger will now have same weapons equipped as Dante - Mia.
		cloneWeapons[weaponIndex] = queuedWeapons[weaponIndex];

		// In-mission Doppelganger reads the active data.
		activeCloneWeapons[weaponIndex] = activeWeapons[weaponIndex];

		GUI_PopDisable(condition);
	}
	return newactorweaponindex;
}


void LiveLoadoutGUI(uint8 playerIndex, uint8 characterIndex, bool isProgression) {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowWidth = 40.0f * queuedConfig.globalScale;
	auto& newActorData = GetNewActorData(playerIndex, GetPlayerData(playerIndex).activeCharacterIndex, ENTITY::MAIN);
	CharacterData& activeCharacterData = GetActiveCharacterData(playerIndex, characterIndex, 0);
	CharacterData& activeCharacterDataClone = isProgression ? GetActiveCharacterData(playerIndex, characterIndex, 1) : ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][1];
	CharacterData& queuedCharacterData = isProgression ? GetQueuedCharacterData(playerIndex, characterIndex, 0) : ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][0];
	CharacterData& queuedCharacterDataClone = isProgression ? GetQueuedCharacterData(playerIndex, characterIndex, 1) : ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][1];
	uint8 maxMeleeDante = isProgression ? weaponProgression.devilArmsUnlockedQtt + 1 : MELEE_WEAPON_COUNT_DANTE;
	uint8 maxRangedDante = isProgression ? weaponProgression.gunsUnlockedQtt + 1 : RANGED_WEAPON_COUNT_DANTE;
	std::vector<uint8> meleeProgressDante = isProgression ? weaponProgression.meleeWeaponIds : weaponProgression.meleeWeaponNaturalIds;
	std::vector<uint8> rangedProgressDante = isProgression ? weaponProgression.rangedWeaponIds : weaponProgression.rangedWeaponNaturalIds;
	if (ImGui::BeginTable("WeaponLoadout", 2)) {

		ImGui::TableNextRow(0, rowWidth);
		//auto& profile = (g_scene == SCENE::GAME || g_scene == SCENE::MISSION_START) ? ExpConfig::missionProfileData[playerIndex] : ExpConfig::sessionProfileData[playerIndex];
		if (queuedCharacterData.character == CHARACTER::DANTE) {

			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.0f]);
			ImGui::Text("RANGED");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth);

			int weaponIndex = LiveLoadoutUpdate(activeCharacterData.rangedWeaponCount,
				queuedCharacterData.rangedWeaponCount,
				queuedCharacterDataClone.rangedWeaponCount,
				activeCharacterDataClone.rangedWeaponCount,
				maxRangedDante,
				rangedProgressDante,
				activeCharacterData.rangedWeapons,
				queuedCharacterData.rangedWeapons,
				queuedCharacterDataClone.rangedWeapons,
				activeCharacterDataClone.rangedWeapons);
			if (weaponIndex >= 0 && newActorData.baseAddr != nullptr) {
				auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
				actorData.rangedWeaponIndex = (uint8)weaponIndex;
			}
			ImGui::PopItemWidth();
		}

		ImGui::TableNextColumn();

		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.0f]);
		ImGui::Text("MELEE");
		ImGui::PopFont();

		ImGui::PushItemWidth(itemWidth);
		int weaponIndex = -1;
		if (queuedCharacterData.character == CHARACTER::DANTE) {
			weaponIndex = LiveLoadoutUpdate(activeCharacterData.meleeWeaponCount,
				queuedCharacterData.meleeWeaponCount,
				queuedCharacterDataClone.meleeWeaponCount,
				activeCharacterDataClone.meleeWeaponCount,
				maxMeleeDante,
				meleeProgressDante,
				activeCharacterData.meleeWeapons,
				queuedCharacterData.meleeWeapons,
				queuedCharacterDataClone.meleeWeapons,
				activeCharacterDataClone.meleeWeapons);
		}
		else if (queuedCharacterData.character == CHARACTER::VERGIL) {
			weaponIndex = LiveLoadoutUpdate(activeCharacterData.meleeWeaponCount,
				queuedCharacterData.meleeWeaponCount,
				queuedCharacterDataClone.meleeWeaponCount,
				activeCharacterDataClone.meleeWeaponCount,
				MELEE_WEAPON_COUNT_VERGIL,
				weaponProgression.meleeWeaponNaturalIdsVergil,
				activeCharacterData.meleeWeapons,
				queuedCharacterData.meleeWeapons,
				queuedCharacterDataClone.meleeWeapons,
				activeCharacterDataClone.meleeWeapons);

		}
		if (weaponIndex >= 0 && newActorData.baseAddr != nullptr) {
			auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
			actorData.meleeWeaponIndex = (uint8)weaponIndex;
		}
		ImGui::PopItemWidth();
		ImGui::EndTable();
	}
}


void QueuedLoadoutGUI(uint8 playerIndex, uint8 characterIndex,bool isProgression) {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowWidth = 40.0f * queuedConfig.globalScale;
	CharacterData& queuedCharacterData		= isProgression ? GetQueuedCharacterData(playerIndex, characterIndex, 0)	: ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][0];
	CharacterData& queuedCharacterDataClone = isProgression ? GetQueuedCharacterData(playerIndex, characterIndex, 1)	: ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][1];
	uint8 maxMeleeDante						= isProgression ? weaponProgression.devilArmsUnlockedQtt + 1				: MELEE_WEAPON_COUNT_DANTE;
	uint8 maxRangedDante					= isProgression ? weaponProgression.gunsUnlockedQtt + 1						: RANGED_WEAPON_COUNT_DANTE;
	std::vector<uint8> meleeProgressDante	= isProgression ? weaponProgression.meleeWeaponIds	: weaponProgression.meleeWeaponNaturalIds;
	std::vector<uint8> rangedProgressDante	= isProgression ? weaponProgression.rangedWeaponIds : weaponProgression.rangedWeaponNaturalIds;
	if (ImGui::BeginTable("WeaponLoadout", 2)) {

		ImGui::TableNextRow(0, rowWidth);
		//auto& profile = (g_scene == SCENE::GAME || g_scene == SCENE::MISSION_START) ? ExpConfig::missionProfileData[playerIndex] : ExpConfig::sessionProfileData[playerIndex];
		if (queuedCharacterData.character == CHARACTER::DANTE) {

			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.0f]);
			ImGui::Text("RANGED");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth);

			QueuedLoadoutUpdate(queuedCharacterData.rangedWeaponCount,
				queuedCharacterDataClone.rangedWeaponCount,
				maxRangedDante,
				rangedProgressDante,
				queuedCharacterData.rangedWeapons,
				queuedCharacterDataClone.rangedWeapons);
			ImGui::PopItemWidth();
		}

		ImGui::TableNextColumn();

		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.0f]);
		ImGui::Text("MELEE");
		ImGui::PopFont();

		ImGui::PushItemWidth(itemWidth);



		if (queuedCharacterData.character == CHARACTER::DANTE) {
			QueuedLoadoutUpdate(queuedCharacterData.meleeWeaponCount,
				queuedCharacterDataClone.meleeWeaponCount,
				maxMeleeDante,
				meleeProgressDante,
				queuedCharacterData.meleeWeapons,
				queuedCharacterDataClone.meleeWeapons);

		}
		else if (queuedCharacterData.character == CHARACTER::VERGIL) {
			QueuedLoadoutUpdate(queuedCharacterData.meleeWeaponCount,
				queuedCharacterDataClone.meleeWeaponCount,
				MELEE_WEAPON_COUNT_VERGIL,
				weaponProgression.meleeWeaponNaturalIdsVergil,
				queuedCharacterData.meleeWeapons,
				queuedCharacterDataClone.meleeWeapons);
		}
		ImGui::PopItemWidth();
		ImGui::EndTable();
	}
}

void Actor_CharacterTab(uint8 playerIndex, uint8 characterIndex, uint8 entityIndex, uint8 profileIndex, size_t defaultFontSize,bool isArcade) {

	auto& activeCharacterData = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][entityIndex] : GetActiveCharacterData(playerIndex, characterIndex, entityIndex);
	auto& queuedCharacterData = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][entityIndex] : GetQueuedCharacterData(playerIndex, characterIndex, entityIndex);

	auto& activeCharacterDataClone = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][ENTITY::CLONE] : GetActiveCharacterData(playerIndex, characterIndex, 1);
	auto& queuedCharacterDataClone = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][ENTITY::CLONE] : GetQueuedCharacterData(playerIndex, characterIndex, 1);

	auto& mainActiveCharacterData = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][ENTITY::MAIN] : GetActiveCharacterData(playerIndex, characterIndex, ENTITY::MAIN);
	auto& mainQueuedCharacterData = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData().characterData[characterIndex][ENTITY::MAIN] : GetQueuedCharacterData(playerIndex, characterIndex, ENTITY::MAIN);
	
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	auto& playerData = GetPlayerData(playerIndex);
	auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);

	ImU32 checkmarkColor = UI::SwapColorEndianness(0xFFFFFFFF);

	if ((entityIndex == ENTITY::CLONE) && (mainQueuedCharacterData.character >= CHARACTER::MAX)) {
		return;
	}

	bool disableDoppelgangerConfig = (entityIndex == ENTITY::CLONE) &&
		(mainQueuedCharacterData.character == CHARACTER::DANTE) &&
		!activeCrimsonGameplay.Gameplay.Dante.advDoppelganger;
	GUI_PushDisable(disableDoppelgangerConfig);

	ImGui::Text("");
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColor);

	{
		const float columnWidth = 0.8f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("CharacterSelection", 1)) {

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
			ImGui::TableSetupColumn("c1", 0, columnWidth);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth);
			ImGui::Text("%s", crimsonProfileNames[ClampProfileIndex(profileIndex)]);
			//Only show character select if not index 0
			if (characterIndex > 0/*profileIndex == PROFILE::CHARSWAP*/){
				//Use this unless legacy characters
				if (!activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters) {
					if (UI::ComboMapValue("CHARACTER", crimsonCharacterNames, crimsonCharacterMap,
						queuedCharacterData.character)) {
						OnChangeCharacterData(activeCharacterData, queuedCharacterData, queuedCharacterDataClone);
					}
				} else {
					//Only show boss characters for P1 (for reasons??)
					if (playerIndex == 0) {
						if (UI::ComboMap("CHARACTER", ddmkCharacterNames, ddmkCharactersMap, Actor_newCharacterIndices[playerIndex][characterIndex][entityIndex],
							queuedCharacterData.character)) {
							OnChangeCharacterData(activeCharacterData, queuedCharacterData, queuedCharacterDataClone);
						}
					} else {
						if (UI::Combo("CHARACTER", ddmkCharacter2PNames, queuedCharacterData.character)) {
							OnChangeCharacterData(activeCharacterData, queuedCharacterData, queuedCharacterDataClone);
						}
					}
				}
			}

			ImGui::PopItemWidth();
			ImGui::PopFont();

			BackgroundPlayerText(playerIndex);


			if ((queuedCharacterData.character == CHARACTER::DANTE) || (queuedCharacterData.character == CHARACTER::VERGIL)) {
				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);

				ImGui::TableNextRow(0, rowWidth);
				ImGui::TableNextColumn();
				ImGui::PushItemWidth(itemWidth);

				// Costume
				{
					bool condition = queuedCharacterData.ignoreCostume || queuedCharacterData.forceFiles;

					GUI_PushDisable(condition);
					switch (queuedCharacterData.character) {
						case CHARACTER::DANTE:
							UI::Combo2("Costume", costumeNamesDante, activeCharacterData.costume, queuedCharacterData.costume);
							break;
						case CHARACTER::VERGIL:
						case CHARACTER::BOB:
						case CHARACTER::BOSS_VERGIL:
							UI::Combo2("Costume", costumeNamesVergil, activeCharacterData.costume, queuedCharacterData.costume);
							break;
						case CHARACTER::LADY:
						case CHARACTER::BOSS_LADY:
							UI::Combo2("Costume", costumeNamesLady, activeCharacterData.costume, queuedCharacterData.costume);
							break;
						default:
							break;
					}
					GUI_PopDisable(condition);


					if (GUI_Checkbox("Use In-Game Setting ", queuedCharacterData.ignoreCostume)) {
						queuedCharacterDataClone.ignoreCostume = queuedCharacterData.ignoreCostume;
					}
					ImGui::SameLine();
				}

				ImGui::SameLine();


				if (GUI_Checkbox("Force Specific Model", queuedCharacterData.forceFiles)) {
					queuedCharacterDataClone.forceFiles = queuedCharacterData.forceFiles;
				}


				if (queuedCharacterData.forceFiles) {

					ImGui::TableNextRow(0, rowWidth);
					ImGui::TableNextColumn();

					if (UI::Combo("Force Model Character", ddmkCharacter2PNames, queuedCharacterData.forceFilesCharacter)) {
						queuedCharacterDataClone.forceFilesCharacter = queuedCharacterData.forceFilesCharacter;
					}

					if (queuedCharacterData.forceFilesCharacter == CHARACTER::DANTE) {
						UI::Combo2("Force Files Costume", costumeNamesDante, activeCharacterData.forceFilesCostume, queuedCharacterData.forceFilesCostume);
					} else if (queuedCharacterData.forceFilesCharacter == CHARACTER::VERGIL)  {
						UI::Combo2("Force Files Costume", costumeNamesVergil, activeCharacterData.forceFilesCostume, queuedCharacterData.forceFilesCostume);
					} else if (queuedCharacterData.forceFilesCharacter == CHARACTER::LADY || queuedCharacterData.forceFilesCharacter == CHARACTER::BOSS_LADY) {
						UI::Combo2("Force Files Costume", costumeNamesLady, activeCharacterData.forceFilesCostume, queuedCharacterData.forceFilesCostume);
					}
				}
				//if we are dante and haven't unlocked doppelganger, we shouldn't show this menu option.
				if (!queuedCharacterData.character == CHARACTER::DANTE || sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER]) {
					const bool danteNeedsAdv = (queuedCharacterData.character == CHARACTER::DANTE) &&
						!activeCrimsonGameplay.Gameplay.Dante.advDoppelganger;
					const bool vergilNeedsMirage = (queuedCharacterData.character == CHARACTER::VERGIL) &&
						!activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger;
					const bool disableCloneCombo = danteNeedsAdv || vergilNeedsMirage;

					GUI_PushDisable(disableCloneCombo);
					const bool cloneChanged = UI::Combo("Doppelganger", ddmkCharacter2PNames, queuedCharacterDataClone.character);
					OptionHelpRecordHover("Doppelganger");
					if (cloneChanged) {
						ApplyDefaultCharacterData(queuedCharacterDataClone, queuedCharacterDataClone.character);

						Actor_UpdateIndices();
					}
					GUI_PopDisable(disableCloneCombo);

					if (disableCloneCombo && OptionHelpHovered()) {
						OptionTooltip("%s", danteNeedsAdv
							? "Disabled because Adv. Doppelganger is off. Vanilla's Doppelganger is always a copy of Dante, "
							  "with his weapons and costume.\nTurn on Adv. Doppelganger in Gameplay Options to configure it."
							: "Disabled because Mirage Trigger is off.\nTurn on Mirage Trigger in Gameplay Options to configure "
							  "Vergil's Doppelganger.");
					}
				}

				ImGui::PopItemWidth();
				ImGui::PopFont();
			}


			ImGui::EndTable();
		}
	}

	ImGui::Text("");

	ImGui::PopStyleColor();

	if (queuedCharacterData.character != CHARACTER::DANTE && queuedCharacterData.character != CHARACTER::VERGIL) {
		GUI_PopDisable(disableDoppelgangerConfig);
		return;
	}

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("WEAPON LOADOUT");
	//GUI_SectionEnd(SectionFlags_NoNewLine);
	ImGui::PopFont();

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
	{

		if (queuedCharacterData.character == activeCharacterData.character && profileIndex == g_playerProfile[playerIndex]) {
			LiveLoadoutGUI(playerIndex, characterIndex, !isArcade);
		}
		else {
			QueuedLoadoutGUI(playerIndex, characterIndex, !isArcade);
		}

		//const float columnWidth = 0.5f * queuedConfig.globalScale;
		//const float rowWidth = 40.0f * queuedConfig.globalScale;

		//if (ImGui::BeginTable("WeaponLoadout", 2)) {

		//	ImGui::TableNextRow(0, rowWidth);
		//	//auto& profile = (g_scene == SCENE::GAME || g_scene == SCENE::MISSION_START) ? ExpConfig::missionProfileData[playerIndex] : ExpConfig::sessionProfileData[playerIndex];
		//	if (queuedCharacterData.character == CHARACTER::DANTE) {

		//		ImGui::TableNextColumn();

		//		ImGui::PushFont(UI::g_ImGuiFont_RussoOne[defaultFontSize * 1.0f]);
		//		ImGui::Text("RANGED");
		//		ImGui::PopFont();


		//		ImGui::PushItemWidth(itemWidth);



		//		if (queuedCharacterData.character == activeCharacterData.character && profileIndex == g_playerProfile[playerIndex]) {
		//			auto weaponIndex = LiveLoadoutUpdate(activeCharacterData.rangedWeaponCount,
		//				queuedCharacterData.rangedWeaponCount,
		//				weaponProgression.gunsUnlockedQtt + 1,
		//				weaponProgression.rangedWeaponIds,
		//				activeCharacterData.rangedWeapons,
		//				queuedCharacterData.rangedWeapons,
		//				queuedCharacterDataClone.rangedWeapons);
		//			if (weaponIndex != -1 && newActorData.baseAddr != nullptr) {
		//				auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		//				actorData.rangedWeaponIndex = weaponIndex;
		//			}
		//		}
		//		else {
		//			QueuedLoadoutUpdate(queuedCharacterData.rangedWeaponCount,
		//				weaponProgression.gunsUnlockedQtt + 1,
		//				weaponProgression.rangedWeaponIds,
		//				queuedCharacterData.rangedWeapons,
		//				queuedCharacterDataClone.rangedWeapons);
		//		}
		//	}

		//	ImGui::TableNextColumn();

		//	ImGui::PushFont(UI::g_ImGuiFont_RussoOne[defaultFontSize * 1.0f]);
		//	ImGui::Text("MELEE");
		//	ImGui::PopFont();

		//	ImGui::PushItemWidth(itemWidth);


		//	if (queuedCharacterData.character == CHARACTER::DANTE) {
		//		if (queuedCharacterData.character == activeCharacterData.character && profileIndex == g_playerProfile[playerIndex]) {
		//			auto weaponIndex = LiveLoadoutUpdate(activeCharacterData.meleeWeaponCount,
		//				queuedCharacterData.meleeWeaponCount,
		//				weaponProgression.devilArmsUnlockedQtt + 1,
		//				weaponProgression.meleeWeaponIds,
		//				activeCharacterData.meleeWeapons,
		//				queuedCharacterData.meleeWeapons,
		//				queuedCharacterDataClone.meleeWeapons);

		//			if (weaponIndex != -1 && newActorData.baseAddr != nullptr) {
		//				auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		//				actorData.meleeWeaponIndex = weaponIndex;
		//			}
		//		}
		//		else {
		//			QueuedLoadoutUpdate(queuedCharacterData.meleeWeaponCount,
		//				weaponProgression.devilArmsUnlockedQtt + 1,
		//				weaponProgression.meleeWeaponIds,
		//				queuedCharacterData.meleeWeapons,
		//				queuedCharacterDataClone.meleeWeapons);
		//		}
		//	} else if (queuedCharacterData.character == CHARACTER::VERGIL) {
		//		auto meleeSlider = [&]() {
		//			if (queuedCharacterData.character == activeCharacterData.character && profileIndex == g_playerProfile[playerIndex]) {
		//				if (GUI_Slider2<uint8>("", queuedCharacterData.meleeWeaponCount,
		//					activeCharacterData.meleeWeaponCount, 1, WEAPON_COUNT_VERGIL)) {
		//					if (!newActorData.baseAddr) return;
		//					auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		//					auto& characterData = GetCharacterData(actorData);
		//				}
		//			} else {
		//				GUI_Slider<uint8>("", queuedCharacterData.meleeWeaponCount, 1, WEAPON_COUNT_VERGIL);
		//			}
		//			};

		//		meleeSlider();

		//		queuedCharacterDataClone.meleeWeaponCount = queuedCharacterData.meleeWeaponCount;


		//		old_for_all(uint8, meleeWeaponIndex, WEAPON_COUNT_VERGIL) {
		//			bool condition = (meleeWeaponIndex >= queuedCharacterData.meleeWeaponCount);

		//			GUI_PushDisable(condition);

		//			// Check if the queuedCharacter matches the activeCharacter for realTime WeaponSwitching
		//			if (queuedCharacterData.character == activeCharacterData.character && profileIndex == g_playerProfile[playerIndex]) {
		//				if (UI::ComboMapValue2("", meleeWeaponNamesVergil, meleeWeaponsVergil,
		//					queuedCharacterData.meleeWeapons[meleeWeaponIndex], activeCharacterData.meleeWeapons[meleeWeaponIndex])) {

		//					if (!newActorData.baseAddr) break;
		//					auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		//					actorData.meleeWeaponIndex = queuedCharacterData.meleeWeapons[meleeWeaponIndex];
		//				}
		//			} else {
		//				UI::ComboMapValue("", meleeWeaponNamesVergil, meleeWeaponsVergil,
		//					queuedCharacterData.meleeWeapons[meleeWeaponIndex]);
		//			}

		//			// Doppelganger will now have same weapons equipped as Dante - Mia.
		//			queuedCharacterDataClone.meleeWeapons[meleeWeaponIndex] = queuedCharacterData.meleeWeapons[meleeWeaponIndex];

		//			GUI_PopDisable(condition);
		//		}
		//	}
		//}
		//	//I think one of these is ranged weapons and we only pop it if we're dante?
		//	if (queuedCharacterData.character == CHARACTER::DANTE) {
		//		ImGui::PopItemWidth();
		//	};
		//	ImGui::PopItemWidth();

		//	ImGui::EndTable();

		}
	GUI_PopDisable(disableDoppelgangerConfig);
	ImGui::PopFont();
}

void Actor_PlayerTab(uint8 playerIndex,uint8 profileIndex, size_t defaultFontSize, bool isArcade) {
	auto& activePlayerData = GetActivePlayerData(playerIndex);
	auto& queuedPlayerData = GetQueuedPlayerData(playerIndex);
	auto& hotswapPlayerData = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex].GetPlayerData() : queuedPlayerData;

	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowWidth = 40.0f * queuedConfig.globalScale;

	ImGui::Text("");

	ImGui::PushItemWidth(itemWidth);
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);

	ImGui::PushItemWidth(itemWidth * 1.2f);
	UI::ComboMapValue("Hotswap Type", hotswapTypeNames, hotswapTypes, hotswapPlayerData.hotswapType);
	OptionHelpRecordHover("Hotswap Type");
	ImGui::PopItemWidth();

	if (OptionHelpHovered()) {
		OptionTooltip("Double Tap D-pad Up (or the Doppel Switch Button, if enabled in Button Configuration) to hotswap.");
	}

	if (hotswapPlayerData.hotswapType == HOTSWAPTYPE::CHARACTER) {
		if (hotswapPlayerData.characterCount < 2 || hotswapPlayerData.characterCount > CHARACTER_COUNT) {
			hotswapPlayerData.characterCount = std::clamp<uint8>(hotswapPlayerData.characterCount, 2, CHARACTER_COUNT);
		}

		GUI_Slider<uint8>("Number of Characters", hotswapPlayerData.characterCount, 2, CHARACTER_COUNT);
	}

	if (hotswapPlayerData.hotswapType == HOTSWAPTYPE::LOADOUT) {
		if (hotswapPlayerData.loadoutCount < 2 || hotswapPlayerData.loadoutCount > LOADOUT_COUNT) {
			hotswapPlayerData.loadoutCount = std::clamp<uint8>(hotswapPlayerData.loadoutCount, 2, LOADOUT_COUNT);
		}

		GUI_Slider<uint8>("Number of Loadouts", hotswapPlayerData.loadoutCount, 2, LOADOUT_COUNT);
	}

	if (queuedConfig.Actor.playerCount > 1) {

		UI::ComboMap("Type (Collision Group)", collisionGroupNames, collisionGroups, Actor_collisionGroupIndices[playerIndex],
			queuedPlayerData.collisionGroup);

	}
	BackgroundPlayerText(playerIndex);


	//     if (GUI_Button("Reset")) {
	//         CopyMemory(&queuedConfig.Actor.playerData[playerIndex].removeBusyFlag, &defaultConfig.Actor.playerData[playerIndex].removeBusyFlag,
	//             sizeof(queuedConfig.Actor.playerData[playerIndex].removeBusyFlag));
	//         CopyMemory(&activeConfig.Actor.playerData[playerIndex].removeBusyFlag, &queuedConfig.Actor.playerData[playerIndex].removeBusyFlag,
	//             sizeof(activeConfig.Actor.playerData[playerIndex].removeBusyFlag));
	// 
	//         CopyMemory(&queuedConfig.Actor.playerData[playerIndex].removeBusyFlagButtons,
	//             &defaultConfig.Actor.playerData[playerIndex].removeBusyFlagButtons,
	//             sizeof(queuedConfig.Actor.playerData[playerIndex].removeBusyFlagButtons));
	//         CopyMemory(&activeConfig.Actor.playerData[playerIndex].removeBusyFlagButtons,
	//             &queuedConfig.Actor.playerData[playerIndex].removeBusyFlagButtons,
	//             sizeof(activeConfig.Actor.playerData[playerIndex].removeBusyFlagButtons));
	// 
	// 
	//         Actor_UpdateIndices();
	//     }
	/*    ImGui::Text("");*/


	// 	GUI_Checkbox2("Remove Busy Flag", activePlayerData.removeBusyFlag, queuedPlayerData.removeBusyFlag);
	// 	ImGui::SameLine();
	// 	TooltipHelper("Removes the actor's busy flag which allows you to do insane combos or just look stupid.");
	// 	ImGui::Text("");
	// 
	// 
	//     {
	//         bool condition = !activePlayerData.removeBusyFlag;
	// 
	//         GUI_PushDisable(condition);
	// 
	// 
	//         old_for_all(uint8, buttonIndex, 4) {
	//             UI::ComboMap2(buttonIndexNames[buttonIndex], buttonNames, buttons, Actor_removeBusyFlagButtonIndices[playerIndex][buttonIndex],
	//                 activePlayerData.removeBusyFlagButtons[buttonIndex], queuedPlayerData.removeBusyFlagButtons[buttonIndex],
	//                 ImGuiComboFlags_HeightLargest);
	//         }
	// 
	// 
	//         GUI_PopDisable(condition);
	// 
	//     }

	ImGui::PopItemWidth();
	ImGui::PopFont();
}

//Weapon pickers for one extra loadout.
void LoadoutTab(PlayerData& playerData, uint8 playerIndex, uint8 loadoutIndex, bool isProgression) {
	auto& mainCharacterData = playerData.characterData[0][ENTITY::MAIN];

	if (mainCharacterData.character != CHARACTER::DANTE && mainCharacterData.character != CHARACTER::VERGIL) {
		return;
	}

	auto& loadout = playerData.extraLoadouts[loadoutIndex - 1];

	const float rowWidth = 40.0f * queuedConfig.globalScale;
	bool isDante = (mainCharacterData.character == CHARACTER::DANTE);

	uint8 maxMeleeDante  = isProgression ? weaponProgression.devilArmsUnlockedQtt + 1 : MELEE_WEAPON_COUNT_DANTE;
	uint8 maxRangedDante = isProgression ? weaponProgression.gunsUnlockedQtt + 1 : RANGED_WEAPON_COUNT_DANTE;
	std::vector<uint8> meleeProgressDante  = isProgression ? weaponProgression.meleeWeaponIds : weaponProgression.meleeWeaponNaturalIds;
	std::vector<uint8> rangedProgressDante = isProgression ? weaponProgression.rangedWeaponIds : weaponProgression.rangedWeaponNaturalIds;

	ImGui::PushID(playerIndex * LOADOUT_COUNT + loadoutIndex);

	if (ImGui::BeginTable("LoadoutWeapons", 2)) {

		ImGui::TableNextRow(0, rowWidth);

		if (isDante) {

			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[UI::g_UIContext.DefaultFontSize * 1.0f]);
			ImGui::Text("RANGED");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth);
			QueuedLoadoutUpdate(loadout.rangedWeaponCount,
				maxRangedDante,
				rangedProgressDante,
				loadout.rangedWeapons);
			ImGui::PopItemWidth();
		}

		ImGui::TableNextColumn();

		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[UI::g_UIContext.DefaultFontSize * 1.0f]);
		ImGui::Text("MELEE");
		ImGui::PopFont();

		ImGui::PushItemWidth(itemWidth);
		if (isDante) {
			QueuedLoadoutUpdate(loadout.meleeWeaponCount,
				maxMeleeDante,
				meleeProgressDante,
				loadout.meleeWeapons);
		} else {
			QueuedLoadoutUpdate(loadout.meleeWeaponCount,
				MELEE_WEAPON_COUNT_VERGIL,
				weaponProgression.meleeWeaponNaturalIdsVergil,
				loadout.meleeWeapons);
		}
		ImGui::PopItemWidth();

		ImGui::EndTable();
	}

	ImGui::PopID();
}

struct HotswapEditSnapshot {
	uint8 profileIndex;
	uint8 hotswapType;
	uint8 characterCount;
	uint8 loadoutCount;
	LoadoutData loadout1;
	LoadoutData extraLoadouts[LOADOUT_COUNT - 1];
};

static void CaptureHotswapEditSource(HotswapEditSnapshot& snapshot, PlayerProfileData& source) {
	auto& playerData = source.GetPlayerData();
	auto& mainCharacterData = playerData.characterData[0][ENTITY::MAIN];

	snapshot = {};
	snapshot.profileIndex   = source.profileIndex;
	snapshot.hotswapType    = playerData.hotswapType;
	snapshot.characterCount = playerData.characterCount;
	snapshot.loadoutCount   = playerData.loadoutCount;

	snapshot.loadout1.meleeWeaponCount = mainCharacterData.meleeWeaponCount;
	CopyMemory(snapshot.loadout1.meleeWeapons, mainCharacterData.meleeWeapons, sizeof(snapshot.loadout1.meleeWeapons));

	snapshot.loadout1.rangedWeaponCount = mainCharacterData.rangedWeaponCount;
	CopyMemory(snapshot.loadout1.rangedWeapons, mainCharacterData.rangedWeapons, sizeof(snapshot.loadout1.rangedWeapons));

	for_all(loadoutIndex, LOADOUT_COUNT - 1) {
		snapshot.extraLoadouts[loadoutIndex] = playerData.extraLoadouts[loadoutIndex];
	}
}

static void SyncHotswapEdit(uint8 playerIndex, bool isArcade, PlayerProfileData& source) {
	auto& srcData = source.GetPlayerData();

	// Arcade edits its own slot, push it into the queued config the game reads.
	if (isArcade) {
		queuedConfig.Actor.playerProfileData[playerIndex] = source;
	}

	auto& activeProfile = activeConfig.Actor.playerProfileData[playerIndex];

	if (activeProfile.profileIndex == source.profileIndex) {
		auto& activeData = activeProfile.GetPlayerData();

		activeData.loadoutCount = srcData.loadoutCount;

		for_all(loadoutIndex, LOADOUT_COUNT - 1) {
			activeData.extraLoadouts[loadoutIndex] = srcData.extraLoadouts[loadoutIndex];
		}

		// Character switching needs its actors spawned at room load, only swap the type live when both sides allow it.
		bool srcCharacters    = (srcData.hotswapType == HOTSWAPTYPE::CHARACTER || srcData.hotswapType == HOTSWAPTYPE::TAGTEAM);
		bool activeCharacters = (activeData.hotswapType == HOTSWAPTYPE::CHARACTER || activeData.hotswapType == HOTSWAPTYPE::TAGTEAM);

		if (!srcCharacters && !activeCharacters) {
			activeData.hotswapType = srcData.hotswapType;
		}
	}

	SyncLiveLoadout(playerIndex);
}

// Arcade profile edits are flushed to the slot file once the item is released.
static bool s_profileEditsDirty = false;

void SelectPlayerLoadoutsWeaponsTab(bool isArcade = false) {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;

	const float columnWidth = 0.8f * queuedConfig.globalScale;
	const float rowWidth = 40.0f * queuedConfig.globalScale;
	uint8 activePlayerIndex;
	uint8 profile_index[PLAYER_COUNT];

	for_all(playerIndex, PLAYER_COUNT) {
		//Get either the mission or session profile data depending on where we are.
				//If in game or in mission start scenes, we want missionprofile, otherwise we want session profile (I think). 
				//In theory we should only be looking at this alongside the customize screen in GAME & MISSION_START,
				//but because this is also viewable in the player tab, we fall back on sessionProfileData there.
		//auto& profile = (g_scene == SCENE::GAME || g_scene == SCENE::MISSION_START) ? ExpConfig::missionProfileData[playerIndex] : ExpConfig::sessionProfileData[playerIndex];
		//store the profileIndex values for this GUI update.
		profile_index[playerIndex] = ClampProfileIndex(isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex].profileIndex : queuedConfig.Actor.playerProfileData[playerIndex].profileIndex);
		//load the profile PlayerData into the queued config.
		//queuedConfig.Actor.playerData[playerIndex] = profile.playerData[profile_index[playerIndex]];
	}

	HotswapEditSnapshot hotswapBefore[PLAYER_COUNT] = {};
	PlayerProfileData profilesBefore[PLAYER_COUNT] = {};

	for_all(playerIndex, PLAYER_COUNT) {
		auto& source = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex] : queuedConfig.Actor.playerProfileData[playerIndex];

		CaptureHotswapEditSource(hotswapBefore[playerIndex], source);
		profilesBefore[playerIndex] = source;
	}

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.0]);
	ImGui::Text("PLAYER SETTINGS / LOADOUTS");
	ImGui::PopFont();

	if (ImGui::BeginTable("CharacterTable", 2)) {

		// ImGui::TableSetColumnWidth(0, columnWidth);
		ImGui::TableSetupColumn("c1", 0, columnWidth);
		ImGui::TableNextRow(0, rowWidth);
		ImGui::TableNextColumn();


		if (ImGui::BeginTabBar("PlayerTabs")) {
			old_for_all(uint8, playerIndex, PLAYER_COUNT) {
				auto condition = (playerIndex >= queuedConfig.Actor.playerCount);
				//responsible for loading the correct profile from mission or session data depending on context.
				//we have to get missionprofiledata so that live weapon updates still work i'm pretty sure. 
				auto& profile = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex] : queuedConfig.Actor.playerProfileData[playerIndex];//(g_scene == SCENE::GAME || g_scene == SCENE::MISSION_START) ? ExpConfig::missionProfileData[playerIndex] : ExpConfig::sessionProfileData[playerIndex];
				GUI_PushDisable(condition);

				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);

				if (ImGui::BeginTabItem(playerIndexNames[playerIndex])) {
					//ImGui::Text("");
					if (g_VergilUnlocked || isArcade){

						const bool danteActive = (profile.profileIndex == PROFILE::DANTE);

						ImGui::PushStyleVar(ImGuiStyleVar_Alpha, danteActive ? 1.0f : 0.5f);
						if (GUI_Button("DANTE")) {
							if (profile.profileIndex != PROFILE::DANTE) {
								profile.profileIndex = PROFILE::DANTE;
								profile.profileChosen = true;

								//Arcade slots don't reach the game on their own, hand it to queued.
								if (isArcade) {
									queuedConfig.Actor.playerProfileData[playerIndex] = ExpConfig::profiles[SAVE_COUNT][playerIndex];
								}
							}
						}
						ImGui::PopStyleVar();
						ImGui::SameLine();
						ImGui::PushStyleVar(ImGuiStyleVar_Alpha, danteActive ? 0.5f : 1.0f);
						if (GUI_Button("VERGIL")) {
							if (profile.profileIndex != PROFILE::VERGIL) {
								profile.profileIndex = PROFILE::VERGIL;
								profile.profileChosen = true;

								if (isArcade) {
									queuedConfig.Actor.playerProfileData[playerIndex] = ExpConfig::profiles[SAVE_COUNT][playerIndex];
								}
							}
						}
						ImGui::PopStyleVar();
					}
					else {
						if (profile.profileIndex != 0) {
							profile.profileIndex = 0;

							if (isArcade) {
								queuedConfig.Actor.playerProfileData[playerIndex] = ExpConfig::profiles[SAVE_COUNT][playerIndex];
							}
						}
					}
					Actor_PlayerTab(playerIndex,profile_index[playerIndex], defaultFontSize, isArcade);
					activePlayerIndex = playerIndex;


					ImGui::EndTabItem();
				}

				ImGui::PopFont();


				GUI_PopDisable(condition);

			}

			ImGui::EndTabBar();
		}

		ImGui::TableNextColumn();

		if (ImGui::BeginTabBar("CharacterTabs")) {

			auto& editPlayerData = isArcade
				? ExpConfig::profiles[SAVE_COUNT][activePlayerIndex].GetPlayerData()
				: GetQueuedPlayerData(activePlayerIndex);

			//makes it so we check if character switching is on before we show the character tabs.
			if (editPlayerData.hotswapType == HOTSWAPTYPE::CHARACTER) {

				old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
					auto condition = (characterIndex >= editPlayerData.characterCount);

					GUI_PushDisable(condition);

					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);

					if (ImGui::BeginTabItem(characterIndexNames[characterIndex])) {

						//pass the profile_index being used by the GUI for the current player
						Actor_CharacterTab(activePlayerIndex, characterIndex, 0, profile_index[activePlayerIndex], defaultFontSize, isArcade);

						ImGui::EndTabItem();
					}

					ImGui::PopFont();

					GUI_PopDisable(condition);
				}
			}
			else if (editPlayerData.hotswapType == HOTSWAPTYPE::LOADOUT) {

				old_for_all(uint8, loadoutIndex, LOADOUT_COUNT) {
					auto condition = (loadoutIndex >= editPlayerData.loadoutCount);

					GUI_PushDisable(condition);

					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);

					if (ImGui::BeginTabItem(loadoutIndexNames[loadoutIndex])) {

						if (loadoutIndex == 0) {
							//Loadout 1 is the character slot 0 weapons.
							Actor_CharacterTab(activePlayerIndex, 0, 0, profile_index[activePlayerIndex], defaultFontSize, isArcade);
						} else {
							LoadoutTab(editPlayerData, activePlayerIndex, loadoutIndex, !isArcade);
						}

						ImGui::EndTabItem();
					}

					ImGui::PopFont();

					GUI_PopDisable(condition);
				}
			}
			else {
				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
				//pass the profile_index being used by the GUI for the current player
				//pass 0 here as our char index bc character switching is off.
				Actor_CharacterTab(activePlayerIndex, 0, 0, profile_index[activePlayerIndex], defaultFontSize, isArcade);
				ImGui::PopFont();
			}

			ImGui::EndTabBar();
		}

		ImGui::EndTable();

	}

	//Push edits back into the config the game actually reads, the arcade tab edits its own slot.
	HotswapEditSnapshot hotswapAfter = {};

	for_all(playerIndex, PLAYER_COUNT) {
		auto& source = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex] : queuedConfig.Actor.playerProfileData[playerIndex];

		CaptureHotswapEditSource(hotswapAfter, source);

		if (memcmp(&hotswapBefore[playerIndex], &hotswapAfter, sizeof(HotswapEditSnapshot)) == 0) {
			continue;
		}

		// Profile button swapped the source this frame, nothing to push.
		if (hotswapBefore[playerIndex].profileIndex != hotswapAfter.profileIndex) {
			continue;
		}

		SyncHotswapEdit((uint8)playerIndex, isArcade, source);
	}

	// Same for the whole profile, the file gets written once the mouse lets go.
	if (isArcade) {
		for_all(playerIndex, PLAYER_COUNT) {
			auto& source = isArcade ? ExpConfig::profiles[SAVE_COUNT][playerIndex] : queuedConfig.Actor.playerProfileData[playerIndex];

			if (memcmp(&profilesBefore[playerIndex], &source, sizeof(PlayerProfileData)) == 0) {
				continue;
			}

			s_profileEditsDirty = true;

			if (isArcade) {
				queuedConfig.Actor.playerProfileData[playerIndex] = ExpConfig::profiles[SAVE_COUNT][playerIndex];
			}
		}

		if (s_profileEditsDirty && !ImGui::IsAnyItemActive()) {
			ExpConfig::SaveArcadeProfile();

			s_profileEditsDirty = false;
		}
	}
}

void CharacterSection(size_t defaultFontSize) {

	const float columnWidth = 0.8f * queuedConfig.globalScale;
	const float rowWidth = 40.0f * queuedConfig.globalScale;
	ImU32 checkmarkColor = UI::SwapColorEndianness(0xFFFFFFFF);

	bool actorCondition = (!queuedConfig.Actor.enable);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	GUI_PushDisable(activeCrimsonGameplay.GameMode.preset < GAMEMODEPRESETS::CUSTOM);
	GUI_Checkbox("CRIMSON CHARACTER SYSTEM (CCS)      ", queuedConfig.Actor.enable);
	GUI_PopDisable(activeCrimsonGameplay.GameMode.preset < GAMEMODEPRESETS::CUSTOM);
	ImGui::PopFont();

	if (!queuedConfig.Actor.enable) {
		ImGui::SameLine();
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.871f, 0.110f, 0.298f, 1.0f));
		ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
		ImGui::Text("Crimson Character System is disabled. Most Gameplay Options and Multiplayer will not work.");
		ImGui::PopStyleColor();
		ImGui::PopFont();
	}
	UI::SeparatorEx(defaultFontSize * 23.35f);

	GUI_PushDisable(actorCondition);

	ImGui::Text("");

	{
		const float columnWidth = 0.6f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("ActorPlayersTable", 2)) {

			ImGui::TableSetupColumn("c2", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth);

			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
			const char* SPMPText = (queuedConfig.Actor.playerCount == 1) ? SPMPText = "SINGLE PLAYER" : SPMPText = "MULTIPLAYER";
			ImGui::Text(SPMPText);
			ImGui::PopFont();
			BackgroundSPMPText(SPMPText);


			ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
			ImGui::PushItemWidth(itemWidth);
			if (GUI_Slider<uint8>("Number of Players", queuedConfig.Actor.playerCount, 1, PLAYER_COUNT)) {
				if (queuedConfig.Actor.playerCount <= 1) {
					activeConfig.enablePVPFixes = false;
					queuedConfig.enablePVPFixes = false;
				}
			}
			ImGui::PopItemWidth();
			ImGui::PopFont();
			ImGui::TableNextColumn();

			ImGui::Text("");

			GUI_PopDisable(actorCondition);
			if (GUI_Button("BUTTON CONFIGURATION")) {
				g_showControllerRemap = true;
			}
			TooltipHelper("Open the controller button remapping window to customize button bindings for each player and character.");
			GUI_PushDisable(actorCondition);

			ImGui::TableNextColumn();


			ImGui::PushItemWidth(itemWidth);
			UI::Combo2("DMC3 Costume Game Progression", costumeRespectsProgressionNames, activeConfig.costumeRespectsProgression,
				queuedConfig.costumeRespectsProgression);
			OptionHelpRecordHover("DMC3 Costume Game Progression");
			ImGui::PopItemWidth();

			TooltipHelper("Makes DMC3 Costume update as the game progresses, as in the Vanilla game.\n"
				"\n"
				"'Crimson' updates Vergil's Costume at Mission 1.");

			ImGui::EndTable();
		}
	}

	{
		const float columnWidth = 0.6f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("ActorSystemTable", 2)) {

			ImGui::TableSetupColumn("c2", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth);

			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("PLAYER NAMES / COLORS");

			// Static persistent buffers for player names - survive across frames for proper ImGui text editing
			static char s_playerNameBuffers[PLAYER_COUNT][20] = {};
			static bool s_buffersInitialized = false;

			// Initialize buffers once from config
			if (!s_buffersInitialized) {
				for (int i = 0; i < PLAYER_COUNT; i++) {
					const std::string& configName = queuedCrimsonConfig.PlayerProperties.playerName[i];
					size_t copyLen = (configName.length() < 19) ? configName.length() : 19;
					memcpy(s_playerNameBuffers[i], configName.c_str(), copyLen);
					s_playerNameBuffers[i][copyLen] = '\0';
				}
				s_buffersInitialized = true;
			}

			for (int playerIndex = 0; playerIndex < queuedConfig.Actor.playerCount; playerIndex++) {

				ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);

				std::string inputLabel = "##playerName" + std::to_string(playerIndex);
				ImGui::PushItemWidth(itemWidth * 1.3f);

				// ImGui edits the persistent buffer directly
				if (ImGui::InputText(inputLabel.c_str(), s_playerNameBuffers[playerIndex], 20)) {
					activeCrimsonConfig.PlayerProperties.playerName[playerIndex] = s_playerNameBuffers[playerIndex];
					queuedCrimsonConfig.PlayerProperties.playerName[playerIndex] = s_playerNameBuffers[playerIndex];
					GUI::save = true;
				}

				ImGui::PopItemWidth();
				ImGui::PopFont();

				ImGui::SameLine();
				GUI_Color2("", activeCrimsonConfig.PlayerProperties.playerColor[playerIndex], queuedCrimsonConfig.PlayerProperties.playerColor[playerIndex]);
				ImGui::SameLine();
				ImGui::Text("%uP", playerIndex + 1);
				ImGui::SameLine();
				ImGui::SameLine();
				if (GUI_Button("D")) {
					CopyMemory(&activeCrimsonConfig.PlayerProperties.playerColor[playerIndex], &defaultCrimsonConfig.PlayerProperties.playerColor[playerIndex],
						sizeof(activeCrimsonConfig.PlayerProperties.playerColor[playerIndex]));
					CopyMemory(&queuedCrimsonConfig.PlayerProperties.playerColor[playerIndex], &defaultCrimsonConfig.PlayerProperties.playerColor[playerIndex],
						sizeof(queuedCrimsonConfig.PlayerProperties.playerColor[playerIndex]));
				}


			}
			ImGui::PopFont();
			ImGui::TableNextColumn();

			ImGui::Text("");
			ImGui::Text("");

			GUI_PushDisable(queuedConfig.Actor.playerCount <= 1);
			GUI_Checkbox2("PVP Fixes", activeConfig.enablePVPFixes, queuedConfig.enablePVPFixes);
			ImGui::SameLine();
			WarningTooltip("Allows you to set up PVP Multiplayer.\n"
				"Lock On in PVP requires an enemy spawned in order to work properly.\n"
				"WARNING: This option WILL break actual enemies (they will freeze). Use with caution.", 2048.0f);
			GUI_PopDisable(queuedConfig.Actor.playerCount <= 1);

			ImGui::EndTable();
		}
	}
	SelectPlayerLoadoutsWeaponsTab(activeConfig.Arcade.enable);

	GUI_PopDisable(actorCondition);


	GUI_PushDisable(actorCondition);

	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColor);

	

	GUI_PopDisable(actorCondition);
	ImGui::PopStyleColor();
	//
	//ImGui::PopItemWidth();
	//ImGui::PopFont();
}

#pragma endregion

#pragma region Arcade

uint8 Arcade_modeIndex = 0;
uint8 Arcade_meleeWeaponIndexDante[2] = {};
uint8 Arcade_rangedWeaponIndexDante[2] = {};


void Arcade_UpdateIndices() {
	UpdateMapIndex(modes, Arcade_modeIndex, activeConfig.Arcade.mode);

	UpdateMapIndex(meleeWeaponsDante, Arcade_meleeWeaponIndexDante[0], activeConfig.Arcade.weapons[0]);

	UpdateMapIndex(meleeWeaponsDante, Arcade_meleeWeaponIndexDante[1], activeConfig.Arcade.weapons[1]);

	UpdateMapIndex(rangedWeaponsDante, Arcade_rangedWeaponIndexDante[0], activeConfig.Arcade.weapons[2]);

	UpdateMapIndex(rangedWeaponsDante, Arcade_rangedWeaponIndexDante[1], activeConfig.Arcade.weapons[3]);
}

void ArcadeSection(size_t defaultFontSize) {

	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowWidth = 40.0f * queuedConfig.globalScale;

	ImU32 highlightColorBg = UI::SwapColorEndianness(0xFFFFFFFF);
	ImU32 highlightColorText = UI::SwapColorEndianness(0xFF809FFF);


	if (GUI_TitleCheckbox2("ARCADE", activeConfig.Arcade.enable, queuedConfig.Arcade.enable)) {
		Arcade::Toggle(activeConfig.Arcade.enable);
	}

	ImGui::PushItemWidth(itemWidth);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, highlightColorBg);

	if (ImGui::BeginTable("ArcadeTable", 2)) {

		// ImGui::TableSetColumnWidth(0, columnWidth);
		ImGui::TableSetupColumn("c1", 0, columnWidth);
		ImGui::TableNextRow(0, rowWidth * 0.5f);

		ImGui::TableNextColumn();

		ImGui::PushItemWidth(itemWidth);

		UI::Combo2("", missionNames, activeConfig.Arcade.mission, queuedConfig.Arcade.mission, ImGuiComboFlags_HeightLargest);

		ImGui::SameLine();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
		ImGui::Text("MISSION");
		ImGui::PopFont();


		ImGui::TableNextColumn();

		if (activeConfig.Arcade.mission > 0) {
			ImGui::PushItemWidth(itemWidth);
			UI::ComboMap2("", modeNames, modes, Arcade_modeIndex, activeConfig.Arcade.mode, queuedConfig.Arcade.mode);

			ImGui::SameLine();
			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
			ImGui::Text("DIFFICULTY");
			ImGui::PopFont();

		}

		ImGui::TableNextRow(0, rowWidth);
		ImGui::TableNextColumn();


		if (activeConfig.Arcade.mission > 0) {
			GUI_InputDefault2<float>("Max HP", activeConfig.Arcade.hitPoints, queuedConfig.Arcade.hitPoints,
				defaultConfig.Arcade.hitPoints, 1000, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

			ImGui::TableNextColumn();

			GUI_InputDefault2<float>("Max Devil Trigger", activeConfig.Arcade.magicPoints, queuedConfig.Arcade.magicPoints,
				defaultConfig.Arcade.magicPoints, 1000, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
		}

		ImGui::TableNextRow(0, rowWidth);
		ImGui::TableNextColumn();

		UI::Combo2("Campaign", ddmkCharacter2PNames, activeConfig.Arcade.character, queuedConfig.Arcade.character);

		{
			auto queuedCharacterData = GetQueuedCharacterData(0, 0, 0);
			bool disableCondition = queuedConfig.Actor.enable;

			if (activeConfig.Arcade.mission > 0 && (queuedCharacterData.ignoreCostume || !queuedConfig.Actor.enable)) {
				ImGui::TableNextColumn();
				if (queuedConfig.Arcade.character == CHARACTER::DANTE) {
					UI::Combo2("Costume", costumeNamesDante, activeConfig.Arcade.costume, queuedConfig.Arcade.costume);
				} else if (queuedConfig.Arcade.character == CHARACTER::VERGIL) {
					UI::Combo2("Costume", costumeNamesVergil, activeConfig.Arcade.costume, queuedConfig.Arcade.costume);
				} else if (queuedConfig.Arcade.character == CHARACTER::LADY || queuedConfig.Arcade.character == CHARACTER::BOSS_LADY) {
					UI::Combo2("Costume", costumeNamesLady, activeConfig.Arcade.costume, queuedConfig.Arcade.costume);
				}

			}


			if ((activeConfig.Arcade.mission > 0) && (activeConfig.Arcade.character == CHARACTER::DANTE) && !queuedConfig.Actor.enable) {
				ImGui::TableNextRow(0, rowWidth);
				ImGui::TableNextColumn();

				UI::Combo2("Style                  ", styleNamesDante, activeConfig.Arcade.style, queuedConfig.Arcade.style);

				ImGui::TableNextColumn();
				UI::ComboMap2("Ranged 1", rangedWeaponNamesDante, rangedWeaponsDante, Arcade_rangedWeaponIndexDante[0],
					activeConfig.Arcade.weapons[2], queuedConfig.Arcade.weapons[2]);

				ImGui::TableNextRow(0, rowWidth);
				ImGui::TableNextColumn();

				UI::ComboMap2("Melee 1             ", meleeWeaponNamesDante, meleeWeaponsDante, Arcade_meleeWeaponIndexDante[0],
					activeConfig.Arcade.weapons[0], queuedConfig.Arcade.weapons[0]);

				ImGui::TableNextColumn();
				UI::ComboMap2("Ranged 2", rangedWeaponNamesDante, rangedWeaponsDante, Arcade_rangedWeaponIndexDante[1],
					activeConfig.Arcade.weapons[3], queuedConfig.Arcade.weapons[3]);

				ImGui::TableNextRow(0, rowWidth);
				ImGui::TableNextColumn();
				UI::ComboMap2("Melee 2", meleeWeaponNamesDante, meleeWeaponsDante, Arcade_meleeWeaponIndexDante[1],
					activeConfig.Arcade.weapons[1], queuedConfig.Arcade.weapons[1]);

			}
			else {
				//ImGui::TableNextRow(0, 300* queuedConfig.globalScale);
				//ImGui::TableNextColumn();
				//SelectPlayerLoadoutsWeaponsTab(true);
				//QueuedLoadoutGUI(0,0,false);
			}
			
		}

		if ((activeConfig.Arcade.mission >= 1) && (activeConfig.Arcade.mission <= 20)) {

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			// Room
			{
				bool condition = !activeConfig.Arcade.enableRoomSelection;

				GUI_PushDisable(condition);

				ImGui::PushItemWidth(itemWidth * 1.3f);
				UI::ComboMapValue2("", roomNames, roomsMapu32, activeConfig.Arcade.room, queuedConfig.Arcade.room, 0);
				ImGui::PopItemWidth();

				GUI_PopDisable(condition);

				ImGui::SameLine();
				ImGui::Text("Room");


				ImGui::SameLine();
				GUI_Checkbox2("", activeConfig.Arcade.enableRoomSelection, queuedConfig.Arcade.enableRoomSelection);
			}

			ImGui::TableNextColumn();

			// Position
			{
				bool condition = !activeConfig.Arcade.enablePositionSelection;

				GUI_PushDisable(condition);

				GUI_InputDefault2<uint32>("", activeConfig.Arcade.position, queuedConfig.Arcade.position,
					defaultConfig.Arcade.position, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);

				GUI_PopDisable(condition);

				ImGui::SameLine();
				ImGui::Text("Position");

				ImGui::SameLine();
				GUI_Checkbox2("", activeConfig.Arcade.enablePositionSelection, queuedConfig.Arcade.enablePositionSelection);
			}
		}

		if (activeConfig.Arcade.mission == MISSION::BLOODY_PALACE) {

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			UI::Combo2("Floor", floorNames, activeConfig.Arcade.floor, queuedConfig.Arcade.floor, ImGuiComboFlags_HeightLargest);

			ImGui::TableNextColumn();

			GUI_InputDefault2<uint16>("Level", activeConfig.Arcade.level, queuedConfig.Arcade.level, defaultConfig.Arcade.level, 1, "%u",
				ImGuiInputTextFlags_EnterReturnsTrue);
		}


		ImGui::EndTable();
	}


	ImGui::SameLine();

	//
	ImGui::PopItemWidth();
	ImGui::PopFont();
	ImGui::PopStyleColor();

	ImGui::Text("");

	if ((activeConfig.Arcade.mission > 0) && (activeConfig.Arcade.character == CHARACTER::DANTE) && !queuedConfig.Actor.enable) {
		//the laziest it's ever been

	}
	else {
		//SelectPlayerLoadoutsWeaponsTab(true);
		//QueuedLoadoutGUI(0,0,false);
	}

}

#pragma endregion

#pragma region MultiplayerBars

const char* barsNames[PLAYER_COUNT] = {
	"Bars1",
	"Bars2",
	"Bars3",
	"Bars4",
};

bool showBars = false;

void RoyalGaugeMainPlayer() {
	if (!(activeConfig.Actor.enable && InGame() && crimsonPlayer[0].character == CHARACTER::DANTE && !g_inGameCutscene)) {
		return;
	}
	static bool show = true;
	auto name_80 = *reinterpret_cast<byte8**>(appBaseAddr + 0xCF2680);
	if (!name_80) {
		return;
	}
	auto& hudData = *reinterpret_cast<HUDData*>(name_80);

	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_10222 || !pool_10222[3]) {
		return;
	}
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);

	auto royalGauge = mainActorData.royalguardReleaseDamage;
	float miragePointsColor[4] = { 1.0f , 1.0f, 1.0, hudData.topLeftAlpha / 127.0f };
	float progressBarBgColor[4] = { 0.2f , 0.2f, 0.2f, hudData.topLeftAlpha / 127.0f };

	// Base resolution (1920x1080)
	const float baseWidth = 1920.0f;
	const float baseHeight = 1080.0f;

	// Calculate scaling factors
	float widthScale = g_windowSize.x / baseWidth;
	float heightScale = g_windowSize.y / baseHeight;

	// Adjust the size of the bar
	float barLength = 130.0f * widthScale * (crimsonPlayer[0].vergilDoppelganger.maxMiragePoints / maxMiragePointsAmount);
	vec2 size = { barLength, 10.0f * heightScale };

	// Calculate position 
	float posX = 90.0f * widthScale;
	float posY = 170.0f * heightScale;

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	ImGui::SetNextWindowPos(ImVec2(posX, posY));

	if (ImGui::Begin("MirageMainPlayer", &show, windowFlags)) {
		ImGui::PushStyleColor(ImGuiCol_PlotHistogram, *reinterpret_cast<ImVec4*>(&miragePointsColor));
		ImGui::PushStyleColor(ImGuiCol_FrameBg, *reinterpret_cast<ImVec4*>(&progressBarBgColor));
		ImGui::ProgressBar(royalGauge, *reinterpret_cast<ImVec2*>(&size), "");
		ImGui::PopStyleColor(2);
	}

	ImGui::End();
}

// Mission result: each player's Stylish Pts, highest first. Placement in 1080p units.
struct MissionResultStylishPtsPlacement {
	float x;
	float y;
	float scale;
};

constexpr MissionResultStylishPtsPlacement HUD_MISSION_RESULT_STYLISH_PTS = {
	268.0f,
	892.5f,
	0.890f,
};

void RenderMissionResultStylishPtsList(ImU32 textColor) {
	if (activeConfig.Actor.playerCount < 2) {
		return;
	}

	struct Entry {
		uint8 player;
		float points;
	};
	Entry entries[PLAYER_COUNT];
	int count = 0;
	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount && playerIndex < PLAYER_COUNT; ++playerIndex) {
		float points = CrimsonOnTick::GetPlayerStylishPts(playerIndex);
		if (points <= 0.0f) {
			continue;
		}
		entries[count++] = { playerIndex, points };
	}
	if (count == 0) {
		return;
	}

	std::sort(entries, entries + count, [](const Entry& a, const Entry& b) { return a.points > b.points; });

	const auto& placement = HUD_MISSION_RESULT_STYLISH_PTS;
	ImGui::SetNextWindowPos(ImVec2(placement.x * scaleFactorY, placement.y * scaleFactorY), ImGuiCond_Always);

	if (ImGui::Begin("MissionResultStylishPts", nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_AlwaysAutoResize)) {
		ImGui::SetWindowFontScale(scaleFactorY * placement.scale);
		ImGui::PushStyleColor(ImGuiCol_Text, textColor);
		ImGui::Text("STYLISH PTS");
		for (int i = 0; i < count; ++i) {
			ImGui::Text("%dP    %.0f", entries[i].player + 1, entries[i].points);
		}
		ImGui::PopStyleColor();
	}
	ImGui::End();
}

void RenderMissionResultGameModeStats() {
	using namespace UI;
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	const char* missionResultGameModeString = nullptr;
	std::string customModeDisplay;
	ImU32 gameModeStringColor = 0;
	auto defaultFontSize = g_UIContext.DefaultFontSize;
	ImVec2 windowSize = ImVec2(1800.0f * scaleFactorY, 200.0f * scaleFactorY);
	ImVec2 windowPos = ImVec2(
		(g_uiSize.x - windowSize.x) * 0.5f + (990.0f * scaleFactorY),
		scaleFactorY / 2 + (147.0f * scaleFactorY)
	);

	// We use this to identify whether or not we're in the exact Mission Result Screen
	uint32 inMissionResultScreenInt = *reinterpret_cast<uint32*>(appBaseAddr + 0x5CF9A0);
	bool inMissionResultScreen = true;
	bool shouldShow = false;
	if (sessionData.mission == MISSION::BLOODY_PALACE || sessionData.mission == 0) { // Skips Screen Break
		shouldShow = g_inMissionResultBPScreen;
	}
	else if (sessionData.mission == 20) { // Skips Screen Break
		shouldShow = g_inMissionResultScreen;
	}
	else {
		if (activeConfig.skipCutscenes) { // Skips Screen Break
			shouldShow = g_inMissionResultScreen;
		}
		else {
			shouldShow = g_inMissionResultScreen && g_screenBreakTriggered;
		}
	}

	if (g_scene != SCENE::MISSION_RESULT) {
		g_screenBreakTriggered = false;
	}

	// Static variables to track fade state
	static bool wasShowing = false;
	static float fadeStartTime = 0.0f;
	static bool isFadingIn = false;
	static bool isFadingOut = false;

	float currentTime = ImGui::GetTime();
	const float fadeDuration = 1.0f; // 1 second fade

	// Handle fade state transitions
	if (shouldShow && !wasShowing) {
		// Start fade in
		isFadingIn = true;
		isFadingOut = false;
		fadeStartTime = currentTime;
	} else if (!shouldShow && wasShowing) {
		// Start fade out
		isFadingIn = false;
		isFadingOut = true;
		fadeStartTime = currentTime;
	}

	wasShowing = shouldShow;

	// Calculate alpha based on fade state
	float alpha = 1.0f;
	if (isFadingIn) {
		float fadeProgress = (currentTime - fadeStartTime) / fadeDuration;
		if (fadeProgress >= 1.0f) {
			alpha = 1.0f;
			isFadingIn = false;
		} else {
			alpha = fadeProgress;
		}
	} else if (isFadingOut) {
		float fadeProgress = GetFadeToBlackProgress(30.0f);
		if (fadeProgress >= 1.0f) {
			alpha = 0.0f;
			isFadingOut = false;
			return; // Completely faded out, stop rendering
		} else {
			alpha = 1.0f - fadeProgress;
		}
	} else if (!shouldShow) {
		return; // Not showing and not fading, don't render
	}

	// Helper function to apply alpha to color
	auto applyAlpha = [alpha](ImU32 color) -> ImU32 {
		ImU32 a = (ImU32)(alpha * 255.0f);
		return (color & 0x00FFFFFF) | (a << 24);
		};

	switch (gameModeData.missionResultGameMode) {
	case GAMEMODEPRESETS::VANILLA:
		missionResultGameModeString = gameModeData.names[GAMEMODEPRESETS::VANILLA].c_str();
		gameModeStringColor = applyAlpha(0xFFFFFFFF);
		break;

	case GAMEMODEPRESETS::STYLE_SWITCHER:
		missionResultGameModeString = gameModeData.names[GAMEMODEPRESETS::STYLE_SWITCHER].c_str();
		gameModeStringColor = applyAlpha(SwapColorEndianness(0xE8BA18FF));
		break;

	case GAMEMODEPRESETS::CRIMSON:
		missionResultGameModeString = gameModeData.names[GAMEMODEPRESETS::CRIMSON].c_str();
		gameModeStringColor = applyAlpha(SwapColorEndianness(0xDA1B53FF));
		break;

	case GAMEMODEPRESETS::CUSTOM:
		customModeDisplay = CrimsonGameModes::GetCustomModeDisplayName(gameModeData.missionResultCustomSlot);
		missionResultGameModeString = customModeDisplay.c_str();
		gameModeStringColor = applyAlpha(SwapColorEndianness(0x4050FFFF));
		break;

	case GAMEMODEPRESETS::UNRATED:
		missionResultGameModeString = gameModeData.names[GAMEMODEPRESETS::UNRATED].c_str();
		gameModeStringColor = applyAlpha(0xD5D9DBFF);
		break;

	default:
		missionResultGameModeString = "Unknown";
		gameModeStringColor = applyAlpha(0xFFFFFFFF);
		break;
	}

	// Apply alpha to ImGui style
	ImGui::PushStyleColor(ImGuiCol_Text, applyAlpha(0xD5D9DBFF));
	//ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

	ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(windowSize + ImVec2(50.0f, 50.0f), ImGuiCond_Always);
	ImFont* font = UI::g_ImGuiFont_Messenger[30.0f];
	ImGui::PushFont(font);

	if (ImGui::Begin("MissionResultStats", nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground)) {

		ImGui::SetWindowFontScale(scaleFactorY);

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		ImVec2 textSize = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, missionResultGameModeString);
		ImVec2 textPos = ImGui::GetWindowPos() + ImVec2(10.0f * scaleFactorY, 0.0f);

		UI::DropShadowText(g_ImGuiFont_Benguiat256, scaledFontSize * 3.8f, textPos, UI::ColorToImVec4(UI::SwapColorEndianness(gameModeStringColor)), missionResultGameModeString,NULL,0.0f,NULL, ImVec2(5.0f,5.0f));

		if (gameModeData.missionResultGameMode == GAMEMODEPRESETS::CUSTOM && gameModeData.missionResultCustomSlot >= 0) {
			const char* customTag = " (CUSTOM)";
			const float titleFontSize = scaledFontSize * 3.8f;
			const float customTagFontSize = scaledFontSize * 1.25f;
			const ImVec2 titleSize = g_ImGuiFont_Benguiat256->CalcTextSizeA(titleFontSize, FLT_MAX, 0.0f, missionResultGameModeString);
			// Match the title baseline; ImGui places text from the top of the line box.
			const float customTagBaselineOffset = (titleFontSize - customTagFontSize) * (g_ImGuiFont_Benguiat256->Ascent / g_ImGuiFont_Benguiat256->FontSize);
			const ImVec2 customTagPos = ImVec2(
				textPos.x + titleSize.x + (4.0f * scaleFactorY),
				textPos.y + customTagBaselineOffset);
			const float customTagShadowOffset = 5.0f * (customTagFontSize / titleFontSize);
			UI::DropShadowText(g_ImGuiFont_Benguiat256, customTagFontSize, customTagPos, UI::ColorToImVec4(UI::SwapColorEndianness(gameModeStringColor)), customTag, NULL, 0.0f, NULL, ImVec2(customTagShadowOffset, customTagShadowOffset));
		}

		ImGui::End();
	}

	ImVec2 difficultyWindowPos = ImVec2(
		(g_uiSize.x - windowSize.x) * 0.5f + (268.0f * scaleFactorY),
		scaleFactorY / 2 + (230.0f * scaleFactorY)
	);

	ImGui::SetNextWindowPos(difficultyWindowPos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(windowSize + ImVec2(50.0f, 50.0f), ImGuiCond_Always);

	auto currentDifficultyMode = activeCrimsonGameplay.Gameplay.ExtraDifficulty.forceDifficultyMode != DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF ?
		activeCrimsonGameplay.Gameplay.ExtraDifficulty.forceDifficultyMode
		: sessionData.difficultyMode;

	if (ImGui::Begin("DifficultyStats", nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground)) {

		std::string difficultyDisplay = gameModeData.difficultyModeNames[currentDifficultyMode];
		if (currentDifficultyMode == DIFFICULTY_MODE::HARD && sessionData.oneHitKill) {
			difficultyDisplay = "Heaven or Hell";
		}
		if (activeCrimsonGameplay.Gameplay.ExtraDifficulty.forceDifficultyMode != DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF) {
			difficultyDisplay += " (Forced)";
		}
		const char* difficultyString = difficultyDisplay.c_str();
		ImVec2 difficultyTextSize = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, difficultyString);
		ImGui::SetWindowFontScale(scaleFactorY);

		ImVec2 difficultyTextPos = ImGui::GetWindowPos() + ImVec2(10.0f * scaleFactorY, 0.0f);

		ImGui::SetCursorScreenPos(difficultyTextPos);
		ImGui::Text("%s", difficultyString);

		ImGui::SameLine();
		std::string ldkMissionText = std::string(reinterpret_cast<const char*>(u8"• ")) + ldkModeNames[gameModeData.ldkNissionResult];
		std::string mustStyleMissionText = std::string(reinterpret_cast<const char*>(u8"• Must Style (")) + std::string(styleRankNames[gameModeData.mustStyleMissionResult]) + ")";
		std::string enemyDTMissionText = (std::string(reinterpret_cast<const char*>(u8"• ")) + (std::string)enemyDTModeNames[gameModeData.enemyDTMissionResult]);
		std::string forceDifficultyText = (std::string(reinterpret_cast<const char*>(u8"• Force Difficulty")));

		if (gameModeData.ldkNissionResult != LDKMODE::OFF) {
			ImGui::Text(ldkMissionText.c_str());
		}
		ImGui::SameLine();
		if (gameModeData.mustStyleMissionResult != STYLE_RANK::NONE) {
			ImGui::Text(mustStyleMissionText.c_str());
		}
		ImGui::SameLine();
		if (gameModeData.enemyDTMissionResult != ENEMYDTMODE::DEFAULT && sessionData.difficultyMode == DIFFICULTY_MODE::DANTE_MUST_DIE) {
			ImGui::Text(enemyDTMissionText.c_str());
		}

		if (gameModeData.forceDifficultyResult) {
			ImGui::Text(forceDifficultyText.c_str());
		}

		ImGui::End();
	}

	ImGui::SetNextWindowPos(ImVec2(difficultyWindowPos.x + (70.0f), difficultyWindowPos.y + (620.0)), ImGuiCond_Always);
	ImGui::SetNextWindowSize(windowSize + ImVec2(50.0f, 50.0f), ImGuiCond_Always);

	if (ImGui::Begin("MiscGameOptionsWindow", nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground)) {

		if (gameModeData.arcadeMissionEnabled) {
			ImGui::PushFont(g_ImGuiFont_Messenger[25.0f]);
			ImGui::Text("Arcade");
			ImGui::PopFont();
		}

		if (gameModeData.arcadeMissionEnabled && gameModeData.bossRushMissionEnabled) {
			ImGui::SameLine();
			ImGui::Text((const char*)u8"•");
		}

		if (gameModeData.bossRushMissionEnabled) {
			ImGui::SameLine();
			ImGui::PushFont(g_ImGuiFont_Messenger[25.0f]);
			ImGui::Text("Boss Rush");
			ImGui::PopFont();
		}

		if ((gameModeData.arcadeMissionEnabled || gameModeData.bossRushMissionEnabled) &&
			gameModeData.characterSwitchingEnabled) {
			ImGui::SameLine();
			ImGui::Text((const char*)u8"•");
		}

		if (gameModeData.characterSwitchingEnabled) {
			ImGui::SameLine();
			ImGui::PushFont(g_ImGuiFont_Messenger[25.0f]);
			ImGui::Text("Char. Switching");
			ImGui::PopFont();
		}

		if ((gameModeData.arcadeMissionEnabled || gameModeData.bossRushMissionEnabled 
			|| gameModeData.characterSwitchingEnabled) &&
			gameModeData.multiplayerEnabled) {
			ImGui::SameLine();
			ImGui::Text((const char*)u8"•");
		}

		if (gameModeData.multiplayerEnabled) {
			ImGui::SameLine();
			ImGui::PushFont(g_ImGuiFont_Messenger[25.0f]);
			ImGui::Text("Multiplayer");

			if (activeCrimsonGameplay.Gameplay.General.multiplayerDamageScaling && 
				!activeCrimsonGameplay.Cheats.General.customDamage) {
				ImGui::SameLine();
				ImGui::Text(" (Dmg Scaling %.1f)", activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult);
			} else {
				ImGui::SameLine();
				ImGui::Text(" (Dmg Scaling OFF)");
			}
			ImGui::PopFont();
		}

		ImGui::End();
	}

	RenderMissionResultStylishPtsList(applyAlpha(0xD5D9DBFF));

	ImGui::PopFont();
	ImGui::PopStyleColor(); // Pop the alpha style var
}

void RenderMissionResultVersionDisplay() {
	using namespace UI;
	auto sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	// We use this to identify whether or not we're in the exact Mission Result Screen
	uint32 inMissionResultScreenInt = *reinterpret_cast<uint32*>(appBaseAddr + 0x5CF9A0);
	bool inMissionResultScreen = true;
	bool shouldShow = false;
	if (sessionData.mission == MISSION::BLOODY_PALACE || sessionData.mission == 0) { // Skips Screen Break
		shouldShow = g_inMissionResultBPScreen;
	}
	else if (sessionData.mission == 20) { // Skips Screen Break
		shouldShow = g_inMissionResultScreen;
	}
	else {
		if (activeConfig.skipCutscenes) { // Skips Screen Break
			shouldShow = g_inMissionResultScreen;
		}
		else {
			shouldShow = g_inMissionResultScreen && g_screenBreakTriggered;
		}
	}

	if (g_scene != SCENE::MISSION_RESULT) {
		g_screenBreakTriggered = false;
	}

	if (g_scene != SCENE::MISSION_RESULT) {
		g_screenBreakTriggered = false;
	}

	// Static variables to track fade state (shared with other mission result windows)
	static bool wasShowing = false;
	static float fadeStartTime = 0.0f;
	static bool isFadingIn = false;
	static bool isFadingOut = false;

	float currentTime = ImGui::GetTime();
	const float fadeDuration = 1.0f;

	// Handle fade state transitions
	if (shouldShow && !wasShowing) {
		isFadingIn = true;
		isFadingOut = false;
		fadeStartTime = currentTime;
	} else if (!shouldShow && wasShowing) {
		isFadingIn = false;
		isFadingOut = true;
		fadeStartTime = currentTime;
	}

	wasShowing = shouldShow;

	// Calculate alpha based on fade state
	float alpha = 1.0f;
	if (isFadingIn) {
		float fadeProgress = (currentTime - fadeStartTime) / fadeDuration;
		if (fadeProgress >= 1.0f) {
			alpha = 1.0f;
			isFadingIn = false;
		} else {
			alpha = fadeProgress;
		}
	} else if (isFadingOut) {
		float fadeProgress = GetFadeToBlackProgress(30.0f);
		if (fadeProgress >= 1.0f) {
			alpha = 0.0f;
			isFadingOut = false;
			return;
		} else {
			alpha = 1.0f - fadeProgress;
		}
	} else if (!shouldShow) {
		return;
	}

	// Build version string
	std::string versionDisplay = " Crimson " + std::string(CrimsonVersion::Text());

	ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	// Offset from the right edge — larger than the RedOrb counter (~38) to keep distance
	float edgeOffsetX = 60.0f * scaleFactorY;
	float edgeOffsetY = 30.0f * scaleFactorY;

	ImFont* font = g_ImGuiFont_Benguiat[20.0f];
	ImGui::PushFont(font);
	ImVec2 textSize = ImGui::CalcTextSize(versionDisplay.c_str());

	// Window size and position - bottom right corner, with generous right offset
	ImVec2 windowSize = ImVec2(textSize.x + 30.0f * scaleFactorY, 100.0f * scaleFactorY);
	ImVec2 windowPos = ImVec2(displaySize.x - windowSize.x - edgeOffsetX, displaySize.y - windowSize.y - edgeOffsetY);

	ImGui::SetNextWindowSize(windowSize);
	ImGui::SetNextWindowPos(windowPos);

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	ImGui::Begin("MissionResultVersionWindow", nullptr, windowFlags);

	ImGui::SetWindowFontScale(scaleFactorY);

	// Apply alpha to text color
	ImU32 alphaPacked = (ImU32)(alpha * 255.0f);
	ImU32 textColor = (0xD5D9DBFF & 0x00FFFFFF) | (alphaPacked << 24);

	ImVec2 textPos = ImVec2(0.0f, (windowSize.y - textSize.y * scaleFactorY) / 2.0f);
	ImGui::SetCursorScreenPos(ImGui::GetWindowPos() + textPos);
	ImGui::TextColored(ImColor(textColor), "%s", versionDisplay.c_str());

	ImGui::End();
	ImGui::PopFont();
}

void RenderMissionResultCheatsUsed() {
	using namespace UI;
	const char* missionResultGameModeString = nullptr;
	std::string customModeDisplay;
	ImU32 gameModeStringColor = 0;
	auto defaultFontSize = g_UIContext.DefaultFontSize;
	ImVec2 windowSize = ImVec2(1300.0f * scaleFactorY, 230.0f * scaleFactorY);
	ImVec2 windowPos = ImVec2(
		(g_uiSize.x - windowSize.x) * 0.5f + (1200.0f * scaleFactorY),
		scaleFactorY / 2 + (347.0f * scaleFactorY)
	);

	// We use this to identify whether or not we're in the exact Mission Result Screen
	uint32 inMissionResultScreenInt = *reinterpret_cast<uint32*>(appBaseAddr + 0x5CF9A0);
	bool inMissionResultScreen = inMissionResultScreenInt == 0x14FD80 ? true : false;
	bool shouldShow = (g_scene == SCENE::MISSION_RESULT && inMissionResultScreen);

	// Static variables to track fade state
	static bool wasShowing = false;
	static float fadeStartTime = 0.0f;
	static bool isFadingIn = false;
	static bool isFadingOut = false;

	float currentTime = ImGui::GetTime();
	const float fadeDuration = 1.0f; // 1 second fade

	// Handle fade state transitions
	if (shouldShow && !wasShowing) {
		// Start fade in
		isFadingIn = true;
		isFadingOut = false;
		fadeStartTime = currentTime;
	} else if (!shouldShow && wasShowing) {
		// Start fade out
		isFadingIn = false;
		isFadingOut = true;
		fadeStartTime = currentTime;
	}

	wasShowing = shouldShow;

	// Calculate alpha based on fade state
	float alpha = 1.0f;
	if (isFadingIn) {
		float fadeProgress = (currentTime - fadeStartTime) / fadeDuration;
		if (fadeProgress >= 1.0f) {
			alpha = 1.0f;
			isFadingIn = false;
		} else {
			alpha = fadeProgress;
		}
	} else if (isFadingOut) {
		float fadeProgress = GetFadeToBlackProgress(30.0f);
		if (fadeProgress >= 1.0f) {
			alpha = 0.0f;
			isFadingOut = false;
			return; // Completely faded out, stop rendering
		} else {
			alpha = 1.0f - fadeProgress;
		}
	} else if (!shouldShow) {
		return; // Not showing and not fading, don't render
	}

	// Helper function to apply alpha to color
	auto applyAlpha = [alpha](ImU32 color) -> ImU32 {
		ImU32 a = (ImU32)(alpha * 255.0f);
		return (color & 0x00FFFFFF) | (a << 24);
		};

	switch (gameModeData.missionResultGameMode) {
	case GAMEMODEPRESETS::VANILLA:
		missionResultGameModeString = gameModeData.names[GAMEMODEPRESETS::VANILLA].c_str();
		gameModeStringColor = applyAlpha(0xFFFFFFFF);
		break;

	case GAMEMODEPRESETS::STYLE_SWITCHER:
		missionResultGameModeString = gameModeData.names[GAMEMODEPRESETS::STYLE_SWITCHER].c_str();
		gameModeStringColor = applyAlpha(SwapColorEndianness(0xE8BA18FF));
		break;

	case GAMEMODEPRESETS::CRIMSON:
		missionResultGameModeString = gameModeData.names[GAMEMODEPRESETS::CRIMSON].c_str();
		gameModeStringColor = applyAlpha(SwapColorEndianness(0xDA1B53FF));
		break;

	case GAMEMODEPRESETS::CUSTOM:
		customModeDisplay = CrimsonGameModes::GetCustomModeDisplayName(gameModeData.missionResultCustomSlot);
		missionResultGameModeString = customModeDisplay.c_str();
		gameModeStringColor = applyAlpha(SwapColorEndianness(0x4050FFFF));
		break;

	case GAMEMODEPRESETS::UNRATED:
		missionResultGameModeString = gameModeData.names[GAMEMODEPRESETS::UNRATED].c_str();
		gameModeStringColor = applyAlpha(0xFFFFFFFF);
		break;

	default:
		missionResultGameModeString = "Unknown";
		gameModeStringColor = applyAlpha(0xFFFFFFFF);
		break;
	}

	// Apply alpha to ImGui style
	ImGui::PushStyleColor(ImGuiCol_Text, applyAlpha(0xD5D9DBFF));

	ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(windowSize + ImVec2(50.0f, 50.0f), ImGuiCond_Always);

	if (ImGui::Begin("MissionResultCheatsUsed", nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground)) {

		ImGui::SetWindowFontScale(scaleFactorY);

		ImFont* font = UI::g_ImGuiFont_Benguiat[40.0f];
		ImGui::PushFont(font);

		if (gameModeData.missionUsedCheats.size() > 0)
			ImGui::Text("CHEATS USED:");

		for (auto cheat : gameModeData.missionUsedCheats) {
			ImGui::PushFont(g_ImGuiFont_Benguiat[23.0f]);
			ImGui::Text("%s", gameModeData.cheatsNames[cheat].c_str());
			ImGui::PopFont();
		}

		ImGui::PopFont();
	}

	ImGui::End();
	ImGui::PopStyleColor(); // Pop the alpha style var
}


void RenderPlayerTag(int playerIndex, PlayerActorData& actorData) {
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT) {
		return;
	}

	const auto state = activeCrimsonConfig.MultiplayerHUD.showPlayerTags;
	const bool inMultiplayer = showBars || activeConfig.Actor.playerCount > 1;
	if (activeCrimsonConfig.HudOptions.hideMainHUD ||
		state == HUDELEMENTSHOWSTATE::OFF || (state == HUDELEMENTSHOWSTATE::ONLY_IN_MP && !inMultiplayer)) {
		return;
	}

	float tagX = 0.0f;
	float tagY = 0.0f;
	float tagScale = 1.0f;
	bool alignRight = false;
	const bool hud2Tag = CrimsonHUD::DanteHUD2PlayerTagPlacement(playerIndex, tagX, tagY, tagScale);
	if (!hud2Tag && !HUD_PlayerTagAnchor(playerIndex, g_uiSize.x, g_uiSize.y, tagX, tagY, tagScale, alignRight)) {
		return;
	}

	ImGui::SetNextWindowPos(ImVec2(tagX, tagY), ImGuiCond_Always, ImVec2(alignRight ? 1.0f : 0.0f, 0.0f));

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0, 0));

	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));

	ImGuiWindowFlags windowFlags =
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	std::string label = "PlayerTag " + std::to_string(playerIndex + 1);

	if (ImGui::Begin(label.c_str(), nullptr, windowFlags)) {
		// Splitscreen: keep the tag inside its own view.
		ImDrawList* drawList = ImGui::GetWindowDrawList();
		float minX, minY, maxX, maxY;
		const bool clipped = CrimsonSplitscreen::ViewRect(playerIndex, g_uiSize.x, g_uiSize.y, minX, minY, maxX, maxY);
		if (clipped) {
			drawList->PushClipRect(ImVec2(minX, minY), ImVec2(maxX, maxY), true);
		}

		const float scale = scaleFactorY * tagScale;
		ImGui::SetWindowFontScale(scale);

		const ImVec2 iconSize(34.0f * scale, 34.0f * scale);
		const ImVec2 iconMin = ImGui::GetCursorScreenPos();
		ImGui::Dummy(iconSize);
		CrimsonMultiplayerBars::DrawPlayerIcon(drawList, ImVec2(iconMin.x + iconSize.x * 0.5f, iconMin.y + iconSize.y * 0.5f),
			iconSize.x, playerIndex, 1.0f);
		ImGui::SameLine(0.0f, 0);
		ImGui::Text("  ");

		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[22.0f]);
		ImGui::SameLine();
		ImGui::Text(activeCrimsonConfig.PlayerProperties.playerName[playerIndex].c_str());

		// Revive prompt of a fallen player.
		if (actorData.dead) {
			ImGui::PushFont(UI::g_ImGuiFont_RussoOne[18.0f]);
			if (CrimsonGameplay::CanBeRevived(static_cast<uint8>(playerIndex))) {
				ImGui::Text("Hold start to revive");
			}
			if (auto missionDataPtr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30)) {
				auto& missionData = *reinterpret_cast<MissionData*>(missionDataPtr);
				auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
				if (sessionData.useGoldOrb) {
					ImGui::Text("Gold orbs left: %u", missionData.itemCounts[ITEM::GOLD_ORB]);
				}
			}
			ImGui::PopFont();
		}
		ImGui::PopFont();

		if (clipped) {
			drawList->PopClipRect();
		}
	}

	ImGui::End();
	ImGui::PopStyleColor();
	ImGui::PopStyleVar(4);
}

void MultiplayerBars(IDXGISwapChain* pSwapChain) {
	if (!showBars && !(activeConfig.Actor.enable && InGame())) {
		return;
	}

	if (InCutscene() || InCredits() || !activeConfig.Actor.enable || g_inGameCutscene ) {
		return;
	}

	uint8 playerCount = (showBars) ? PLAYER_COUNT : activeConfig.Actor.playerCount;

	int minimum = 1;



	old_for_all(uint8, playerIndex, playerCount) {

		if (activeCrimsonConfig.MultiplayerBarsWorldSpace.show1PBar == HUDELEMENTSHOWSTATE::OFF) {
			minimum = 1;
		}
		else if ((activeCrimsonConfig.MultiplayerBarsWorldSpace.show1PBar == HUDELEMENTSHOWSTATE::ONLY_IN_MP
			&& activeConfig.Actor.playerCount > 1) ||
			(activeCrimsonConfig.MultiplayerBarsWorldSpace.show1PBar == HUDELEMENTSHOWSTATE::ALWAYS)) {
			minimum = 0;
		}

		if (playerIndex >= minimum) {


			float hit = 0.75f;
			float magic = 0.5f;

			[&]() {
				auto& playerData = GetPlayerData(playerIndex);

				auto& characterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
				auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);

				auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
				auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

				auto& leadCharacterData = GetCharacterData(playerIndex, 0, ENTITY::MAIN);
				auto& leadNewActorData = GetNewActorData(playerIndex, 0, ENTITY::MAIN);

				auto& mainCharacterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
				auto& mainNewActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);


				if (activeCharacterData.character >= CHARACTER::MAX) {
					hit = 1.0f;
					magic = 1.0f;

					return;
				}

				if (!activeNewActorData.baseAddr) {
					return;
				}
				auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
				auto playerIndex = activeActorData.newPlayerIndex;

				hit = (activeActorData.hitPoints / activeActorData.maxHitPoints);
				magic = (activeActorData.magicPoints / activeActorData.maxMagicPoints);

				// Splitscreen: every view gets its own copy of the player's bar / out-of-view icon.
				if (showBars || activeCrimsonConfig.MultiplayerBarsWorldSpace.show) {
					CrimsonHUD::WorldSpacePlayerIcons(activeActorData, barsNames[playerIndex]);
				}

				//WorldSpaceWeaponWheelsController2P(activeActorData, pSwapChain);
				}();
		}

		auto& playerData = GetPlayerData(playerIndex);
		auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

		if (!activeNewActorData.baseAddr) {
			continue;
		}
		auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);

		// The cockpit of every player is the original HUD (HUD.cpp); only the name tag beside it is drawn here.
		RenderPlayerTag(playerIndex, activeActorData);
	}
}

void BarsSection(size_t defaultFontSize) {

	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;


		if (ImGui::BeginTable("MultiplayerBarsOptionsTable", 2)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth * 0.5f);
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			GUI_Title("PLAYER TAGS");

			ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

			ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);

			ImGui::PushItemWidth(itemWidth);
			UI::ComboMapValue2("Show Player Tags", hudElementShowStateNames, hudElementShowStateMap,
				activeCrimsonConfig.MultiplayerHUD.showPlayerTags,
				queuedCrimsonConfig.MultiplayerHUD.showPlayerTags);
			ImGui::PopItemWidth();

			ImGui::PopStyleColor();
			ImGui::PopFont();


			ImGui::TableNextColumn();

			GUI_TitleCheckbox2("WORLD SPACE MULTIPLAYER BARS", activeCrimsonConfig.MultiplayerBarsWorldSpace.show,
				queuedCrimsonConfig.MultiplayerBarsWorldSpace.show, true);

			ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

			ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);

			ImGui::PushItemWidth(itemWidth);
			UI::ComboMapValue2("Show 1P Bar", hudElementShowStateNames, hudElementShowStateMap,
				activeCrimsonConfig.MultiplayerBarsWorldSpace.show1PBar,
				queuedCrimsonConfig.MultiplayerBarsWorldSpace.show1PBar);
			ImGui::PopItemWidth();

			GUI_Checkbox2("Out of View Icons",
				activeCrimsonConfig.MultiplayerBarsWorldSpace.showOutOfViewIcons,
				queuedCrimsonConfig.MultiplayerBarsWorldSpace.showOutOfViewIcons);
			GUI_Checkbox2("Show Player Names",
				activeCrimsonConfig.MultiplayerBarsWorldSpace.showPlayerNames,
				queuedCrimsonConfig.MultiplayerBarsWorldSpace.showPlayerNames);
			GUI_Checkbox2("Distance Color Shift",
				activeCrimsonConfig.MultiplayerBarsWorldSpace.hpDistanceColorShift,
				queuedCrimsonConfig.MultiplayerBarsWorldSpace.hpDistanceColorShift);

			ImGui::PopFont();

			ImGui::PopStyleColor();
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::EndTable();
		}
	}


}

#pragma endregion

#pragma region Boss Rush

void BossRushSection(size_t defaultFontSize) {

	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowWidth = 30.0f * queuedConfig.globalScale;
	const float rowWidth2 = 40.0f * queuedConfig.globalScale;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);

	GUI_Checkbox2("BOSS RUSH", activeConfig.BossRush.enable, queuedConfig.BossRush.enable);

	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);


	ImGui::PushItemWidth(itemWidth);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::Text("");

	// 	if (GUI_ResetButton()) {
	// 		CopyMemory(&queuedConfig.BossRush, &defaultConfig.BossRush, sizeof(queuedConfig.BossRush));
	// 		CopyMemory(&activeConfig.BossRush, &queuedConfig.BossRush, sizeof(activeConfig.BossRush));
	// 	}

	if (ImGui::BeginTable("BossRushTable", 2)) {

		ImGui::TableSetupColumn("c1", 0, columnWidth);
		ImGui::TableNextRow(0, rowWidth);
		ImGui::TableNextColumn();

		ImGui::Text("Mission 5");

		ImGui::TableNextColumn();
		ImGui::Text("Mission 12");

		ImGui::TableNextRow(0, rowWidth);
		ImGui::TableNextColumn();

		GUI_Checkbox2("Skip Jester", activeConfig.BossRush.Mission5.skipJester, queuedConfig.BossRush.Mission5.skipJester);

		ImGui::TableNextColumn();
		GUI_Checkbox2("Skip Jester", activeConfig.BossRush.Mission12.skipJester, queuedConfig.BossRush.Mission12.skipJester);

		ImGui::TableNextRow(0, rowWidth2);
		ImGui::TableNextColumn();

		ImGui::TableNextColumn();
		GUI_Checkbox2(
			"Skip Geryon Part 1", activeConfig.BossRush.Mission12.skipGeryonPart1, queuedConfig.BossRush.Mission12.skipGeryonPart1);

		ImGui::TableNextRow(0, rowWidth);
		ImGui::TableNextColumn();

		ImGui::Text("Mission 17");

		ImGui::TableNextColumn();
		ImGui::Text("Mission 19");

		ImGui::TableNextRow(0, rowWidth);
		ImGui::TableNextColumn();

		GUI_Checkbox2("Skip Jester", activeConfig.BossRush.Mission17.skipJester, queuedConfig.BossRush.Mission17.skipJester);

		ImGui::TableNextColumn();

		GUI_Checkbox2(
			"Skip Arkham Part 1", activeConfig.BossRush.Mission19.skipArkhamPart1, queuedConfig.BossRush.Mission19.skipArkhamPart1);

		GUI_Checkbox2(
			"Skip Arkham Part 2", activeConfig.BossRush.Mission19.skipArkhamPart2, queuedConfig.BossRush.Mission19.skipArkhamPart2);

		ImGui::EndTable();

	}

	ImGui::PopFont();
	ImGui::PopItemWidth();
	ImGui::PopStyleColor();

}

#pragma endregion

#pragma region Camera

const char* cameraAutoAdjustNames[] = {
	"Default",
	"Manual",
	"Disable",
};

void CameraSection(size_t defaultFontSize) {
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::PushItemWidth(itemWidth);

	float smallerComboMult = 0.7f;

	{
		GUI_Title("GENERAL CAMERA OPTIONS");
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;

		if (ImGui::BeginTable("CameraOptionsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.7f);
			GUI_InputDefault2("FOV Multiplier", activeCrimsonConfig.Camera.fovMultiplier, queuedCrimsonConfig.Camera.fovMultiplier, defaultCrimsonConfig.Camera.fovMultiplier, 0.1f, "%g",
				ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.7f);
			ImGui::BeginGroup();
			GUI_InputDefault2("Cutscene FOV Multiplier", activeCrimsonConfig.Camera.cutsceneFovMultiplier,
				queuedCrimsonConfig.Camera.cutsceneFovMultiplier, defaultCrimsonConfig.Camera.cutsceneFovMultiplier, 0.1f, "%g",
				ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::EndGroup();
			OptionHelpRecordHover("Cutscene FOV Multiplier");
			if (OptionHelpHovered()) {
				OptionTooltip("FOV multiplier for the scripted camera used by cutscenes.\n"
					"(Default: 1)");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.1f);
			UI::Combo2("Follow-Up Speed", cameraFollowUpSpeedNames, activeCrimsonConfig.Camera.followUpSpd, queuedCrimsonConfig.Camera.followUpSpd);
			ImGui::PopItemWidth();

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			GUI_PushDisable(activeCrimsonConfig.Camera.panoramicCam);
			ImGui::PushItemWidth(itemWidth * 1.1f);
			UI::Combo2("Distance", cameraDistanceNames, activeCrimsonConfig.Camera.distance, queuedCrimsonConfig.Camera.distance);
			OptionHelpRecordHover("Distance");
			if (OptionHelpHovered()) {
				OptionTooltip("Camera Distance relative to the player outside Lock-On.\n"
					"\n"
					"Dynamic Option adjusts based on whether player is airborne.");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.1f);
			UI::Combo2(
				"LockOn Distance", cameraLockOnDistanceNames, activeCrimsonConfig.Camera.lockOnDistance, queuedCrimsonConfig.Camera.lockOnDistance);
			OptionHelpRecordHover("LockOn Distance");
			if (OptionHelpHovered()) {
				OptionTooltip("Camera Distance relative to the player in Lock-On.\n"
					"\n"
					"Dynamic Option adjusts based on whether player is airborne.");
			}
			ImGui::PopItemWidth();
			GUI_PopDisable(activeCrimsonConfig.Camera.panoramicCam);

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.1f);
			UI::Combo2("Vertical Tilt", cameraTiltNames, activeCrimsonConfig.Camera.verticalTilt, queuedCrimsonConfig.Camera.verticalTilt);
			ImGui::PopItemWidth();

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			UI::Combo2<uint8>("Auto-Adjust", cameraAutoAdjustNames, activeCrimsonConfig.Camera.autoAdjust, queuedCrimsonConfig.Camera.autoAdjust);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.87f);
			UI::ComboMapValue2("Camera Centering", rightStickCenterCamNames, rightStickCenterCamMap,
				activeCrimsonConfig.Camera.rightStickCameraCentering, queuedCrimsonConfig.Camera.rightStickCameraCentering);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.27f);
			UI::ComboMapValue2("Camera Shake", cameraShakeNames, cameraShakeMap,
				activeCrimsonConfig.Camera.cameraShake, queuedCrimsonConfig.Camera.cameraShake);
			ImGui::PopItemWidth();

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Disable Boss Camera", activeCrimsonConfig.Camera.disableBossCamera, queuedCrimsonConfig.Camera.disableBossCamera)) {
				Camera::ToggleDisableBossCamera(activeCrimsonConfig.Camera.disableBossCamera);
			}

			ImGui::EndTable();
		}

		ImGui::Text("");

		GUI_Title("CONTROLLER CAMERA");
		ImGui::TextDisabled("Player 1");
		OptionHelpRecordHover("Player 1");
		if (OptionHelpHovered()) {
			OptionTooltip("Players 2-4 set theirs in Button Configuration.");
		}

		if (ImGui::BeginTable("ControllerCameraTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			UI::Combo2<uint8>("Orbit Mode", cameraOrbitModeNames, activeCrimsonConfig.Camera.orbitMode, queuedCrimsonConfig.Camera.orbitMode);
			OptionHelpRecordHover("Orbit Mode");
			if (OptionHelpHovered()) {
				OptionTooltip("Right stick camera in Third Person Camera sections.\n"
					"Locked Off: the right stick turns the camera and up/down snaps the tilt.\n"
					"Full Orbit: the right stick turns and tilts the camera freely, like the mouse.\n"
					"Off (Vanilla): uses the game's right-stick camera.");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.1f);
			GUI_Slider2<uint8>("Sensitivity##Pad", activeCrimsonConfig.Camera.sensitivityLevel, queuedCrimsonConfig.Camera.sensitivityLevel, 0, 10);
			if (OptionHelpHovered()) {
				OptionTooltip("0 is vanilla, 5 is the default.");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Invert X##Pad", activeCrimsonConfig.Camera.invertX, queuedCrimsonConfig.Camera.invertX)) {
				Camera::ToggleInvertX(activeCrimsonConfig.Camera.invertX);
			}

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			GUI_PushDisable(activeCrimsonConfig.Camera.orbitMode != ORBITMODE::FULL_ORBIT);
			ImGui::PushItemWidth(itemWidth * 1.1f);
			GUI_Slider2Float("Acceleration##Pad", activeCrimsonConfig.Camera.acceleration, queuedCrimsonConfig.Camera.acceleration,
				CrimsonMouseCamera::MIN_ACCELERATION, CrimsonMouseCamera::MAX_ACCELERATION, 0.05f, "%.2f");
			if (OptionHelpHovered()) {
				OptionTooltip("Full Orbit only. Response curve, eases the start of a right stick push so small movements aim finer, 1 is linear.");
			}
			ImGui::PopItemWidth();
			GUI_PopDisable(activeCrimsonConfig.Camera.orbitMode != ORBITMODE::FULL_ORBIT);

			ImGui::TableNextColumn();

			GUI_PushDisable(activeCrimsonConfig.Camera.orbitMode != ORBITMODE::FULL_ORBIT);
			ImGui::PushItemWidth(itemWidth * 1.1f);
			GUI_Slider2Float("Smoothing (ms)##Pad", activeCrimsonConfig.Camera.smoothingMs, queuedCrimsonConfig.Camera.smoothingMs,
				0.0f, CrimsonMouseCamera::MAX_SMOOTHING_MS, 1.0f, "%.0f ms");
			if (OptionHelpHovered()) {
				OptionTooltip("Full Orbit only. Eases the stick's turn over time, 0 turns it off.");
			}
			ImGui::PopItemWidth();
			GUI_PopDisable(activeCrimsonConfig.Camera.orbitMode != ORBITMODE::FULL_ORBIT);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Invert Y##Pad", activeCrimsonConfig.Camera.invertY, queuedCrimsonConfig.Camera.invertY);
			if (OptionHelpHovered()) {
				OptionTooltip("Inverts the right stick's vertical camera tilt.");
			}

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			GUI_PushDisable(activeCrimsonConfig.Camera.orbitMode != ORBITMODE::FULL_ORBIT);
			GUI_Checkbox2("Auto-Center Vertically##Pad", activeCrimsonConfig.Camera.autoCenterVertical, queuedCrimsonConfig.Camera.autoCenterVertical);
			if (OptionHelpHovered()) {
				OptionTooltip("Full Orbit only. Eases the right stick's vertical tilt back to the default after a second without camera input.");
			}
			GUI_PopDisable(activeCrimsonConfig.Camera.orbitMode != ORBITMODE::FULL_ORBIT);

			ImGui::EndTable();
		}

		ImGui::Text("");

		GUI_Title("MOUSE CAMERA");

		GUI_PushDisable(!activeCrimsonInput.mouseSupport);
		if (ImGui::BeginTable("MouseCameraTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.1f);
			GUI_Slider2<uint8>("Sensitivity##Mouse", activeCrimsonInput.mouseSensitivityLevel, queuedCrimsonInput.mouseSensitivityLevel, 0, 10);
			if (OptionHelpHovered()) {
				OptionTooltip("Mouse look speed.");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.1f);
			GUI_Slider2Float("Acceleration##Mouse", activeCrimsonInput.mouseAcceleration, queuedCrimsonInput.mouseAcceleration,
				CrimsonMouseCamera::MIN_ACCELERATION, CrimsonMouseCamera::MAX_ACCELERATION, 0.05f, "%.2f");
			if (OptionHelpHovered()) {
				OptionTooltip("Slow mouse movements turn less and fast movements turn more. 1 is linear.");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.1f);
			GUI_Slider2Float("Smoothing (ms)##Mouse", activeCrimsonInput.mouseSmoothingMs, queuedCrimsonInput.mouseSmoothingMs,
				0.0f, CrimsonMouseCamera::MAX_SMOOTHING_MS, 1.0f, "%.0f ms");
			if (OptionHelpHovered()) {
				OptionTooltip("Eases the mouse turn over time, 0 turns it off.");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			GUI_Checkbox2("Invert X##Mouse", activeCrimsonInput.mouseInvertX, queuedCrimsonInput.mouseInvertX);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Invert Y##Mouse", activeCrimsonInput.mouseInvertY, queuedCrimsonInput.mouseInvertY);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Auto-Center Vertically##Mouse", activeCrimsonInput.mouseAutoCenterVertical, queuedCrimsonInput.mouseAutoCenterVertical);

			ImGui::EndTable();
		}
		GUI_PopDisable(!activeCrimsonInput.mouseSupport);

		ImGui::Text("");

		GUI_Title("ADVANCED CAMERA OPTIONS");

		if (ImGui::BeginTable("AdvancedCameraOptionsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			GUI_Checkbox2("Third Person Camera", activeCrimsonConfig.Camera.thirdPersonCamera, queuedCrimsonConfig.Camera.thirdPersonCamera);
			if (OptionHelpHovered()) {
				OptionTooltip("Replaces (almost) every Fixed Camera with the Third Person Camera, switching to Fixed Angles when apropriate.\n"
					"The Shared Camera in Multiplayer always uses the Third Person Camera.");
			}

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Panoramic Camera", activeCrimsonConfig.Camera.panoramicCam, queuedCrimsonConfig.Camera.panoramicCam)) {
				activeCrimsonConfig.Camera.distance = 2;
				queuedCrimsonConfig.Camera.distance = 2;

				activeCrimsonConfig.Camera.lockOnDistance = 2;
				queuedCrimsonConfig.Camera.lockOnDistance = 2;
			}
			if (OptionHelpHovered()) {
				OptionTooltip("A dynamic camera mode designed to enhance in-combat readability. Distances itself based on enemies' positioning.");
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("Shared Camera in Single Player", activeCrimsonConfig.Camera.singlePlayerSharedCamera, queuedCrimsonConfig.Camera.singlePlayerSharedCamera);
			if (OptionHelpHovered()) {
				OptionTooltip("Uses the Shared Camera, which frames every playable character, while Doppelganger is summoned\n"
					"in Single Player.");
			}

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 1.27f);
			UI::Combo2("Multiplayer Camera", multiplayerCameraNames, activeCrimsonConfig.Camera.multiplayerCameraMode, queuedCrimsonConfig.Camera.multiplayerCameraMode);
			OptionHelpRecordHover("Multiplayer Camera");
			if (OptionHelpHovered()) {
				OptionTooltip("Default camera of multiplayer sessions.\n"
					"\n"
					"Splitscreen: every player gets their own view.\n"
					"Shared Camera: a single camera frames every player.\n"
					"Single Player Camera: the camera follows Player 1 only.\n"
					"\n"
					"Can be switched during a multiplayer session with the Toggle Multiplayer Camera hotkey (Hotkeys tab).");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			GUI_Checkbox2("Wall Pull-In", activeCrimsonConfig.Camera.wallPullIn, queuedCrimsonConfig.Camera.wallPullIn);
			if (OptionHelpHovered()) {
				OptionTooltip("When the Third Person Camera hits a wall, it moves closer to the character instead of getting stuck,\n"
					"so it can keep rotating around them.");
			}

			ImGui::EndTable();
		}

		ImGui::Text("");

		GUI_Title("CAMERA PRESETS");

		if (GUI_Button("Vanilla")) {
			activeCrimsonConfig.Camera.distance = 0;
			queuedCrimsonConfig.Camera.distance = 0;

			activeCrimsonConfig.Camera.lockOnDistance = 0;
			queuedCrimsonConfig.Camera.lockOnDistance = 0;

			activeCrimsonConfig.Camera.verticalTilt = 0;
			queuedCrimsonConfig.Camera.verticalTilt = 0;

			activeCrimsonConfig.Camera.fovMultiplier = 1.0f;
			queuedCrimsonConfig.Camera.fovMultiplier = 1.0f;

			activeCrimsonConfig.Camera.cutsceneFovMultiplier = 1.0f;
			queuedCrimsonConfig.Camera.cutsceneFovMultiplier = 1.0f;

			activeCrimsonConfig.Camera.invertX = true;
			queuedCrimsonConfig.Camera.invertX = true;

			activeCrimsonConfig.Camera.invertY = false;
			queuedCrimsonConfig.Camera.invertY = false;

			activeCrimsonConfig.Camera.orbitMode = ORBITMODE::OFF;
			queuedCrimsonConfig.Camera.orbitMode = ORBITMODE::OFF;

			activeCrimsonConfig.Camera.autoCenterVertical = true;
			queuedCrimsonConfig.Camera.autoCenterVertical = true;

			activeCrimsonConfig.Camera.rightStickCameraCentering = 2;
			queuedCrimsonConfig.Camera.rightStickCameraCentering = 2;

			activeCrimsonConfig.Camera.followUpSpd = 0;
			queuedCrimsonConfig.Camera.followUpSpd = 0;

			activeCrimsonConfig.Camera.autoAdjust = 0;
			queuedCrimsonConfig.Camera.autoAdjust = 0;

			activeCrimsonConfig.Camera.cameraShake = CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM;
			queuedCrimsonConfig.Camera.cameraShake = CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM;

			activeCrimsonConfig.Camera.thirdPersonCamera = false;
			queuedCrimsonConfig.Camera.thirdPersonCamera = false;

			activeCrimsonConfig.Camera.panoramicCam = false;
			queuedCrimsonConfig.Camera.panoramicCam = false;

			activeCrimsonConfig.Camera.disableBossCamera = false;
			queuedCrimsonConfig.Camera.disableBossCamera = false;

			activeCrimsonConfig.Camera.singlePlayerSharedCamera = true;
			queuedCrimsonConfig.Camera.singlePlayerSharedCamera = true;

			activeCrimsonConfig.Camera.wallPullIn = false;
			queuedCrimsonConfig.Camera.wallPullIn = false;
		}

		ImGui::SameLine();

		if (GUI_Button("Vanilla Quality of Life")) {
			activeCrimsonConfig.Camera.distance = 2;
			queuedCrimsonConfig.Camera.distance = 2;

			activeCrimsonConfig.Camera.lockOnDistance = 0;
			queuedCrimsonConfig.Camera.lockOnDistance = 0;

			activeCrimsonConfig.Camera.verticalTilt = 0;
			queuedCrimsonConfig.Camera.verticalTilt = 0;

			activeCrimsonConfig.Camera.fovMultiplier = 1.0f;
			queuedCrimsonConfig.Camera.fovMultiplier = 1.0f;

			activeCrimsonConfig.Camera.cutsceneFovMultiplier = 1.0f;
			queuedCrimsonConfig.Camera.cutsceneFovMultiplier = 1.0f;

			activeCrimsonConfig.Camera.invertX = true;
			queuedCrimsonConfig.Camera.invertX = true;

			activeCrimsonConfig.Camera.invertY = false;
			queuedCrimsonConfig.Camera.invertY = false;

			activeCrimsonConfig.Camera.orbitMode = ORBITMODE::LOCKED_OFF;
			queuedCrimsonConfig.Camera.orbitMode = ORBITMODE::LOCKED_OFF;

			activeCrimsonConfig.Camera.autoCenterVertical = true;
			queuedCrimsonConfig.Camera.autoCenterVertical = true;

			activeCrimsonConfig.Camera.rightStickCameraCentering = 2;
			queuedCrimsonConfig.Camera.rightStickCameraCentering = 2;

			activeCrimsonConfig.Camera.followUpSpd = 0;
			queuedCrimsonConfig.Camera.followUpSpd = 0;

			activeCrimsonConfig.Camera.autoAdjust = 0;
			queuedCrimsonConfig.Camera.autoAdjust = 0;

			activeCrimsonConfig.Camera.cameraShake = CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM;
			queuedCrimsonConfig.Camera.cameraShake = CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM;

			activeCrimsonConfig.Camera.thirdPersonCamera = false;
			queuedCrimsonConfig.Camera.thirdPersonCamera = false;

			activeCrimsonConfig.Camera.panoramicCam = false;
			queuedCrimsonConfig.Camera.panoramicCam = false;

			activeCrimsonConfig.Camera.disableBossCamera = false;
			queuedCrimsonConfig.Camera.disableBossCamera = false;

			activeCrimsonConfig.Camera.singlePlayerSharedCamera = true;
			queuedCrimsonConfig.Camera.singlePlayerSharedCamera = true;

			activeCrimsonConfig.Camera.wallPullIn = true;
			queuedCrimsonConfig.Camera.wallPullIn = true;
		}

		ImGui::SameLine();

		if (GUI_Button("Crimson")) {
			activeCrimsonConfig.Camera.distance = 2;
			queuedCrimsonConfig.Camera.distance = 2;

			activeCrimsonConfig.Camera.lockOnDistance = 2;
			queuedCrimsonConfig.Camera.lockOnDistance = 2;

			activeCrimsonConfig.Camera.verticalTilt = 0;
			queuedCrimsonConfig.Camera.verticalTilt = 0;

			activeCrimsonConfig.Camera.fovMultiplier = 1.2f;
			queuedCrimsonConfig.Camera.fovMultiplier = 1.2f;

			activeCrimsonConfig.Camera.cutsceneFovMultiplier = 1.0f;
			queuedCrimsonConfig.Camera.cutsceneFovMultiplier = 1.0f;

			activeCrimsonConfig.Camera.invertX = true;
			queuedCrimsonConfig.Camera.invertX = true;

			activeCrimsonConfig.Camera.invertY = false;
			queuedCrimsonConfig.Camera.invertY = false;

			activeCrimsonConfig.Camera.orbitMode = ORBITMODE::FULL_ORBIT;
			queuedCrimsonConfig.Camera.orbitMode = ORBITMODE::FULL_ORBIT;

			activeCrimsonConfig.Camera.autoCenterVertical = true;
			queuedCrimsonConfig.Camera.autoCenterVertical = true;

			activeCrimsonConfig.Camera.rightStickCameraCentering = 1;
			queuedCrimsonConfig.Camera.rightStickCameraCentering = 1;

			activeCrimsonConfig.Camera.followUpSpd = 0;
			queuedCrimsonConfig.Camera.followUpSpd = 0;

			activeCrimsonConfig.Camera.autoAdjust = 0;
			queuedCrimsonConfig.Camera.autoAdjust = 0;

			activeCrimsonConfig.Camera.cameraShake = CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM;
			queuedCrimsonConfig.Camera.cameraShake = CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM;

			activeCrimsonConfig.Camera.thirdPersonCamera = true;
			queuedCrimsonConfig.Camera.thirdPersonCamera = true;

			activeCrimsonConfig.Camera.panoramicCam = false;
			queuedCrimsonConfig.Camera.panoramicCam = false;

			activeCrimsonConfig.Camera.disableBossCamera = false;
			queuedCrimsonConfig.Camera.disableBossCamera = false;

			activeCrimsonConfig.Camera.singlePlayerSharedCamera = true;
			queuedCrimsonConfig.Camera.singlePlayerSharedCamera = true;

			activeCrimsonConfig.Camera.wallPullIn = true;
			queuedCrimsonConfig.Camera.wallPullIn = true;
		}
	}

	ImGui::Text("");

	if (activeCrimsonGameplay.Debug.debugTools) {
		auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
		if (!pool_4449 || !pool_4449[147]) {
			return;
		}
		auto& cameraData = *reinterpret_cast<CameraData*>(pool_4449[147]);

		GUI_Title("LIVE CAMERA READINGS");

		ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);

		if (g_scene == SCENE::GAME) {
			auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
			if (pool_4449 && pool_4449[147]) {
				auto& cameraData = *reinterpret_cast<CameraData*>(pool_4449[147]);

				ImGui::PushItemWidth(itemWidth * 0.8f);

				const float columnWidth = 0.5f * queuedConfig.globalScale;
				const float rowWidth = 40.0f * queuedConfig.globalScale;

				if (ImGui::BeginTable("LiveCameraReadingsTable", 3)) {

					ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
					ImGui::TableNextRow(0, rowWidth);
					ImGui::TableNextColumn();
					ImGui::PushItemWidth(itemWidth * 0.8f);
					GUI_Input("FOV", cameraData.fov, 0.1f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
					ImGui::PopItemWidth();
					ImGui::Text("");

					ImGui::TableNextRow(0, rowWidth);
					ImGui::TableNextColumn();

					for (int index = 0; index < countof(cameraData.data); index++) {
						if (index > 0) {
							ImGui::TableNextColumn();
						}

						ImGui::PushItemWidth(itemWidth * 0.8f);
						ImGui::Text(dataNames[index]);
						GUI_Input("X", cameraData.data[index].x, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
						GUI_Input("Y", cameraData.data[index].y, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
						GUI_Input("Z", cameraData.data[index].z, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
						GUI_Input("A", cameraData.data[index].a, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
						ImGui::Text("");
						ImGui::PopItemWidth();
					}

					ImGui::TableNextRow(0, rowWidth);
					ImGui::TableNextColumn();

					GUI_Input("Height", cameraData.height, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

					ImGui::TableNextColumn();

					GUI_Input("Tilt", cameraData.tilt, 0.05f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

					ImGui::TableNextRow(0, rowWidth);
					ImGui::TableNextColumn();

					GUI_Input("Distance", cameraData.distanceCam, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

					ImGui::TableNextColumn();

					GUI_Input("Distance Lock-On", cameraData.distanceLockOn, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

					ImGui::EndTable();
				}

				ImGui::PopItemWidth();
			}
		}

		ImGui::PopFont(); // Pop Roboto (defaultFontSize * 0.9f)
	}

	ImGui::PopItemWidth(); // Pop initial PushItemWidth
	ImGui::PopStyleColor(); // Pop CheckMark color
	ImGui::PopFont(); // Pop initial Roboto (defaultFontSize * 0.9f)

	ImGui::Text("");
}

#pragma endregion

#pragma region Damage

void CustomDamageSection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;

	float smallerComboMult = 0.7f;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);
	//Gui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	if (GUI_Checkbox2("CUSTOM DAMAGE CHEATS", activeCrimsonGameplay.Cheats.General.customDamage, queuedCrimsonGameplay.Cheats.General.customDamage)) {
		if (!activeCrimsonGameplay.Cheats.General.customDamage) {
			// Reset damage config to default when the checkbox is unchecked
			CopyMemory(&queuedCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult, 
				&defaultCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult, sizeof(queuedCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult));
			CopyMemory(&activeCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult, 
				&queuedCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult, sizeof(activeCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult));

			CopyMemory(&queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult,
				&defaultCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult, sizeof(queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult));
			CopyMemory(&activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult,
				&queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult, sizeof(activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult));
		}
	}
	ImGui::PopFont();
	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::Text("");

	auto DamageDataInput = [](float& active, float& queued, float& defaultVar) {
		auto defaultFontSize = UI::g_UIContext.DefaultFontSize;

		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;
		float smallerComboMult = 0.7f;

		ImGui::PushItemWidth(itemWidth * smallerComboMult);
		GUI_InputDefault2("", active, queued, defaultVar, 0.1f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::PopItemWidth();
		};

	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	{
		// Get initial cursor position for manual layout
		ImVec2 initialPos = ImGui::GetCursorPos();
		const float columnWidth = queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;
		GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.customDamage);

		ImGui::SetCursorPos(initialPos);
		// Start first table (left side)
		if (ImGui::BeginTable("DamageOptionsTable", 3)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();
			GUI_Checkbox2("Disable Player Damage", activeCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable, queuedCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable);
			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("PLAYER RECEIVED DAMAGE MULT.");
			ImGui::PopFont();
			DamageDataInput(activeCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult, 
				queuedCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult, defaultCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult);
			ImGui::SameLine();
			{
				static bool toggled = false;
				if (GUI_Button("One Hit Kills Player")) {

					if (!toggled) {
						toggled = true;
						activeCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult = queuedCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult = 500.0f;
					}
					else {
						toggled = false;
						activeCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult = queuedCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult =
							defaultCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult;
					}
				}
			}
			ImGui::TableNextColumn();

			GUI_Checkbox2("Disable Enemy Damage", activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable, queuedCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable);
			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("ENEMY RECEIVED DAMAGE MULT.");
			ImGui::PopFont();
			DamageDataInput(activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult, 
				queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult, defaultCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult);
			ImGui::SameLine();
			{
				static bool toggled = false;
				if (GUI_Button("One Hit Kills Enemy")) {

					if (!toggled) {
						toggled = true;
						activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 9999.0f;
					}
					else {
						toggled = false;
						activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 
							defaultCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult;
					}
				}
			}


			//I do not give a fuck.
			if (g_cerbDamageValue != activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult)
				g_cerbDamageValue = activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult;

			GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.customDamage);
			ImGui::EndTable();
		}
	}

	
	ImGui::PopStyleColor();
	ImGui::PopFont();
	ImGui::Text("");
}

#pragma endregion

#pragma region Dante

// @Todo: Move.
template <typename T>
void ActionData(const char* label, T(&vars)[2], T(&vars2)[2], T(&defaultVars)[2], T step = 1, const char* format = 0,
	ImGuiInputTextFlags flags = 0, float32 width = 150) {
	auto& style = ImGui::GetStyle();

	ImGui::PushItemWidth(width);
	GUI_InputDefault2("", vars[0], vars2[0], defaultVars[0], step, format, flags);
	ImGui::SameLine(0, style.ItemInnerSpacing.x);
	GUI_InputDefault2(label, vars[1], vars2[1], defaultVars[1], step, format, flags);
	ImGui::PopItemWidth();
}

#pragma endregion

#pragma region Shop

namespace Shop {

const char* tabNames[] = {
	"Dante Devil Arms",
	"Dante Guns",
	"Dante Styles",
	"Vergil Devil Arms",
	"Vergil Summoned Swords",
	"Vergil Style",
	"Items",
};

struct ShopItemHelper {
	const uint8 itemIndex;
	const uint8 buyIndex;
	const uint8 maxItemCount;
	const uint32* prices;
	const uint8 priceCount;
};


constexpr ShopItemHelper itemHelpers[] = {
	{ITEM::VITAL_STAR_SMALL, BUY::VITAL_STAR_SMALL, 30, itemVitalStarSmallPrices, static_cast<uint8>(countof(itemVitalStarSmallPrices))},
	{ITEM::VITAL_STAR_LARGE, BUY::VITAL_STAR_LARGE, 30, itemVitalStarLargePrices, static_cast<uint8>(countof(itemVitalStarLargePrices))},
	{ITEM::DEVIL_STAR, BUY::DEVIL_STAR, 10, itemDevilStarPrices, static_cast<uint8>(countof(itemDevilStarPrices))},
	{ITEM::HOLY_WATER, BUY::HOLY_WATER, 30, itemHolyWaterPrices, static_cast<uint8>(countof(itemHolyWaterPrices))},
	{ITEM::BLUE_ORB, BUY::BLUE_ORB, 6, itemBlueOrbPrices, static_cast<uint8>(countof(itemBlueOrbPrices))},
	{ITEM::PURPLE_ORB, BUY::PURPLE_ORB, 7, itemPurpleOrbPrices, static_cast<uint8>(countof(itemPurpleOrbPrices))},
	{ITEM::GOLD_ORB, BUY::GOLD_ORB, 3, itemGoldOrbPrices, static_cast<uint8>(countof(itemGoldOrbPrices))},
	{ITEM::YELLOW_ORB, BUY::YELLOW_ORB, 99, itemYellowOrbPrices, static_cast<uint8>(countof(itemYellowOrbPrices))},
};


namespace ITEM_HELPER {
enum {
	BLUE_ORB = 4,
	PURPLE_ORB,
};
};

// Function Declarations
void ShowExperienceTab(const ExpConfig::ShopUnlockEntry* entries, new_size_t entryCount, MissionData& missionData, ExpConfig::ExpData& expData);
void ShowExperienceStyleTab(const ExpConfig::ShopStyleEntry* entries, new_size_t entryCount, MissionData& missionData, ExpConfig::ExpData& expData);
void ShowItemTab(MissionData& missionData, QueuedMissionActorData& queuedMissionActorData, ActiveMissionActorData& activeMissionActorData, bool unlockDevilTrigger);
void HandleItemPurchase(uint8 itemHelperIndex, MissionData& missionData, ActiveMissionActorData& activeMissionActorData, uint32 price);
void HandleItemSale(uint8 itemHelperIndex, MissionData& missionData, ActiveMissionActorData& activeMissionActorData);
uint32 GetItemPrice(const ShopItemHelper& itemHelper, uint8 buyCount);

void ShopWindow() {
	static bool run = false;
	static std::chrono::steady_clock::time_point shopOpenedTime;
	static bool shopCooldownActive = false;

	if (!g_showShop) {
		run = false;
		shopCooldownActive = false;
		return;
	}

	auto missionDataPtr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!missionDataPtr) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(missionDataPtr);
	auto& queuedMissionActorData = *reinterpret_cast<QueuedMissionActorData*>(missionDataPtr + 0xC0);
	auto& activeMissionActorData = *reinterpret_cast<ActiveMissionActorData*>(missionDataPtr + 0x16C);

	const auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	const auto* game = (pool && pool[5]) ? reinterpret_cast<const CSceneGameMain*>(pool[5]) : nullptr;
	// The Crimson statue skips the native Customize event, so wait for the overlay pause.
	const bool staticShop = g_scene == SCENE::MISSION_START ||
		(g_scene == SCENE::GAME && game && game->event == EVENT::MAIN &&
			activeCrimsonConfig.GUI.pauseWhenOpened && g_inGUIPause);
	if (staticShop && !g_inGameCutscene && !g_inCredits && !InCutscene() &&
		CrimsonOnboarding::ShowDarkslayerUnlockNotice()) {
		return;
	}

	bool unlockDevilTrigger = (activeMissionActorData.maxMagicPoints >= 3000);

	if (!run) {
		// TODO: Play Divine Statue Track - Mia
		//PlayTrack("afs/sound/Jikushinzou.ogg");
		run = true;
		shopOpenedTime = std::chrono::steady_clock::now();
		shopCooldownActive = true;
	}

	// Check if cooldown has expired (0.2 seconds)
	if (shopCooldownActive) {
		auto now = std::chrono::steady_clock::now();
		auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - shopOpenedTime).count();
		if (elapsed >= 200) {
			shopCooldownActive = false;
		}
	}

	float width = 1500 * scaleFactorY;
	float height = 1020 * scaleFactorY;

	ImGui::SetNextWindowSize(ImVec2(width, height));
	ImGui::SetNextWindowPos(ImVec2(((g_uiSize.x - width) / 2), ((g_uiSize.y - height) / 2)));

	if (ImGuiBackFor(IMGUI_BACK::SHOP)) {
		if (!shopCooldownActive) {
			CloseShop();
			run = false;
			shopCooldownActive = false;
		}
	}

	if (ImGui::Begin("ShopWindow", 0, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) {
		ImGui::SetWindowFontScale(scaleFactorY);
		// Darken button colors for the shop UI
		ImGui::PushStyleColor(ImGuiCol_Button, UI::SwapColorEndianness(0x96183CFF));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, UI::SwapColorEndianness(0xBA1F4BFF));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, UI::SwapColorEndianness(0x70122DFF));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.10f, 0.05f, 0.05f, 0.50f));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, UI::SwapColorEndianness(0x96183CFF));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, UI::SwapColorEndianness(0xBA1F4BFF));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, UI::SwapColorEndianness(0x70122DFF));
		if (GUI_CloseX(true)) {
			if (!shopCooldownActive) {
				CloseShop();
				run = false;
				shopCooldownActive = false;
			}
		}
		ImGui::Text("");
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0, 0, 1));
		ImGui::PushFont(UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 2.0f]);
		// Red orb icon instead of bullet
		if (auto* orbTex = CrimsonHUD::getRedOrbTexture(); orbTex && orbTex->IsValid()) {
			constexpr float ORB_ASPECT = 142.0f / 200.0f;
			float orbHeight = UI::g_UIContext.DefaultFontSize * 2.0f * scaleFactorY;
			float orbWidth = orbHeight * ORB_ASPECT;
			ImVec2 cursorPos = ImGui::GetCursorScreenPos();
			ImVec2 orbSize(orbWidth, orbHeight);
			ImGui::GetWindowDrawList()->AddImage(orbTex->GetTexture(), cursorPos, cursorPos + orbSize);
			ImGui::Dummy(orbSize);
		} else {
			constexpr auto BULLET = u8"•";
			ImGui::Text((const char*)BULLET);
		}
		ImGui::PopStyleColor();
		ImGui::SameLine();

		// Red orb count with backdrop shadow (same styling as RedOrbCounterWindow)
		{
			char numBuf[32];
			snprintf(numBuf, sizeof(numBuf), "%u", missionData.redOrbs);
			float fontSizePx = UI::g_UIContext.DefaultFontSize * 2.0f * scaleFactorY;
			ImVec2 cursorPos = ImGui::GetCursorScreenPos();
			ImU32 shadowColor = IM_COL32(100, 10, 10, 255);
			ImU32 textColor = IM_COL32(255, 255, 255, 255);
			ImGui::GetWindowDrawList()->AddText(
				UI::g_ImGuiFont_RedOrbRussoBackdrop[UI::g_UIContext.DefaultFontSize * 2.0f],
				fontSizePx, cursorPos, shadowColor, numBuf);
			ImGui::GetWindowDrawList()->AddText(
				UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 2.0f],
				fontSizePx, cursorPos, textColor, numBuf);
			ImGui::Dummy(ImVec2(ImGui::CalcTextSize(numBuf).x, fontSizePx));
		}
		ImGui::PopFont();
		ImGui::Text("");
		auto BACKGROUND_FADED_TEXT = g_scene != SCENE::MISSION_START ? u8"Divinity Statue" : u8"Customize";
		ImFont* fadedFont = UI::g_ImGuiFont_Benguiat256;
		float fadedFontSize = scaledFontSize * 4.8f;
		
		ImVec2 bgFadedTextSize = ImGui::CalcTextSize((const char*)BACKGROUND_FADED_TEXT, 
				nullptr, false, fadedFontSize);
		
		// Get window position and size
		ImVec2 winPos = ImGui::GetWindowPos();
		ImVec2 winSize = ImGui::GetWindowSize();

		float rightMargin = 600.0f * scaleFactorY;

		float x = winPos.x + winSize.x - bgFadedTextSize.x - rightMargin;
		float y = winPos.y + 15.0f * scaleFactorY; // top margin

		// Only show Divinity Statue text if not in mission start scene
		
		ImGui::GetWindowDrawList()->AddText(
			fadedFont, fadedFontSize,
			ImVec2(x, y),
			UI::SwapColorEndianness(0xFFFFFF10),
			(const char*)BACKGROUND_FADED_TEXT
		);
		

		// 		for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; ++playerIndex) {
		// 			auto& gamepad = GetGamepad(actorData.newGamepad);
		// 
		// 			if ((gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION))) {
		// 				CloseShop();
		// 			}
		// 		}
		
		SelectPlayerLoadoutsWeaponsTab();
		ImGuiWindow* cntWindow = ImGui::GetCurrentWindow();
		//const ImVec2 regionSize = 
		const ImVec2 areaSize = ImGui::GetContentRegionAvail() * ImVec2{ 0.98f, 0.95f };

		if (ImGui::BeginTabBar("ShopTabs")) {
			for (uint8 tabIndex = 0; tabIndex < TAB::COUNT; ++tabIndex) {
				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[UI::g_UIContext.DefaultFontSize * 1.08f]);
				bool tabOpen = ImGui::BeginTabItem(tabNames[tabIndex]);
				ImGui::PopFont();
				if (tabOpen) {
					ImGui::Text("");

					switch (tabIndex) {
					case TAB::DANTE_DEVILARM: {
						uint32 entryCount = 0;
						const auto* entries = ExpConfig::GetShopUnlockEntries(ExpConfig::ShopCategory::DanteDevilArms, entryCount);
						ShowExperienceTab(entries, entryCount, missionData, ExpConfig::missionExpDataDante);
						break;
					}
					case TAB::DANTE_GUN: {
						uint32 entryCount = 0;
						const auto* entries = ExpConfig::GetShopUnlockEntries(ExpConfig::ShopCategory::DanteGuns, entryCount);
						ShowExperienceTab(entries, entryCount, missionData, ExpConfig::missionExpDataDante);
						break;
					}
					case TAB::DANTE_STYLE: {
						uint32 entryCount = 0;
						const auto* entries = ExpConfig::GetShopStyleEntries(ExpConfig::ShopCategory::DanteStyles, entryCount);
						ShowExperienceStyleTab(entries, entryCount, missionData, ExpConfig::missionExpDataDante);
						break;
					}
					case TAB::VERGIL_DEVILARM: {
						uint32 entryCount = 0;
						const auto* entries = ExpConfig::GetShopUnlockEntries(ExpConfig::ShopCategory::VergilDevilArms, entryCount);
						ShowExperienceTab(entries, entryCount, missionData, ExpConfig::missionExpDataVergil);
						break;
					}
					case TAB::VERGIL_GUN: {
						uint32 entryCount = 0;
						const auto* entries = ExpConfig::GetShopUnlockEntries(ExpConfig::ShopCategory::VergilSummonedSwords, entryCount);
						ShowExperienceTab(entries, entryCount, missionData, ExpConfig::missionExpDataVergil);
						break;
					}
					case TAB::VERGIL_STYLE: {
						uint32 entryCount = 0;
						const auto* entries = ExpConfig::GetShopStyleEntries(ExpConfig::ShopCategory::VergilStyle, entryCount);
						ShowExperienceStyleTab(entries, entryCount, missionData, ExpConfig::missionExpDataVergil);
						break;
					}
					case TAB::ITEMS:
						ShowItemTab(missionData, queuedMissionActorData, activeMissionActorData, unlockDevilTrigger);
						break;
					}
					//ImGui::EndChild();
					ImGui::EndTabItem();
				}
			}
			ImGui::EndTabBar();
		}

		ImGui::PopStyleColor(7);
		ImGui::End();
	}
}


void ShowExperienceTab(const ExpConfig::ShopUnlockEntry* entries, new_size_t entryCount, MissionData& missionData, ExpConfig::ExpData& expData) {
	const float rowHeight = 40.0f * queuedConfig.globalScale;
	// Center the table within the available width
	{
		float availW = ImGui::GetContentRegionAvail().x;
		float tableW = (675.0f + 155.0f + 675.0f + 155.0f) * scaleFactorY;
		float off = (availW - tableW) * 0.5f;
		if (off > 0.0f) ImGui::SetCursorPosX(off);
	}
	if (ImGui::BeginTable("SkillTable", 4)) {
		ImGui::TableSetupColumn("Col1", ImGuiTableColumnFlags_WidthAuto, 675.0f * scaleFactorY);
		ImGui::TableSetupColumn("SellCol1", ImGuiTableColumnFlags_WidthAuto, 155.0f * scaleFactorY);
		ImGui::TableSetupColumn("Col2", ImGuiTableColumnFlags_WidthAuto, 675.0f * scaleFactorY);
		ImGui::TableSetupColumn("SellCol2", ImGuiTableColumnFlags_WidthAuto, 155.0f * scaleFactorY);
		ImGui::TableNextRow(0, rowHeight);

		for (size_t entryIndex = 0; entryIndex < entryCount; ++entryIndex) {
			auto& entry = entries[entryIndex];

			const ExpConfig::ShopResult buyResult = ExpConfig::ValidateShopUnlockEntry(entry, ExpConfig::ShopAction::Purchase, expData, missionData.redOrbs);
			const bool buyDisabled = buyResult != ExpConfig::ShopResult::Ok && buyResult != ExpConfig::ShopResult::InsufficientFunds;
			const ExpConfig::ShopResult sellResult = ExpConfig::ValidateShopUnlockEntry(entry, ExpConfig::ShopAction::Refund, expData, missionData.redOrbs);
			const bool sellDisabled = sellResult != ExpConfig::ShopResult::Ok;

			ImGui::TableNextColumn();
			auto Buy = [&]() {
				const auto result = ExpConfig::ExecuteShopUnlockTransaction(entry, ExpConfig::ShopAction::Purchase);
				FMOD_PlaySound(0, result == ExpConfig::ShopResult::Ok ? 18 : 19);
			};

			auto Sell = [&]() {
				const auto result = ExpConfig::ExecuteShopUnlockTransaction(entry, ExpConfig::ShopAction::Refund);
				FMOD_PlaySound(0, result == ExpConfig::ShopResult::Ok ? 18 : 19);
			};

			const bool alreadyPurchased = expData.unlocks[entry.unlockId];
			GUI_PushDisable(buyDisabled);

			// Begin a new row
			ImGui::BeginGroup();
			if (alreadyPurchased) {
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
				ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
			}
			ImVec2 btnSize(555.0f * scaleFactorY, 80.0f * scaleFactorY);
			ImVec2 btnPos = ImGui::GetCursorScreenPos();
			bool result = GUI_Button(entry.name, btnSize);
			if (alreadyPurchased) {
				ImGui::PopStyleColor(3);
				const char* soldOutText = "SOLD OUT";
				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[UI::g_UIContext.DefaultFontSize * 0.7f]);
				ImVec2 textSize = ImGui::CalcTextSize(soldOutText);
				float pad = 6.0f * scaleFactorY;
				ImVec2 textPos(btnPos.x + btnSize.x - textSize.x - pad, btnPos.y + btnSize.y - textSize.y - pad);
				ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, IM_COL32(200, 60, 60, 255), soldOutText);
				ImGui::PopFont();
			}
			if (entry.description[0] != '\0') {
				if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
					ImGui::BeginTooltip();
					ImGui::SetWindowFontScale(scaleFactorY);
					ImGui::PushTextWrapPos(555.0f * scaleFactorY);
					ImGui::Text(entry.description);
					ImGui::PopTextWrapPos();
					ImGui::EndTooltip();
				}
			}
			if (result) {
				Buy();
			}

			GUI_PopDisable(buyDisabled);

			ImGui::SameLine(120 * scaleFactorY);

			bool priceCondition = (missionData.redOrbs < entry.price);
			if (auto* orbTex = CrimsonHUD::getRedOrbTexture(); orbTex && orbTex->IsValid()) {
				constexpr float ORB_ASPECT = 142.0f / 200.0f;
				float orbHeight = UI::g_UIContext.DefaultFontSize * 1.5f * scaleFactorY;
				float orbWidth = orbHeight * ORB_ASPECT;
				ImVec2 cursorPos = ImGui::GetCursorScreenPos();
				ImVec2 orbSize(orbWidth, orbHeight);
				ImGui::GetWindowDrawList()->AddImage(orbTex->GetTexture(), cursorPos, cursorPos + orbSize);
				ImGui::Dummy(orbSize);
			} else {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0, 0, 1));
				ImGui::PushFont(UI::g_ImGuiFont_RussoOne[UI::g_UIContext.DefaultFontSize * 1.5f]);
				constexpr auto BULLET = u8"•";
				ImGui::Text((const char*)BULLET);
				ImGui::PopFont();
				ImGui::PopStyleColor();
			}

			GUI_PushDisable(priceCondition);
			ImGui::SameLine();

			{
				char numBuf[32];
				snprintf(numBuf, sizeof(numBuf), "%u", entry.price);
				float fontSizePx = UI::g_UIContext.DefaultFontSize * 1.5f * scaleFactorY;
				ImVec2 cursorPos = ImGui::GetCursorScreenPos();
				ImU32 shadowColor = priceCondition ? IM_COL32(30, 3, 3, 255) : IM_COL32(100, 10, 10, 255);
				ImU32 textColor = priceCondition ? IM_COL32(80, 80, 80, 255) : IM_COL32(255, 255, 255, 255);
				ImGui::GetWindowDrawList()->AddText(
					UI::g_ImGuiFont_RedOrbRussoBackdrop[UI::g_UIContext.DefaultFontSize * 1.5f],
					fontSizePx, cursorPos, shadowColor, numBuf);
				ImGui::GetWindowDrawList()->AddText(
					UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 1.5f],
					fontSizePx, cursorPos, textColor, numBuf);
				ImVec2 ts = UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 1.5f]->CalcTextSizeA(fontSizePx, FLT_MAX, 0.0f, numBuf);
				ImGui::Dummy(ts);
			}
			GUI_PopDisable(priceCondition);

			ImGui::EndGroup();
			ImGui::TableNextColumn();

			GUI_PushDisable(sellDisabled);

			if (GUI_Button("Sell", ImVec2(80.0f * scaleFactorY, 80.0f * scaleFactorY))) {
				Sell();
			}
			GUI_PopDisable(sellDisabled);

			if (entry.nextTier == -1) {
				ImGui::Spacing();
				ImGui::TableNextRow(0, rowHeight);
			}
		}
		ImGui::EndTable();
	}
}

void ShowExperienceStyleTab(const ExpConfig::ShopStyleEntry* entries, new_size_t entryCount, MissionData& missionData, ExpConfig::ExpData& expData) {
	const float rowHeight = 40.0f * queuedConfig.globalScale;
	// Center the table within the available width
	{
		float availW = ImGui::GetContentRegionAvail().x;
		float tableW = (455.0f + 110.0f + 455.0f + 110.0f + 455.0f + 110.0f) * scaleFactorY;
		float off = (availW - tableW) * 0.5f;
		if (off > 0.0f) ImGui::SetCursorPosX(off);
	}
	if (ImGui::BeginTable("SkillTable", 6)) {
		ImGui::TableSetupColumn("Col1", ImGuiTableColumnFlags_WidthAuto, 455.0f * scaleFactorY);
		ImGui::TableSetupColumn("SellCol1", ImGuiTableColumnFlags_WidthAuto, 110.0f * scaleFactorY);
		ImGui::TableSetupColumn("Col2", ImGuiTableColumnFlags_WidthAuto, 455.0f * scaleFactorY);
		ImGui::TableSetupColumn("SellCol2", ImGuiTableColumnFlags_WidthAuto, 110.0f * scaleFactorY);
		ImGui::TableSetupColumn("Col3", ImGuiTableColumnFlags_WidthAuto, 455.0f * scaleFactorY);
		ImGui::TableSetupColumn("SellCol3", ImGuiTableColumnFlags_WidthAuto, 110.0f * scaleFactorY);

		for (size_t entryIndex = 0; entryIndex < entryCount; ++entryIndex) {
			auto& entry = entries[entryIndex];
			if (entry.styleId >= STYLE::MAX) {
				continue;
			}
			const bool darkslayer = entry.character == CHARACTER::DANTE &&
				entry.moddedUnlockId == UNLOCK_DANTE::DARKSLAYER_STYLE;
			if (darkslayer && !g_VergilUnlocked) {
				continue;
			}

			const ExpConfig::ShopResult buyResult = ExpConfig::ValidateShopStyleEntry(entry, ExpConfig::ShopAction::Purchase, expData, missionData.redOrbs);
			const bool buyDisabled = buyResult != ExpConfig::ShopResult::Ok && buyResult != ExpConfig::ShopResult::InsufficientFunds;
			const ExpConfig::ShopResult sellResult = ExpConfig::ValidateShopStyleEntry(entry, ExpConfig::ShopAction::Refund, expData, missionData.redOrbs);
			const bool sellDisabled = sellResult != ExpConfig::ShopResult::Ok;

			if (entry.moddedUnlockId > -1) {
				ImGui::TableNextColumn();

				auto Buy = [&]() {
					const auto result = ExpConfig::ExecuteShopStyleTransaction(entry, ExpConfig::ShopAction::Purchase);
					FMOD_PlaySound(0, result == ExpConfig::ShopResult::Ok ? 18 : 19);
				};

				auto Sell = [&]() {
					const auto result = ExpConfig::ExecuteShopStyleTransaction(entry, ExpConfig::ShopAction::Refund);
					FMOD_PlaySound(0, result == ExpConfig::ShopResult::Ok ? 18 : 19);
				};

				const bool alreadyPurchased = expData.unlocks[entry.moddedUnlockId];
				GUI_PushDisable(buyDisabled);

				ImGui::BeginGroup();

				if (alreadyPurchased) {
					ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
					ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
				}
				ImVec2 btnSize(375.0f * scaleFactorY, 80.0f * scaleFactorY);
				ImVec2 btnPos = ImGui::GetCursorScreenPos();
				if (GUI_Button(entry.name, btnSize)) {
					Buy();
				}
				if (alreadyPurchased) {
					ImGui::PopStyleColor(3);
					const char* soldOutText = "SOLD OUT";
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[UI::g_UIContext.DefaultFontSize * 0.7f]);
					ImVec2 textSize = ImGui::CalcTextSize(soldOutText);
					float pad = 6.0f * scaleFactorY;
					ImVec2 textPos(btnPos.x + btnSize.x - textSize.x - pad, btnPos.y + btnSize.y - textSize.y - pad);
					ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, IM_COL32(200, 60, 60, 255), soldOutText);
					ImGui::PopFont();
				}

				if (entry.description[0] != '\0') {
					if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
						ImGui::BeginTooltip();
						ImGui::SetWindowFontScale(scaleFactorY);
						ImGui::PushTextWrapPos(375.0f * scaleFactorY);
						ImGui::Text(entry.description);
						ImGui::PopTextWrapPos();
						ImGui::EndTooltip();
					}
				}

				GUI_PopDisable(buyDisabled);

				ImGui::SameLine(90);

				if (auto* orbTex = CrimsonHUD::getRedOrbTexture(); orbTex && orbTex->IsValid()) {
					constexpr float ORB_ASPECT = 142.0f / 200.0f;
					float orbHeight = UI::g_UIContext.DefaultFontSize * 1.5f * scaleFactorY;
					float orbWidth = orbHeight * ORB_ASPECT;
					ImVec2 cursorPos = ImGui::GetCursorScreenPos();
					ImVec2 orbSize(orbWidth, orbHeight);
					ImGui::GetWindowDrawList()->AddImage(orbTex->GetTexture(), cursorPos, cursorPos + orbSize);
					ImGui::Dummy(orbSize);
				} else {
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0, 0, 1));
					ImGui::PushFont(UI::g_ImGuiFont_RussoOne[UI::g_UIContext.DefaultFontSize * 1.5f]);
					constexpr auto BULLET = u8"•";
					ImGui::Text((const char*)BULLET);
					ImGui::PopFont();
					ImGui::PopStyleColor();
				}
				ImGui::SameLine();

				{
					char numBuf[32];
					snprintf(numBuf, sizeof(numBuf), "%u", entry.price);
					float fontSizePx = UI::g_UIContext.DefaultFontSize * 1.5f * scaleFactorY;
					ImVec2 cursorPos = ImGui::GetCursorScreenPos();
					ImU32 shadowColor = IM_COL32(100, 10, 10, 255);
					ImU32 textColor = IM_COL32(255, 255, 255, 255);
					ImGui::GetWindowDrawList()->AddText(
						UI::g_ImGuiFont_RedOrbRussoBackdrop[UI::g_UIContext.DefaultFontSize * 1.5f],
						fontSizePx, cursorPos, shadowColor, numBuf);
					ImGui::GetWindowDrawList()->AddText(
						UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 1.5f],
						fontSizePx, cursorPos, textColor, numBuf);
					ImVec2 ts = UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 1.5f]->CalcTextSizeA(fontSizePx, FLT_MAX, 0.0f, numBuf);
					ImGui::Dummy(ts);
				}

				ImGui::EndGroup();
				ImGui::TableNextColumn();

				GUI_PushDisable(sellDisabled);
				if (GUI_Button("Sell", ImVec2(80.0f * scaleFactorY, 80.0f * scaleFactorY))) {
					Sell();
				}
				GUI_PopDisable(sellDisabled);

				ImGui::Spacing();
				ImGui::TableNextRow(0, rowHeight);
			}
			else {
				ImGui::TableNextColumn();

				const uint32 percentage_discount = ExpConfig::GetShopStyleDiscountPercent(entry, expData);
				const uint32 rorb_cost_calculated = ExpConfig::GetShopStylePrice(entry, expData);

				auto Buy = [&]() {
					const auto result = ExpConfig::ExecuteShopStyleTransaction(entry, ExpConfig::ShopAction::Purchase);
					FMOD_PlaySound(0, result == ExpConfig::ShopResult::Ok ? 18 : 19);
				};

				auto Sell = [&]() {
					const auto result = ExpConfig::ExecuteShopStyleTransaction(entry, ExpConfig::ShopAction::Refund);
					FMOD_PlaySound(0, result == ExpConfig::ShopResult::Ok ? 18 : 19);
				};

				const bool alreadyPurchased = (expData.styleLevels[entry.styleId] >= entry.styleLevel);
				GUI_PushDisable(buyDisabled);

				ImGui::BeginGroup();

				if (alreadyPurchased) {
					ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
					ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
				}
				if (GUI_Button(alreadyPurchased ? "SOLD OUT" : entry.name, ImVec2(375.0f * scaleFactorY, 80.0f * scaleFactorY))) {
					Buy();
				}
				if (alreadyPurchased) {
					ImGui::PopStyleColor(3);
				}

				GUI_PopDisable(buyDisabled);

				ImGui::SameLine(90);

				bool priceCondition = (missionData.redOrbs < rorb_cost_calculated) || buyDisabled;
				if (auto* orbTex = CrimsonHUD::getRedOrbTexture(); orbTex && orbTex->IsValid()) {
					constexpr float ORB_ASPECT = 142.0f / 200.0f;
					float orbHeight = UI::g_UIContext.DefaultFontSize * 1.5f * scaleFactorY;
					float orbWidth = orbHeight * ORB_ASPECT;
					ImVec2 cursorPos = ImGui::GetCursorScreenPos();
					ImVec2 orbSize(orbWidth, orbHeight);
					ImGui::GetWindowDrawList()->AddImage(orbTex->GetTexture(), cursorPos, cursorPos + orbSize);
					ImGui::Dummy(orbSize);
				} else {
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0, 0, 1));
					ImGui::PushFont(UI::g_ImGuiFont_RussoOne[UI::g_UIContext.DefaultFontSize * 1.5f]);
					constexpr auto BULLET = u8"•";
					ImGui::Text((const char*)BULLET);
					ImGui::PopFont();
					ImGui::PopStyleColor();
				}

				GUI_PushDisable(priceCondition);
				ImGui::SameLine();
				if (!alreadyPurchased) {
					float fontSizePx = UI::g_UIContext.DefaultFontSize * 1.5f * scaleFactorY;
					ImU32 shadowColor = priceCondition ? IM_COL32(30, 3, 3, 255) : IM_COL32(100, 10, 10, 255);
					ImU32 textColor = priceCondition ? IM_COL32(80, 80, 80, 255) : IM_COL32(255, 255, 255, 255);

					char numBuf[32];
					snprintf(numBuf, sizeof(numBuf), "%u", rorb_cost_calculated);
					ImVec2 cursorPos = ImGui::GetCursorScreenPos();
					ImGui::GetWindowDrawList()->AddText(
						UI::g_ImGuiFont_RedOrbRussoBackdrop[UI::g_UIContext.DefaultFontSize * 1.5f],
						fontSizePx, cursorPos, shadowColor, numBuf);
					ImGui::GetWindowDrawList()->AddText(
						UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 1.5f],
						fontSizePx, cursorPos, textColor, numBuf);
					ImVec2 ts = UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 1.5f]->CalcTextSizeA(fontSizePx, FLT_MAX, 0.0f, numBuf);
					ImGui::Dummy(ts);

					if (rorb_cost_calculated != entry.price) {
						ImGui::SameLine(0, 0);
						ImGui::Text(" (%u%% off!)", percentage_discount);
						GUI_PopDisable(priceCondition);
						TooltipHelper("Discount is based on XP earned for this style. Resets on purchase.");
						GUI_PushDisable(priceCondition);
					}
				}
				GUI_PopDisable(priceCondition);

				ImGui::EndGroup();
				ImGui::TableNextColumn();

				GUI_PushDisable(sellDisabled);

				if (GUI_Button("Sell", ImVec2(80.0f * scaleFactorY, 80.0f * scaleFactorY))) {
					Sell();
				}
				GUI_PopDisable(sellDisabled);

				if (entry.styleLevel == STYLE_LEVEL::LEVEL_THREE && (entry.moddedChildId == -1 || !activeCrimsonGameplay.Gameplay.General.extramoves)) {
					ImGui::Spacing();
					ImGui::TableNextRow(0, rowHeight);
				}
			}
		}
		ImGui::EndTable();
	}
}
void ShowItemTab(MissionData& missionData, QueuedMissionActorData& queuedMissionActorData, ActiveMissionActorData& activeMissionActorData, bool unlockDevilTrigger) {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	for (int itemHelperIndex = 0; itemHelperIndex < sizeof(itemHelpers) / sizeof(ShopItemHelper); ++itemHelperIndex) {
		auto& itemHelper = itemHelpers[itemHelperIndex];

		uint8& itemCount = missionData.itemCounts[itemHelper.itemIndex];
		uint8& buyCount = missionData.buyCounts[itemHelper.buyIndex];

		if ((itemHelper.itemIndex == ITEM::PURPLE_ORB || itemHelper.itemIndex == ITEM::DEVIL_STAR) && !unlockDevilTrigger) {
			continue;
		}
		if (itemHelper.itemIndex == ITEM::GOLD_ORB && !sessionData.useGoldOrb)
			continue;
		if (itemHelper.itemIndex == ITEM::YELLOW_ORB && sessionData.useGoldOrb)
			continue;
		uint32 price = GetItemPrice(itemHelper, buyCount);

		if (GUI_Button(itemNames[itemHelper.itemIndex], ImVec2(875.0f * scaleFactorY, 80.0f * scaleFactorY))) {
			HandleItemPurchase(itemHelperIndex, missionData, activeMissionActorData, price);
		}
		ImGui::SameLine(120);

		bool priceCondition = (missionData.redOrbs < price);
		// Red orb icon instead of bullet
		if (auto* orbTex = CrimsonHUD::getRedOrbTexture(); orbTex && orbTex->IsValid()) {
			constexpr float ORB_ASPECT = 142.0f / 200.0f;
			float orbHeight = UI::g_UIContext.DefaultFontSize * 1.5f * scaleFactorY;
			float orbWidth = orbHeight * ORB_ASPECT;
			ImVec2 cursorPos = ImGui::GetCursorScreenPos();
			ImVec2 orbSize(orbWidth, orbHeight);
			ImGui::GetWindowDrawList()->AddImage(orbTex->GetTexture(), cursorPos, cursorPos + orbSize);
			ImGui::Dummy(orbSize);
		} else {
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0, 0, 1));
			ImGui::PushFont(UI::g_ImGuiFont_RussoOne[UI::g_UIContext.DefaultFontSize * 1.5f]);
			constexpr auto BULLET = u8"•";
			ImGui::Text((const char*)BULLET);
			ImGui::PopFont();
			ImGui::PopStyleColor();
		}

		GUI_PushDisable(priceCondition);
		ImGui::SameLine();

		// Price with backdrop shadow (same styling as RedOrbCounterWindow)
		{
			char numBuf[32];
			snprintf(numBuf, sizeof(numBuf), "%u", price);
			float fontSizePx = UI::g_UIContext.DefaultFontSize * 1.5f * scaleFactorY;
			ImVec2 cursorPos = ImGui::GetCursorScreenPos();
			ImU32 shadowColor = priceCondition ? IM_COL32(30, 3, 3, 255) : IM_COL32(100, 10, 10, 255);
			ImU32 textColor = priceCondition ? IM_COL32(80, 80, 80, 255) : IM_COL32(255, 255, 255, 255);
			ImGui::GetWindowDrawList()->AddText(
				UI::g_ImGuiFont_RedOrbRussoBackdrop[UI::g_UIContext.DefaultFontSize * 1.5f],
				fontSizePx, cursorPos, shadowColor, numBuf);
			ImGui::GetWindowDrawList()->AddText(
				UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 1.5f],
				fontSizePx, cursorPos, textColor, numBuf);
			ImVec2 ts = UI::g_ImGuiFont_RedOrbRusso[UI::g_UIContext.DefaultFontSize * 1.5f]->CalcTextSizeA(fontSizePx, FLT_MAX, 0.0f, numBuf);
			ImGui::Dummy(ts);
		}
		GUI_PopDisable(priceCondition);

		ImGui::SameLine(300);

		bool quantityCondition = (itemCount >= itemHelper.maxItemCount);
		GUI_PushDisable(quantityCondition);
		ImGui::Text("x%02u / %02u", itemCount, itemHelper.maxItemCount);
		GUI_PopDisable(quantityCondition);


		if (!(itemHelper.itemIndex == ITEM::BLUE_ORB || itemHelper.itemIndex == ITEM::PURPLE_ORB) && itemCount != 0) {
			ImGui::SameLine(550);
			if (GUI_Button("Sell")) {
				HandleItemSale(itemHelperIndex, missionData, activeMissionActorData);
			}
		}
	}
}

void UpdateStatsAfterPurchase(const ShopItemHelper& itemHelper, ActiveMissionActorData& activeMissionActorData) {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	if (itemHelper.itemIndex == ITEM::BLUE_ORB) {
		float value = (activeMissionActorData.maxHitPoints + 1000);

		[&]() {
			if (!g_defaultNewActorData[0].baseAddr) {
				return;
			}
			auto& actorData = *reinterpret_cast<PlayerActorData*>(g_defaultNewActorData[0].baseAddr);
			value = (actorData.maxHitPoints + 1000);
			actorData.hitPoints = actorData.maxHitPoints = value;
		}();
		//stop serp from overwriting blorb to session data on purchase, now if you reset mission without saving the max HP increase shouldn't be saved
		//activeMissionActorData.hitPoints = activeMissionActorData.maxHitPoints = sessionData.hitPoints = value;
		 activeMissionActorData.hitPoints = activeMissionActorData.maxHitPoints = value;


		for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
			for (uint8 characterIndex = 0; characterIndex < CHARACTER_COUNT; ++characterIndex) {
				for (uint8 entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
					auto& newActorData = GetNewActorData(playerIndex, characterIndex, entityIndex);

					if (!newActorData.baseAddr) {
						continue;
					}
					auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

					actorData.hitPoints = actorData.maxHitPoints = value;
				}
			}
		}
	}
	else if (itemHelper.itemIndex == ITEM::PURPLE_ORB) {
		float value = (activeMissionActorData.maxMagicPoints + 1000);

		[&]() {
			if (!g_defaultNewActorData[0].baseAddr) {
				return;
			}
			auto& actorData = *reinterpret_cast<PlayerActorData*>(g_defaultNewActorData[0].baseAddr);
			value = (actorData.maxMagicPoints + 1000);
			actorData.magicPoints = actorData.maxMagicPoints = value;
		}();

		//stop serp from overwriting porb to session data on purchase, now if you reset mission without saving the max DT increase shouldn't be saved
		//activeMissionActorData.magicPoints = activeMissionActorData.maxMagicPoints = sessionData.magicPoints = value;
		activeMissionActorData.magicPoints = activeMissionActorData.maxMagicPoints = value;
		for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
			for (uint8 characterIndex = 0; characterIndex < CHARACTER_COUNT; ++characterIndex) {
				for (uint8 entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
					auto& newActorData = GetNewActorData(playerIndex, characterIndex, entityIndex);

					if (!newActorData.baseAddr) {
						continue;
					}
					auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

					activeMissionActorData.magicPoints = activeMissionActorData.maxMagicPoints = value;
					actorData.magicPoints = actorData.maxMagicPoints = value;
				}
			}
		}
	}
}

void HandleItemPurchase(uint8 itemHelperIndex, MissionData& missionData, ActiveMissionActorData& activeMissionActorData, uint32 price) {
	auto& itemHelper = itemHelpers[itemHelperIndex];

	uint8& itemCount = missionData.itemCounts[itemHelper.itemIndex];
	uint8& buyCount = missionData.buyCounts[itemHelper.buyIndex];
	
	if ((itemCount >= itemHelper.maxItemCount) || (missionData.redOrbs < price)) {
		FMOD_PlaySound(0, 19);
		return;
	}

	itemCount++;
	buyCount++;

	if (buyCount > 254) {
		buyCount = 254;
	}

	missionData.redOrbs -= price;
	FMOD_PlaySound(0, 18);

	UpdateStatsAfterPurchase(itemHelper, activeMissionActorData);
}

void HandleItemSale(uint8 itemHelperIndex, MissionData& missionData, ActiveMissionActorData& activeMissionActorData) {
	auto& itemHelper = itemHelpers[itemHelperIndex];

	uint8& itemCount = missionData.itemCounts[itemHelper.itemIndex];
	uint8& buyCount = missionData.buyCounts[itemHelper.buyIndex];
	uint32 price = 0;

	itemCount--;
	if (buyCount > 0) {
		buyCount--;
	}

	price = GetItemPrice(itemHelper, 0);

	missionData.redOrbs += price;
	FMOD_PlaySound(0, 18);
}

uint32 GetItemPrice(const ShopItemHelper& itemHelper, uint8 buyCount) {
	if (buyCount >= itemHelper.priceCount) {
		return itemHelper.prices[itemHelper.priceCount - 1];
	}
	return itemHelper.prices[buyCount];
}

void CloseShop() {
	g_showShop = false;
	if (g_scene == SCENE::GAME) {
		PlayTrack("");
	}
}
}

#pragma endregion

#pragma region DebugSection

bool showExpWindow = false;
bool showSplitscreenHudWindow = false;
bool showDanteHUD2Window = false;
bool showDanteHUD2SplitWindow = false;
bool showBossHUD2Window = false;
bool showReviveTuningWindow = false;
bool showSinglePlayerHudWindow = false;
bool showMultiplayerHudWindow = false;
bool showLockOnHudWindow = false;
bool showMultiplayerBarsWindow = false;
bool showMissionDataWindow = false;
bool showFileDataWindow = false;
bool showActorWindow = false;
bool showEventDataWindow = false;
bool showRegionDataWindow = false;
bool showSoundWindow = false;
bool showDarkslayerAerialCleaveWindow = false;
bool showDarkslayerDimensionSlashWindow = false;
bool showShootingStarWindow = false;
bool showDanteAerialTweaksWindow = false;
bool showVergilAerialTweaksWindow = false;
bool showEcstasyWindow = false;
bool showButtonPromptsWindow = false;


void ExpWindow() {
    if (!showExpWindow) {
        return;
    }


    static bool run = false;
    if (!run) {
        run = true;


        constexpr float width  = 700;
        constexpr float height = 700;


        ImGui::SetNextWindowSize(ImVec2(width, height));

        // // Center
        // ImGui::SetNextWindowPos
        // (
        // 	ImVec2
        // 	(
        // 		((g_renderSize.x - width ) / 2),
        // 		((g_renderSize.y - height) / 2)
        // 	)
        // );

        // Top Right
        ImGui::SetNextWindowPos(ImVec2((g_uiSize.x - width), 0));
    }


    if (ImGui::Begin("Exp Stuff", &showExpWindow)) {
		ImGui::SetWindowFontScale(scaleFactorY);
        ImGui::Text("");


        if (GUI_Button("Save")) {
            ExpConfig::SaveExp();
        }
        ImGui::SameLine();

        if (GUI_Button("Load")) {
            ExpConfig::LoadExp();
        }
        ImGui::Text("");


        ImGui::PushItemWidth(150);

        GUI_Input<new_size_t>("g_saveIndex", g_saveIndex, 1, "%llu", ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::Text("");

        ImGui::PopItemWidth();


        if (GUI_Button("SavePlayerActorExp")) {
            ExpConfig::SavePlayerActorExp();
        }
        ImGui::SameLine();

        if (GUI_Button("UpdatePlayerActorExps")) {
            ExpConfig::UpdatePlayerActorExps();
        }
        ImGui::Text("");


        auto FunctionOnce = [&](ExpConfig::ExpData& expData, const char* name, ExpConfig::ShopCategory category) {
            if (!ImGui::CollapsingHeader(name)) {
                return;
            }
            ImGui::Text("");

            ImGui::PushItemWidth(200);


            ImGui::Text("styleLevels");
            for_all(styleIndex, STYLE::MAX) {
                GUI_Input<uint32>(indexNames[styleIndex], expData.styleLevels[styleIndex], 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            }
            ImGui::Text("");


            ImGui::Text("styleExpPoints");
            for_all(styleIndex, STYLE::MAX) {
                GUI_Input<float>(indexNames[styleIndex], expData.styleExpPoints[styleIndex], 1, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
            }
            ImGui::Text("");


            ImGui::Text("unlocks");
            uint32 entryCount = 0;
            const auto* entries = ExpConfig::GetShopUnlockEntries(category, entryCount);
            for_all(index, entryCount) {
                GUI_Checkbox(entries[index].name, expData.unlocks[entries[index].unlockId]);
            }
            ImGui::Text("");

			GUI_Checkbox("hasPairedWithActorSystem", expData.hasPairedWithActorSystem);
			ImGui::Text("");

            ImGui::PopItemWidth();
        };


        auto FunctionLoop = [&](ExpConfig::ExpData* expDataAddr, const char** saveNames, ExpConfig::ShopCategory category) {
            for_all(saveIndex, SAVE_COUNT) {
                auto& expData = expDataAddr[saveIndex];

                FunctionOnce(expData, saveNames[saveIndex], category);
            }
        };


        FunctionOnce(ExpConfig::missionExpDataDante, "Dante Mission", ExpConfig::ShopCategory::DanteDevilArms);
        FunctionOnce(ExpConfig::sessionExpDataDante, "Dante Session", ExpConfig::ShopCategory::DanteDevilArms);
        FunctionLoop(ExpConfig::savedExpDataDante, saveNamesDante, ExpConfig::ShopCategory::DanteDevilArms);
        ImGui::Text("");


        FunctionOnce(ExpConfig::missionExpDataVergil, "Vergil Mission", ExpConfig::ShopCategory::VergilDevilArms);
        FunctionOnce(ExpConfig::sessionExpDataVergil, "Vergil Session", ExpConfig::ShopCategory::VergilDevilArms);
        FunctionLoop(ExpConfig::savedExpDataVergil, saveNamesVergil, ExpConfig::ShopCategory::VergilDevilArms);
        ImGui::Text("");

        auto Content = [&](PlayerActorData& actorData) {
            ImGui::PushItemWidth(200);

            GUI_Input<uint32>("character", actorData.character, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);


            GUI_Input<uint32>("style", actorData.style, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);


            GUI_Input<uint32>("styleLevel", actorData.styleLevel, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);

            GUI_Input<float>("styleExpPoints", actorData.styleExpPoints, 1, "%g", ImGuiInputTextFlags_EnterReturnsTrue);


            ImGui::Text("activeExpertise");
            for_all(index, countof(actorData.activeExpertise)) {
                GUI_Input<byte32>(indexNames[index], actorData.activeExpertise[index], 1, "%X",
                    ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsHexadecimal);
            }


            ImGui::Text("newWeaponLevels");
            for_all(index, countof(actorData.newWeaponLevels)) {
                GUI_Input<uint32>(indexNames[index], actorData.newWeaponLevels[index], 1, "%u",
                    ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsHexadecimal);
            }


            ImGui::PopItemWidth();
        };


        [&]() {
            if (!ImGui::CollapsingHeader("Default")) {
                return;
            }
            ImGui::Text("");

            // IntroduceMainActorData(actorData, return);

            if (!g_defaultNewActorData[0].baseAddr) {
                return;
            }
            auto& actorData = *reinterpret_cast<PlayerActorData*>(g_defaultNewActorData[0].baseAddr);


            Content(actorData);
            ImGui::Text("");
        }();


        old_for_all(uint8, playerIndex, PLAYER_COUNT) {
            if (!ImGui::CollapsingHeader(playerIndexNames[playerIndex])) {
                continue;
            }

            ImGui::Indent(20);


            old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
                if (!ImGui::CollapsingHeader(characterIndexNames[characterIndex])) {
                    continue;
                }
                ImGui::Text("");


                old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                    auto& playerData = GetPlayerData(playerIndex);

                    auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);
                    auto& newActorData  = GetNewActorData(playerIndex, characterIndex, entityIndex);

                    auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
                    auto& activeNewActorData  = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

                    auto& leadCharacterData = GetCharacterData(playerIndex, 0, ENTITY::MAIN);
                    auto& leadNewActorData  = GetNewActorData(playerIndex, 0, ENTITY::MAIN);

                    auto& mainCharacterData = GetCharacterData(playerIndex, characterIndex, ENTITY::MAIN);
                    auto& mainNewActorData  = GetNewActorData(playerIndex, characterIndex, ENTITY::MAIN);


                    if (!newActorData.baseAddr) {
                        continue;
                    }
                    auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

                    ImGui::Text(entityNames[entityIndex]);
                    Content(actorData);
                    ImGui::Text("");
                }
            }


            ImGui::Unindent(20);
        }


        ImGui::Text("");
    }

    ImGui::End();
}


void MissionDataWindow() {
    if (!showMissionDataWindow) {
        return;
    }

    auto name_6975 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
    if (!name_6975) {
        return;
    }
    auto& missionData = *reinterpret_cast<MissionData*>(name_6975);


    auto pool_6996 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    if (!pool_6996 || !pool_6996[8]) {
        return;
    }
    auto& eventData = *reinterpret_cast<EventData*>(pool_6996[8]);


    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);


    static bool run = false;
    if (!run) {
        run = true;

        ImGui::SetNextWindowSize(ImVec2(500, 700));
        ImGui::SetNextWindowPos(ImVec2(0, 200));
    }


    if (ImGui::Begin("MissionData", &showMissionDataWindow)) {
		ImGui::SetWindowFontScale(scaleFactorY);
        ImGui::Text("");


        ImGui::PushItemWidth(200);

        GUI_Input<uint32>("Red Orbs", missionData.redOrbs, 1000, "%u", ImGuiInputTextFlags_EnterReturnsTrue);

        ImGui::PopItemWidth();

        ImGui::Text("");

	
        GUI_Checkbox("unlockDevilTrigger", sessionData.unlockDevilTrigger);
		TooltipHelper("Applies to sessionData. Needs Mission Restart for it to take effect.");
        ImGui::Text("");
		


        [&]() {
            auto name_7058 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
            if (!name_7058) {
                return;
            }
            auto& queuedMissionActorData = *reinterpret_cast<QueuedMissionActorData*>(name_7058 + 0xC0);
            auto& activeMissionActorData = *reinterpret_cast<ActiveMissionActorData*>(name_7058 + 0x16C);


            ImGui::PushItemWidth(200);

            ImGui::Text("Active");
            GUI_Input<float>("hitPoints", activeMissionActorData.hitPoints, 1000, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<float>("maxHitPoints", activeMissionActorData.maxHitPoints, 1000, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<float>("magicPoints", activeMissionActorData.magicPoints, 1000, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<float>("maxMagicPoints", activeMissionActorData.maxMagicPoints, 1000, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::Text("");

            ImGui::Text("Queued");
            GUI_Input<float>("hitPoints", queuedMissionActorData.hitPoints, 1000, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<float>("magicPoints", queuedMissionActorData.magicPoints, 1000, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

            ImGui::PopItemWidth();

            ImGui::Text("");
        }();


        ImGui::Text("Item Count");
        ImGui::Text("");

        ImGui::PushItemWidth(150);

        old_for_all(uint8, itemIndex, ITEM::COUNT) {
            ImGui::Text("%.4u %llX", itemIndex, &missionData.itemCounts[itemIndex]);
            ImGui::SameLine();

            GUI_Input<uint8>(itemNames[itemIndex], missionData.itemCounts[itemIndex], 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
        }

        ImGui::PopItemWidth();

        ImGui::Text("");


        ImGui::Text("Buy Count");
        ImGui::Text("");

        ImGui::PushItemWidth(150);

        old_for_all(uint8, buyIndex, BUY::COUNT) {
            ImGui::Text("%.4u %llX", buyIndex, &missionData.buyCounts[buyIndex]);
            ImGui::SameLine();

            GUI_Input<uint8>(buyNames[buyIndex], missionData.buyCounts[buyIndex], 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
        }

        ImGui::PopItemWidth();


        ImGui::Text("");

        if (GUI_Button("Status")) {
            eventData.event = EVENT::STATUS;
        }

        if (GUI_Button("Customize")) {
            eventData.event = EVENT::CUSTOMIZE;
        }


        ImGui::Text("");
    }

    ImGui::End();
}


struct FileContainer : Container<> {
    const char* operator[](uint32 index);

    void Push(uint32 size);
};

const char* FileContainer::operator[](uint32 index) {
    if (index >= count) {
        return 0;
    }

    auto& metadata = reinterpret_cast<Metadata*>(metadataAddr)[index];

    return reinterpret_cast<const char*>(dataAddr + metadata.off);
}

void FileContainer::Push(uint32 size) {
    auto& metadata = reinterpret_cast<Metadata*>(metadataAddr)[count];

    metadata.off  = pos;
    metadata.size = size;

    pos += size;
    count++;
}

void FileDataWindow() {
    constexpr uint32 fileDataGroupItemCounts[] = {
        4,
        136,
        60,
        28,
        1,
        128,
        6,
    };
    constexpr uint8 fileDataGroupCount                              = static_cast<uint8>(countof(fileDataGroupItemCounts));
    static FileContainer fileDataGroupNames                         = {};
    static FileContainer fileDataGroupItemNames[fileDataGroupCount] = {};
    static FileContainer enemyFileDataItemNames                     = {};
    static FileContainer enemyFileDataMetadataItemNames             = {};

    static bool run = false;
    if (!run) {
        run = true;

        {
            auto& container = fileDataGroupNames;

            container.Init((fileDataGroupCount * 5), (fileDataGroupCount * sizeof(FileContainer::Metadata)));

            old_for_all(uint8, groupIndex, fileDataGroupCount) {
                auto dest = reinterpret_cast<char*>(container.dataAddr + container.pos);
                auto size = (container.dataSize - container.pos);

                snprintf(dest, size, "%.4u", groupIndex);

                container.Push(5);
            }
        }


        uint32 g_itemIndex = 0;

        old_for_all(uint8, groupIndex, fileDataGroupCount) {
            auto& container = fileDataGroupItemNames[groupIndex];
            auto& itemCount = fileDataGroupItemCounts[groupIndex];

            container.Init((itemCount * 10), (itemCount * sizeof(FileContainer::Metadata)));

            old_for_all(uint32, itemIndex, itemCount) {
                auto dest = reinterpret_cast<char*>(container.dataAddr + container.pos);
                auto size = (container.dataSize - container.pos);

                snprintf(dest, size, "%.4u %.4u", itemIndex, g_itemIndex);

                container.Push(10);

                g_itemIndex++;
            }
        }


        {
            const uint32 itemCount = ENEMY_FILE_DATA_COUNT;

            auto& container = enemyFileDataItemNames;

            container.Init((itemCount * 6), (itemCount * sizeof(FileContainer::Metadata)));


            old_for_all(uint32, itemIndex, itemCount) {
                auto dest = reinterpret_cast<char*>(container.dataAddr + container.pos);
                auto size = (container.dataSize - container.pos);

                snprintf(dest, size, "%.4u ", itemIndex);

                container.Push(6);
            }
        }


        {
            const uint32 itemCount = ENEMY::COUNT;

            auto& container = enemyFileDataMetadataItemNames;

            container.Init((itemCount * 7), (itemCount * sizeof(FileContainer::Metadata)));


            old_for_all(uint32, itemIndex, itemCount) {
                auto dest = reinterpret_cast<char*>(container.dataAddr + container.pos);
                auto size = (container.dataSize - container.pos);

                snprintf(dest, size, "%.4u  ", itemIndex);

                container.Push(7);
            }
        }
    }


    if (!showFileDataWindow) {
        return;
    }


    static bool run2 = false;
    if (!run2) {
        run2 = true;

        ImGui::SetNextWindowSize(ImVec2(700, 700));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
    }


    if (ImGui::Begin("FileData", &showFileDataWindow)) {
		ImGui::SetWindowFontScale(scaleFactorY);
        ImGui::Text("");

        auto GUI_FileData = [&](FileData& fileData) {
            ImGui::PushItemWidth(200);

            auto addr = &fileData;

            GUI_Input<uint64>("this", *reinterpret_cast<uint64*>(&addr), 0, "%.16llX", ImGuiInputTextFlags_ReadOnly);
            GUI_Input<uint32>("group", fileData.group, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint32>("status", fileData.status, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint64>(
                "typeDataAddr", *reinterpret_cast<uint64*>(&fileData.typeDataAddr), 0, "%.16llX", ImGuiInputTextFlags_EnterReturnsTrue);
            if (fileData.typeDataAddr) {
                ImGui::Text((*fileData.typeDataAddr).typeName);
            }
            GUI_Input<uint64>("file", *reinterpret_cast<uint64*>(&fileData.file), 0, "%.16llX", ImGuiInputTextFlags_EnterReturnsTrue);
            if (GUI_Button("Reset")) {
                SetMemory(&fileData, 0, sizeof(fileData));
            }

            ImGui::PopItemWidth();
        };

        auto GUI_FileDataMetadata = [&](FileDataMetadata& metadata) {
            ImGui::PushItemWidth(200);

            auto addr = &metadata;

            GUI_Input<uint64>("this", *reinterpret_cast<uint64*>(&addr), 0, "%.16llX", ImGuiInputTextFlags_ReadOnly);

            GUI_Input<uint64>(
                "funcAddrs", *reinterpret_cast<uint64*>(&metadata.funcAddrs), 0, "%.16llX", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint64>(
                "lastAddr", *reinterpret_cast<uint64*>(&metadata.lastAddr), 0, "%.16llX", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint64>(
                "nextAddr", *reinterpret_cast<uint64*>(&metadata.nextAddr), 0, "%.16llX", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint64>(
                "fileDataAddr", *reinterpret_cast<uint64*>(&metadata.fileDataAddr), 0, "%.16llX", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint32>("category", metadata.category, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint32>("fileSetIndex", metadata.fileSetIndex, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            if (GUI_Button("Reset")) {
                SetMemory(&metadata, 0, sizeof(metadata));
            }

            ImGui::PopItemWidth();
        };


        GUI_SectionStart("Default File Data");

        uint32 g_itemIndex = 0;

        old_for_all(uint32, groupIndex, fileDataGroupCount) {
            auto open = ImGui::CollapsingHeader(fileDataGroupNames[groupIndex]);

            auto& itemCount = fileDataGroupItemCounts[groupIndex];

            ImGui::Indent(20);

            old_for_all(uint32, itemIndex, itemCount) {
                if (open && ImGui::CollapsingHeader(fileDataGroupItemNames[groupIndex][itemIndex])) {
                    ImGui::Indent(20);

                    auto& fileData = reinterpret_cast<FileData*>(appBaseAddr + 0xC99D30)[g_itemIndex];

                    GUI_FileData(fileData);

                    ImGui::Unindent(20);
                }

                g_itemIndex++;
            }

            ImGui::Unindent(20);
        }

        GUI_SectionEnd();
        ImGui::Text("");

        GUI_SectionStart("Enemy File Data");

        old_for_all(uint32, fileDataIndex, ENEMY_FILE_DATA_COUNT) {
            if (ImGui::CollapsingHeader(enemyFileDataItemNames[fileDataIndex])) {
                ImGui::Indent(20);

                GUI_FileData(enemyFileData[fileDataIndex]);

                ImGui::Unindent(20);
            }
        }

        GUI_SectionEnd();
        ImGui::Text("");

        GUI_SectionStart("Enemy File Data Metadata");

        old_for_all(uint32, index, ENEMY::COUNT) {
            if (ImGui::CollapsingHeader(enemyFileDataMetadataItemNames[index])) {
                ImGui::Indent(20);

                GUI_FileDataMetadata(enemyFileDataMetadata[index]);

                ImGui::Unindent(20);
            }
        }

        ImGui::Text("");
    }

    ImGui::End();
}


void ActorWindow() {
    if (!showActorWindow) {
        return;
    }


    static bool run = false;
    if (!run) {
        run = true;

        ImGui::SetNextWindowSize(ImVec2(700, 700));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
    }


    if (ImGui::Begin("ActorWindow", &showActorWindow)) {
		ImGui::SetWindowFontScale(scaleFactorY);
        ImGui::Text("");


        if (ImGui::CollapsingHeader("Default")) {
            ImGui::Text("");

            old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                auto& newActorData = g_defaultNewActorData[entityIndex];

                // auto & characterName = characterIndexNames[characterIndex];
                auto& entityName = entityEnumNames[entityIndex];

                ImGui::Text(entityName);

                ImGui::PushItemWidth(150.0f);

                GUI_Input<byte64>(
                    "baseAddr", *reinterpret_cast<byte64*>(&newActorData.baseAddr), 0, "%llX", ImGuiInputTextFlags_EnterReturnsTrue);
                GUI_Input<uint8>("visibility", newActorData.visibility, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
                GUI_Checkbox("enableCollision", newActorData.enableCollision);
                [&]() {
                    if (!newActorData.baseAddr) {
                        return;
                    }
                    auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

                    GUI_Input("Speed", actorData.speed, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input("Speed Multiplier", actorData.speedMultiplier, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

                    GUI_Input("x", actorData.position.x, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input("y", actorData.position.y, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input("z", actorData.position.z, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input("a", actorData.position.a, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

                    GUI_Input("Hit Points", actorData.hitPoints, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input("Max Hit Points", actorData.maxHitPoints, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input("Magic Points", actorData.magicPoints, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input("Max Magic Points", actorData.maxMagicPoints, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                }();

                ImGui::PopItemWidth();

                ImGui::Text("");
            }
        }


        old_for_all(uint8, playerIndex, PLAYER_COUNT) {
            auto& playerData = GetPlayerData(playerIndex);

            // auto playerName = playerNames[playerIndex];

            if (!ImGui::CollapsingHeader(playerIndexNames[playerIndex])) {
                continue;
            }

            ImGui::Text("");

            ImGui::PushItemWidth(150.0f);
            GUI_Input<uint8>("characterCount", playerData.characterCount, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint8>("characterIndex", playerData.characterIndex, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint8>("lastCharacterIndex", playerData.lastCharacterIndex, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint8>("activeCharacterIndex", playerData.activeCharacterIndex, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            GUI_Input<uint8>("collisionGroup", playerData.collisionGroup, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::PopItemWidth();
            ImGui::Text("");

            ImGui::Indent(20);

            old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
                auto& characterName = characterIndexNames[characterIndex];

                if (!ImGui::CollapsingHeader(characterName)) {
                    continue;
                }

                ImGui::Text("");

                old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                    auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);
                    auto& newActorData  = GetNewActorData(playerIndex, characterIndex, entityIndex);

                    // auto & characterName = characterIndexNames[characterIndex];
                    auto& entityName = entityEnumNames[entityIndex];

                    ImGui::Text(entityName);

                    ImGui::PushItemWidth(150.0f);

                    GUI_Input<uint8>("character", characterData.character, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input<uint8>("costume", characterData.costume, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input<byte64>(
                        "baseAddr", *reinterpret_cast<byte64*>(&newActorData.baseAddr), 0, "%llX", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input<uint8>("visibility", newActorData.visibility, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Checkbox("enableCollision", newActorData.enableCollision);
                    [&]() {
                        if (!newActorData.baseAddr) {
                            return;
                        }
                        auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

                        GUI_Input("Speed", actorData.speed, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                        GUI_Input("Speed Multiplier", actorData.speedMultiplier, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

                        GUI_Input("x", actorData.position.x, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                        GUI_Input("y", actorData.position.y, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                        GUI_Input("z", actorData.position.z, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                        GUI_Input("a", actorData.position.a, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

                        GUI_Input("Hit Points", actorData.hitPoints, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                        GUI_Input("Max Hit Points", actorData.maxHitPoints, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                        GUI_Input("Magic Points", actorData.magicPoints, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                        GUI_Input("Max Magic Points", actorData.maxMagicPoints, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
                    }();

                    ImGui::PopItemWidth();

                    ImGui::Text("");
                }
            }

            ImGui::Unindent(20);

            ImGui::Text("");
        }


        ImGui::Text("");
    }

    ImGui::End();
}


void EventDataWindow() {
    if (!showEventDataWindow) {
        return;
    }

    auto pool_8096 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    if (!pool_8096 || !pool_8096[8]) {
        return;
    }
    auto& eventData = *reinterpret_cast<EventData*>(pool_8096[8]);


    static EventData eventData2 = {};

    static bool run = false;
    if (!run) {
        run = true;

        ImGui::SetNextWindowSize(ImVec2(700, 700));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
    }


    if (ImGui::Begin("EventData", &showEventDataWindow)) {
		ImGui::SetWindowFontScale(scaleFactorY);
        ImGui::Text("");

        ImGui::PushItemWidth(150);

        GUI_Input<uint32>("room", eventData2.room, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
        GUI_Input<uint32>("position", eventData2.position, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
        GUI_Input<uint32>("event", eventData2.event, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
        GUI_Input<uint32>("subevent", eventData2.subevent, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
        GUI_Input<uint32>("screen", eventData2.screen, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
        GUI_Input<uint32>("nextScreen", eventData2.nextScreen, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);

        ImGui::PopItemWidth();

        ImGui::Text("");

        if (GUI_Button("Apply")) {
            eventData.room       = eventData2.room;
            eventData.position   = eventData2.position;
            eventData.event      = eventData2.event;
            eventData.subevent   = eventData2.subevent;
            eventData.screen     = eventData2.screen;
            eventData.nextScreen = eventData2.nextScreen;
        }

        ImGui::Text("");
    }

    ImGui::End();
}


void RegionDataWindow() {
    static bool run = false;
    if (!run) {
        run = true;
    }

    if (!showRegionDataWindow) {
        return;
    }

    static bool run2 = false;
    if (!run2) {
        run2 = true;

        ImGui::SetNextWindowSize(ImVec2(700, 700));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
    }

    if (ImGui::Begin("RegionData", &showRegionDataWindow)) {
		ImGui::SetWindowFontScale(scaleFactorY);
        ImGui::Text("");


        auto GUI_RegionData = [&](RegionData& regionData) {
            ImGui::PushItemWidth(200);

            GUI_Input<uint64>("metadataAddr", *reinterpret_cast<uint64*>(&regionData.metadataAddr), 0, "%llX",
                ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_ReadOnly);
            GUI_Input<uint64>("dataAddr", *reinterpret_cast<uint64*>(&regionData.dataAddr), 0, "%llX",
                ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_ReadOnly);
            GUI_Input<uint32>(
                "capacity", regionData.capacity, 0, "%X", ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_ReadOnly);
            GUI_Input<uint32>(
                "boundary", regionData.boundary, 0, "%X", ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_ReadOnly);
            GUI_Input<uint32>("size", regionData.size, 0, "%X", ImGuiInputTextFlags_ReadOnly);
            GUI_Input<uint32>("pipe", regionData.pipe, 0, "%u", ImGuiInputTextFlags_ReadOnly);
            GUI_Input<uint32>("count", regionData.count, 0, "%u", ImGuiInputTextFlags_ReadOnly);

            ImGui::PopItemWidth();
        };

        auto regionDataAddr = reinterpret_cast<RegionData*>(appBaseAddr + 0xCA8910);
        /*
        dmc3.exe+2C61BF - 4C 8D 25 4A279E00 - lea r12,[dmc3.exe+CA8910]
        dmc3.exe+2C61C6 - 44 8B C5          - mov r8d,ebp
        */

        static uint32 count = 3;

        GUI_Input<uint32>("Count", count, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);

        old_for_all(uint32, index, count) {
            auto& regionData = regionDataAddr[index];

            GUI_RegionData(regionData);
            ImGui::Text("");
        }

        ImGui::Text("");
    }
    ImGui::End();
}


void SoundWindow() {
    if (!showSoundWindow) {
        return;
    }

    static bool run = false;
    if (!run) {
        run = true;

        ImGui::SetNextWindowSize(ImVec2(600, 650));
        ImGui::SetNextWindowPos(ImVec2(0, 0));
    }

    if (ImGui::Begin("Sound", &showSoundWindow)) {
		ImGui::SetWindowFontScale(scaleFactorY);
        ImGui::Text("");


        static uint32 fmodChannelIndex       = 0;
        static FMOD_CHANNEL* fmodChannelAddr = 0;
        static float volume                  = 1.0f;
        static FMOD_RESULT fmodResult        = 0;

        ImGui::PushItemWidth(200);
        if (GUI_Input<uint32>("FMOD Channel Index", fmodChannelIndex, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue)) {
            fmodChannelAddr = reinterpret_cast<FMOD_CHANNEL**>(appBaseAddr + 0x5DE3E0)[fmodChannelIndex];
        }
        GUI_Input<uint64>("FMOD Channel Address", *reinterpret_cast<uint64*>(&fmodChannelAddr), 0, "%llX",
            ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
        GUI_Input<float>("Volume", volume, 0.1f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopItemWidth();
        ImGui::Text("");

        if (GUI_Button("SetVolume")) {
            fmodResult = FMOD_Channel_SetVolume(fmodChannelAddr, volume);
        }

        ImGui::Text("fmodResult %X", fmodResult);


        static byte8* headMetadataAddr = 0;

        ImGui::PushItemWidth(200);
        GUI_Input<uint64>("Head Metadata Address", *reinterpret_cast<uint64*>(&headMetadataAddr), 0, "%llX",
            ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopItemWidth();
        ImGui::Text("");

        [&]() {
            if (!headMetadataAddr) {
                return;
            }

            auto& headMetadata = *reinterpret_cast<HeadMetadata*>(headMetadataAddr);

            auto& vagiMetadata = *reinterpret_cast<VagiMetadata*>(headMetadataAddr + headMetadata.vagiMetadataOff);


            if (ImGui::CollapsingHeader("Vagi")) {
                ImGui::Text("");

                ImGui::PushItemWidth(200);

                GUI_Input<uint32>(
                    "size", vagiMetadata.size, 0, "%X", ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
                GUI_Input<uint32>("last", vagiMetadata.last, 0);

                ImGui::Text("");

                auto itemCount = (vagiMetadata.last + 1);

                ImGui::Text("itemCount %u", itemCount);

                old_for_all(uint32, itemIndex, itemCount) {
                    auto& item = vagiMetadata.items[itemIndex];

                    ImGui::Text("");

                    ImGui::Text("%u", itemIndex);
                    GUI_Input<uint32>(
                        "off", item.off, 0, "%X", ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input<uint32>(
                        "size", item.size, 0, "%X", ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
                    GUI_Input<uint32>("sampleRate", item.sampleRate, 1000, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
                }

                ImGui::PopItemWidth();

                ImGui::Text("");
            }
        }();

        ImGui::Text("");
    }
    ImGui::End();
}


#ifndef NDEBUG
void MemlimitIncreaseSection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	GUI_Title("MEMLIMIT INCREASE");

	ImGui::PushItemWidth(itemWidth);
	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::TextWrapped("Check an option to turn that patch OFF. Changes apply the next time the game is launched.");
	ImGui::Text("");

	GUI_Checkbox2("Disable D3D Buffer Increase", activeCrimsonConfig.Memlimit.disableD3DBuffers, queuedCrimsonConfig.Memlimit.disableD3DBuffers);
	GUI_Checkbox2("Disable Heap Size Increase", activeCrimsonConfig.Memlimit.disableHeapSizes, queuedCrimsonConfig.Memlimit.disableHeapSizes);
	GUI_Checkbox2("Disable Heap Block Size Increase", activeCrimsonConfig.Memlimit.disableBlockSizes, queuedCrimsonConfig.Memlimit.disableBlockSizes);
	GUI_Checkbox2("Disable Render Pool Increase", activeCrimsonConfig.Memlimit.disableRenderPools, queuedCrimsonConfig.Memlimit.disableRenderPools);
	GUI_Checkbox2("Legacy File Sizes (128 MB / 64 MB)", activeCrimsonConfig.Memlimit.legacyFileMemory, queuedCrimsonConfig.Memlimit.legacyFileMemory);

	ImGui::PopStyleColor();
	ImGui::PopFont();
	ImGui::PopItemWidth();
	ImGui::Text("");
}
#endif

void DebugSection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	GUI_Title("DEBUG OPTIONS");

	ImGui::PushItemWidth(itemWidth);
	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	float smallerComboMult = 0.7f;

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;

		if (ImGui::BeginTable("DebugCheatsOptionsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Debug Tools", activeCrimsonGameplay.Debug.debugTools, queuedCrimsonGameplay.Debug.debugTools)) {
				if (activeCrimsonGameplay.Debug.debugTools) {
					activeConfig.debugOverlayData.enable = true;
					queuedConfig.debugOverlayData.enable = true;
				} else {
					activeConfig.debugOverlayData.enable = false;
					queuedConfig.debugOverlayData.enable = false;
				}
			}

			if (!activeCrimsonGameplay.Debug.debugTools) {
				ImGui::EndTable();
				ImGui::PopStyleColor();
				ImGui::PopFont();
				ImGui::PopItemWidth();
				ImGui::Text("");
				return;
			}
			
			ImGui::TableNextColumn();
			GUI_Checkbox2("Debug Overlay", activeConfig.debugOverlayData.enable, queuedConfig.debugOverlayData.enable);
			ImGui::EndTable();
		}
	}

	

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	if (ImGui::CollapsingHeader("DEBUG")) {

		ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
		

		ImGui::Text("");

		GUI_Checkbox2("Show Hitboxes", activeCrimsonGameplay.Debug.showHitboxes, queuedCrimsonGameplay.Debug.showHitboxes);
		ImGui::Indent();
		GUI_Checkbox2("Attack Hitboxes", activeCrimsonGameplay.Debug.showAttackHitboxes, queuedCrimsonGameplay.Debug.showAttackHitboxes);
		GUI_Checkbox2("Hurt Hitboxes", activeCrimsonGameplay.Debug.showHurtHitboxes, queuedCrimsonGameplay.Debug.showHurtHitboxes);
		if (activeCrimsonGameplay.Debug.showHitboxes) {
			CrimsonCollisionDebug::DrawLegend();
		}
		ImGui::Unindent();

		bool condition = (!InGame() || activeConfig.Actor.playerCount == 1);
		GUI_PushDisable(condition);
		for_each(players, 1, activeConfig.Actor.playerCount) {
			bool isDead = CrimsonGameplay::CanBeRevived(players);
			//GUI_PushDisable(!isDead);
			std::string inputLabel = "Revive Player " + std::to_string(players + 1) + "##playerReviveLabel";
			if (GUI_Button(inputLabel.c_str())) {
				CrimsonGameplay::RevivePlayer(players);
			}

			//GUI_PopDisable(!isDead);
		}



		GUI_PopDisable(condition);
		if (ImGui::Button("heheh")) {
			CrimsonDetours::SampleModDetour1();
		}

		CrimsonEfk::EffekDrawImgui();
		// if (ImGui::Button("EnableCrazyComboHook")){
		//	HoldToCrazyComboHook->Toggle(true);
		// }

		// Move these variables if you wanted
		static int vfxBank = 0;
		static int vfxId = 0;
		static int boneIdx = 0;
		static bool enableCustomColor = false;

		ImGui::InputInt("Effect Bank", &vfxBank);
		ImGui::InputInt("Effect ID", &vfxId);
		ImGui::InputInt("Effect Bone", &boneIdx);
		static int effectPlayerID = 0;
		ImGui::InputInt("Player", &effectPlayerID);
		ImGui::Checkbox("CustomColor", &enableCustomColor);
		auto pPlayer = (void*)crimsonPlayer[effectPlayerID].playerPtr;
		uint32 vfxColor = CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[0]);
		if (ImGui::Button("CreateEffect")) {
			CrimsonDetours::CreateEffectDetour(pPlayer, vfxBank, vfxId, boneIdx, enableCustomColor, vfxColor, 1);
		}

		ImGui::Text("");

		GUI_Checkbox2("Original JDC VFX Reference for JF", activeCrimsonConfig.VFX.originalJDCReference,
			queuedCrimsonConfig.VFX.originalJDCReference);

		GUI_Checkbox("g_noTeleport", g_noTeleport);


		GUI_Checkbox("g_showShop", g_showShop);

		GUI_Input<float>("saveTimeout", GUI::saveTimeout, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);


		{
			static int32 group = 0;
			static int32 index = 0;

			ImGui::PushItemWidth(150);
			GUI_Input<int32>("group", group, 1, "%d", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input<int32>("index", index, 1, "%d", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();
			ImGui::Text("");

			if (GUI_Button("Play Sound")) {
				FMOD_PlaySound(group, index);
			}
		}

		ImGui::Text("");


		GUI_Checkbox2("Welcome", activeConfig.welcome, queuedConfig.welcome);
		ImGui::Text("");


		if (ImGui::BeginTable("DebugWindowButtons", 5, ImGuiTableFlags_SizingFixedFit)) {
			ImGui::TableNextColumn();
			if (GUI_Button("Actor")) {
				showActorWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Menu Rects")) {
				CrimsonMouseMenu::g_showMenuRectsWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("EventData")) {
				showEventDataWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Exp Stuff")) {
				showExpWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("File Data")) {
				showFileDataWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Mission Data")) {
				showMissionDataWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Region Data")) {
				showRegionDataWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Sound")) {
				showSoundWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Splitscreen HUD")) {
				showSplitscreenHudWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Single Player HUD")) {
				showSinglePlayerHudWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Multiplayer HUD")) {
				showMultiplayerHudWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Lock-On HUD")) {
				showLockOnHudWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Crimson HUD 2.0")) {
				showDanteHUD2Window = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Crimson HUD 2.0 Multiplayer")) {
				showDanteHUD2SplitWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Multiplayer Bars")) {
				showMultiplayerBarsWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("HUD 2.0 Boss Bars")) {
				showBossHUD2Window = true;
			}

			/*
			ImGui::TableNextColumn();
			if (GUI_Button("Dante Aerial Tweaks")) {
				showDanteAerialTweaksWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Vergil Aerial Tweaks")) {
				showVergilAerialTweaksWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Darkslayer Dimension Slash")) {
				showDarkslayerDimensionSlashWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Shooting Star")) {
				showShootingStarWindow = true;
			}

			ImGui::TableNextColumn();
			if (GUI_Button("Ecstasy")) {
				showEcstasyWindow = true;
			}
			*/

			// ImGui::TableNextColumn();
			// if (GUI_Button("Button Prompts")) {
			//	showButtonPromptsWindow = true;
			// }

			// ImGui::TableNextColumn();
			// if (GUI_Button("Revive Tuning")) {
			//	showReviveTuningWindow = true;
			// }

			// ImGui::TableNextColumn();
			// if (GUI_Button("Darkslayer Aerial Cleave")) {
			//	showDarkslayerAerialCleaveWindow = true;
			// }
			ImGui::EndTable();
		}
		ImGui::Text("");

		if (GUI_Button("Close All")) {
			showSplitscreenHudWindow = false;
			showDanteHUD2Window = false;
			showDanteHUD2SplitWindow = false;
			showBossHUD2Window = false;
			showReviveTuningWindow = false;
			showSinglePlayerHudWindow = false;
			showMultiplayerHudWindow = false;
			showLockOnHudWindow = false;
			showMultiplayerBarsWindow = false;
			showActorWindow = false;
			showEventDataWindow = false;
			showExpWindow = false;
			showFileDataWindow = false;
			showMissionDataWindow = false;
			showRegionDataWindow = false;
			showSoundWindow = false;
			showDarkslayerAerialCleaveWindow = false;
			showDarkslayerDimensionSlashWindow = false;
			showShootingStarWindow = false;
			showDanteAerialTweaksWindow = false;
			showVergilAerialTweaksWindow = false;
			showEcstasyWindow = false;
			showButtonPromptsWindow = false;
			CrimsonMouseMenu::g_showMenuRectsWindow = false;
		}
		ImGui::Text("");


		auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);


		GUI_Checkbox("One Hit Kill", sessionData.oneHitKill);
		ImGui::Text("");

		GUI_Checkbox("unlockDevilTrigger", sessionData.unlockDevilTrigger);
		ImGui::SameLine();							
		if (GUI_Button("Fix Devil Trigger")) {
			sessionData.unlockDevilTrigger = true;
			sessionData.magicPoints = 3000;
		}
		TooltipHelper("Applies to sessionData. Needs Mission Restart for it to take effect.");
		ImGui::Text("");


		ImGui::Text("");

		if (GUI_Checkbox2(
			"Disable Player Actor Idle Timer", activeConfig.disablePlayerActorIdleTimer, queuedConfig.disablePlayerActorIdleTimer)) {
			ToggleDisablePlayerActorIdleTimer(activeConfig.disablePlayerActorIdleTimer);
		}
		ImGui::Text("");


		{
			static ModelData* modelDataAddr = 0;
			static BodyPartData* bodyPartDataAddr = 0;
			static NewArchiveMetadata* archiveAddr = 0;

			static uint16 cacheFileIndex = em034;

			static char buffer[8];
			static byte8* file = 0;
			static uint32 fileIndex = 0;

			static char subbuffer[8];
			static byte8* subfile = 0;
			static uint32 subfileIndex = 0;


			GUI_Input<byte64>("modelDataAddr", *reinterpret_cast<byte64*>(&modelDataAddr), 0, "%llX",
				ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsHexadecimal);

			GUI_Input<byte64>("bodyPartDataAddr", *reinterpret_cast<byte64*>(&bodyPartDataAddr), 0, "%llX",
				ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsHexadecimal);

			GUI_Input<byte64>("archiveAddr", *reinterpret_cast<byte64*>(&archiveAddr), 0, "%llX",
				ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsHexadecimal);


			// @Todo: Set Archive.

			GUI_Input<uint16>("cacheFileIndex", cacheFileIndex, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);


			ImGui::PushItemWidth(50);
			ImGui::InputText("", buffer, sizeof(buffer));
			ImGui::PopItemWidth();
			ImGui::SameLine();

			ImGui::PushItemWidth(150);
			GUI_Input<byte64>("", *reinterpret_cast<byte64*>(&file), 0, "%llX",
				ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::SameLine();
			GUI_Input<uint32>("", fileIndex);
			ImGui::PopItemWidth();
			ImGui::SameLine();
			if (GUI_Button("Set File")) {
				[&]() {
					if (!archiveAddr) {
						return;
					}
					auto& archive = *archiveAddr;


					file = archive[fileIndex];

					SetMemory(buffer, 0, sizeof(buffer));


					if (!file) {
						return;
					}

					CopyMemory(buffer, file, 4);
					}();
			}


			ImGui::PushItemWidth(50);
			ImGui::InputText("", subbuffer, sizeof(subbuffer));
			ImGui::PopItemWidth();
			ImGui::SameLine();
			ImGui::PushItemWidth(150);
			GUI_Input<uint64>("", *reinterpret_cast<uint64*>(&subfile), 0, "%llX",
				ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::SameLine();
			GUI_Input<uint32>("", subfileIndex);
			ImGui::PopItemWidth();
			ImGui::SameLine();
			// @Todo: Update.
			if (GUI_Button("Set Subfile")) {
				[&]() {
					auto subarchive = file;
					if (!subarchive) {
						return;
					}

					auto& subarchiveMetadata = *reinterpret_cast<ArchiveMetadata*>(subarchive);

					if ((subarchiveMetadata.signature[0] != 'P') || (subarchiveMetadata.signature[1] != 'A') ||
						(subarchiveMetadata.signature[2] != 'C')) {
						MessageBoxA(0, "Wrong Signature", 0, 0);

						return;
					}

					if (subfileIndex >= subarchiveMetadata.fileCount) {
						MessageBoxA(0, "Out of range.", 0, 0);

						return;
					}

					auto subfileOff = subarchiveMetadata.fileOffs[subfileIndex];
					if (!subfileOff) {
						return;
					}

					subfile = (file + subfileOff);

					SetMemory(subbuffer, 0, sizeof(subbuffer));

					if (!subfile) {
						return;
					}

					CopyMemory(subbuffer, (subfile + 4), 3);
					}();
			}


			if (GUI_Button("Play File Motion")) {
				[&]() {
					// IntroduceMainActorData(actorBaseAddr, actorData, return);
					if (!modelDataAddr) {
						return;
					}

					func_8AC80(
						// actorData.newModelData[0],
						*modelDataAddr, UPPER_BODY, file, 0, false);
					func_8AC80(
						// actorData.newModelData[0],
						*modelDataAddr, LOWER_BODY, file, 0, false);
					}();
			}

			if (GUI_Button("Play Subfile Motion")) {
				[&]() {
					if (!modelDataAddr) {
						return;
					}
					// IntroduceMainActorData(actorBaseAddr, actorData, return);

					func_8AC80(
						// actorData.newModelData[0],
						*modelDataAddr, UPPER_BODY, subfile, 0, false);
					func_8AC80(
						// actorData.newModelData[0],
						*modelDataAddr, LOWER_BODY, subfile, 0, false);

					// auto bodyPartData2

					auto& done1 = *reinterpret_cast<bool*>(reinterpret_cast<byte8*>(&bodyPartDataAddr[0]) + 0xBA) = false;
					auto& done2 = *reinterpret_cast<bool*>(reinterpret_cast<byte8*>(&bodyPartDataAddr[1]) + 0xBA) = false;
					}();
			}
		}


		{
			static vec4 __declspec(align(16)) position = {};
			static vec4 __declspec(align(16)) multiplier = {};
			static __m128 __declspec(align(16)) height = {};


			GUI_Input("position x", position.x, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("position y", position.y, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("position z", position.z, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("position a", position.a, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);

			GUI_Input("multiplier x", multiplier.x, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("multiplier y", multiplier.y, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("multiplier z", multiplier.z, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("multiplier a", multiplier.a, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);


			GUI_Input("height x", height.m128_f32[0], 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("height y", height.m128_f32[1], 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("height z", height.m128_f32[2], 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input("height a", height.m128_f32[3], 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);


			if (GUI_Button("Grenade")) {
				// HoboBreak();

				func_175210(&position, &multiplier, height);
			}
		}


		{
			static uint32 event = 0;
			static uint8 action = 0;
			static uint64 actorIndex = 0;

			GUI_Input<decltype(actorIndex)>("actorIndex", actorIndex, 1, "%llu", ImGuiInputTextFlags_EnterReturnsTrue);

			GUI_Input<uint32>("event", event, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);

			GUI_Input<decltype(action)>("action", action, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);


			if (GUI_Button("Event")) {

				[&]() {
					if (!g_playerActorBaseAddrs[actorIndex]) {
						return;
					}
					auto& actorData = *reinterpret_cast<PlayerActorData*>(g_playerActorBaseAddrs[actorIndex]);

					actorData.action = action;

					func_1E09D0(actorData, event);
					}();
			}
		}

		ImGui::PopFont();

		
	}

	ImGui::PopFont();


	ImGui::PopItemWidth();
	ImGui::PopFont();
	ImGui::PopStyleColor();
	ImGui::Text("");
    
}

#pragma endregion

#pragma region Enemy

void EnemySpawnerToolSection() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);
	float smallerComboMult = 0.8f;

	if (GUI_TitleCheckbox2("ENEMY SPAWNER TOOL", activeCrimsonGameplay.Cheats.General.enemySpawnerTool,
		queuedCrimsonGameplay.Cheats.General.enemySpawnerTool, false)) {
		if (!activeCrimsonGameplay.Cheats.General.enemySpawnerTool) {
			activeConfig.enemyAutoSpawn = false;
			queuedConfig.enemyAutoSpawn = false;
		}
		CopyMemory(&queuedConfig.enemyCount, &defaultConfig.enemyCount, sizeof(queuedConfig.enemyCount));
		CopyMemory(&activeConfig.enemyCount, &queuedConfig.enemyCount, sizeof(activeConfig.enemyCount));

		CopyMemory(&queuedConfig.configCreateEnemyActorData, &defaultConfig.configCreateEnemyActorData, sizeof(queuedConfig.configCreateEnemyActorData));
		CopyMemory(&activeConfig.configCreateEnemyActorData, &queuedConfig.configCreateEnemyActorData, sizeof(activeConfig.configCreateEnemyActorData));

		CopyMemory(&queuedConfig.enemyAutoSpawn, &defaultConfig.enemyAutoSpawn, sizeof(queuedConfig.enemyAutoSpawn));
		CopyMemory(&activeConfig.enemyAutoSpawn, &queuedConfig.enemyAutoSpawn, sizeof(activeConfig.enemyAutoSpawn));
	}

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.enemySpawnerTool);

	const float columnWidth = 0.48f * queuedConfig.globalScale;
	const float rowHeight = 40.0f * queuedConfig.globalScale;

	if (ImGui::BeginTable("EnemySpawnerTable", 2)) {
		ImGui::TableSetupColumn("Left", 0, columnWidth * 2.0f);
		ImGui::TableSetupColumn("Right", 0, columnWidth * 2.0f);

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		GUI_Slider2<uint8>("Enemy Quantity", activeConfig.enemyCount, queuedConfig.enemyCount, 1, static_cast<uint8>(countof(activeConfig.configCreateEnemyActorData)));

		ImGui::TableNextColumn();
		GUI_Checkbox2("Auto Spawn", activeConfig.enemyAutoSpawn, queuedConfig.enemyAutoSpawn);

		ImGui::TableNextRow(0, rowHeight * 0.9f);
		ImGui::TableNextColumn();
		if (GUI_Button("SPAWN ALL", ImVec2(150.0f * scaleFactorY, 30.0f * scaleFactorY))) {
			old_for_all(uint8, index, activeConfig.enemyCount) {
				auto& data = activeConfig.configCreateEnemyActorData[index];
				CreateEnemyActor(data);
			}
		}

		ImGui::TableNextColumn();
		if (GUI_Button("Kill All Ladies")) {
			auto pool_9347 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
			if (pool_9347 && pool_9347[8]) {
				auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_9347[8]);
				old_for_all(uint32, enemyIndex, countof(enemyVectorData.metadata)) {
					auto& metadata = enemyVectorData.metadata[enemyIndex];
					if (!metadata.baseAddr) continue;

					auto& actor = *reinterpret_cast<EnemyActorDataLady*>(metadata.baseAddr);
					if (!actor.baseAddr || actor.enemy != ENEMY::LADY) continue;

					actor.event = EVENT_BOSS_LADY::DEATH;
					actor.state = 0;
					actor.friendly = false;
				}
			}
		}
		ImGui::EndTable();
	}

	ImGui::Spacing();

	// Enemy Entries
	ImGui::PushItemWidth(200);
	if (ImGui::BeginTable("EnemySpawnerTable2", 3)) {
		ImGui::TableSetupColumn("Left", 0, columnWidth * 2.0f);
		ImGui::TableSetupColumn("Right", 0, columnWidth * 2.0f);

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		old_for_all(uint8, index, activeConfig.enemyCount) {
			auto& activeData = activeConfig.configCreateEnemyActorData[index];
			auto& queuedData = queuedConfig.configCreateEnemyActorData[index];

			ImGui::PushID(index);

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("Enemy Slot %u", index + 1);
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth * 1.7f);
			UI::Combo2("Enemy", enemyNames, activeData.enemy, queuedData.enemy, ImGuiComboFlags_HeightLarge);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * 0.9f);
			GUI_Input2<uint32>("Variant", activeData.variant, queuedData.variant, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();
			GUI_Checkbox2("Use 1P Character Position", activeData.useMainActorData, queuedData.useMainActorData);

			bool disablePos = activeData.useMainActorData;
			GUI_PushDisable(disablePos);

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Input2<float>("X", activeData.position.x, queuedData.position.x, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();
			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Input2<float>("Y", activeData.position.y, queuedData.position.y, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();
			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Input2<float>("Z", activeData.position.z, queuedData.position.z, 10.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();
			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Input2<uint16>("Rotation", activeData.rotation, queuedData.rotation, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			GUI_PopDisable(disablePos);

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Input2<uint16>("Spawn Method", activeData.spawnMethod, queuedData.spawnMethod, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			if (GUI_Button("SPAWN", ImVec2(150.0f * scaleFactorY, 50.0f * scaleFactorY))) {
				CreateEnemyActor(activeData);
			}

			ImGui::PopID();
			ImGui::TableNextColumn();
		}

		ImGui::EndTable();
	}
	ImGui::PopItemWidth();

	GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.enemySpawnerTool);
	ImGui::PopStyleColor();
	ImGui::PopFont();
}


#pragma endregion

#pragma region Jukebox

void FMODJukeboxSection() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
	float smallerComboMult = 0.8f;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	GUI_Title("FMOD JUKEBOX TOOL", false);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	static char location[512];
	static char fileName[256];
	static new_size_t index = 0;
	static bool run = false;

	if (!run) {
		run = true;
		snprintf(fileName, sizeof(fileName), "%s", trackFilenames[index]);
	}

	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowHeight = 40.0f * queuedConfig.globalScale;

	if (ImGui::BeginTable("JukeboxTable", 2)) {
		ImGui::TableSetupColumn("c1", 0, columnWidth * 2.0f);
		ImGui::TableSetupColumn("c2", 0, columnWidth * 2.0f);

		ImGui::TableNextRow(0, rowHeight * 0.75f);
		ImGui::TableNextColumn();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("TRACK SELECTION");
		ImGui::PopFont();

		ImGui::TableNextColumn();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("CONTROL");
		ImGui::PopFont();

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();

		ImGui::PushItemWidth(itemWidth * smallerComboMult);
		ImGui::InputText("##Filename", fileName, sizeof(fileName));
		ImGui::PopItemWidth();

		ImGui::PushItemWidth(itemWidth * 1.3f);
		if (UI::Combo("", trackNames, index, ImGuiComboFlags_HeightLarge)) {
			snprintf(fileName, sizeof(fileName), "%s", trackFilenames[index]);
		}
		ImGui::PopItemWidth();

		ImGui::TableNextColumn();

		if (GUI_Button("PLAY", ImVec2(150.0f * scaleFactorY, 50.0f * scaleFactorY))) {
			snprintf(location, sizeof(location), "afs/sound/%s", fileName);
			PlayTrack(location);
		}

		if (GUI_Button("STOP", ImVec2(150.0f * scaleFactorY, 50.0f * scaleFactorY))) {
			PlayTrack("");
		}

		ImGui::EndTable();
	}

	ImGui::PopStyleColor();
	ImGui::PopFont();
}

#pragma endregion

#pragma region MusicSwitcher

// The same popup the cheat toggles use, so a hotkey press is visible on screen.
// The song title is left to the Now Playing banner.
void MusicSwitcherPreviousSong() {
	if (!CrimsonMusicSwitcher::PreviousSong()) {
		return;
	}

	cheatsPopUp.cheatText = "Previous Song (Music Switcher)";
	cheatsPopUp.showPopUp = true;

	if (activeCrimsonConfig.GUI.sounds) FMOD_PlaySound(0, 25);
}

void MusicSwitcherSkipSong() {
	if (!CrimsonMusicSwitcher::SkipSong()) {
		return;
	}

	cheatsPopUp.cheatText = "Next Song (Music Switcher)";
	cheatsPopUp.showPopUp = true;

	if (activeCrimsonConfig.GUI.sounds) FMOD_PlaySound(0, 25);
}

void MusicSwitcherSection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);
	auto& active = activeCrimsonConfig.MusicSwitcher;
	auto& queued = queuedCrimsonConfig.MusicSwitcher;

	GUI_TitleCheckbox2("MUSIC SWITCHER", active.enabled, queued.enabled, false, false, true);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	const auto& songs = CrimsonMusicSwitcher::Songs();
	const auto& playlists = CrimsonMusicSwitcher::Playlists();

	// Which playlist the editor is showing. Kept as a name so a rescan cannot
	// leave a dangling pointer behind.
	static std::string s_selected;
	static char s_nameBuffer[64] = {};
	static char s_newName[64] = {};
	static std::string s_nameBufferOwner;

	if (s_selected.empty() && !playlists.empty()) {
		s_selected = playlists.front().name;
	}

	auto PlaylistCombo = [&](const char* label, std::string& activeName, std::string& queuedName) {
		std::vector<std::string> names;
		names.push_back("None");

		for (const auto& playlist : CrimsonMusicSwitcher::Playlists()) {
			names.push_back(playlist.name);
		}

		size_t queuedIndex = 0;
		size_t activeIndex = 0;

		for (size_t index = 0; index < names.size(); ++index) {
			if (names[index] == queuedName) {
				queuedIndex = index;
			}
			if (names[index] == activeName) {
				activeIndex = index;
			}
		}

		ImGui::PushItemWidth(itemWidth);

		const bool changed = UI::ComboVectorString2(label, names, activeIndex, queuedIndex);

		ImGui::PopItemWidth();

		if (changed) {
			queuedName = (queuedIndex == 0) ? std::string() : names[queuedIndex];
			activeName = queuedName;
		}
	};
	if (ImGui::BeginTable("MusicSwitcherOptions", 2,
			ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_PadOuterX)) {
		ImGui::TableNextRow();

		// ---- Playback ----
		ImGui::TableNextColumn();
		ImGui::TextDisabled("PLAYBACK");

		GUI_Checkbox2("Per Character Playlists", active.perCharacterPools, queued.perCharacterPools);
		TooltipHelper("Dante and Vergil each get their own playlist. The pool is picked from whoever "
			"Player 1 is playing the moment a battle theme starts: Vergil reads the Vergil playlist, every "
			"other character reads the Dante one, so a mid-mission swap counts.");

		GUI_PushDisable(!queued.perCharacterPools);
		GUI_Checkbox2("Swap Playlist Mid-Fight", active.switchPlaylistOnCharacterSwap,
			queued.switchPlaylistOnCharacterSwap);
		TooltipHelper("Experimental: when Player 1 switches character during a fight, the song "
			"jumps to the new character's playlist. Off, a fight keeps the song it started with.");
		GUI_PopDisable(!queued.perCharacterPools);

		if (queued.perCharacterPools) {
			PlaylistCombo("Dante Battle Playlist", active.danteBattlePlaylist, queued.danteBattlePlaylist);
			PlaylistCombo("Vergil Battle Playlist", active.vergilBattlePlaylist, queued.vergilBattlePlaylist);
		} else {
			PlaylistCombo("Battle Playlist", active.battlePlaylist, queued.battlePlaylist);
		}

		GUI_Checkbox2("Keep Playing In Bloody Palace", active.keepPlayingInBloodyPalace,
			queued.keepPlayingInBloodyPalace);
		TooltipHelper("Bloody Palace only: keeps the battle song running through the room clears, the "
			"way a continuous mix would, instead of vanilla dropping the music between rooms. Songs hand over "
			"to the next one when they end instead of looping.");

		// ---- Defaults for new songs ----
		ImGui::TableNextColumn();
		ImGui::TextDisabled("NEW SONG DEFAULTS");

		int defaultMin = queued.defaultStartMinPercent;
		int defaultMax = queued.defaultStartMaxPercent;

		ImGui::PushItemWidth(itemWidth * 0.5f);

		if (ImGui::InputInt("Default Start Min", &defaultMin, 5, 10)) {
			queued.defaultStartMinPercent = (uint8)std::clamp(defaultMin, 0, 100);
			queued.defaultStartMaxPercent =
				(uint8)std::max<int>(queued.defaultStartMinPercent, queued.defaultStartMaxPercent);
			active.defaultStartMinPercent = queued.defaultStartMinPercent;
			active.defaultStartMaxPercent = queued.defaultStartMaxPercent;
			::GUI::save = true;
		}
		ImGui::SameLine();
		ImGui::TextDisabled("%%");

		if (ImGui::InputInt("Default Start Max", &defaultMax, 5, 10)) {
			queued.defaultStartMaxPercent = (uint8)std::clamp(defaultMax, 0, 100);
			queued.defaultStartMinPercent =
				(uint8)std::min<int>(queued.defaultStartMinPercent, queued.defaultStartMaxPercent);
			active.defaultStartMinPercent = queued.defaultStartMinPercent;
			active.defaultStartMaxPercent = queued.defaultStartMaxPercent;
			::GUI::save = true;
		}
		ImGui::SameLine();
		ImGui::TextDisabled("%%");

		ImGui::PopItemWidth();

		ImGui::TextDisabled("Songs added from now on start in this window.");

		MusicSwitcherPlaylist* defaultsPlaylist = CrimsonMusicSwitcher::EditablePlaylist(s_selected);
		const bool canApplyDefaults = (defaultsPlaylist != NULL) && !defaultsPlaylist->songs.empty();

		GUI_PushDisable(!canApplyDefaults);
		if (GUI_Button("APPLY DEFAULTS TO ALL SONGS",
				ImVec2(330.0f * scaleFactorY, 28.0f * scaleFactorY))) {
			CrimsonMusicSwitcher::ApplyDefaultStartToAll(*defaultsPlaylist);
			CrimsonMusicSwitcher::SavePlaylist(*defaultsPlaylist);
		}
		GUI_PopDisable(!canApplyDefaults);

		TooltipHelper("Sets Start Min and Start Max of every song in the playlist being edited to the "
			"defaults above. Each row can still be edited on its own afterwards.");

		// ---- Library and display ----
		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::TextDisabled("LIBRARY");

		GUI_Checkbox2("Include Original Game Songs", active.includeVanillaSongs, queued.includeVanillaSongs);
		TooltipHelper("Also offers the music in data\\dmc3\\afs\\sound, so the game's own tracks "
			"can be used in playlists.");

		ImGui::TableNextColumn();
		ImGui::TextDisabled("AUDIO & DISPLAY");

		static float defaultLufs = MusicSwitcherLoudness::kDefaultTargetLufs;

		ImGui::PushItemWidth(itemWidth * 1.1f);
		GUI_Slider2FloatDefault("Normalized Volume (LUFS)", active.normalizeTargetLufs,
			queued.normalizeTargetLufs, defaultLufs, -40.0f, -10.0f, 0.1f, "%.1f");
		ImGui::PopItemWidth();

		char lufsTooltip[256];
		snprintf(lufsTooltip, sizeof(lufsTooltip),
			"Level every song is measured onto. Lower is quieter; %.1f roughly matches "
			"the Vanilla game's battle music volume in a fight.", MusicSwitcherLoudness::kDefaultTargetLufs);
		TooltipHelper(lufsTooltip);

		GUI_Checkbox2("Now Playing Banner", active.nowPlayingBanner, queued.nowPlayingBanner);
		TooltipHelper("Shows the song title, artist, cover art and progress in the top right when a "
			"battle song starts.");

		ImGui::EndTable();
	}

	const bool canStepSong = CrimsonMusicSwitcher::CanStepSong();

	GUI_PushDisable(!canStepSong);
	if (GUI_Button("PREVIOUS", ImVec2(130.0f * scaleFactorY, 40.0f * scaleFactorY))) {
		MusicSwitcherPreviousSong();
	}
	ImGui::SameLine();
	if (GUI_Button("NEXT", ImVec2(100.0f * scaleFactorY, 40.0f * scaleFactorY))) {
		MusicSwitcherSkipSong();
	}
	GUI_PopDisable(!canStepSong);

	TooltipHelper("Steps through the pool in use while a battle song is playing. Sequential and "
		"Random pools can step; Per Mission is fixed by mission number. Hotkeys: F7 previous, F8 next.");

	// --- Playlist editor ---------------------------------------------------
	ImGui::SetCursorPosY(ImGui::GetCursorPosY() + defaultFontSize * 0.6f);
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
	ImGui::Text("PLAYLISTS");
	ImGui::PopFont();

	ImGui::Text("%u songs, %u playlists", (uint32)songs.size(), (uint32)playlists.size());
	if (!CrimsonMusicSwitcher::AreDurationsProbed() && !songs.empty()) {
		ImGui::SameLine();
		ImGui::TextDisabled("(reading lengths...)");
	}
	if (!CrimsonMusicSwitcher::AreLevelsProbed() && !songs.empty()) {
		ImGui::SameLine();
		ImGui::TextDisabled("(measuring levels...)");
	}

	{
		std::vector<std::string> playlistNames;

		for (const auto& playlist : playlists) {
			playlistNames.push_back(playlist.name);
		}

		if (!playlistNames.empty()) {
			size_t current = 0;

			for (size_t index = 0; index < playlistNames.size(); ++index) {
				if (playlistNames[index] == s_selected) {
					current = index;
				}
			}

			size_t chosen = current;

			ImGui::PushItemWidth(itemWidth);

			const bool changed = UI::ComboVectorString2("Edit Playlist", playlistNames, current, chosen);

			ImGui::PopItemWidth();

			if (changed) {
				s_selected = playlistNames[chosen];
			}
		}
	}

	MusicSwitcherPlaylist* playlist = CrimsonMusicSwitcher::EditablePlaylist(s_selected);

	if (playlist == NULL) {
		ImGui::TextWrapped("Create a playlist to hold the songs. Songs come from %s.",
			Paths::musicSwitcher);
	} else {
		if (s_nameBufferOwner != s_selected) {
			snprintf(s_nameBuffer, sizeof(s_nameBuffer), "%s", s_selected.c_str());
			s_nameBufferOwner = s_selected;
		}

		ImGui::PushItemWidth(itemWidth * 1.1f);
		if (ImGui::InputText("Playlist Name", s_nameBuffer, sizeof(s_nameBuffer),
				ImGuiInputTextFlags_EnterReturnsTrue)) {
			const std::string newName = s_nameBuffer;

			if (!newName.empty() && newName != s_selected &&
				CrimsonMusicSwitcher::EditablePlaylist(newName) == NULL) {
				std::string oldName = s_selected;

				playlist->name = newName;

				if (CrimsonMusicSwitcher::SavePlaylist(*playlist)) {
					// Anything pointing at the old name has to follow it.
					auto renameReference = [&](std::string& value) {
						if (value == oldName) {
							value = newName;
						}
					};

					renameReference(active.battlePlaylist);
					renameReference(queued.battlePlaylist);
					renameReference(active.danteBattlePlaylist);
					renameReference(queued.danteBattlePlaylist);
					renameReference(active.vergilBattlePlaylist);
					renameReference(queued.vergilBattlePlaylist);

					s_selected        = newName;
					s_nameBufferOwner = newName;
				} else {
					playlist->name = oldName;
				}
			} else {
				snprintf(s_nameBuffer, sizeof(s_nameBuffer), "%s", s_selected.c_str());
			}
		}
		ImGui::PopItemWidth();

		const char* modeLabels[] = {
			"Sequential",
			"Random",
			"Per Mission",
		};
		static_assert(countof(modeLabels) == MUSICPLAYLISTMODE::COUNT);

		std::vector<std::string> modeNames(modeLabels, modeLabels + countof(modeLabels));

		size_t mode = playlist->mode;
		size_t mode2 = mode;

		ImGui::PushItemWidth(itemWidth);

		const bool modeChanged = UI::ComboVectorString2("Song Order", modeNames, mode, mode2);

		ImGui::PopItemWidth();

		if (modeChanged) {
			playlist->mode = (uint8)mode;

			CrimsonMusicSwitcher::SavePlaylist(*playlist);
		}

		ImGui::SameLine();

		if (playlist->mode == MUSICPLAYLISTMODE::PER_MISSION) {
			ImGui::TextDisabled("Rows 1-19 are missions 1-19; row 20 is Bloody Palace. Mission 20 (Vergil 3 "
				"and the credits) has no row.");
		} else if (playlist->mode == MUSICPLAYLISTMODE::RANDOM) {
			ImGui::TextDisabled("A different song is picked for each battle.");
		} else {
			ImGui::TextDisabled("Songs play in this order, one per battle.");
		}

		if (GUI_Checkbox("Loop Themes", playlist->loopThemes)) {
			CrimsonMusicSwitcher::SavePlaylist(*playlist);
		}
		TooltipHelper("On, a battle song repeats until the fight ends. Off, this playlist moves on to "
			"the next song when the current one finishes. Per Mission always loops, and Bloody Palace "
			"continuity never does.");

		// ---- Songs in the playlist ----
		if (playlist->songs.empty()) {
			ImGui::TextWrapped("This playlist is empty. Add songs from the list below.");
		} else if (ImGui::BeginTable("MusicSwitcherPlaylistTable", 5,
				ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) {
			ImGui::TableSetupColumn("Song", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn("Start Min", ImGuiTableColumnFlags_WidthFixed, 100.0f * scaleFactorX);
			ImGui::TableSetupColumn("Start Max", ImGuiTableColumnFlags_WidthFixed, 100.0f * scaleFactorX);
			ImGui::TableSetupColumn("Random Start", ImGuiTableColumnFlags_WidthFixed, 110.0f * scaleFactorX);
			ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 250.0f * scaleFactorX);
			ImGui::TableHeadersRow();

			int removeIndex = -1;
			size_t moveFrom = 0;
			size_t moveTo   = 0;

			const ImVec2 rowButtonSize(42.0f * scaleFactorX, 0.0f);
			const ImVec2 previewButtonSize(86.0f * scaleFactorX, 0.0f);

			// Grayed out instead of hidden, so the rows keep one shape.
			auto RowButton = [&](const char* label, bool enabled, const ImVec2& size) {
				if (!enabled) {
					ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.35f);
				}

				const bool pressed = GUI_Button(label, size);

				if (!enabled) {
					ImGui::PopStyleVar();
				}

				return pressed && enabled;
			};

			// Repeated rows stay in the file when the order is not Per Mission, but
			// that order never plays them; they are dimmed to show they are unused.
			const bool duplicatesIgnored = playlist->mode != MUSICPLAYLISTMODE::PER_MISSION;

			auto isRepeatedRow = [&](size_t index) {
				if (!duplicatesIgnored || playlist->songs[index].file.empty()) {
					return false;
				}

				for (size_t other = 0; other < index; ++other) {
					if (playlist->songs[other].file == playlist->songs[index].file) {
						return true;
					}
				}

				return false;
			};

			// Per Mission keeps empty slots on screen; the other orders hide them but
			// leave them in the file, so switching back restores the exact layout.
			const bool showGaps = playlist->mode == MUSICPLAYLISTMODE::PER_MISSION;

			std::vector<size_t> rowIndex;
			rowIndex.reserve(playlist->songs.size());

			for (size_t index = 0; index < playlist->songs.size(); ++index) {
				if (showGaps || !playlist->songs[index].file.empty()) {
					rowIndex.push_back(index);
				}
			}

			for (size_t row = 0; row < rowIndex.size(); ++row) {
				const size_t index = rowIndex[row];
				auto& entry        = playlist->songs[index];
				const bool gap     = entry.file.empty();
				const MusicSwitcherSong* song = gap ? NULL : CrimsonMusicSwitcher::FindSong(entry.file);

				// Table cells share an ID scope per column, so rows need their own.
				ImGui::PushID((int)index);

				const bool repeatedRow = isRepeatedRow(index);

				if (repeatedRow) {
					ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.4f);
				}

				ImGui::TableNextRow();

				ImGui::TableNextColumn();
				{
					ImFont* rowLabelFont = UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f];

					ImGui::PushFont(rowLabelFont);

					if (showGaps) {
						if (static_cast<int>(index) == CrimsonMusicSwitcher::kPalaceRow) {
							ImGui::TextUnformatted("BLOODY PALACE.");
						} else if (static_cast<int>(index) > CrimsonMusicSwitcher::kPalaceRow) {
							ImGui::TextUnformatted("UNUSED.");
						} else {
							ImGui::Text("MISSION %u.", (uint32)(index + 1));
						}
					} else {
						ImGui::Text("%u.", (uint32)(row + 1));
					}

					ImGui::PopFont();
				}

				ImGui::SameLine();
				if (gap) {
					ImGui::TextDisabled("(empty slot)");
				} else if (song != NULL) {
					ImGui::Text("%s", song->title.c_str());
				} else {
					ImGui::TextDisabled("%s (missing)", entry.file.c_str());
				}

				bool changed = false;

				if (gap) {
					// Nothing to adjust on an empty slot; keep the cells so rows line up.
					ImGui::TableNextColumn();
					ImGui::TableNextColumn();
					ImGui::TableNextColumn();
				} else {
					ImGui::TableNextColumn();
					int minPercent = entry.startMinPercent;
					ImGui::SetNextItemWidth(80.0f * scaleFactorX);
					if (ImGui::InputInt("##startMin", &minPercent, 5, 10)) {
						entry.startMinPercent = (uint8)std::clamp(minPercent, 0, 100);
						entry.startMaxPercent = (uint8)std::max<int>(entry.startMinPercent, entry.startMaxPercent);
					}
					changed |= ImGui::IsItemDeactivatedAfterEdit();
					ImGui::SameLine();
					ImGui::TextDisabled("%%");

					ImGui::TableNextColumn();
					int maxPercent = entry.startMaxPercent;
					ImGui::SetNextItemWidth(80.0f * scaleFactorX);
					if (ImGui::InputInt("##startMax", &maxPercent, 5, 10)) {
						entry.startMaxPercent = (uint8)std::clamp(maxPercent, 0, 100);
						entry.startMinPercent = (uint8)std::min<int>(entry.startMinPercent, entry.startMaxPercent);
					}
					changed |= ImGui::IsItemDeactivatedAfterEdit();
					ImGui::SameLine();
					ImGui::TextDisabled("%%");

					ImGui::TableNextColumn();
					changed |= ImGui::Checkbox("##randomStart", &entry.randomStart);
					OptionHelpRecordHover("Random Start");
					if (OptionHelpHovered()) {
						OptionTooltip(
							"Where in the song each battle starts.\n"
							"On: a new random point between Start Min and Start Max.\n"
							"Off: always Start Min.");
					}
				}

				ImGui::TableNextColumn();

				if (!gap) {
					const bool previewing = CrimsonMusicSwitcher::IsPreviewing(entry.file);
					if (RowButton(previewing ? "STOP" : "PREVIEW", song != NULL, previewButtonSize)) {
						if (previewing) {
							CrimsonMusicSwitcher::StopPreview();
						} else {
							CrimsonMusicSwitcher::PreviewSong(entry.file);
						}
					}
					if (ImGui::IsItemHovered()) {
						ImGui::SetTooltip("Plays a random 5 seconds of this song.");
					}
					ImGui::SameLine();
				}

				if (RowButton("UP", row > 0, rowButtonSize)) {
					moveFrom = index;
					moveTo   = rowIndex[row - 1];
				}
				ImGui::SameLine();
				if (RowButton("DN", row + 1 < rowIndex.size(), rowButtonSize)) {
					moveFrom = index;
					moveTo   = rowIndex[row + 1];
				}
				ImGui::SameLine();
				if (RowButton("X", true, rowButtonSize)) {
					removeIndex = (int)index;
				}

				// Typing a number should not rewrite the file on every keystroke.
				if (changed) {
					CrimsonMusicSwitcher::SavePlaylist(*playlist);
				}

				if (repeatedRow) {
					ImGui::PopStyleVar();
				}

				ImGui::PopID();
			}

			ImGui::EndTable();

			// Editing the file inside the loop would invalidate the row data.
			if (removeIndex >= 0) {
				CrimsonMusicSwitcher::RemoveSongFromPlaylist(*playlist, (size_t)removeIndex);
				CrimsonMusicSwitcher::SavePlaylist(*playlist);
			} else if (moveFrom != moveTo) {
				CrimsonMusicSwitcher::MoveSongInPlaylist(*playlist, moveFrom, moveTo);
				CrimsonMusicSwitcher::SavePlaylist(*playlist);
			}
		}

		// ---- Empty slot ----
		if (playlist->mode == MUSICPLAYLISTMODE::PER_MISSION) {
			if (GUI_Button("ADD EMPTY SLOT", ImVec2(170.0f * scaleFactorY, 34.0f * scaleFactorY))) {
				CrimsonMusicSwitcher::AddGapToPlaylist(*playlist);
				CrimsonMusicSwitcher::SavePlaylist(*playlist);
			}
			TooltipHelper("Leaves a mission without a song. Empty slots are saved with the playlist "
				"and only shown in Per Mission order; Sequential and Random skip them.");
		}

		// ---- Available songs ----
		ImGui::SetCursorPosY(ImGui::GetCursorPosY() + defaultFontSize * 0.4f);
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("ADD SONGS");
		ImGui::PopFont();

		// Per Mission needs to know where the song lands; the other orders append.
		static size_t s_addMission = 0;

		if (playlist->mode == MUSICPLAYLISTMODE::PER_MISSION) {
			std::vector<std::string> missionNames;
			missionNames.push_back("Next empty slot");

			for (int row = 0; row <= CrimsonMusicSwitcher::kPalaceRow; ++row) {
				char label[64] = "";

				if (row == CrimsonMusicSwitcher::kPalaceRow) {
					snprintf(label, sizeof(label), "BLOODY PALACE");
				} else {
					snprintf(label, sizeof(label), "MISSION %d", row + 1);
				}

				missionNames.push_back(label);
			}

			if (s_addMission >= missionNames.size()) {
				s_addMission = 0;
			}

			size_t chosen = s_addMission;

			ImGui::PushItemWidth(itemWidth * 1.4f);
			if (UI::ComboVectorString2("Add To", missionNames, s_addMission, chosen)) {
				s_addMission = chosen;
			}
			ImGui::PopItemWidth();
		}

		if (songs.empty()) {
			ImGui::TextWrapped("No music files found. Drop .mp3, .ogg, .wav or .flac files into the folder.");
		} else {
			std::string addFile;
			bool add = false;

			// Per Mission fills one row per mission, so a song already listed can be
			// added again; the other orders only offer songs that are not in yet.
			const bool allowDuplicates = (playlist->mode == MUSICPLAYLISTMODE::PER_MISSION);

			ImGui::BeginChild("MusicSwitcherAvailableSongs", ImVec2(0.0f, 150.0f * scaleFactorY), true);
			for (const auto& song : songs) {
				size_t rows = 0;
				for (const auto& entry : playlist->songs) {
					if (entry.file == song.fileName) {
						++rows;
					}
				}

				if (rows > 0 && !allowDuplicates) {
					continue;
				}

				char duration[16] = "";
				if (song.durationMs > 0) {
					snprintf(duration, sizeof(duration), "%d:%02d", song.durationMs / 60000,
						(song.durationMs / 1000) % 60);
				}

				char level[24] = "";
				if (song.loudnessKnown) {
					snprintf(level, sizeof(level), "  %.1f LUFS", song.lufs);
				}

				ImGui::PushID(song.fileName.c_str());

				const ImVec2 addButtonSize(46.0f * scaleFactorX, 0.0f);
				const ImVec2 previewButtonSize(86.0f * scaleFactorX, 0.0f);

				if (GUI_Button("ADD", addButtonSize)) {
					addFile = song.fileName;
					add     = true;
				}
				ImGui::SameLine();

				if (!song.artist.empty()) {
					ImGui::Text("%s - %s  %s%s", song.title.c_str(), song.artist.c_str(), duration, level);
				} else {
					ImGui::Text("%s  %s%s", song.title.c_str(), duration, level);
				}

				if (song.vanilla) {
					ImGui::SameLine();
					ImGui::TextDisabled("(game)");
				}

				if (rows > 0) {
					ImGui::SameLine();
					ImGui::TextDisabled("(already %u row%s)", (uint32)rows, (rows == 1) ? "" : "s");
				}

				// The preview sits at the right edge of the row, away from ADD.
				ImGui::SameLine();
				const float rowRight = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
				ImGui::SameLine(rowRight - previewButtonSize.x);

				const bool previewing = CrimsonMusicSwitcher::IsPreviewing(song.fileName);
				if (GUI_Button(previewing ? "STOP" : "PREVIEW", previewButtonSize)) {
					if (previewing) {
						CrimsonMusicSwitcher::StopPreview();
					} else {
						CrimsonMusicSwitcher::PreviewSong(song.fileName);
					}
				}
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Plays a random 5 seconds of this song.");
				}
				ImGui::PopID();
			}
			ImGui::EndChild();

			if (add) {
				// Outside Per Mission the added song leaves this list, taking with it the
				// button that would stop its audition.
				if (playlist->mode != MUSICPLAYLISTMODE::PER_MISSION &&
					CrimsonMusicSwitcher::IsPreviewing(addFile)) {
					CrimsonMusicSwitcher::StopPreview();
				}

				if (playlist->mode == MUSICPLAYLISTMODE::PER_MISSION) {
					size_t slot = playlist->songs.size();

					if (s_addMission == 0) {
						// "Next empty slot": the first gap, or the end when there is none.
						for (size_t index = 0; index < playlist->songs.size(); ++index) {
							if (playlist->songs[index].file.empty()) {
								slot = index;
								break;
							}
						}
					} else {
						slot = s_addMission - 1;
					}

					CrimsonMusicSwitcher::AddSongToPlaylistAt(*playlist, addFile, slot);
				} else {
					CrimsonMusicSwitcher::AddSongToPlaylist(*playlist, addFile);
				}

				CrimsonMusicSwitcher::SavePlaylist(*playlist);
			}
		}
	}

	// ---- New playlist ----
	ImGui::SetCursorPosY(ImGui::GetCursorPosY() + defaultFontSize * 0.4f);
	ImGui::PushItemWidth(itemWidth * 1.1f);
	ImGui::InputText("##newPlaylistName", s_newName, sizeof(s_newName));
	ImGui::PopItemWidth();

	ImGui::SameLine();
	if (GUI_Button("NEW PLAYLIST", ImVec2(150.0f * scaleFactorY, 40.0f * scaleFactorY))) {
		const std::string newName = s_newName;

		if (CrimsonMusicSwitcher::CreatePlaylist(newName)) {
			// Show the playlist that was just made, not whichever sorts first.
			s_selected        = newName;
			s_nameBufferOwner.clear();
			s_newName[0]      = '\0';
		}
	}

	ImGui::SameLine();
	if (GUI_Button("RESCAN FOLDER", ImVec2(150.0f * scaleFactorY, 40.0f * scaleFactorY))) {
		CrimsonMusicSwitcher::Rescan();
	}

	ImGui::PopStyleColor();
	ImGui::PopFont();
}

#pragma endregion

#pragma region Lady

void LegacyDDMKCharactersSection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);

	GUI_PushDisable(!activeConfig.Actor.enable);
	if (GUI_TitleCheckbox2("LEGACY DDMK CHARACTERS", activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters,
		queuedCrimsonGameplay.Cheats.General.legacyDDMKCharacters, true, true, "These are incomplete playable characters adapted from their respective bosses in DDMK.\n"
		"Enables them to be selected at PLAYER -> CHARACTER.")) {
		if (!activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters) {
			CopyMemory(&queuedConfig.kalinaAnnHookMultiplier, &defaultConfig.kalinaAnnHookMultiplier,
				sizeof(queuedConfig.kalinaAnnHookMultiplier));
			CopyMemory(&activeConfig.kalinaAnnHookMultiplier, &queuedConfig.kalinaAnnHookMultiplier,
				sizeof(activeConfig.kalinaAnnHookMultiplier));

			CopyMemory(&queuedConfig.kalinaAnnHookGrenadeHeight, &defaultConfig.kalinaAnnHookGrenadeHeight,
				sizeof(queuedConfig.kalinaAnnHookGrenadeHeight));
			CopyMemory(&activeConfig.kalinaAnnHookGrenadeHeight, &queuedConfig.kalinaAnnHookGrenadeHeight,
				sizeof(activeConfig.kalinaAnnHookGrenadeHeight));

			CopyMemory(&queuedConfig.kalinaAnnHookGrenadeTime, &defaultConfig.kalinaAnnHookGrenadeTime,
				sizeof(queuedConfig.kalinaAnnHookGrenadeTime));
			CopyMemory(&activeConfig.kalinaAnnHookGrenadeTime, &queuedConfig.kalinaAnnHookGrenadeTime,
				sizeof(activeConfig.kalinaAnnHookGrenadeTime));

			CopyMemory(&queuedConfig.enableBossVergilFixes, &defaultConfig.enableBossVergilFixes,
				sizeof(queuedConfig.enableBossVergilFixes));

			CopyMemory(&queuedConfig.enableBossLadyFixes, &defaultConfig.enableBossLadyFixes,
				sizeof(queuedConfig.enableBossLadyFixes));
			
		}
	}

	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	ImGui::PushItemWidth(itemWidth * 0.5f);

	// Helper for Lady Options
	auto LadyInput = [](const char* label, float& active, float& queued, float& defaultVar, float step = 1.0f) {
		const float smallerComboMult = 0.9f;
		ImGui::PushItemWidth(itemWidth * smallerComboMult);
		GUI_InputDefault2(label, active, queued, defaultVar, step, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::PopItemWidth();
		};

	GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters);
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
	ImGui::Text("LADY OPTIONS");
	ImGui::PopFont();

	// Table layout for Lady's Kalina Ann options
	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowHeight = 40.0f * queuedConfig.globalScale * 0.5f;

	if (ImGui::BeginTable("LadyOptionsTable", 3)) {
		ImGui::TableSetupColumn("col1", 0, columnWidth * 2.0f);
		ImGui::TableSetupColumn("col2", 0, columnWidth * 2.0f);

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		LadyInput("Hook Multiplier X", activeConfig.kalinaAnnHookMultiplier.x,
			queuedConfig.kalinaAnnHookMultiplier.x, defaultConfig.kalinaAnnHookMultiplier.x);

		ImGui::TableNextColumn();
		LadyInput("Hook Multiplier Y", activeConfig.kalinaAnnHookMultiplier.y,
			queuedConfig.kalinaAnnHookMultiplier.y, defaultConfig.kalinaAnnHookMultiplier.y);

		ImGui::TableNextColumn();
		LadyInput("Hook Multiplier Z", activeConfig.kalinaAnnHookMultiplier.z,
			queuedConfig.kalinaAnnHookMultiplier.z, defaultConfig.kalinaAnnHookMultiplier.z);

		ImGui::TableNextColumn();
		LadyInput("Hook Multiplier A", activeConfig.kalinaAnnHookMultiplier.a,
			queuedConfig.kalinaAnnHookMultiplier.a, defaultConfig.kalinaAnnHookMultiplier.a);

		ImGui::TableNextColumn();
		LadyInput("Hook Grenade Height", activeConfig.kalinaAnnHookGrenadeHeight,
			queuedConfig.kalinaAnnHookGrenadeHeight, defaultConfig.kalinaAnnHookGrenadeHeight, 10.0f);

		ImGui::TableNextColumn();
		LadyInput("Hook Grenade Time", activeConfig.kalinaAnnHookGrenadeTime,
			queuedConfig.kalinaAnnHookGrenadeTime, defaultConfig.kalinaAnnHookGrenadeTime, 10.0f);

		ImGui::EndTable();
	}

	ImGui::Text("");
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
	ImGui::Text("CHARACTER FIXES");
	ImGui::PopFont();

	if (ImGui::BeginTable("CharacterFixesTable", 3)) {
		ImGui::TableSetupColumn("col1", 0, columnWidth * 2.0f);
		ImGui::TableSetupColumn("col2", 0, columnWidth * 2.0f);

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		if (GUI_Checkbox2("Boss Lady Fixes", activeConfig.enableBossLadyFixes, queuedConfig.enableBossLadyFixes)) {
			ToggleBossLadyFixes(activeConfig.enableBossLadyFixes);
		}
		ImGui::SameLine();
		WarningTooltip("Allows you to more properly test Legacy Playable Boss Lady.\n"
			"WARNING: This checkbox WILL break the actual Boss Lady (ENEMY). Use with caution.", 2048.0f);

		ImGui::TableNextColumn();


		if (GUI_Checkbox2("Boss Vergil Fixes", activeConfig.enableBossVergilFixes, queuedConfig.enableBossVergilFixes)) {
			ToggleBossVergilFixes(activeConfig.enableBossVergilFixes);
		}
		ImGui::SameLine();
		WarningTooltip("Allows you to more properly test Legacy Playable Boss Vergil.\n"
			"WARNING: This checkbox WILL break the actual Boss Vergil (ENEMY). Use with caution.", 2048.0f);

		ImGui::EndTable();
	}

	GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters);

	ImGui::PopItemWidth();
	ImGui::PopStyleColor();
	ImGui::PopFont();
	GUI_PopDisable(!activeConfig.Actor.enable);

	ImGui::Text("");
}

#pragma endregion

#pragma region Mobility

void CustomMobilitySection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;

	float smallerComboMult = 0.7f;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);
	GUI_PushDisable(!activeConfig.Actor.enable);
	//Gui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	ImGui::PushItemWidth(itemWidth);

	if (GUI_TitleCheckbox2("CUSTOM MOBILITY", activeCrimsonGameplay.Cheats.General.customMobility,
		queuedCrimsonGameplay.Cheats.General.customMobility, true)) {
		if (!activeCrimsonGameplay.Cheats.General.customMobility) {
			CopyMemory(&queuedCrimsonGameplay.Cheats.Mobility, &defaultCrimsonGameplay.Cheats.Mobility, sizeof(queuedCrimsonGameplay.Cheats.Mobility));
			CopyMemory(&activeCrimsonGameplay.Cheats.Mobility, &queuedCrimsonGameplay.Cheats.Mobility, sizeof(activeCrimsonGameplay.Cheats.Mobility));

			if (activeCrimsonGameplay.Gameplay.Dante.dmc4Mobility) {
				queuedCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 2;
				queuedCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 2;
				queuedCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 2;
				queuedCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 2;

				activeCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 2;
				activeCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 2;
				activeCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 2;
				activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 2;
			}
		}
	}

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);

	auto MobilityDataInput = [](const char* label, uint8(&active)[2], uint8(&queued)[2], uint8(&defaultVar)[2]) {
		auto defaultFontSize = UI::g_UIContext.DefaultFontSize;

		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;
		float smallerComboMult = 0.7f;

		for (size_t i = 0; i < 2; ++i) {
			if (i == 0) {
				ImGui::TableNextRow(0, rowWidth);
				ImGui::TableNextColumn();
			}

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_InputDefault2("", active[i], queued[i], defaultVar[i], (uint8)1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			if (i == 0) {
				ImGui::TableNextColumn();
			} else {
				ImGui::SameLine();
				ImGui::Text(label);
			}
		}
		};

	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	{
		// Get initial cursor position for manual layout
		ImVec2 initialPos = ImGui::GetCursorPos();
		const float columnWidth = 0.15f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;
		GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.customMobility);

		ImGui::SetCursorPos(initialPos);
		// Start first table (left side)
		if (ImGui::BeginTable("MobilityOptionsTable1", 2)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("HUMAN");
			ImGui::TableNextColumn();
			ImGui::Text("DEVIL TRIGGER");
			ImGui::PopFont();

			// First half of mobility options
			MobilityDataInput("Air Hike Count", activeCrimsonGameplay.Cheats.Mobility.airHikeCount, 
				queuedCrimsonGameplay.Cheats.Mobility.airHikeCount, defaultCrimsonGameplay.Cheats.Mobility.airHikeCount);
			MobilityDataInput("Kick Jump Count", activeCrimsonGameplay.Cheats.Mobility.kickJumpCount, 
				queuedCrimsonGameplay.Cheats.Mobility.kickJumpCount, defaultCrimsonGameplay.Cheats.Mobility.kickJumpCount);
			MobilityDataInput("Wall Hike Count", activeCrimsonGameplay.Cheats.Mobility.wallHikeCount, 
				queuedCrimsonGameplay.Cheats.Mobility.wallHikeCount, defaultCrimsonGameplay.Cheats.Mobility.wallHikeCount);
			MobilityDataInput("Dash Count", activeCrimsonGameplay.Cheats.Mobility.dashCount, 
				queuedCrimsonGameplay.Cheats.Mobility.dashCount, defaultCrimsonGameplay.Cheats.Mobility.dashCount);
			MobilityDataInput("Sky Star Count", activeCrimsonGameplay.Cheats.Mobility.skyStarCount, 
				queuedCrimsonGameplay.Cheats.Mobility.skyStarCount, defaultCrimsonGameplay.Cheats.Mobility.skyStarCount);

			ImGui::EndTable();
		}

		// Add some space between the tables
		ImGui::SetCursorPos(ImVec2(initialPos.x + (420 * queuedConfig.globalScale * scaleFactorY), initialPos.y));

		// Start second table (right side)
		if (ImGui::BeginTable("MobilityOptionsTable2", 2)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.3f);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("HUMAN");
			ImGui::TableNextColumn();
			ImGui::Text("DEVIL TRIGGER");
			ImGui::PopFont();

			// Second half of mobility options
			MobilityDataInput("Dante Air Trick Count", activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount, 
				queuedCrimsonGameplay.Cheats.Mobility.danteAirTrickCount, defaultCrimsonGameplay.Cheats.Mobility.danteAirTrickCount);
			MobilityDataInput("Vergil Air Trick Count", activeCrimsonGameplay.Cheats.Mobility.vergilAirTrickCount, 
				queuedCrimsonGameplay.Cheats.Mobility.vergilAirTrickCount, defaultCrimsonGameplay.Cheats.Mobility.vergilAirTrickCount);
			MobilityDataInput("Trick Up Count", activeCrimsonGameplay.Cheats.Mobility.trickUpCount, 
				queuedCrimsonGameplay.Cheats.Mobility.trickUpCount, defaultCrimsonGameplay.Cheats.Mobility.trickUpCount);
			MobilityDataInput("Trick Down Count", activeCrimsonGameplay.Cheats.Mobility.trickDownCount, 
				queuedCrimsonGameplay.Cheats.Mobility.trickDownCount, defaultCrimsonGameplay.Cheats.Mobility.trickDownCount);

			ImGui::EndTable();
		}

		GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.customMobility);
	}

	//GUI_InputDefault2("", vars[0], vars2[0], defaultVars[0], step, format, flags);
	GUI_PopDisable(!activeConfig.Actor.enable);
	ImGui::PopItemWidth();
	ImGui::PopStyleColor();
	ImGui::PopFont();
	ImGui::Text("");
}


#pragma endregion

#pragma region MiscCheats

const char* dotShadowNames[] = {"Default", "Disable", "Disable Player Actors Only"};


void MiscCheatsSection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImGui::Text("");
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	if (GUI_TitleCheckbox2("MISC CHEATS", activeCrimsonGameplay.Cheats.General.miscCheats,
		queuedCrimsonGameplay.Cheats.General.miscCheats, false)) {
		if (!activeCrimsonGameplay.Cheats.General.miscCheats) {
			CopyMemory(&queuedCrimsonGameplay.Cheats.Misc, &defaultCrimsonGameplay.Cheats.Misc, sizeof(queuedCrimsonGameplay.Cheats.Misc));
			CopyMemory(&activeCrimsonGameplay.Cheats.Misc, &queuedCrimsonGameplay.Cheats.Misc, sizeof(activeCrimsonGameplay.Cheats.Misc));
		}
	}
	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::PushItemWidth(itemWidth * 0.5f);

	auto MiscCheatInput = [](const char* label, float(&active), float(&queued), float(&defaultVar)) {
		auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;
		float smallerComboMult = 0.9f;
		
		ImGui::PushItemWidth(itemWidth * smallerComboMult);
		GUI_InputDefault2(label, active, queued, defaultVar, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::PopItemWidth();
			
		};

	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowHeight = 40.0f * queuedConfig.globalScale * 0.5f;

	GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.miscCheats);

	if (ImGui::BeginTable("MiscCheatsOptionsTable", 3)) {
		ImGui::TableSetupColumn("col1", 0, columnWidth * 2.0f);
		ImGui::TableSetupColumn("col2", 0, columnWidth * 2.0f);

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();

		

		auto name_6975 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
		if (!name_6975) {
			
		}
		else {
			auto& missionData = *reinterpret_cast<MissionData*>(name_6975);
			ImGui::PushItemWidth(200);
			GUI_Input<uint32>("Red Orbs", missionData.redOrbs, 1000, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input<uint8>("Gold Orbs", missionData.itemCounts[ITEM::GOLD_ORB], 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input<uint8>("Vital Stars Small", missionData.itemCounts[ITEM::VITAL_STAR_SMALL], 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input<uint8>("Vital Stars Large", missionData.itemCounts[ITEM::VITAL_STAR_LARGE], 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input<uint8>("Devil Stars", missionData.itemCounts[ITEM::DEVIL_STAR], 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			GUI_Input<uint8>("Holy Waters", missionData.itemCounts[ITEM::HOLY_WATER], 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();
		}


		MiscCheatInput("Quicksilver Depletion", activeCrimsonGameplay.Cheats.Misc.quicksilverDepletion, queuedCrimsonGameplay.Cheats.Misc.quicksilverDepletion,
			defaultCrimsonGameplay.Cheats.Misc.quicksilverDepletion);

		ImGui::TableNextColumn();
		MiscCheatInput("Doppelganger Depletion", activeCrimsonGameplay.Cheats.Misc.doppelgangerDepletion, queuedCrimsonGameplay.Cheats.Misc.doppelgangerDepletion,
			defaultCrimsonGameplay.Cheats.Misc.doppelgangerDepletion);

		ImGui::TableNextColumn();
		MiscCheatInput("DT Depletion", activeCrimsonGameplay.Cheats.Misc.dTDepletion, queuedCrimsonGameplay.Cheats.Misc.dTDepletion,
			defaultCrimsonGameplay.Cheats.Misc.dTDepletion);

		ImGui::TableNextColumn();
		MiscCheatInput("Orb Reach Distance", activeCrimsonGameplay.Cheats.Misc.orbReach, queuedCrimsonGameplay.Cheats.Misc.orbReach,
			defaultCrimsonGameplay.Cheats.Misc.orbReach);

		ImGui::TableNextColumn();

		GUI_PushDisable(!activeConfig.Actor.enable);
		GUI_Checkbox2("Reset Motion State", activeCrimsonGameplay.Cheats.Misc.resetMotionState, queuedCrimsonGameplay.Cheats.Misc.resetMotionState);
		ImGui::SameLine();
		GUI_CCSRequirementButton();
		ImGui::SameLine();
		GUI_LegacyButton();
		TooltipHelper("Deprecated in favor of 'Improved Cancels'. Also called 'Remove Busy Flag'.\n"
			"Allows you to cancel any move by pressing any direction on the d-pad. AFFECTS game balance significantly.");
		GUI_PopDisable(!activeConfig.Actor.enable);

		ImGui::EndTable();
	}

	GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.miscCheats);

	ImGui::PopItemWidth();
	ImGui::PopStyleColor();
	ImGui::PopFont();

	ImGui::Text("");
}

#pragma endregion

#pragma region Interface

const char* mainOverlayLabel = "DebugOverlay";

void DebugOverlayWindow(size_t defaultFontSize) {
    
    auto Function = [&]() {
		ImGui::SetWindowFontScale(scaleFactorY);
        if (activeConfig.debugOverlayData.showFocus) {
            auto color = ImVec4(0, 1, 0, 1);
            if (GetForegroundWindow() != appWindow) {
                color = ImVec4(1, 0, 0, 1);
            }
            ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::Text("Focus");
            ImGui::PopStyleColor();
        }


        if (activeConfig.debugOverlayData.showFPS) {
            ImGui::Text("%.2f FPS", ImGui::GetIO().Framerate);
        }

        if (activeConfig.debugOverlayData.showSizes) {
            ImGui::Text("g_windowSize %g %g", g_windowSize.x, g_windowSize.y);
            ImGui::Text("g_clientSize %g %g", g_clientSize.x, g_clientSize.y);
            ImGui::Text("g_renderSize %g %g", g_renderSize.x, g_renderSize.y);
            ImGui::Text("g_uiSize %g %g", g_uiSize.x, g_uiSize.y);
        }


        if (activeConfig.debugOverlayData.showFrameRateMultiplier) {
            ImGui::Text("g_frameRateMultiplier %g", g_frameRateMultiplier);
			ImGui::Text("g_FrameRateTimeMultiplier %g", g_FrameRateTimeMultiplier);
			ImGui::Text("g_FrameRateTimeMultiplierRounded %g", g_FrameRateTimeMultiplierRounded);
        }

        if (activeConfig.debugOverlayData.showFocus || activeConfig.debugOverlayData.showFPS || activeConfig.debugOverlayData.showSizes ||
            activeConfig.debugOverlayData.showFrameRateMultiplier) {
            ImGui::Text("");
        }

        if (activeConfig.debugOverlayData.showEventData) {
            if (g_scene >= SCENE::COUNT) {
                ImGui::Text("Unknown");
            } else {
                auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
				auto& gamepad = GetGamepad(0);
                
				auto name_7058 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);

				
				ImGui::Text("inMainMenu: %u", g_inMainMenu);
				ImGui::Text("inMissionResultScreen: %u", g_inMissionResultScreen);
                ImGui::Text(sceneNames[g_scene]);
                ImGui::Text("sessionData mission:  %u", sessionData.mission);
                ImGui::Text("SCENE:  %u", g_scene);
                ImGui::Text("TRACK PLAYING: %s", g_gameTrackPlaying.c_str());
				ImGui::Text("sessionData.expertise[1]: %x", sessionData.expertise[1]);
				for_all(playerIndex, activeConfig.Actor.playerCount) {
					ImGui::Text("Player %u active: profile: %s", playerIndex, crimsonProfileNames[ClampProfileIndex(g_playerProfile[playerIndex])]);
				}

// 				for (int i = 0; i < 8; i++) {
// 					ImGui::Text("sessionData expertise[%u]:  %x", i, sessionData.expertise[i]);
// 				}
// 
// 				for (int i = 0; i < 5; i++) {
// 					ImGui::Text("sessionData rangedWeaponLevels[%u]:  %x", i, sessionData.rangedWeaponLevels[i]);
// 				}

//                 for (int i = 0; i < 14; i++) {
//                     ImGui::Text("sessionData unlock[%u] : %u", i, sessionData.weaponStyleUnlocks[i]);
//                 }
//                 ImGui::Text("SessionData Style Level Royalguard: %u", ExpConfig::missionExpDataDante.styleLevels[3]);
// 				ImGui::Text("Cerbus Unlocked Session? %u", sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::CERBERUS]);
// 				ImGui::Text("sessionData.quicksilver? %u", sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::QUICKSILVER]);
// 				ImGui::Text("sessionData.doppelganger? %u", sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER]);
// 				ImGui::Text("sessionData.quicksilverLevel: %u", sessionData.styleLevels[STYLE::QUICKSILVER]);
// 				ImGui::Text("sessionData.doppelgangerLevel: %u", sessionData.styleLevels[STYLE::DOPPELGANGER]);
				ImGui::Text("GunUnlockedQtt: %u", weaponProgression.gunsUnlockedQtt);
				ImGui::Text("sessionData.character: %u", sessionData.character);
				ImGui::Text("sessionData.unlockDevilTrigger: %u", sessionData.unlockDevilTrigger);
				ImGui::Text("sessionData.magicPoints: %g", sessionData.magicPoints);
				ImGui::Text("queuedCharacterData.rangedWeaponCount: %u", GetQueuedPlayerData(0).characterData[0][0].rangedWeaponCount);
// 				for (auto cheat : gameModeData.currentlyUsedCheats) {
// 					ImGui::Text("Cheat: %s", gameModeData.cheatsNames[cheat]);
// 				}
// 				for (auto cheat : gameModeData.missionUsedCheats) {
// 					ImGui::Text("Mission Cheat: %s", gameModeData.cheatsNames[cheat]);
// 				}
// 				for (int i = 0; i < weaponProgression.rangedWeaponIds.size(); i++) {
// 					ImGui::Text("RangedWeaponId[%u]: %u", i, weaponProgression.rangedWeaponIds[i]);
// 				}
//  				for (int i = 0; i < weaponProgression.meleeWeaponIds.size(); i++) {
// 					ImGui::Text("MeleeWeaponName[%u]: %s", i, weaponProgression.meleeWeaponNames[i]);
//  				}
// 				for (size_t i = 0; i < queuedConfig.Actor.playerData[0].characterData[0][0].rangedWeaponCount; i++) {
// 					ImGui::Text("RangedWeaponQeued[%u]: %u", i, queuedConfig.Actor.playerData[0].characterData[0][0].rangedWeapons[i]);
// 				} 
				
               // ImGui::Text("Gamepad Style Button: %u", gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION));
// 				ImGui::Text("activePreset: %u", activeCrimsonGameplay.GameMode.preset);
// 				ImGui::Text("queuedPreset: %u", queuedCrimsonGameplay.GameMode.preset);
//                 ImGui::Text("Quicksilver Level: %u", sessionData.styleLevels[4]);


                /*ImGui::Text("Sky Launch:  %u", executingSkyLaunch);
                ImGui::Text("Sky Launch Tracker Running:  %u", skyLaunchTrackerRunning);
                ImGui::Text("Royal Release:  %u", executingRoyalRelease);
                ImGui::Text("Royal Release Tracker Running:  %u", royalReleaseTrackerRunning);
                ImGui::Text("Forcing Just Frame Royal Release:  %u", forcingJustFrameRoyalRelease);
                ImGui::Text("skyLaunchSetJustFrameTrue:  %u", skyLaunchSetJustFrameTrue);
                ImGui::Text("Royal Release Executed:  %u", royalReleaseExecuted);*/


                /*ImGui::Text("backtoforward Back:  %u", b2F.backCommand);
                ImGui::Text("backtoforward Back Buffer:  %g", b2F.backBuffer);
                ImGui::Text("backtoforward Forward:  %u", b2F.forwardCommand);
                ImGui::Text("backtoforward Forward Buffer:  %g", b2F.forwardBuffer);
                ImGui::Text("backtoforward Back Direction Changed:  %u", b2F.backDirectionChanged);
                ImGui::Text("backtoforward Forward Direction Changed:  %u", b2F.backDirectionChanged);*/

                // 					ImGui::Text("delayed Combo Effect timer:  %g", delayedComboFX.timer);
                // 					ImGui::Text("delayed Combo Effect Start Timer:  %u", delayedComboFX.startTimer);
                // 					ImGui::Text("delayed Combo Effect Duration:  %g", delayedComboFX.duration);
                // 					ImGui::Text("delayed Combo Effect Weapon:  %u",
                // delayedComboFX.weaponThatStartedMove); 					ImGui::Text("trickCancel Cooldown:  %u", trickUpCancel.cooldown);

                ImGui::Text("sprint Can Sprint:  %u", crimsonPlayer[0].sprint.canSprint);
                ImGui::Text("Sprint Timer:  %g", crimsonPlayer[0].sprint.timer);
                ImGui::Text("Sprint Run Timer:  %u", crimsonPlayer[0].sprint.runTimer);
				ImGui::Text("missionStyleLevels sword: %u", heldStyleExpDataDante.missionStyleLevels[0]);
				ImGui::Text("missionStyleLevels gun: %u", heldStyleExpDataDante.missionStyleLevels[1]);
				ImGui::Text("missionStyleLevels trick: %u", heldStyleExpDataDante.missionStyleLevels[2]);
				ImGui::Text("missionStyleLevels royal: %u", heldStyleExpDataDante.missionStyleLevels[3]);
				ImGui::Text("accumulatedStylePts sword: %u", heldStyleExpDataDante.accumulatedStylePoints[0]);


                if (CrimsonSDL::IsMusicPlaying() == 0) {
                    ImGui::Text("no music playing");
                } else {
                    ImGui::Text("MUSICPLAYING");
                }
            }

            [&]() {
                if (g_scene != SCENE::GAME) {
                    return;
                }

				auto pool_10298 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
				if (!pool_10298 || !pool_10298[8]) {
					return;
				}
				auto& eventData = *reinterpret_cast<EventData*>(pool_10298[8]);

                auto pool_10329 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
                if (!pool_10329 || !pool_10329[12]) {
                    return;
                }
                auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_10329[12]);


                if (eventData.event >= EVENT::COUNT) {
                    ImGui::Text("Unknown");
                } else {
                    ImGui::Text(eventNames[eventData.event]);
                }

				ImGui::Text("subEvent:  %u", eventData.subevent);

                ImGui::Text("");

                ImGui::Text("room         %u", eventData.room);
                ImGui::Text("position     %u", eventData.position);
                ImGui::Text("event	      %u", eventData.event);
                ImGui::Text("nextRoom     %u", nextEventData.room);
                ImGui::Text("nextPosition %u", nextEventData.position);
				ImGui::Text("Camera Index %u", CrimsonCameraController::g_currentCameraIndex);
				ImGui::Text("Camera Type %u", CrimsonCameraController::g_currentCameraType);
            }();

            ImGui::Text("");
        }
// 		if (activeConfig.Actor.enable) {
// 			[&]() {
// 				ImGui::Text("Arkham CCS Fight Phase			%u", arkhamFightData.fightPhase);
// 				ImGui::Text("Arkham CCS Next Fight Phase	%u", arkhamFightData.nextFightPhase);
// 				ImGui::Text("Arkham CCS Fight Active		%u", arkhamFightData.fightActive);
// 				ImGui::Text("Arkham CCS Fight Ending		%u", arkhamFightData.fightEnding);
// 				}();
// 		}
        if (activeConfig.debugOverlayData.showPosition) {
            [&]() {
                auto pool_10213 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
                if (!pool_10213 || !pool_10213[3]) {
                    return;
                }
                auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_10213[3]);

                ImGui::Text("X        %g", actorData.position.x);
                ImGui::Text("Y        %g", actorData.position.y);
                ImGui::Text("Z        %g", actorData.position.z);
                ImGui::Text("Rotation %u", actorData.rotation);
            }();


            auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
            if (!pool_10222 || !pool_10222[3]) {
                return;
            }
            auto& actorData      = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);
            auto& characterData  = GetCharacterData(actorData);
            auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);
            auto& gamepad        = GetGamepad(0);
            auto tiltDirection   = GetRelativeTiltDirection(actorData);

            auto pool_10320 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
            if (!pool_10320 || !pool_10320[8]) {
                return;
            }
            auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_10320[8]);

            auto pool_10371 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
            if (!pool_10371 || !pool_10371[8]) {
                return;
            }
            auto& eventData = *reinterpret_cast<EventData*>(pool_10371[8]);

            auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);


            auto& metadata = enemyVectorData.metadata[0];


            auto pool_12857 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
            if (!pool_12857 || !pool_12857[3]) {
                return;
            }
            auto& mainActorData = *reinterpret_cast<PlayerActorDataDante*>(pool_12857[3]);

			auto name_7058 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);

			auto& missionData = *reinterpret_cast<MissionData*>(name_7058);
            auto& queuedMissionActorData = *reinterpret_cast<QueuedMissionActorData*>(name_7058 + 0xC0);
			auto& activeMissionActorData = *reinterpret_cast<ActiveMissionActorData*>(name_7058 + 0x16C);

            auto name_80 = *reinterpret_cast<byte8**>(appBaseAddr + 0xCF2680);
            if (!name_80) {
                return;
            }
            auto& hudData = *reinterpret_cast<HUDData*>(name_80);

// 			if (!actorData.lockOnData.targetBaseAddr60) {
// 				return;
// 			}
// 
// 			auto& lockedOnEnemyData = *reinterpret_cast<EnemyActorData*>(actorData.lockOnData.targetBaseAddr60 - 0x60);

			//ImGui::Text("TargetPosZ %g", actorData.lockOnData.targetPosition.z);

//             for (int i = 0; i < 8; i++) {
//                 ImGui::Text("expertise[%u]:  %x", i, actorData.activeExpertise[i]);
//             }
// 
// 			for (int i = 0; i < 10; i++) {
// 				ImGui::Text("actorData rangedWeaponLevels[%u]:  %x", i, actorData.newWeaponLevels[i]);
// 			}
			auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
			if (!pool_4449 || !pool_4449[147]) return;
			auto& cameraData = *reinterpret_cast<CameraData*>(pool_4449[147]); // 0x498 = 1176 / 8 = 147
			auto& cameraControlMetadata = *reinterpret_cast<CameraControlMetadata*>(pool_4449);

			auto& costume = GetActivePlayerData(0).characterData[0]->costume;

// 			auto& enemy = enemyVectorData.metadata[0];
// 			if (!enemy.baseAddr) return;
// 			auto& enemyData = *reinterpret_cast<EnemyActorData*>(enemy.baseAddr);
// 			if (!enemyData.baseAddr) return;
			
            // crazyComboHold = g_HoldToCrazyComboFuncA();
// 			if (meleeWeaponWheel[0]) {
// 				ImGui::Text("Wheel 0 timer: %g", meleeWeaponWheel[0]->m_SinceLatestChangeMs);
// 			}
// 			if (meleeWeaponWheel[1]) {
// 				ImGui::Text("Wheel 1 timer: %g", meleeWeaponWheel[1]->m_SinceLatestChangeMs);
// 			}
			auto savingInGameDataAddr = *reinterpret_cast<byte8**>(appBaseAddr + 0xCF2548);
			if (!savingInGameDataAddr) {
				return;
			}
			auto& savingInGameData = *reinterpret_cast<SavingInGameData*>(savingInGameDataAddr);

			ImGui::Text("spiralHoldTimer: %g", *reinterpret_cast<const float*>(actorData + 0x68F8));
			ImGui::Text("spiralSwordsActive: %u", *reinterpret_cast<bool*>(actorData + 0xB598));
			ImGui::Text("desiredFormation: %u", crimsonPlayer[0].swordFormationTracker.bufferedFormation);
			ImGui::Text("gracePeriodTimer: %g", crimsonPlayer[0].swordFormationTracker.gracePeriodTimer);
			ImGui::Text("formationBuffered: %u", crimsonPlayer[0].swordFormationTracker.formationBuffered);
			ImGui::Text("trickUpCount: %u", actorData.newTrickUpCount);
			ImGui::Text("Horizontal Pull  %g", actorData.horizontalPull);
			ImGui::Text("Horizontal Pull Multiplier %g", actorData.horizontalPullMultiplier);
			ImGui::Text("Vertical Pull  %g", actorData.verticalPull);
			ImGui::Text("Vertical Pull Multiplier %g", actorData.verticalPullMultiplier);
			ImGui::Text("action Timer Main Actor:  %g", crimsonPlayer[0].actionTimer);
			ImGui::Text("ACTION:  %u", actorData.action);
			ImGui::Text("MovePart %u", actorData.recoverState[0]);
			ImGui::Text("cameraLag: %g", cameraData.cameraLag);
			ImGui::Text("fixedCamAddr: %llX", static_cast<unsigned long long>(cameraControlMetadata.fixedCameraAddr));
			ImGui::Text("in JustFrame JDC:  %u", crimsonPlayer[0].jCut.inJustFrameJDC);
			ImGui::Text("bufferedAction:  %u", actorData.bufferedAction);
			ImGui::Text("gunButtonTimer : % g", crimsonPlayer[0].bulletMagnetism.gunButtonTimer);
			ImGui::Text("inertiaRotation : % x", actorData.inertiaRotation);
			ImGui::Text("ANIMFRAMELOWER: %g", actorData.newModelData[actorData.activeModelIndexMirror].Motion.timer[0]);
			ImGui::Text("ANIMFRAMEUPPER: %g", actorData.newModelData[actorData.activeModelIndexMirror].Motion.timer[1]);
			ImGui::Text("MOTION TIMER:  %g", crimsonPlayer[0].motionTimer);
			ImGui::Text("MOTION GROUP:  %u", actorData.motionData[0].group);
			ImGui::Text("MOTION INDEX:  %u", actorData.motionData[0].index);
			ImGui::Text("drive inPart2 : %d", crimsonPlayer[0].drive.inPart2);
			ImGui::Text("drive inPart3 : %d", crimsonPlayer[0].drive.inPart3);
			ImGui::Text("yamatoHighTimeClone : %d", crimsonPlayer[0].inYamatoHighTimeClone);
			ImGui::Text("yamatoMotionState : %d", actorData.weaponMotionState[7]);
			ImGui::Text("airSwordAttackCount : %d", actorData.airSwordAttackCount);
			ImGui::Text("airGunAttackCount: %d", actorData.airGunAttackCount);
			ImGui::Text("inYamatoHighTime : %d", crimsonPlayer[0].inYamatoHighTime);
			ImGui::Text("drive levelTimer: %g", crimsonPlayer[0].drive.levelTimer);
			ImGui::Text("actor speed: %g", actorData.speed);
			ImGui::Text("inertia Rotation : %g", actorData.inertiaRotation);
			ImGui::Text("Jcut MeleeHoldTime:  %g", crimsonPlayer[0].jCut.meleeHoldTime);
			ImGui::Text("meleeHold jcut %g", crimsonPlayer[0].jCut.meleeButtonHold);
			ImGui::Text("meleeHold stinger %g", crimsonPlayer[0].stingerInput.meleeButtonHold);
			ImGui::Text("melee Released Stinger %u", crimsonPlayer[0].stingerInput.meleeReleasedStinger);
			ImGui::Text("action Timer Trick not change:  %g", crimsonPlayer[0].actionTimerNotTrickChange);
			ImGui::Text("Event Data %u", actorData.eventData[0].event);
			ImGui::Text("Actor Data Permissions: %d", actorData.permissions);
			ImGui::Text("isAJustFrameCharged %d", crimsonPlayer[0].jCut.isJustFrameCharged);
			ImGui::Text("isAfterJustFrameCharged %d", crimsonPlayer[0].jCut.isAfterJustFrameCharged);
			ImGui::Text("Motion Data 1: %u", crimsonPlayer[0].motion);
			ImGui::Text("characterData.weapon %d", characterData.meleeWeapons[characterData.meleeWeaponIndex]);
			ImGui::Text("Crazy announcer timer %g \ was hit %d", rankAnnouncer[1].timer, rankAnnouncer[1].wasHit);
			ImGui::Text("actorData event %d", actorData.eventData[0].event);
			ImGui::Text("actorData.state %d", actorData.state);
			ImGui::Text("air Counts Rising Sun %d", actorData.newAirRisingSunCount);
			ImGui::Text("inRisingStar %d", crimsonPlayer[0].inRisingStar);
			ImGui::Text("lastActionTime %g", crimsonPlayer[0].lastActionTime);
			ImGui::Text("actionTImerNotEventChange %g", crimsonPlayer[0].actionTimerNotEventChange);
			ImGui::Text("closeToEnemy %u", crimsonPlayer[0].isCloseToEnemy);
			ImGui::Text("guardTimer %g", actorData.guardTimer);
			ImGui::Text("skyLaunch Executing %u", crimsonPlayer[0].skyLaunch.executing);
			ImGui::Text("inertia airguard %g", crimsonPlayer[0].inertia.airGuard.cachedPull);
			ImGui::Text("mirageGauge %g", crimsonPlayer[0].vergilDoppelganger.miragePoints);
			ImGui::Text("maxMirageGauge %g", crimsonPlayer[0].vergilDoppelganger.maxMiragePoints);
			ImGui::Text("Vertical Pull Multiplier %g", actorData.verticalPullMultiplier);
			ImGui::Text("cameraHittingWall: %u", g_cameraHittingWall);
			ImGui::Text("wallPullIn active %d wanted %g hit %g resolved %g", CrimsonCameraController::g_wallPullIn.active,
				CrimsonCameraController::g_wallPullIn.wantedDistance, CrimsonCameraController::g_wallPullIn.hitDistance,
				CrimsonCameraController::g_wallPullIn.resolvedDistance);
			ImGui::Text("actorData styleLevel: %u", actorData.styleLevel);
			ImGui::Text("frameCOunt Mission: %u", missionData.frameCount);
			ImGui::Text("heldStyleLevels sword: %u", heldStyleExpDataDante.accumulatedStyleLevels[0]);
			ImGui::Text("expDataStyleLevels sword: %u", ExpConfig::missionExpDataDante.styleLevels[0]);
			ImGui::Text("royalguardDamage: %g", actorData.royalguardReleaseDamage);
			ImGui::Text("styleExpPoints: %g", actorData.styleExpPoints);
			ImGui::Text("Actor Base Addr: %x", actorData.baseAddr);
			ImGui::Text("TrickDash Timer: %g", crimsonPlayer[0].trickDashTimer);
			ImGui::Text("lockOnEnemyMinusStun: %g", crimsonPlayer[0].lockedOnEnemyMinusStun);
			ImGui::Text("lockOnEnemyMinusDisplacement: %g", crimsonPlayer[0].lockedOnEnemyMinusDisplacement);
			ImGui::Text("gameModeData.mustStyleMissionResult: %u", gameModeData.mustStyleMissionResult);
			ImGui::Text("gameModeData.enemyDTMisionResult: %u", gameModeData.enemyDTMissionResult);
			ImGui::Text("lockedEnemyScreenPositionX: %g", crimsonPlayer[0].lockedEnemyScreenPosition.x);
			ImGui::Text("lockedEnemyScreenPositionX: %g", actorData.lockOnData.targetPosition.x);
			ImGui::Text("lockOnEnemyStun: %g", crimsonPlayer[0].lockedOnEnemyStun);
			ImGui::Text("lockOnEnemyDisplacement: %g", crimsonPlayer[0].lockedOnEnemyDisplacement);
			ImGui::Text("lockOnEnemyHP: %g", crimsonPlayer[0].lockedOnEnemyHP);
			ImGui::Text("lockOnEnemyMaxHP: %g", crimsonPlayer[0].lockedOnEnemyMaxHP);
			ImGui::Text("savingInGameData.expertise[1]: %x", savingInGameData.expertise[1]);
			ImGui::Text("missionData frameCount: %u", missionData.frameCount);
			ImGui::Text("artemis Charge: %g", actorData.artemisCharge);
			ImGui::Text("fixedCameraAddr: %llX", static_cast<unsigned long long>(cameraControlMetadata.fixedCameraAddr));
			ImGui::Text("Starting From Ground: %u", crimsonPlayer[0].vergilMoves.startingRisingSunFromGround);
// 			ImGui::Text("Enemy Speed: %g", enemyData.speed);
// 			ImGui::Text("Enemy Base Addr: %x", enemyData.baseAddr);
// 			ImGui::Text("Enemy's Target Pos Y: %g", enemyData.targetPosition.y);
			ImGui::Text("AllActorsSpawned: %u", g_allActorsSpawned);
			ImGui::Text("costume: %u", costume);
			ImGui::Text("NextActionPolicyTrickster: %u", actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::TRICKSTER_DARK_SLAYER]);
			ImGui::Text("NextActionPolicyMelee: %u", actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK]);
			ImGui::Text("BufferedAction: %u", actorData.bufferedAction);
			ImGui::Text("Air Trick Count : %u", actorData.newAirTrickCount);
			ImGui::Text("rainstorm cached inertia:  %g", crimsonPlayer[0].inertia.rainstorm.cachedPull);
			ImGui::Text("AIR SWORD COUNT: %u", actorData.airSwordAttackCount);
			ImGui::Text("B2F Step: %u", crimsonPlayer[0].b2F.step);
			ImGui::Text("B2F Step Timer: %g", crimsonPlayer[0].b2F.stepTimer);
			ImGui::Text("B2F Active Timer: %g", crimsonPlayer[0].b2F.activeTimer);
			ImGui::Text("B2F Step Clone: %u", crimsonPlayer[0].b2FClone.step);
			ImGui::Text("B2F Step Timer Clone: %g", crimsonPlayer[0].b2FClone.stepTimer);
			ImGui::Text("B2F Active Timer Clone: %g", crimsonPlayer[0].b2FClone.activeTimer);
			ImGui::Text("Royal Block: %u", actorData.royalBlock);
			ImGui::Text("Guard: %u", actorData.guard);
			ImGui::Text("maxDT: %g", actorData.maxMagicPoints);
			ImGui::Text("anim Timer Clone:  %g", crimsonPlayer[0].motionTimerClone);
			ImGui::Text("action Timer Clone:  %g", crimsonPlayer[0].actionTimerClone);
			ImGui::Text("AIR GUARD: %u", actorData.airGuard);
			ImGui::Text("GUARDFLY PULL: %g", crimsonPlayer[0].inertia.airGuard.cachedPull);
			ImGui::Text("GUARDFLY TIMER: %g", crimsonPlayer[0].inertia.guardflyTimer);
			ImGui::Text("actorCameraDirection: %u", actorData.actorCameraDirection);
			ImGui::Text("Rotation Offset: %u", actorData.rotationOffset);
			ImGui::Text("Rotation Towards Enemy2: %u", crimsonPlayer[0].rotationTowardsEnemy);
			ImGui::Text("isMPActive:  %u", g_isMPCamActive);
			ImGui::Text("isPanoramicCamActive:  %u", g_isParanoramicCamActive);
			ImGui::Text("CAMERA LAG:  %g", cameraData.cameraLag);
			ImGui::Text("LOCK ON CAM:  %u", cameraData.transitionToLockOnCam);
			ImGui::Text("ACTOR SPEED:  %g", actorData.speed);
			ImGui::Text("ALL ENTITY COUNT:  %u", g_activeAllEntitiesCount);
			ImGui::Text("PLAYABLE ENTITY COUNT:  %u", g_activePlayableEntitiesCount);
			ImGui::Text("avgPos x: %g", g_customCameraPos[0]);
			ImGui::Text("avgPos y: %g", g_customCameraPos[1]);
			ImGui::Text("avgPos z: %g", g_customCameraPos[2]);
			ImGui::Text("RED ORB ALPHA:  %u", crimsonHud.redOrbAlpha);
			ImGui::Text("SKY LAUNCH EXECUTING:  %u", crimsonPlayer[0].skyLaunch.executing);
			ImGui::Text("ROYAL RELEASE EXECUTING:  %u", crimsonPlayer[0].royalRelease.executing);
			ImGui::Text("STORED RELEASE LEVEL:  %u", crimsonPlayer[0].skyLaunch.storedReleaseLevel);
			ImGui::Text("ROYAL GAUGE:  %g", actorData.royalguardReleaseDamage);
            ImGui::Text("action Timer Main Actor:  %g", crimsonPlayer[0].actionTimer);
            ImGui::Text("DTE CHARGE: %g", actorData.dtExplosionCharge);
            ImGui::Text("DTE CHARGE: %g", crimsonPlayer[0].dtExplosionCharge);
            // ImGui::Text("crazy combo hold:  %u", crazyComboHold);
            ImGui::Text("Chain Count (weight):  %u", actorData.airSwordAttackCount);
            ImGui::Text("Air Guard:  %u", actorData.airGuard);
            // ImGui::Text("Gravity Tweak:  %g", crimsonPlayer[0].airRaveTweak.gravity);
            // ImGui::Text("drive timer:  %g", crimsonPlayer[0].drive.timer);
            // ImGui::Text("Actor Speed %g", actorData.speed);
            ImGui::Text("TOP LEFT ALPHA: %u", hudData.topLeftAlpha);
            ImGui::Text("distance: %u", crimsonPlayer[0].cameraPlayerDistanceClamped);
            ImGui::Text("Release Damage: %g", actorData.royalguardReleaseDamage);
			ImGui::Text("ACTOR STATUS: %u", actorData.status);
            ImGui::Text("MIRAGE GAUGE: %g", crimsonPlayer[0].vergilDoppelganger.miragePoints);
            ImGui::Text("Vergil Dopp Timer Start: %u", crimsonPlayer[0].vergilDoppelganger.drainStart);
            ImGui::Text("Vergil Dopp Timer: %g", crimsonPlayer[0].vergilDoppelganger.drainTime);
            ImGui::Text("HP: %g", actorData.hitPoints);
            ImGui::Text("DT: %g", actorData.magicPoints);
            ImGui::Text("storedHP: %g", storedHP);
            ImGui::Text("storedDT: %g", storedDT);
            ImGui::Text("missionData DAMAGE: %u", missionData.damage);
            ImGui::Text("missionData FRAME: %u", missionData.frameCount);
            ImGui::Text("IN ROYAL BLOCK: %u", ((actorData.eventData[0].event == 20 && actorData.motionData[0].index == 32) || (actorData.eventData[0].event == 20 && actorData.motionData[0].index == 34)));
            ImGui::Text("IN NORMAL BLOCK: %u", ((actorData.eventData[0].event == 20 && actorData.motionData[0].index == 2) || (actorData.eventData[0].event == 20 && actorData.motionData[0].index == 7) || (actorData.eventData[0].event == 20 && actorData.motionData[0].index == 12)));
            ImGui::Text("IN GUARD: %u", actorData.guard);
            ImGui::Text("IN COMBAT: %u", g_inCombat);
            ImGui::Text("FLUX TIME: %g", crimsonPlayer[0].fluxtime);
            ImGui::Text("TRICKSTER TEXT HANDLE: %d", crimsonPlayer[0].styleSwitchText.entries[0].handle);
            // 					ImGui::Text("Trick Cooldown %g", crimsonPlayer[1].cancels.trickCooldown);
            // 					ImGui::Text("Guns Cooldown %g", crimsonPlayer[1].cancels.gunsCooldown);
            // 					ImGui::Text("Rainstorm Cooldown %g", crimsonPlayer[1].cancels.rainstormCooldown);
            // ImGui::Text("Weapon %u", actorData.newWeapons[actorData.meleeWeaponIndex]);
            ImGui::Text("Weapon Ranged %u", actorData.newWeapons[actorData.rangedWeaponIndex]);
            ImGui::Text("Weapon Melee actual %u", characterData.lastMeleeWeaponIndex);
            ImGui::Text("Artemis Status %u", mainActorData.artemisStatus);
            ImGui::Text("lock On: %u", crimsonPlayer[1].lockOn);
            ImGui::Text("tilt direction %u", crimsonPlayer[1].tiltDirection);
            ImGui::Text("Enemy Count %u", enemyVectorData.count);
            ImGui::Text("enemy distance %g", distanceToEnemy);
            // ImGui::Text("enemy vertical Pull Multiplier %g", enemyData.verticalPullMultiplier);
            ImGui::Text("rainstormCancel Cooldown %u", rainstormCancel.cooldown);
            ImGui::Text("In Royal Block:  %u", inRoyalBlock);
            ImGui::Text("Gun Shoot Inverted %u", gunShootInverted);
            ImGui::Text("Gun Shoot Normalized %u", gunShootNormalized);

            ImGui::Text("new speed Set Rapid Slash %u", fasterRapidSlash.newSpeedSet);
            ImGui::Text("inRapidSlash %u", inRapidSlash);
            ImGui::Text("fRapidSlash storedSpeedDevil %g", fasterRapidSlash.storedSpeedDevil[0]);
            ImGui::Text("fDarklasyer storedSpeedDevil %g", fasterDarkslayer.storedSpeedDevil[0]);
            ImGui::Text("Last Event Data %u", actorData.eventData[0].lastEvent);
            ImGui::Text("Last Last Event %u", crimsonPlayer[0].lastLastEvent);
            ImGui::Text("State %u", actorData.state);
            ImGui::Text("Last State %u", actorData.lastState);
            ImGui::Text("Last Last State %u", crimsonPlayer[0].lastLastState);
            ImGui::Text("Character Action %u", crimsonPlayer[0].action);
            ImGui::Text("Character Last Action %u", actorData.lastAction);
            ImGui::Text("Position  %g", actorData.position);
            ImGui::Text("Rotation %g", actorData.rotation);
            ImGui::Text("Camera Direction %u", actorData.cameraDirection);
            ImGui::Text("Actor Camera Direction %u", actorData.actorCameraDirection);
            ImGui::Text("RelativeTilt %u", relativeTiltController);
            ImGui::Text("LeftStick Position %u", gamepad.leftStickPosition);
		
            ImGui::Text("Royal Block Type:  %u", actorData.royalguardBlockType);
            ImGui::Text("Guardflying:  %u", inGuardfly);
            // ImGui::Text("Track %s", eventData.track);

            ImGui::Text("Air Guard Inertia  %g", crimsonPlayer[0].inertia.airGuard.cachedPull);
            ImGui::Text("Weapon Character Data %u", characterData.meleeWeaponIndex);
            ImGui::Text("Active Weapon %u", actorData.activeWeapon);
            ImGui::Text("Trick Up Count %u", actorData.newTrickUpCount);
            ImGui::Text("Sky Star Count %u", actorData.newSkyStarCount);
            ImGui::Text("Air Hike Count %u", actorData.newAirHikeCount);
            ImGui::Text("Air Rising Sun Count %u", actorData.newAirRisingSunCount);


            ImGui::Text("Config Inf HP: %u", activeCrimsonGameplay.Cheats.Training.infiniteDT);

            /*ImGui::Text("SDL3 %s", SDL3Initialization);
            ImGui::Text("Mixer  %s", MixerInitialization);
            ImGui::Text("Mixer2  %s", MixerInitialization2);*/

            ImGui::Text("Quick Double Tap Buffer %u", quickDoubleTap[0].buffer);
            ImGui::Text("Dopp Double Tap Buffer %u", doppDoubleTap[0].buffer);

            ImGui::Text("Magic Points Dopp %g", currentDTDoppOn);
            ImGui::Text("Magic Points Dopp DT %g", currentDTDoppDTOn);
            ImGui::Text("Dopp Milliseconds %g", doppSeconds);
            ImGui::Text("Dopp DT Milliseconds %g", doppSecondsDT);
            ImGui::Text("Dopp Tracker Running %u", doppTimeTrackerRunning);
            ImGui::Text("styleVFXCount %u", styleVFXCount);


            using namespace ACTION_DANTE;
            using namespace ACTION_VERGIL;

            auto name_10438 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
            if (!name_10438) {
                return;
            }
           


            ImGui::Text("Doppelganger active %u", actorData.doppelganger);
            ImGui::Text("Actor Mode %u", actorData.mode);


            ImGui::Text("IsDevil2 %u", actorData.devil);
            ImGui::Text("Style %u", actorData.style);
            ImGui::Text("StyleRank %u", actorData.styleData.rank);
            ImGui::Text("StyleRank Meter %g", actorData.styleData.meter);
            ImGui::Text("StyleRank Quotient %g", actorData.styleData.quotient);
            ImGui::Text("StyleRank Divident %g", actorData.styleData.dividend);
            ImGui::Text("StyleRank Divisor %g", actorData.styleData.divisor);
            ImGui::Text("Permissions %u", actorData.permissions);
            if (actorData.cloneActorBaseAddr) {
                ImGui::Text("StyleRankClone %u", cloneActorData.styleData.rank);
                ImGui::Text("StyleRankClone Meter %g", cloneActorData.styleData.meter);
                ImGui::Text("StyleRankClone Quotient %g", cloneActorData.styleData.quotient);
            }


            /*
            ImGui::Text("Style Indice 0 %u", characterData.styleButtons[0]);
            ImGui::Text("Style Indice 1 %u", characterData.styleButtons[1]);
            ImGui::Text("Style Indice 2 %u", characterData.styleButtons[2]);
            ImGui::Text("Style Indice 3 %u", characterData.styleButtons[3]);
            ImGui::Text("Style Indice 4 %u", characterData.styleButtons[4]);
            ImGui::Text("Style Indice 5 %u", characterData.styleButtons[5]);*/


            ImGui::Text("");
        }


        if (activeConfig.debugOverlayData.showRegionData) {
            ImGui::Text("Region Data");

            auto Function = [&](RegionData& regionData) -> void {
                ImGui::Text("metadataAddr %llX", regionData.metadataAddr);
                ImGui::Text("dataAddr     %llX", regionData.dataAddr);
                ImGui::Text("capacity     %u", regionData.capacity);
                ImGui::Text("boundary     %X", regionData.boundary);
                ImGui::Text("size         %X", regionData.size);
                ImGui::Text("pipe         %u", regionData.pipe);
                ImGui::Text("count        %u", regionData.count);
            };

            auto regionDataAddr = reinterpret_cast<RegionData*>(appBaseAddr + 0xCA8910);
            /*
            dmc3.exe+2C61BF - 4C 8D 25 4A279E00 - lea r12,[dmc3.exe+CA8910]
            dmc3.exe+2C61C6 - 44 8B C5          - mov r8d,ebp
            */

            constexpr new_size_t count = 3;

            for_all(index, count) {
                auto& regionData = regionDataAddr[index];

                ImGui::Text("%.4u", index);
                Function(regionData);
                ImGui::Text("");
            }
        }

//         if constexpr (!debug) {
//             return;
//         }

        ImGui::Text("g_saveIndex     %llu", g_saveIndex);
        ImGui::Text("g_lastSaveIndex %llu", g_lastSaveIndex);
        ImGui::Text("");

        ImGui::Text("g_show     %u", g_show);
        ImGui::Text("g_lastShow %u", g_lastShow);
        ImGui::Text("g_showMain %u", g_showMain);
        ImGui::Text("g_showShop %u", g_showShop);


        {
            auto& io = ImGui::GetIO();

            ImGui::Text("io.NavActive  %u", io.NavActive);
            ImGui::Text("io.NavVisible %u", io.NavVisible);


            [&]() {
                auto contextAddr = ImGui::GetCurrentContext();
                if (!contextAddr) {
                    return;
                }
                auto& context = *contextAddr;

                ImGui::Text("context.NavId %X", context.NavId);
            }();
        }


#ifdef SINGLE

        ImGui::Text("visible     %u", visible);
        ImGui::Text("lastVisible %u", lastVisible);
#else


        ImGui::Text("visibleMain     %u", visibleMain);
        ImGui::Text("lastVisibleMain %u", lastVisibleMain);

        ImGui::Text("visibleShop     %u", visibleShop);
        ImGui::Text("lastVisibleShop %u", lastVisibleShop);

#endif


        [&]() {
            auto pool_10480 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
            if (!pool_10480 || !pool_10480[3]) {
                return;
            }
            auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_10480[3]);

            ImGui::Text("action %u", actorData.action);
        }();

        ImGui::Text("g_shopTimer   %g", g_shopTimer);
        ImGui::Text("g_shopTimeout %g", g_shopTimeout);
        ImGui::Text("");


        ImGui::Text("g_secretMission %u", g_secretMission);


        // [&]()
        // {
        // 	if (g_scene != SCENE::GAME)
        // 	{
        // 		return;
        // 	}

        // 	IntroduceEventData(return);
        // 	IntroduceNextEventData(return);

        // 	ImGui::Text("room          %u", eventData.room        );
        // 	ImGui::Text("position      %u", eventData.position    );
        // 	ImGui::Text("next room     %u", nextEventData.room    );
        // 	ImGui::Text("next position %u", nextEventData.position);
        // }();
    };

    
    OverlayFunction(mainOverlayLabel, activeConfig.debugOverlayData, queuedConfig.debugOverlayData, Function);
}

void MainOverlaySettings() {
    auto Function = [&]() {
        GUI_Checkbox2("Show Focus", activeConfig.debugOverlayData.showFocus, queuedConfig.debugOverlayData.showFocus);
        GUI_Checkbox2("Show FPS", activeConfig.debugOverlayData.showFPS, queuedConfig.debugOverlayData.showFPS);
        GUI_Checkbox2("Show Sizes", activeConfig.debugOverlayData.showSizes, queuedConfig.debugOverlayData.showSizes);
        GUI_Checkbox2("Show Frame Rate Multiplier", activeConfig.debugOverlayData.showFrameRateMultiplier,
            queuedConfig.debugOverlayData.showFrameRateMultiplier);
        GUI_Checkbox2("Show Event Data", activeConfig.debugOverlayData.showEventData, queuedConfig.debugOverlayData.showEventData);
        GUI_Checkbox2("Show Position", activeConfig.debugOverlayData.showPosition, queuedConfig.debugOverlayData.showPosition);
        GUI_Checkbox2("Show Region Data", activeConfig.debugOverlayData.showRegionData, queuedConfig.debugOverlayData.showRegionData);
    };

    OverlaySettings(mainOverlayLabel, activeConfig.debugOverlayData, queuedConfig.debugOverlayData, defaultConfig.debugOverlayData, Function);
}


const char* missionOverlayLabel = "MissionOverlay";

void MissionOverlayWindow(size_t defaultFontSize) {
    auto Function = [&]() {
        ImGui::Text("Mission");

        ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 1.1f]);


        auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
        if (!name_10723) {
            return;
        }
        auto& missionData = *reinterpret_cast<MissionData*>(name_10723);


        auto timeData = TimeData(static_cast<float>(missionData.frameCount), g_FrameRate
            // 60.0f // @Update
        );

        ImGui::Text("Time           %02u:%02u:%02u.%03u", timeData.hours, timeData.minutes, timeData.seconds, timeData.milliseconds);


        ImGui::Text("Damage         %u", missionData.damage);
        ImGui::Text("Orbs Collected %u", missionData.orbsCollected);
        ImGui::Text("Items Used     %u", missionData.itemsUsed);
        ImGui::Text("Kill Count     %u", missionData.killCount);

        auto pool_10621 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
        if (!pool_10621 || !pool_10621[3]) {
            return;
        }
        auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_10621[3]);

        auto stylePoints = (actorData.styleData.quotient * 100.0f);

        ImGui::Text("Style Points   %.2f", stylePoints);
    };

    OverlayFunction(missionOverlayLabel, activeConfig.missionOverlayData, queuedConfig.missionOverlayData, Function);
}

void MissionOverlaySettings() {
    OverlaySettings(
        missionOverlayLabel, activeConfig.missionOverlayData, queuedConfig.missionOverlayData, defaultConfig.missionOverlayData);
}


const char* bossLadyActionsOverlayLabel = "BossLadyActionsOverlay";

void BossLadyActionsOverlayWindow() {
    auto Function = [&]() {
        ImGui::Text("Boss Lady Actions\n"
                    "\n"
                    "Lock-On + Forward + A: Trooper Roll\n"
                    "Lock-On + Right   + A: Wheel Right\n"
                    "Lock-On + Back    + A: Wheel Back\n"
                    "Lock-On + Left    + A: Wheel Left\n"
                    "\n"
                    "Right Trigger: Reload Pistol\n"
                    "Left  Trigger: Reload SMG\n"
                    "\n"
                    "Lock-On + Back + X: Pistol Fall Back Shoot (hold for crossbow)\n"
                    "\n"
                    "B: SMG Roundhouse\n"
                    "\n"
                    "                    Y: Kalina Ann Hook\n"
                    "Lock-On + Forward + Y: Kalina Ann Charged Shot\n"
                    "Lock-On + Back    + Y: Kalina Ann Hysteric\n"
                    "\n"
                    "Left Shoulder: Grenades\n");
    };

    OverlayFunction(
        bossLadyActionsOverlayLabel, activeConfig.bossLadyActionsOverlayData, queuedConfig.bossLadyActionsOverlayData, Function);
}

void BossLadyActionsOverlaySettings() {
    OverlaySettings(bossLadyActionsOverlayLabel, activeConfig.bossLadyActionsOverlayData, queuedConfig.bossLadyActionsOverlayData,
        defaultConfig.bossLadyActionsOverlayData);
}


const char* bossVergilActionsOverlayLabel = "BossVergilActionsOverlay";

void BossVergilActionsOverlayWindow() {
    auto Function = [&]() {
        ImGui::Text("Boss Vergil Actions\n"
                    "\n"
                    "                    Y: Yamato Deflect\n"
                    "Lock-On + Forward + Y: Yamato Super Judgement Cut Follow\n"
                    "Lock-On + Back    + Y: Yamato Super Judgement Cut\n"
                    "\n"
                    "B: Block\n"
                    "\n"
                    "                    X: Shield\n"
                    "Lock-On + Forward + X: Strong Shield\n"
                    "Lock-On + Back    + X: Strong Shield 2\n"
                    "\n"
                    "Left Shoulder: Toggle Devil Form\n"
                    "\n"
                    "Left  Trigger: Taunt\n"
                    "Right Trigger: Rest in Peace\n");
    };

    OverlayFunction(
        bossVergilActionsOverlayLabel, activeConfig.bossVergilActionsOverlayData, queuedConfig.bossVergilActionsOverlayData, Function);
}

void BossVergilActionsOverlaySettings() {
    OverlaySettings(bossVergilActionsOverlayLabel, activeConfig.bossVergilActionsOverlayData, queuedConfig.bossVergilActionsOverlayData,
        defaultConfig.bossVergilActionsOverlayData);
}

ImVec4 GetCrimsonGUIBgColor(float opacity = 1.0f) {
	return ImVec4(0.169f, 0.125f, 0.133f, opacity);
}

void AdjustBackgroundColorAndTransparency() {
	// previously ImVec4(0.207f, 0.156f, 0.168f
   	
    switch (queuedCrimsonConfig.GUI.transparencyMode) {
        // OFF
    case 0 :
        ImGui::PushStyleColor(ImGuiCol_WindowBg, GetCrimsonGUIBgColor());
        break;
        
        // STATIC
    case 1 :
        ImGui::PushStyleColor(ImGuiCol_WindowBg, GetCrimsonGUIBgColor(queuedCrimsonConfig.GUI.opacity));
        break;

        //DYNAMIC
    case 2 :
        if (g_inGameDelayed) {
            ImGui::PushStyleColor(ImGuiCol_WindowBg, GetCrimsonGUIBgColor(queuedCrimsonConfig.GUI.opacity));
        }
		else {
			ImGui::PushStyleColor(ImGuiCol_WindowBg, GetCrimsonGUIBgColor());
		}
        
        break;
    }

}


void InterfaceSection(size_t defaultFontSize, ID3D11Device* pDevice) {

    ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);


    ImGui::Text("CRIMSON GUI OPTIONS");

	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);


	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::PushItemWidth(itemWidth);
	ImGui::Text("");


	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;
		
		if (ImGui::BeginTable("GUIOptiomsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth * 0.5f);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.6f);
			UI::Combo2("Transparency Mode", GUITransparencyNames, activeCrimsonConfig.GUI.transparencyMode, queuedCrimsonConfig.GUI.transparencyMode);
			OptionHelpRecordHover("Transparency Mode");
			ImGui::PopItemWidth();
			TooltipHelper("Dynamic will apply transparency only in-game.");

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.8f);
			GUI_InputDefault2<float>("Opacity", activeCrimsonConfig.GUI.opacity, queuedCrimsonConfig.GUI.opacity,defaultCrimsonConfig.GUI.opacity, 0.1f, "%g",
				ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();


			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.8f);
			if (GUI_InputDefault2("Global Scale", activeConfig.globalScale, queuedConfig.globalScale, defaultConfig.globalScale, 0.1f, "%g",
				ImGuiInputTextFlags_EnterReturnsTrue)) {
				UpdateGlobalScale();
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Pause When Opened", activeCrimsonConfig.GUI.pauseWhenOpened, queuedCrimsonConfig.GUI.pauseWhenOpened)) {
				if (g_inGameDelayed) {
					activeCrimsonGameplay.Cheats.Speed.defaultGame = queuedCrimsonGameplay.Cheats.Speed.defaultGame; // This resumes the game speed
					activeCrimsonGameplay.Cheats.Speed.turboGame = queuedCrimsonGameplay.Cheats.Speed.turboGame;
					Speed::Toggle(true); // Toggle Speed on and off to set the new speed
					Speed::Toggle(false);
				}
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("GUI Sounds", 
				activeCrimsonConfig.GUI.sounds, queuedCrimsonConfig.GUI.sounds);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Hotkey Cheats Pop Up",
				activeCrimsonConfig.GUI.cheatsPopup, queuedCrimsonConfig.GUI.cheatsPopup);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Disable Gamepad Shortcut",
				activeCrimsonConfig.GUI.disableGamepadShortcut, queuedCrimsonConfig.GUI.disableGamepadShortcut);
			ImGui::SameLine();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.8f);
			const bool titleScreenChanged = UI::ComboVectorString("Title Screen", CrimsonTitleScreen::names, queuedCrimsonConfig.GUI.titleScreen);
			OptionHelpRecordHover("Title Screen");
			if (titleScreenChanged) {
				if (CrimsonTitleScreen::Apply(queuedCrimsonConfig.GUI.titleScreen)) {
					activeCrimsonConfig.GUI.titleScreen = queuedCrimsonConfig.GUI.titleScreen;
				} else {
					queuedCrimsonConfig.GUI.titleScreen = activeCrimsonConfig.GUI.titleScreen;
				}
			}
			if (OptionHelpHovered()) {
				OptionTooltip("Swaps the title screen. Classic uses the original logo.\n"
					"Classic and Hybrid presets select Classic, Modern selects Crimson. Changing it manually can mark the Visual Style as Custom.");
			}
			ImGui::PopItemWidth();

	

			ImGui::EndTable();
		}
	}

    ImGui::PopFont();
    ImGui::PopStyleColor();

    ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);


	ImGui::Text("HUD OPTIONS");

	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);

    ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
    ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

    ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;


		if (ImGui::BeginTable("HUDOptiomsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth * 0.5f);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth);
			UI::ComboVectorString("Select HUD", CrimsonFiles::HUDdirectories, queuedCrimsonConfig.HudOptions.selectedHUD);
			if (queuedCrimsonConfig.HudOptions.selectedHUD != activeCrimsonConfig.HudOptions.selectedHUD) {
				activeCrimsonConfig.HudOptions.selectedHUD = queuedCrimsonConfig.HudOptions.selectedHUD;
				// Only Crimson HUD 1.0 wants the repositioned elements.
				activeCrimsonConfig.CrimsonHudAddons.positionings = CrimsonFiles::HudUsesPositionings(activeCrimsonConfig.HudOptions.selectedHUD);
				queuedCrimsonConfig.CrimsonHudAddons.positionings = activeCrimsonConfig.CrimsonHudAddons.positionings;
				// Copy renamed files to GData.afs for backward compatibility
				CrimsonFiles::CopyHUDFilePactoGameFolder();
				// Load dynamically and hot-reload icons immediately
				CrimsonFiles::ApplySelectedHUD(activeCrimsonConfig.HudOptions.selectedHUD);
				HUD_ReloadIcons();
				CrimsonDetours::ToggleClassicHUDPositionings(!activeCrimsonConfig.CrimsonHudAddons.positionings);
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth);
			if (GUI_Checkbox2("Hide Main HUD", activeCrimsonConfig.HudOptions.hideMainHUD, queuedCrimsonConfig.HudOptions.hideMainHUD)) {
				ToggleHideMainHUD(activeCrimsonConfig.HudOptions.hideMainHUD);
			}
			ImGui::PopItemWidth();


			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth);
			if (GUI_Checkbox2("Always Show Main HUD", activeCrimsonConfig.HudOptions.forceVisibleHUD, queuedCrimsonConfig.HudOptions.forceVisibleHUD)) {
				ToggleForceVisibleHUD(activeCrimsonConfig.HudOptions.forceVisibleHUD);
			}
			if (OptionHelpHovered()) {
				OptionTooltip("The weapon HUD follows Wheel Always Show instead whenever the Classic Weapon Switch UI is in use (Vanilla Mode, or Classic Weapon Switch UI on in CCS).");
			}

			ImGui::PopItemWidth();

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Hide Lock-On", activeCrimsonConfig.HudOptions.hideLockOn, queuedCrimsonConfig.HudOptions.hideLockOn)) {
				CrimsonPatches::ToggleHideLockOn(activeCrimsonConfig.HudOptions.hideLockOn);
			}

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Hide Style Meter", activeCrimsonConfig.HudOptions.hideStyleMeter, queuedCrimsonConfig.HudOptions.hideStyleMeter)) {
				CrimsonDetours::ToggleHideStyleRankHUD(activeCrimsonConfig.HudOptions.hideStyleMeter);
			}

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Hide Boss Damage Bar", activeCrimsonConfig.HudOptions.hideBossHUD, queuedCrimsonConfig.HudOptions.hideBossHUD)) {
				ToggleHideBossHUD(activeCrimsonConfig.HudOptions.hideBossHUD);
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("Disable Style Rank Fadeout", activeCrimsonConfig.HudOptions.disableStyleRankHudFadeout, queuedCrimsonConfig.HudOptions.disableStyleRankHudFadeout);

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth);
			UI::ComboMapValue2("HUD Scale", hudScaleNames, hudScaleMap,
				activeCrimsonConfig.HudOptions.hudScale,
				queuedCrimsonConfig.HudOptions.hudScale);
			OptionHelpRecordHover("HUD Scale");
			ImGui::PopItemWidth();
			if (OptionHelpHovered()) {
				OptionTooltip("Size of the top-left HUD in single player. Multiplayer uses its own layout.");
			}

			ImGui::EndTable();
		}
	}


    ImGui::PopFont();
    ImGui::PopStyleColor();
    
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("CRIMSON HUD ADDONS");
	ImGui::PopFont();
	

	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::Text("");

 	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;


		if (ImGui::BeginTable("CrimsonHUDAddonsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth * 0.5f);
			ImGui::TableNextColumn();

			if (!CrimsonFiles::IsCrimsonHUD2(activeCrimsonConfig.HudOptions.selectedHUD)) {
				if (GUI_Checkbox2("HUD Positionings", activeCrimsonConfig.CrimsonHudAddons.positionings, queuedCrimsonConfig.CrimsonHudAddons.positionings)) {
					CrimsonDetours::ToggleClassicHUDPositionings(!activeCrimsonConfig.CrimsonHudAddons.positionings);
				}
				TooltipHelper("Moves the game's own HUD elements for the Crimson HUD layout.\nTurns off automatically for the Classic HUD.");

				ImGui::TableNextColumn();
			}

			if (CrimsonFiles::IsCrimsonHUD2(activeCrimsonConfig.HudOptions.selectedHUD)) {
				// HUD 2.0 draws its own compass, the broken glass variants don't apply.
				uint8 stylesDisplayOnOff = (queuedCrimsonConfig.CrimsonHudAddons.stylesDisplay != STYLESDISPLAY::OFF)
					? STYLESDISPLAY::WITH_BROKEN_GLASS : STYLESDISPLAY::OFF;
				if (UI::ComboMapValue("Styles Display", stylesDisplayHUD2StateNames, stylesDisplayHUD2StateMap, stylesDisplayOnOff)) {
					activeCrimsonConfig.CrimsonHudAddons.stylesDisplay = stylesDisplayOnOff;
					queuedCrimsonConfig.CrimsonHudAddons.stylesDisplay = stylesDisplayOnOff;
				}

				ImGui::TableNextColumn();
				GUI_Checkbox2("Boss HP Bar", activeCrimsonConfig.CrimsonHudAddons.bossHPBar, queuedCrimsonConfig.CrimsonHudAddons.bossHPBar);

				ImGui::TableNextColumn();
				const bool disableSplitBossBar = !activeCrimsonConfig.CrimsonHudAddons.bossHPBar;
				GUI_PushDisable(disableSplitBossBar);
				GUI_Checkbox2("Boss Bar Per Split View", activeCrimsonConfig.CrimsonHudAddons.bossBarPerSplitView,
					queuedCrimsonConfig.CrimsonHudAddons.bossBarPerSplitView);
				if (OptionHelpHovered()) {
					OptionTooltip("Show the Crimson boss bar in each splitscreen view instead of sharing one across the screen. Requires Boss HP Bar.");
				}
				GUI_PopDisable(disableSplitBossBar);
			} else {
				UI::ComboMapValue2("Styles Display", stylesDisplayStateNames, stylesDisplayStateMap,
					activeCrimsonConfig.CrimsonHudAddons.stylesDisplay,
					queuedCrimsonConfig.CrimsonHudAddons.stylesDisplay);
			}
				

			ImGui::TableNextColumn();

			GUI_Checkbox2("Show Style Names", activeCrimsonConfig.CrimsonHudAddons.displayStyleNames, queuedCrimsonConfig.CrimsonHudAddons.displayStyleNames);

			ImGui::TableNextColumn();

			if (UI::ComboMapValue2("Style Names Set", styleNamesTextureSetNames, styleNamesTextureSetMap,
				activeCrimsonConfig.CrimsonHudAddons.styleNamesSet,
				queuedCrimsonConfig.CrimsonHudAddons.styleNamesSet)) {
				activeCrimsonConfig.CrimsonHudAddons.styleNamesSet = queuedCrimsonConfig.CrimsonHudAddons.styleNamesSet;
				CrimsonHUD::InitStyleNameTextures(pDevice);
			}

			ImGui::TableNextColumn();

			//GUI_PushDisable((activeCrimsonGameplay.GameMode.preset >= GAMEMODEPRESETS::STYLE_SWITCHER) || (activeConfig.Actor.enable != queuedConfig.Actor.enable));

			GUI_Checkbox2("Red Orb Counter", activeCrimsonConfig.CrimsonHudAddons.redOrbCounter, queuedCrimsonConfig.CrimsonHudAddons.redOrbCounter);

			//GUI_PopDisable((activeCrimsonGameplay.GameMode.preset >= GAMEMODEPRESETS::STYLE_SWITCHER) || (activeConfig.Actor.enable != queuedConfig.Actor.enable));

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Style Ranks Meter", activeCrimsonConfig.CrimsonHudAddons.styleRanksMeter, queuedCrimsonConfig.CrimsonHudAddons.styleRanksMeter)) {
				CrimsonDetours::ToggleHideStyleRankHUD(activeCrimsonConfig.CrimsonHudAddons.styleRanksMeter);
			}

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth);
			if (UI::ComboVectorString2("Select Meter", CrimsonFiles::StyleRanksdirectories, activeCrimsonConfig.CrimsonHudAddons.selectedStyleRanks,
				queuedCrimsonConfig.CrimsonHudAddons.selectedStyleRanks)) {
				CrimsonFiles::GetStyleRanksAccoladesDirectories();
				activeCrimsonConfig.CrimsonHudAddons.selectedStyleRanksAccolades = CrimsonFiles::StyleRanksAccoladesdirectories[0];
				queuedCrimsonConfig.CrimsonHudAddons.selectedStyleRanksAccolades = CrimsonFiles::StyleRanksAccoladesdirectories[0];
				CrimsonHUD::InitStyleRankTextures(pDevice);
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth);
			if (UI::ComboVectorString2("Select Meter Accolades", CrimsonFiles::StyleRanksAccoladesdirectories, activeCrimsonConfig.CrimsonHudAddons.selectedStyleRanksAccolades,
				queuedCrimsonConfig.CrimsonHudAddons.selectedStyleRanksAccolades)) {
				CrimsonHUD::InitStyleRankTextures(pDevice);
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			GUI_Checkbox2("Stylish Pts Counter", activeCrimsonConfig.CrimsonHudAddons.stylishPtsCounter, queuedCrimsonConfig.CrimsonHudAddons.stylishPtsCounter);

			ImGui::TableNextColumn();

			UI::ComboMapValue2("Mission Timer Display", missionTimerDisplayStateNames, missionTimerDisplayStateMap,
				activeCrimsonConfig.CrimsonHudAddons.missionTimerDisplay, queuedCrimsonConfig.CrimsonHudAddons.missionTimerDisplay);

			ImGui::TableNextColumn();
			
			GUI_Checkbox2("Lock-On", activeCrimsonConfig.CrimsonHudAddons.lockOn, queuedCrimsonConfig.CrimsonHudAddons.lockOn);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Stun/Displacement Lock-On", activeCrimsonConfig.CrimsonHudAddons.lockOnStunDisplacement,
				queuedCrimsonConfig.CrimsonHudAddons.lockOnStunDisplacement);

			ImGui::TableNextColumn();

			int stunDisplacementNumericHudMode = queuedCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHud
				? (queuedCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudStatic ? 2 : 1)
				: 0;
			if (UI::ComboMapValue("Stun/Displacement Numeric HUD", stunDisplacementNumericHudModeNames, stunDisplacementNumericHudModeMap,
				stunDisplacementNumericHudMode)) {
				activeCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHud = stunDisplacementNumericHudMode != 0;
				queuedCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHud = stunDisplacementNumericHudMode != 0;
				activeCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudStatic = stunDisplacementNumericHudMode == 2;
				queuedCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudStatic = stunDisplacementNumericHudMode == 2;
			}
			OptionHelpRecordHover("Stun/Displacement Numeric HUD");
			
			TooltipHelper("Show numerical stun and displacement values on lock-on (Hells enemies only).\n"
				"Last Move minus value updates each 200ms. Requires CrimsonHUD's Lock-On.\n"
				"World Space places the rows on the lock-on target. Static pins them to the view; X / Y are in the Crimson HUD 2.0 debug window.");

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeCrimsonConfig.CrimsonHudAddons.lockOn);

			GUI_Checkbox2("Use Character Color for Lock-On (Single Player)", activeCrimsonConfig.CrimsonHudAddons.lockOnColorsCharacter,
				queuedCrimsonConfig.CrimsonHudAddons.lockOnColorsCharacter);
			TooltipHelper("Checked: Lock-On reticle uses the character's color (Dante/Vergil colors below).\n"
				"Unchecked: Lock-On reticle uses the Player Color.\n"
				"In Multiplayer, each player's Lock-On color source is configured per player in Button Configuration.");

			ImGui::TableNextColumn();

			GUI_Color2("Dante Lock-On Color", activeCrimsonConfig.CrimsonHudAddons.lockOnDanteColor,
				queuedCrimsonConfig.CrimsonHudAddons.lockOnDanteColor);
			ImGui::SameLine();
			if (GUI_Button("D")) {
				CopyMemory(&activeCrimsonConfig.CrimsonHudAddons.lockOnDanteColor,
					&defaultCrimsonConfig.CrimsonHudAddons.lockOnDanteColor,
					sizeof(activeCrimsonConfig.CrimsonHudAddons.lockOnDanteColor));
				CopyMemory(&queuedCrimsonConfig.CrimsonHudAddons.lockOnDanteColor,
					&defaultCrimsonConfig.CrimsonHudAddons.lockOnDanteColor,
					sizeof(queuedCrimsonConfig.CrimsonHudAddons.lockOnDanteColor));
				GUI::save = true;
			}

			ImGui::TableNextColumn();

			GUI_Color2("Vergil Lock-On Color", activeCrimsonConfig.CrimsonHudAddons.lockOnVergilColor,
				queuedCrimsonConfig.CrimsonHudAddons.lockOnVergilColor);
			ImGui::SameLine();
			if (GUI_Button("D")) {
				CopyMemory(&activeCrimsonConfig.CrimsonHudAddons.lockOnVergilColor,
					&defaultCrimsonConfig.CrimsonHudAddons.lockOnVergilColor,
					sizeof(activeCrimsonConfig.CrimsonHudAddons.lockOnVergilColor));
				CopyMemory(&queuedCrimsonConfig.CrimsonHudAddons.lockOnVergilColor,
					&defaultCrimsonConfig.CrimsonHudAddons.lockOnVergilColor,
					sizeof(queuedCrimsonConfig.CrimsonHudAddons.lockOnVergilColor));
				GUI::save = true;
			}

			GUI_PopDisable(!activeCrimsonConfig.CrimsonHudAddons.lockOn);

			ImGui::EndTable();
		}
	}

	if (CrimsonFiles::IsCrimsonHUD2(activeCrimsonConfig.HudOptions.selectedHUD)) {
		GUI_Checkbox2("Compass Smoke matches Style Color", activeCrimsonConfig.CrimsonHudAddons.compassSmokeMatchesStyleColor,
			queuedCrimsonConfig.CrimsonHudAddons.compassSmokeMatchesStyleColor);
		if (OptionHelpHovered()) {
			OptionTooltip("Dante HUD 2.0. Compass smoke uses the Style Switch Flux colors when on, fixed crimson when off.");
		}
	}

	ImGui::Text("");

	GUI_PushDisable(!activeConfig.Actor.enable);
	GUI_Title("WEAPON WHEEL", true);

	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("WeaponWheelOptionsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth * 0.5f);
			ImGui::TableNextColumn();

			// First Row - Theme
			ImGui::PushItemWidth(itemWidth * 0.8f);
			UI::ComboVectorString2("Theme", weaponWheelThemeNames,
				activeCrimsonConfig.WeaponWheel.theme,
				queuedCrimsonConfig.WeaponWheel.theme);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();
			GUI_Checkbox2("Hybrid Weapon Wheel view",
				activeCrimsonConfig.WeaponWheel.linear,
				queuedCrimsonConfig.WeaponWheel.linear);
			if (OptionHelpHovered()) {
				OptionTooltip("Gives you both a linear view while tapping to switch and a riadial wheel and analog switching, Compatible with any Wheel theme.");
			}

			// Second Row - Melee/Ranged Always Show
			ImGui::TableNextRow(0, rowWidth * 0.5f);
			ImGui::TableNextColumn();

			// Stays usable in Vanilla Mode since the classic weapon HUD follows it there too.
			GUI_PopDisable(!activeConfig.Actor.enable);
			UI::ComboMapValue2("Wheel Always Show (No Splitscreen)", hudElementShowStateNames, hudElementShowStateMap,
				activeCrimsonConfig.WeaponWheel.alwaysShow,
				queuedCrimsonConfig.WeaponWheel.alwaysShow);
			OptionHelpRecordHover("Wheel Always Show (No Splitscreen)");
			if (OptionHelpHovered()) {
				OptionTooltip("Also applies to the Classic Weapon Switch UI, including Vanilla Mode (CCS off).");
			}
			GUI_PushDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
		
			ImGui::PushItemWidth(itemWidth * 0.8f);
			UI::ComboMapValue2("Scale (Single Player)", hudElementScaleStateNames, hudElementScaleStateMap,
				activeCrimsonConfig.WeaponWheel.scale,
				queuedCrimsonConfig.WeaponWheel.scale);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();
			GUI_Checkbox2("Force 1P Multiplayer Positioning/Scale",
				activeCrimsonConfig.WeaponWheel.force1PMultiplayerPosScale,
				queuedCrimsonConfig.WeaponWheel.force1PMultiplayerPosScale);

			ImGui::TableNextRow(0, rowWidth * 0.5f);

			ImGui::TableNextColumn();
			uint8 splitscreenWheelsUi = queuedCrimsonConfig.WeaponWheel.splitscreenWheels == SPLITSCREENWHEELS::OFF
				? SPLITSCREENWHEELS::NORMAL
				: queuedCrimsonConfig.WeaponWheel.splitscreenWheels;
			if (UI::ComboMapValue2("Splitscreen Wheels", splitscreenWheelsNames, splitscreenWheelsMap,
				activeCrimsonConfig.WeaponWheel.splitscreenWheels,
				splitscreenWheelsUi)) {
				queuedCrimsonConfig.WeaponWheel.splitscreenWheels = splitscreenWheelsUi;
			}

			ImGui::TableNextColumn();
			const bool weaponWheelForced = queuedConfig.Actor.playerCount > 1;
			GUI_PushDisable(weaponWheelForced);
			GUI_Checkbox2("Classic Weapon Switch UI (Single Player)",
				activeCrimsonConfig.WeaponWheel.hide,
				queuedCrimsonConfig.WeaponWheel.hide);
			if (OptionHelpHovered()) {
				OptionTooltip("Single player uses classic linear weapon switching and disables all Wheel features, including Analog Weapon Switching.\nAdjust the cooldown under Gameplay > General > Vanilla Weapon Switch Delay.\nVisibility follows Wheel Always Show, in Vanilla Mode too.\nVanilla Mode (CCS off) already uses the Classic Weapon Switch UI regardless of this checkbox.\nMultiplayer always forces the Weapon Wheel in all views.");
			}
			GUI_PopDisable(weaponWheelForced);

			ImGui::TableNextRow(0, rowWidth * 0.5f);

			ImGui::TableNextColumn();
			ImGui::PushItemWidth(itemWidth * 1.0f);
			UI::ComboMapValue2("World Space Wheels", hudElementShowStateNames, hudElementShowStateMap,
				activeCrimsonConfig.WeaponWheel.worldSpaceWheels,
				queuedCrimsonConfig.WeaponWheel.worldSpaceWheels);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			UI::ComboMapValue2("WS Wheel Always Show", hudElementShowStateNames, hudElementShowStateMap,
				activeCrimsonConfig.WeaponWheel.worldSpaceAlwaysShow,
				queuedCrimsonConfig.WeaponWheel.worldSpaceAlwaysShow);


			ImGui::EndTable();
		}
	}
	GUI_PopDisable(!activeConfig.Actor.enable);

	ImGui::Text("");

	ImGui::PopStyleColor();

	ImGui::PopFont();
	ImGui::PopStyleColor();

	ImGui::PopItemWidth();
	//ImGui::PopFont();

	BarsSection(defaultFontSize);

	CrimsonVisualStyle::TrackVisualStyle();
}

#pragma endregion

#pragma region Repair

void Repair() {
    if (ImGui::CollapsingHeader("Repair")) {
        ImGui::Text("");

        DescriptionHelper("Fix wrong values. "
                          "Can be accessed while in the mission select menu. "
                          "Save your game after applying a fix.");
        ImGui::Text("");


        bool condition = (g_scene != SCENE::MISSION_SELECT);

        GUI_PushDisable(condition);

        if (GUI_Button("Reset Weapons")) {
            [&]() {
                auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);


                SetMemory(sessionData.weapons, 0, sizeof(sessionData.weapons));

                switch (sessionData.character) {
                case CHARACTER::DANTE: {
                    sessionData.weapons[0] = WEAPON::REBELLION;
                    sessionData.weapons[1] = WEAPON::CERBERUS;
                    sessionData.weapons[2] = WEAPON::EBONY_IVORY;
                    sessionData.weapons[3] = WEAPON::SHOTGUN;
                    sessionData.weapons[4] = WEAPON::VOID;

                    break;
                }
                case CHARACTER::VERGIL: {
                    sessionData.weapons[0] = WEAPON::YAMATO_VERGIL;
                    sessionData.weapons[1] = WEAPON::BEOWULF_VERGIL;
                    sessionData.weapons[2] = WEAPON::YAMATO_FORCE_EDGE;
                    sessionData.weapons[3] = WEAPON::VOID;
                    sessionData.weapons[4] = WEAPON::VOID;

                    break;
                }
                }

                sessionData.meleeWeaponIndex  = 0;
                sessionData.rangedWeaponIndex = 2;
            }();
        }


        if (GUI_Button("Reset Weapon Levels")) {
            [&]() {
                auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);


                SetMemory(sessionData.rangedWeaponLevels, 0, sizeof(sessionData.rangedWeaponLevels));
            }();
        }

        GUI_PopDisable(condition);


        ImGui::Text("");
    }
}

#pragma endregion

#pragma region Speed

const char* devilSpeedNamesDante[] = {
    "Rebellion",
    "Cerberus",
    "Agni & Rudra",
    "Nevan",
    "Beowulf",
    "Sparda",
};

const char* devilSpeedNamesVergil[] = {
    "Yamato",
    "Beowulf",
    "Yamato & Force Edge",
    "Nero Angelo Yamato",
    "Nero Angelo Beowulf",
};


// @Todo: EnterReturnsTrue.
// @Todo: Apply rounding.

void CustomSpeedSection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
	const float columnWidth = 0.15f * queuedConfig.globalScale;
	const float rowHeight = 40.0f * queuedConfig.globalScale * 0.5f;
	float smallerComboMult = 0.7f;
	ImGui::PushItemWidth(itemWidth);
	// Speed Group Title
	if (GUI_TitleCheckbox2("CUSTOM GAME SPEED CHEATS", activeCrimsonGameplay.Cheats.General.customSpeed,
		queuedCrimsonGameplay.Cheats.General.customSpeed)) {
		if (!activeCrimsonGameplay.Cheats.General.customSpeed) {
			CopyMemory(&queuedCrimsonGameplay.Cheats.Speed, &defaultCrimsonGameplay.Cheats.Speed, sizeof(queuedCrimsonGameplay.Cheats.Speed));
			CopyMemory(&activeCrimsonGameplay.Cheats.Speed, &queuedCrimsonGameplay.Cheats.Speed, sizeof(activeCrimsonGameplay.Cheats.Speed));
			Speed::Toggle(true);
		}
	}
	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	// Reusable speed input
	auto SpeedInput = [](const char* label, float& active, float& queued, float& defaultVal) {
		auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
		ImGui::PushItemWidth(itemWidth * 1.0f);
		GUI_InputDefault2(label, active, queued, defaultVal, 0.1f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::PopItemWidth();
		};
	GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.customSpeed);
	// --- Main Speed Table ---
	if (ImGui::BeginTable("SpeedTable", 2)) {
		ImGui::TableSetupColumn("Left", 0, columnWidth * 3.5f);
		ImGui::TableSetupColumn("Right", 0, columnWidth * 3.5f);
		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("DEFAULT GAME");
		ImGui::PopFont();
		ImGui::TableNextColumn();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("TURBO GAME"); ImGui::SameLine();
		ImGui::PopFont();

		ImGui::TableNextRow(0, rowHeight);

		ImGui::TableNextColumn();
		GUI_PushDisable(IsTurbo());
		ImGui::PushItemWidth(itemWidth * 1.0f);

		GUI_InputDefault2SpeedCalc("", activeCrimsonGameplay.Cheats.Speed.defaultGame, queuedCrimsonGameplay.Cheats.Speed.defaultGame, 
			defaultCrimsonGameplay.Cheats.Speed.defaultGame, 0.1f,
				"%g", ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::PopItemWidth();
		GUI_PopDisable(IsTurbo());

		ImGui::TableNextColumn();

		GUI_PushDisable(!IsTurbo());

		ImGui::PushItemWidth(itemWidth * 1.0f);
		GUI_InputDefault2SpeedCalc("", activeCrimsonGameplay.Cheats.Speed.turboGame, queuedCrimsonGameplay.Cheats.Speed.turboGame,
			defaultCrimsonGameplay.Cheats.Speed.turboGame, 0.1f,
			"%g", ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::PopItemWidth();

		GUI_PopDisable(!IsTurbo());
		ImGui::EndTable();
	}

	// --- Main Speed Table ---
	if (ImGui::BeginTable("SpeedTable2", 2)) {
		ImGui::TableSetupColumn("Left", 0, columnWidth * 3.5f);
		ImGui::TableSetupColumn("Right", 0, columnWidth * 3.5f);
		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("ENEMY CHARACTER");
		ImGui::PopFont();
		ImGui::TableNextColumn();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("PLAYER CHARACTER");
		OptionHelpRecordHover("PLAYER CHARACTER");
		ImGui::SameLine();
		ImGui::PopFont();
		GUI_CCSRequirementButton();
		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		SpeedInput("Enemy", activeCrimsonGameplay.Cheats.Speed.enemy,
			queuedCrimsonGameplay.Cheats.Speed.enemy, defaultCrimsonGameplay.Cheats.Speed.enemy);
		ImGui::TableNextColumn();
		SpeedInput("Human", activeCrimsonGameplay.Cheats.Speed.human, 
			queuedCrimsonGameplay.Cheats.Speed.human, defaultCrimsonGameplay.Cheats.Speed.human);
		ImGui::EndTable();
	}
	ImGui::Text("");
	if (ImGui::BeginTable("SpeedTableDT", 2)) {
		ImGui::TableSetupColumn("Left", 0, columnWidth * 3.5f);
		ImGui::TableSetupColumn("Right", 0, columnWidth * 3.5f);
		// Row 1 - Dante
		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("DEVIL TRIGGERED DANTE");
		ImGui::PopFont();
		for (uint8 i = 0; i < countof(activeCrimsonGameplay.Cheats.Speed.dTDante); ++i) {
			SpeedInput(devilSpeedNamesDante[i], activeCrimsonGameplay.Cheats.Speed.dTDante[i], 
				queuedCrimsonGameplay.Cheats.Speed.dTDante[i], defaultCrimsonGameplay.Cheats.Speed.dTDante[i]);
		}
		// Row 1 - Vergil
		ImGui::TableNextColumn();
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("DEVIL TRIGGERED VERGIL");
		ImGui::PopFont();
		for (uint8 i = 0; i < countof(activeCrimsonGameplay.Cheats.Speed.dTVergil); ++i) {
			SpeedInput(devilSpeedNamesVergil[i], activeCrimsonGameplay.Cheats.Speed.dTVergil[i], 
				queuedCrimsonGameplay.Cheats.Speed.dTVergil[i], defaultCrimsonGameplay.Cheats.Speed.dTVergil[i]);
		}
		// Row 2 - Quicksilver
		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();
		ImGui::Text("");
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("QUICKSILVER");
		ImGui::PopFont();
		SpeedInput("Player Character", activeCrimsonGameplay.Cheats.Speed.quicksilverPlayer, 
			queuedCrimsonGameplay.Cheats.Speed.quicksilverPlayer, defaultCrimsonGameplay.Cheats.Speed.quicksilverPlayer);
		SpeedInput("Enemy Character", activeCrimsonGameplay.Cheats.Speed.quicksilverEnemy, 
			queuedCrimsonGameplay.Cheats.Speed.quicksilverEnemy, defaultCrimsonGameplay.Cheats.Speed.quicksilverEnemy);
		ImGui::EndTable();
	}
	GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.customSpeed);
	ImGui::PopFont();
	ImGui::PopItemWidth();
	ImGui::Text("");
}

#pragma endregion

#pragma region System

const char* Graphics_vSyncNames[] = {
    "Auto",
    "Force Off",
    "Force On",
};

const char* Graphics_windowModeNames[WINDOWMODE::COUNT] = {
    "Fullscreen",
    "Windowed",
};

// Display settings changed in the GUI. They apply right away, including switching between Legacy Fullscreen
// and Fullscreen/Windowed. Anything that can't be applied (a swap chain that can't be created, another monitor
// in Legacy Fullscreen) is put back and waits for a restart.
static void ApplyDisplayChange() {
    auto& active = activeCrimsonConfig.System;
    auto& queued = queuedCrimsonConfig.System;

    active.windowMode                = queued.windowMode;
    active.legacyFullscreen          = queued.legacyFullscreen;
    active.monitorIndex              = queued.monitorIndex;
    active.resolutionWidth           = queued.resolutionWidth;
    active.resolutionHeight          = queued.resolutionHeight;
    active.internalResolutionPercent = queued.internalResolutionPercent;

    CrimsonResolution::ApplyDisplaySettings();
}

static bool DisplayChangePending() {
    auto& active = activeCrimsonConfig.System;
    auto& queued = queuedCrimsonConfig.System;

    return active.Mode() != queued.Mode() || active.monitorIndex != queued.monitorIndex ||
           active.resolutionWidth != queued.resolutionWidth || active.resolutionHeight != queued.resolutionHeight ||
           active.internalResolutionPercent != queued.internalResolutionPercent || active.gpu != queued.gpu;
}

const char* Sound_channelNames[CHANNEL::MAX] = {
    "System",
    "Common",
    "Style Weapon",
    "Weapon 1",
    "Weapon 2",
    "Weapon 3",
    "Weapon 4",
    "Enemy",
    "Room",
    "Music",
    "Demo",
};


void PacAssetsSection(size_t defaultFontSize) {
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("PAC ASSETS");
	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);

	ImGui::Text("");

	const float columnWidth = 0.5f * queuedConfig.globalScale;

	if (ImGui::BeginTable("PacAssetsTable", 2)) {
		ImGui::TableSetupColumn("b1", 0, columnWidth);

		ImGui::TableNextColumn();
		GUI_Checkbox2("Stage Fixes", activeCrimsonConfig.PacRoutes.stageFixes, queuedCrimsonConfig.PacRoutes.stageFixes);
		if (OptionHelpHovered()) {
			OptionTooltip("Fixes stage 'holes' that are especially visible in the Third Person Camera.\n"
				"Takes priority over PS2 Textures when both have the same file.\n"
				"Credits: Vainiuss1");
		}

		ImGui::TableNextColumn();
		GUI_Checkbox2("PS2 Textures", activeCrimsonConfig.PacRoutes.ps2Textures, queuedCrimsonConfig.PacRoutes.ps2Textures);
		if (OptionHelpHovered()) {
			OptionTooltip("Restores the PS2 versions of stage, enemy and cutscene textures.\n"
				"Credits: Spritzkrieg, Che, Brekko, Airdragon");
		}

		ImGui::TableNextColumn();
		if (GUI_Checkbox2("Cutscene-like In-Game models", activeCrimsonConfig.PacRoutes.cutsceneModels,
			queuedCrimsonConfig.PacRoutes.cutsceneModels)) {
			CrimsonVisualStyle::TrackVisualStyle();
		}
		if (OptionHelpHovered()) {
			OptionTooltip("Uses cutscene-like models in gameplay.\n"
				"Classic preset turns this off.\n"
				"Player models switch live, enemy models apply after a game restart.\n"
				"Credits: Airdragon, Garlic Goblin, Che, Vainiuss1");
		}

		ImGui::TableNextColumn();
		GUI_Checkbox2("Grammar Alignment Fix", activeCrimsonConfig.PacRoutes.grammarAlignmentFix,
			queuedCrimsonConfig.PacRoutes.grammarAlignmentFix);
		if (OptionHelpHovered()) {
			OptionTooltip("Fixes English subtitle alignment and wording.\n"
				"Credits: Spritzkrieg");
		}

		ImGui::TableNextColumn();
		GUI_Checkbox2("Revamped Menus", activeCrimsonConfig.PacRoutes.revampedMenus, queuedCrimsonConfig.PacRoutes.revampedMenus);
		if (OptionHelpHovered()) {
			OptionTooltip("A series of high-resolution revamped menu panels and sprites. Credits: Vainiuss1, Airdragon");
		}

		ImGui::EndTable();
	}

	ImGui::PopFont();
}

void SystemSection(size_t defaultFontSize) {

	float smallerComboMult = 0.7f;

	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);


	ImGui::Text("GRAPHICS / WINDOW");

	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);


	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::PushItemWidth(itemWidth * smallerComboMult);
	ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("GraphicsWindowOptionsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			//ImGui::TableNextRow(0, rowWidth * 0.5f);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.9f);
			if (GUI_InputDefault2<float>("Frame Rate", activeCrimsonConfig.System.fpsCap, queuedCrimsonConfig.System.fpsCap, defaultCrimsonConfig.System.fpsCap, 1, "%.2f",
				ImGuiInputTextFlags_EnterReturnsTrue)) {
				Speed::Toggle(true);
				CrimsonOnTick::inputtingFPS = true;
			} else {
				CrimsonOnTick::inputtingFPS = false;
			}
			if (GUI_Button("60 FPS")) {
				activeCrimsonConfig.System.fpsCap = 60.0f;
				queuedCrimsonConfig.System.fpsCap = 60.0f;
			}
			ImGui::SameLine();
			if (GUI_Button("80 FPS")) {
				activeCrimsonConfig.System.fpsCap = 80.0f;
				queuedCrimsonConfig.System.fpsCap = 80.0f;
			}
			ImGui::SameLine();
			if (GUI_Button("120 FPS")) {
				activeCrimsonConfig.System.fpsCap = 120.0f;
				queuedCrimsonConfig.System.fpsCap = 120.0f;
			}

			ImGui::PopItemWidth();

            ImGui::TableNextColumn();

			GUI_Checkbox2("Unlocked Frame Rate", activeCrimsonConfig.System.fpsUnlocked, queuedCrimsonConfig.System.fpsUnlocked);
			if (OptionHelpHovered()) {
				OptionTooltip("This neat experimental feature completely eliminates input lag and greatly boosts game responsiveness.\n"
					"We're actively polishing it, some bugs may still occur.\n"
					"If you find any, please report them on our GitHub issue tracker or Discord server.");
			}
			ImGui::SameLine();
			GUI_WIPButton();

			ImGui::TableNextColumn();


			ImGui::PushItemWidth(itemWidth * 0.8f);
			UI::Combo2("V-Sync", Graphics_vSyncNames, activeConfig.vSync, queuedConfig.vSync);
			OptionHelpRecordHover("V-Sync");
			if (OptionHelpHovered()) {
				OptionTooltip("Synchronizes Monitor Refresh Rate with Frame Rate to eliminate Screen Tearing.\n"
					"WARNING: if On, will introduce a considerable amount of input lag. Keep this on 'Force Off' for lower latency.");
			}

			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			// NVIDIA Reflex
			bool nvReflexAvailable = GetNvApiReflex().IsNvApiLoaded();
			GUI_PushDisable(!nvReflexAvailable);
			if (!nvReflexAvailable) {
				queuedCrimsonConfig.System.nvidiaReflex = false;
				activeCrimsonConfig.System.nvidiaReflex = false;
			}
			GUI_Checkbox2("NVIDIA Reflex Low Latency", activeCrimsonConfig.System.nvidiaReflex, queuedCrimsonConfig.System.nvidiaReflex);
			GUI_PopDisable(!nvReflexAvailable);
			if (OptionHelpHovered()) {
				if (!nvReflexAvailable) {
					OptionTooltip("NVIDIA Reflex is unavailable:\n"
						"- nvapi64.dll not found (NVIDIA driver not installed), or\n"
						"- No NVIDIA GPU detected.\n\n"
						"Requires an NVIDIA GeForce GTX 900 series or newer GPU and driver version 456.38+.");
				} else {
					OptionTooltip("NVIDIA Reflex dynamically reduces input latency by synchronizing the CPU and GPU.\n"
						"Requires an NVIDIA GeForce GTX 900 series or newer GPU and driver version 456.38+.\n"
						"Disables the CPU-based FPS limiter in favor of GPU-optimal frame pacing.");
				}
			}

			if (activeCrimsonConfig.System.nvidiaReflex) {
				ImGui::SameLine();
				GUI_Checkbox2("Boost", activeCrimsonConfig.System.nvidiaReflexBoost, queuedCrimsonConfig.System.nvidiaReflexBoost);
				if (OptionHelpHovered()) {
					OptionTooltip("Reflex Boost keeps the GPU clocks high for even lower latency,\n"
						"at the cost of higher power consumption. Recommended for competitive play.");
				}
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("Disable Menu Fadeouts", activeCrimsonConfig.System.disableMenuFadeouts, queuedCrimsonConfig.System.disableMenuFadeouts);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Disable Cutscene Letterbox", activeCrimsonConfig.System.disableCutsceneLetterbox,
				queuedCrimsonConfig.System.disableCutsceneLetterbox);
			if (OptionHelpHovered()) {
				OptionTooltip("Removes the black bars the game draws during cutscenes.");
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("Aspect Ratio fix", activeCrimsonConfig.System.ultrawideFix, queuedCrimsonConfig.System.ultrawideFix);
			if (OptionHelpHovered()) {
				OptionTooltip("Corrects the field of view, HUD, text and FMVs at aspect ratios other than 16:9.\n"
					"Based on DMCHDFix by Lyall.");
			}
			if (CrimsonUltrawide::StandaloneFixLoaded()) {
				ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "DMCHDFix.asi patched DMC3 before Crimson could disable it,\n"
					"so this and Culling Fix stay off. Restart the game to retry.");
			}

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.8f);
			UI::ComboMapValue2("HUD Anchoring", hudAnchoringNames, hudAnchoringMap,
				activeCrimsonConfig.HudOptions.hudAnchoring,
				queuedCrimsonConfig.HudOptions.hudAnchoring);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			GUI_Checkbox2("Culling Fix", activeCrimsonConfig.System.cullingFix, queuedCrimsonConfig.System.cullingFix);
			if (OptionHelpHovered()) {
				OptionTooltip("Widens the camera's culling to match your aspect ratio, at any resolution.\n"
					"Stops objects and effects from disappearing before they leave the screen edges.");
			}

			ImGui::TableNextColumn();


			if (GUI_Checkbox2("Force Focus", activeConfig.forceWindowFocus, queuedConfig.forceWindowFocus)) {
				ToggleForceWindowFocus(activeConfig.forceWindowFocus);
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("Hide Mouse Cursor", activeConfig.hideMouseCursor, queuedConfig.hideMouseCursor);

			ImGui::TableNextColumn();

			if (!CrimsonButtonPrompts::names.empty()) {
				std::vector<std::string> promptPacks;
				promptPacks.reserve(CrimsonButtonPrompts::names.size() + 1);
				promptPacks.push_back("Auto");
				promptPacks.insert(promptPacks.end(), CrimsonButtonPrompts::names.begin(), CrimsonButtonPrompts::names.end());
				ImGui::PushItemWidth(itemWidth * 0.8f);
				const bool buttonPromptsChanged = UI::ComboVectorString("Button Prompts", promptPacks, queuedCrimsonConfig.System.buttonPrompts);
				OptionHelpRecordHover("Button Prompts");
				if (buttonPromptsChanged) {
					const char* pack = queuedCrimsonConfig.System.buttonPrompts == "Auto"
						? CrimsonButtonPrompts::AutoPackName()
						: queuedCrimsonConfig.System.buttonPrompts.c_str();
					if (CrimsonButtonPrompts::Apply(pack)) {
						activeCrimsonConfig.System.buttonPrompts = queuedCrimsonConfig.System.buttonPrompts;
					} else {
						queuedCrimsonConfig.System.buttonPrompts = activeCrimsonConfig.System.buttonPrompts;
					}
				}
				if (OptionHelpHovered()) {
					OptionTooltip("Swaps the controller button prompts shown in the game's menus/tutorials.\n"
						"Auto follows the last used device.");
				}
				ImGui::PopItemWidth();
			}


			ImGui::EndTable();
		}
	}


	ImGui::Text("");

	{
		auto& queuedSystem  = queuedCrimsonConfig.System;
		auto& defaultSystem = defaultCrimsonConfig.System;

		const int32 liveMode  = queuedSystem.Mode();
		const bool borderless = (liveMode == DISPLAYMODE::BORDERLESS_FULLSCREEN);

		static const char* resolutionTooltip =
			"These settings differ from DMC HD Collection's own resolution options.";

		ImGui::PushItemWidth(itemWidth * 1.3f);

		auto& monitorNames = CrimsonResolution::MonitorNames();
		queuedSystem.monitorIndex = std::clamp<int32>(queuedSystem.monitorIndex, 0, static_cast<int32>(monitorNames.size()) - 1);

		if (UI::ComboVectorString("Monitor", monitorNames, queuedSystem.monitorIndex)) {
			ApplyDisplayChange();
		}

		auto& gpuNames = CrimsonResolution::GpuNames();
		std::string gpuName = queuedSystem.gpu.empty() ? gpuNames[0] : queuedSystem.gpu;
		if (UI::ComboVectorString("GPU", gpuNames, gpuName)) {
			queuedSystem.gpu = (gpuName == gpuNames[0]) ? "" : gpuName;
		}
		if (!queuedSystem.gpu.empty() && !CrimsonResolution::GpuDrivesMonitor(queuedSystem.gpu, queuedSystem.monitorIndex)) {
			ImGui::TextColored(CrimsonUtil::HexToImVec4(0x1DD6FFFF), "The selected monitor isn't plugged into this GPU, the OS has to copy every frame over to the one it is,\n"
				"which costs performance.");
		}

		const bool displayModeChanged = UI::Combo("Display Mode", Graphics_windowModeNames, queuedSystem.windowMode);
		OptionHelpRecordHover("Display Mode");
		if (displayModeChanged) {
			ApplyDisplayChange();
		}
		if (OptionHelpHovered()) {
			OptionTooltip("Fullscreen: a borderless fullscreen window at the monitor's resolution. Uses DXGI Flip Model, which improves\n"
				"alt-tab, latency and adds HDR and VRR/GSync support. This is the recommended choice.\n"
				"Windowed: a window at the selected resolution. Also uses DXGI Flip Model.\n"
				"Alt + Enter switches between Fullscreen and Windowed.\n\n%s", resolutionTooltip);
		}

		// Legacy Fullscreen is the game's original exclusive fullscreen, an alternative to Fullscreen.
		GUI_PushDisable(queuedSystem.windowMode == WINDOWMODE::WINDOWED);

		if (GUI_Checkbox("Legacy Fullscreen", queuedSystem.legacyFullscreen)) {
			ApplyDisplayChange();
		}
		if (OptionHelpHovered()) {
			OptionTooltip("Uses the game's original exclusive fullscreen mode instead of DXGI Flip Model, with the selected resolution.\n"
				"Internal Resolution is not available. Anything that can't be applied waits for a game restart.");
		}

		GUI_PopDisable(queuedSystem.windowMode == WINDOWMODE::WINDOWED);

		ImGui::SameLine();

		GUI_Checkbox2("Anti-Aliasing", activeCrimsonConfig.System.antiAliasing, queuedCrimsonConfig.System.antiAliasing);
		if (OptionHelpHovered()) {
			OptionTooltip("The game's edge anti-aliasing, same as the Antialiasing option in the DMC HD Collection launcher.\n"
				"It's a simple filter that gets blurrier as the resolution goes up, so it's recommended to be off\n"
				"at resolutions above 1080p for a higher quality image.\n"
				"Applies right away and replaces the launcher's setting.");
		}
		// Fullscreen always uses the monitor's own resolution.
		GUI_PushDisable(borderless);

		if (borderless) {
			static std::vector<std::string> monitorResolutionName(1);
			static int32 monitorResolutionIndex = 0;
			monitorResolutionName[0] = CrimsonResolution::MonitorResolutionName(queuedSystem.monitorIndex);
			UI::ComboVectorString("Resolution", monitorResolutionName, monitorResolutionIndex);
		} else {
			auto& resolutionNames = CrimsonResolution::ResolutionNames(queuedSystem.monitorIndex);
			int32 resolutionIndex = CrimsonResolution::ResolutionIndex(queuedSystem.monitorIndex, queuedSystem.resolutionWidth, queuedSystem.resolutionHeight);

			// Keep the setting on an entry of the list, for example after changing monitor.
			int32 listWidth  = 0;
			int32 listHeight = 0;
			CrimsonResolution::ResolutionFromIndex(queuedSystem.monitorIndex, resolutionIndex, listWidth, listHeight);

			if (listWidth != queuedSystem.resolutionWidth || listHeight != queuedSystem.resolutionHeight) {
				queuedSystem.resolutionWidth  = listWidth;
				queuedSystem.resolutionHeight = listHeight;
				ApplyDisplayChange();
			}
			if (UI::ComboVectorString("Resolution", resolutionNames, resolutionIndex)) {
				CrimsonResolution::ResolutionFromIndex(queuedSystem.monitorIndex, resolutionIndex, queuedSystem.resolutionWidth, queuedSystem.resolutionHeight);
				ApplyDisplayChange();
			}
		}

		GUI_PopDisable(borderless);

		ImGui::PopItemWidth();

		ImGui::Text("");

		// Legacy Fullscreen renders at the display mode's resolution.
		const bool legacySession = (liveMode == DISPLAYMODE::EXCLUSIVE_FULLSCREEN);
		GUI_PushDisable(legacySession);

		ImGui::PushItemWidth(itemWidth * 0.9f);

		if (GUI_InputDefault<int32>("Internal Resolution %", queuedSystem.internalResolutionPercent,
			defaultSystem.internalResolutionPercent, 5, "%d", ImGuiInputTextFlags_EnterReturnsTrue)) {
			queuedSystem.internalResolutionPercent = std::clamp<int32>(queuedSystem.internalResolutionPercent, 25, 400);
			ApplyDisplayChange();
		}
		if (OptionHelpHovered()) {
			OptionTooltip("Resolution the game renders at, as a percentage of the resolution above.\n"
				"Lower values boost performance, higher values supersample for a sharper image.\n"
				"The image is stretched to fit the window. Not available in Legacy Fullscreen.");
		}

		ImGui::PopItemWidth();

		static constexpr int32 percentPresets[] = {50, 75, 100, 150, 200};

		for (size_t index = 0; index < countof(percentPresets); index++) {
			if (index > 0) {
				ImGui::SameLine();
			}
			char label[16];
			snprintf(label, sizeof(label), "%d%%", percentPresets[index]);
			if (GUI_Button(label)) {
				queuedSystem.internalResolutionPercent = percentPresets[index];
				ApplyDisplayChange();
			}
		}

		GUI_PopDisable(legacySession);

		if (DisplayChangePending()) {
			ImGui::TextColored(CrimsonUtil::HexToImVec4(0x1DD6FFFF), "Requires Game Restart.");
		}
	}


	ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);


	ImGui::Text("MISC");

	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);

    ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("MiscOptionsTable", 2)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth);
			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.8f);
			if (GUI_Checkbox2("Skip Intro", activeConfig.skipIntro, queuedConfig.skipIntro)) {
				ToggleSkipIntro(activeConfig.skipIntro);
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Skip Cutscenes", activeConfig.skipCutscenes, queuedConfig.skipCutscenes)) {
				ToggleSkipCutscenes(activeConfig.skipCutscenes);
			}

			ImGui::TableNextColumn();

			bool* turboSetting = reinterpret_cast<bool*>(appBaseAddr + 0xD6CEA9);

			GUI_Checkbox("Turbo Mode", *turboSetting);

			// Enable File Mods will be a json file only option for now, don't see much need for it in the GUI. - Mia
// 			ImGui::TableNextRow(0, rowWidth);
// 			ImGui::TableNextColumn();
// 
//             GUI_Checkbox2("Enable File Mods", activeConfig.enableFileMods, queuedConfig.enableFileMods);
//             ImGui::SameLine();
// 			TooltipHelper("WARNING: Necessary for any and all file mods you may have, \n"
// 				"disabling this will disable any file replacement mod, including custom HUDs and Models.");

			ImGui::EndTable();
		}

		ImGui::Text("");

		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);


		ImGui::Text("BLENDING EFFECTS");

		ImGui::PopFont();

		UI::SeparatorEx(defaultFontSize * 23.35f);

		ImGui::Text("");

		{
			const float columnWidth = 0.5f * queuedConfig.globalScale;
			const float rowWidth = 40.0f * queuedConfig.globalScale;

			if (ImGui::BeginTable("BlendingEffectsOptionsTable", 2)) {

				ImGui::TableSetupColumn("b1", 0, columnWidth);
				ImGui::TableNextColumn();

				GUI_PushDisable(activeCrimsonConfig.System.BlendingEffects.disableAll);

				GUI_Checkbox2("Ghosting Trail", activeCrimsonConfig.System.BlendingEffects.ghosting,
					queuedCrimsonConfig.System.BlendingEffects.ghosting);
				if (OptionHelpHovered()) {
					OptionTooltip("PS2-like Ghosting Blur present in some scenes, making the game feel kind of ethereal in movement.\n"
						"The motion trail part of Ghosting, previous frames blended over the current one.\n"
						"This toggle won't apply to screen transitions or cutscenes.\n"
						"Turning it off keeps only the room's color tint.\n"
						"WARNING: Keeping this disabled is recommended for a smoother, lag-free gameplay feel. -Berthrage.");
				}

				ImGui::TableNextColumn();

				GUI_Checkbox2("Color Filter", activeCrimsonConfig.System.BlendingEffects.colorFilter,
					queuedCrimsonConfig.System.BlendingEffects.colorFilter);
				if (OptionHelpHovered()) {
					OptionTooltip("Color filter applied in some scenes.\n"
						"This toggle won't apply to screen transitions or cutscenes.");
				}

				ImGui::TableNextColumn();

				GUI_Checkbox2("Bloom", activeCrimsonConfig.System.BlendingEffects.bloom,
					queuedCrimsonConfig.System.BlendingEffects.bloom);
				if (OptionHelpHovered()) {
					OptionTooltip("This toggle won't apply to screen transitions or cutscenes.");
				}

				ImGui::TableNextColumn();

				GUI_Checkbox2("Fog / Mist", activeCrimsonConfig.System.BlendingEffects.fogMist,
					queuedCrimsonConfig.System.BlendingEffects.fogMist);
				if (OptionHelpHovered()) {
					OptionTooltip("Fog and mist present in some scenes.\nThis toggle won't apply to screen transitions or cutscenes.");
				}

				ImGui::TableNextColumn();

				GUI_Checkbox2("Warping", activeCrimsonConfig.System.BlendingEffects.warp,
					queuedCrimsonConfig.System.BlendingEffects.warp);
				if (OptionHelpHovered()) {
					OptionTooltip("This toggle won't apply to screen transitions or cutscenes.");
				}

				ImGui::TableNextColumn();

				GUI_Checkbox2("Tint", activeCrimsonConfig.System.BlendingEffects.ghostingTint,
					queuedCrimsonConfig.System.BlendingEffects.ghostingTint);
				if (OptionHelpHovered()) {
					OptionTooltip("Color tint some rooms add through Ghosting.\n"
						"Turning it off keeps the trail neutral.");
				}

				ImGui::TableNextColumn();

				GUI_Checkbox2("Depth of Field", activeCrimsonConfig.System.BlendingEffects.depthOfField,
					queuedCrimsonConfig.System.BlendingEffects.depthOfField);
				if (OptionHelpHovered()) {
					OptionTooltip("Blurs the far background in scenes that use it.\n"
						"This toggle won't apply to screen transitions or cutscenes.");
				}

				ImGui::TableNextColumn();

				GUI_PopDisable(activeCrimsonConfig.System.BlendingEffects.disableAll);

				GUI_Checkbox2("Disable All Blending Effects", activeCrimsonConfig.System.BlendingEffects.disableAll,
					queuedCrimsonConfig.System.BlendingEffects.disableAll);
				ImGui::SameLine();
				if (OptionHelpHovered()) {
					OptionTooltip("Disables all post processing effects. Can be useful to gain some slight performance."
						"\nThis toggle won't apply to screen transitions or cutscenes. Doesn't need room reload to apply.");
				}

				ImGui::EndTable();
			}
		}

		
	}

	

	ImGui::PopFont();
	ImGui::PopStyleColor();
    
}

#pragma endregion

#pragma region TeleporterTool

void TeleporterToolSection() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
	float smallerComboMult = 0.8f;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	GUI_TitleCheckbox2("TELEPORTER TOOL", activeCrimsonGameplay.Cheats.General.teleporterTool,
		queuedCrimsonGameplay.Cheats.General.teleporterTool, false);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.teleporterTool);

	if (!InGame()) {
		ImGui::Text("Invalid pointer. Needs to be in-game.");
		ImGui::PopStyleColor();
		GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.teleporterTool);
		ImGui::PopFont();
		return;
	}

	auto pool_11962 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_11962 || !pool_11962[8]) {
		ImGui::PopStyleColor();
		ImGui::PopFont();
		GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.teleporterTool);
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_11962[8]);

	auto pool_12013 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_12013 || !pool_12013[12]) {
		ImGui::PopStyleColor();
		ImGui::PopFont();
		GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.teleporterTool);
		return;
	}
	auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_12013[12]);

	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowHeight = 40.0f * queuedConfig.globalScale;

	if (ImGui::BeginTable("TeleporterTable", 2)) {
		ImGui::TableSetupColumn("c1", 0, columnWidth * 2.0f);
		ImGui::TableSetupColumn("c2", 0, columnWidth * 2.0f);

		ImGui::TableNextRow(0, rowHeight * 0.75f);
		ImGui::TableNextColumn();

		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("CURRENT ROOM");
		ImGui::PopFont();

		ImGui::TableNextColumn();
		
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		ImGui::Text("NEXT ROOM");
		ImGui::PopFont();

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();

		ImGui::PushItemWidth(itemWidth * smallerComboMult);
		GUI_Input<uint32>("", eventData.room, 0, "%u", ImGuiInputTextFlags_ReadOnly);
		ImGui::SameLine();
		size_t roomIndex = -1;
		for (size_t i = 0; i < ROOMS_COUNT; i++) {
			if (roomsMap[i] == eventData.room) {
				roomIndex = i;
				break;
			}
		}
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
		if (roomIndex != -1) {
			const char* currentRoomName = roomNames[roomIndex];
			ImGui::Text("%s", currentRoomName);
		} else {
			ImGui::Text("Unknown Room (%d)", eventData.room);
		}
		ImGui::PopFont();
		
		GUI_Input<uint32>("Position", eventData.position, 0, "%u", ImGuiInputTextFlags_ReadOnly);
		ImGui::PopItemWidth();

		ImGui::TableNextColumn();

		ImGui::PushItemWidth(itemWidth * 0.6f);
		bool updatedRoom = GUI_Input<uint16>("", nextEventData.room, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::PopItemWidth();
		ImGui::SameLine();

		ImGui::PushItemWidth(itemWidth * 1.3f);
		updatedRoom = UI::ComboMapValue("", roomNames, roomsMap, nextEventData.room, 0);
		ImGui::PopItemWidth();

		ImGui::SameLine();
		ImGui::Text("Room");

		ImGui::PushItemWidth(itemWidth * 1.1f);
		bool updatedPos = GUI_Input<uint16>("Position", nextEventData.position, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::PopItemWidth();

		if (GUI_Button("TELEPORT", ImVec2(150.0f * scaleFactorY, 50.0f * scaleFactorY))) {
			eventData.event = EVENT::TELEPORT;
		}

		if (GUI_Button("Use Current Location")) {
			nextEventData.room = static_cast<uint16>(eventData.room);
			nextEventData.position = static_cast<uint16>(eventData.position);
		}
		ImGui::SameLine();
		if (GUI_Button("Clear")) {
			nextEventData.position = nextEventData.room = 0;
		}

		ImGui::EndTable();
	}

	GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.teleporterTool);
	ImGui::PopStyleColor();
	ImGui::PopFont();
}

#pragma endregion

#pragma region Training

void TrainingSection() {
	auto defaultFontSize = UI::g_UIContext.DefaultFontSize;

	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	GUI_Title("TRAINING CHEATS");
	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::PushItemWidth(itemWidth);

	float smallerComboMult = 0.7f;

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;

		if (ImGui::BeginTable("TrainingCheatsOptionsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Disable All Damage", activeCrimsonGameplay.Cheats.Training.infiniteHP, queuedCrimsonGameplay.Cheats.Training.infiniteHP)) {
				ToggleInfiniteHitPoints(activeCrimsonGameplay.Cheats.Training.infiniteHP);
			}

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Infinite Devil Trigger", activeCrimsonGameplay.Cheats.Training.infiniteDT, queuedCrimsonGameplay.Cheats.Training.infiniteDT)) {
				ToggleInfiniteMagicPoints(activeCrimsonGameplay.Cheats.Training.infiniteDT);
				//This might cause vanilla to crash I don't care though sucks to suck
				if (activeCrimsonGameplay.Cheats.Training.infiniteDT && InGame() && activeConfig.Actor.enable) {
					ForEachSpawnedPlayerActor([&](PlayerActorData& playerActor, NewActorData&, uint8 playerIndex, uint8 characterIndex,
						uint8 entityIndex) {
							playerActor.magicPoints = playerActor.maxMagicPoints;
						});
				}
				if (activeCrimsonGameplay.Cheats.Training.infiniteDT && InGame() && !activeConfig.Actor.enable) {
					PlayerActorData* actorData = GetVanillaPlayerActor();
					actorData->magicPoints = actorData->maxMagicPoints;
				}
			}

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Disable Regular Enemy Attacks", activeCrimsonGameplay.Cheats.Training.disableRegularEnemyAttacks, queuedCrimsonGameplay.Cheats.Training.disableRegularEnemyAttacks)) {
				CrimsonPatches::DisableRegularEnemyAttacks(activeCrimsonGameplay.Cheats.Training.disableRegularEnemyAttacks);
			}
			ImGui::SameLine();
			GUI_WIPButton();
			TooltipHelper("Does not work for all regular enemies.");

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Disable Timer", activeCrimsonGameplay.Cheats.Training.disableTimers, queuedCrimsonGameplay.Cheats.Training.disableTimers)) {
				ToggleDisableTimer(activeCrimsonGameplay.Cheats.Training.disableTimers);
			}
			
			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Disable Soul Eater Invisibility", activeCrimsonGameplay.Cheats.Training.disableSoulEaterInvis, queuedCrimsonGameplay.Cheats.Training.disableSoulEaterInvis)) {
				CrimsonPatches::ToggleDisableSoulEaterInvis(activeCrimsonGameplay.Cheats.Training.disableSoulEaterInvis);
			}

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Increased Enemy Juggle Time", activeCrimsonGameplay.Cheats.Training.increasedEnemyJuggleTime, queuedCrimsonGameplay.Cheats.Training.increasedEnemyJuggleTime)) {
				CrimsonPatches::ToggleIncreasedEnemyJuggleTime(activeCrimsonGameplay.Cheats.Training.increasedEnemyJuggleTime);
			}
			TooltipHelper("Enemies stay in the air longer when juggled, air stagger is increased by 17%. Changes from the game mode preset are marked IJT on the Red Orb HUD and Mission Results.");
			
			if (activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters) {
				ImGui::TableNextColumn();

				GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters);
				if (GUI_Checkbox2("Infinite B. Lady Bullets", activeCrimsonGameplay.Cheats.Training.infiniteBossLadyBullets, 
					queuedCrimsonGameplay.Cheats.Training.infiniteBossLadyBullets)) {
					ToggleInfiniteBullets(activeCrimsonGameplay.Cheats.Training.infiniteBossLadyBullets);
				}
				GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters);
				TooltipHelper("For Boss Lady (Legacy DDMK Character).");
			}
			

			ImGui::EndTable();
		}
	}

	ImGui::PopItemWidth();
	ImGui::PopStyleColor();
	ImGui::PopFont();

	ImGui::Text("");
    
}

#pragma endregion

#pragma region Training

void SoundSection(size_t defaultFontSize) {
	const char* changeGunSoundNames[] = { "DMC3 Default", "DMC4/5" };
	const char* changeDevilArmSoundNames[] = { "DMC3 Default", "DMC4/5" };

	const char* styleSwitchNewNames[] = { "DMC3 Switch", "Crimson" };

	float smallerComboMult = 0.7f;

	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);

	ImGui::Text("CRIMSON SFX OPTIONS");

	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::PushItemWidth(itemWidth);
	ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("WeaponwheelSFXTable", 3)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth * 0.5f);
			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("WEAPON WHEEL SFX");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			UI::Combo2<uint8>("Change Gun", changeGunSoundNames, activeCrimsonConfig.SFX.changeGunSound, queuedCrimsonConfig.SFX.changeGunSound);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			UI::Combo2<uint8>("Change Devil Arm", changeDevilArmSoundNames, activeCrimsonConfig.SFX.changeDevilArmSound, queuedCrimsonConfig.SFX.changeDevilArmSound);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("Volume", activeCrimsonConfig.SFX.changeWeaponEffectVolume, queuedCrimsonConfig.SFX.changeWeaponEffectVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("STYLE SWITCH SFX");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			UI::Combo2<uint8>("Style Change Effect", styleSwitchNewNames, activeCrimsonConfig.SFX.styleChangeNew, queuedCrimsonConfig.SFX.styleChangeNew);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("Effect Volume", activeCrimsonConfig.SFX.styleChangeVolume, queuedCrimsonConfig.SFX.styleChangeVolume, 0, 100);
			ImGui::PopItemWidth();
			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("Snap Volume", activeCrimsonConfig.SFX.styleChangeSnapVolume, queuedCrimsonConfig.SFX.styleChangeSnapVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("VO Volume", activeCrimsonConfig.SFX.styleChangeVoiceOverVolume, queuedCrimsonConfig.SFX.styleChangeVoiceOverVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("STYLE RANK ANNOUNCER");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("Volume", activeCrimsonConfig.SFX.announcerVolume, queuedCrimsonConfig.SFX.announcerVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_InputDefault2<uint32>("Cooldown", activeCrimsonConfig.SFX.styleRankAnnouncerCooldownSec, queuedCrimsonConfig.SFX.styleRankAnnouncerCooldownSec, defaultCrimsonConfig.SFX.styleRankAnnouncerCooldownSec, 1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			TooltipHelper("Duration until the Announcer can repeat the same line.\n\n(in Seconds)");
			ImGui::PopItemWidth();

			GUI_Checkbox2("Only Reset Cooldown When Hit", activeCrimsonConfig.SFX.onlyResetAnnouncerWhenHit, queuedCrimsonConfig.SFX.onlyResetAnnouncerWhenHit);
			TooltipHelper("Mimics DMC5 Behavior: Announcer is only truly reset when it's off cooldown AND you got hit by an enemy");

			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::Text("");
			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("DEVIL TRIGGER SFX");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("In L1 Volume", activeCrimsonConfig.SFX.dTInL1Volume, queuedCrimsonConfig.SFX.dTInL1Volume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("In L2 Volume", activeCrimsonConfig.SFX.dTInL2Volume, queuedCrimsonConfig.SFX.dTInL2Volume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("Out Volume", activeCrimsonConfig.SFX.dTOutVolume, queuedCrimsonConfig.SFX.dTOutVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("DT Ready Volume", activeCrimsonConfig.SFX.dTReadyVolume, queuedCrimsonConfig.SFX.dTReadyVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::Text("");

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("DOPPELGANGER SFX");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("In Volume", activeCrimsonConfig.SFX.doppelInVolume, queuedCrimsonConfig.SFX.doppelInVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("Out Volume", activeCrimsonConfig.SFX.doppelOutVolume, queuedCrimsonConfig.SFX.doppelOutVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::Text("");

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("QUICKSILVER SFX");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Slider2<uint8>("In Volume", activeCrimsonConfig.SFX.quickInVolume, queuedCrimsonConfig.SFX.quickInVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth* smallerComboMult);
			GUI_Slider2<uint8>("Out Volume", activeCrimsonConfig.SFX.quickOutVolume, queuedCrimsonConfig.SFX.quickOutVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::Text("");

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("DELAYED COMBO SFX");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth* smallerComboMult);
			UI::ComboMapValue2("SFX Type",
				delayedComboSFXNames,
				delayedComboSFXMap,
				activeCrimsonConfig.SFX.delayedComboEffectType,
				queuedCrimsonConfig.SFX.delayedComboEffectType);

			GUI_Slider2<uint8>("Volume", activeCrimsonConfig.SFX.delayedComboIndicatorVolume, queuedCrimsonConfig.SFX.delayedComboIndicatorVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();
			ImGui::Text("");

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("ROYALGUARD SFX");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth* smallerComboMult);
			GUI_Slider2<uint8>("Royal Block Volume", activeCrimsonConfig.SFX.royalBlockVolume, queuedCrimsonConfig.SFX.royalBlockVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth* smallerComboMult);
			GUI_Slider2<uint8>("Normal Block Volume", activeCrimsonConfig.SFX.normalBlockVolume, queuedCrimsonConfig.SFX.normalBlockVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();
			ImGui::Text("");

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("DT EXPLOSION SFX");
			ImGui::PopFont();

			ImGui::PushItemWidth(itemWidth* smallerComboMult);
			GUI_Slider2<uint8>("Start/Loop Volume", activeCrimsonConfig.SFX.dTEStartLoopVolume, queuedCrimsonConfig.SFX.dTEStartLoopVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth* smallerComboMult);
			GUI_Slider2<uint8>("Finish Volume", activeCrimsonConfig.SFX.dTEFinishVolume, queuedCrimsonConfig.SFX.dTEFinishVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::PushItemWidth(itemWidth* smallerComboMult);
			GUI_Slider2<uint8>("Release Volume", activeCrimsonConfig.SFX.dTEReleaseVolume, queuedCrimsonConfig.SFX.dTEReleaseVolume, 0, 100);
			ImGui::PopItemWidth();

			ImGui::EndTable();
		}
	}

	ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);

	ImGui::Text("IN-GAME SOUND VOLUMES");

	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("InGameVolumesTable", 3)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth * 0.1f);

			for (int channelIndex = 0; channelIndex < CHANNEL::MAX; channelIndex++) {
				if (channelIndex % 3 == 0) {
					ImGui::TableNextRow(0, rowWidth * 0.1f);
				}

				ImGui::TableNextColumn();

				ImGui::PushItemWidth(itemWidth* smallerComboMult);
				if (GUI_Slider2<uint8>(Sound_channelNames[channelIndex],
					activeCrimsonConfig.Sound.channelVolumes[channelIndex], queuedCrimsonConfig.Sound.channelVolumes[channelIndex], 0, 100)) {
					SetVolume(channelIndex, activeCrimsonConfig.Sound.channelVolumes[channelIndex] / 100.0f);
				}

				ImGui::PopItemWidth();
			}

			ImGui::EndTable();
		}
	}

	GUI_Checkbox2("Ignore Enemy Data", activeConfig.soundIgnoreEnemyData, queuedConfig.soundIgnoreEnemyData);
	TooltipHelper("Do not look at enemy data when updating the global indices.\nMost, if not all enemies will lose their sound effects if enabled.\nIntended as a workaround for playable bosses when the sound effect\ninterferences from other enemies get too annoying. - serpentiem");

	GUI_Checkbox2("Override Mission Start Song", activeCrimsonConfig.Sound.overrideMissionStartSong, queuedCrimsonConfig.Sound.overrideMissionStartSong);
	ImGui::SameLine();
	GUI_CCSRequirementButton();
	TooltipHelper("Override the Mission Start song with the Divinity Statue song while in the Customize menu.");

	GUI_Checkbox2("Crimson Mode Changes Music", activeCrimsonConfig.Sound.crimsonModeChangesMusic, queuedCrimsonConfig.Sound.crimsonModeChangesMusic);
	if (OptionHelpHovered()) {
		OptionTooltip("Only changes Mission Results screen music.");
	}
	ImGui::SameLine();
	GUI_CCSRequirementButton();

	ImGui::Text("");

	ImGui::PopFont();
	ImGui::PopStyleColor();
}

const char* dergilNames[] = {
	"Default",
	"Force Off",
	"Force On",
};

void VisualSection(size_t defaultFontSize) {

    float smallerComboMult = 0.7f;

	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);


	ImGui::Text("VFX COLORS");

	ImGui::PopFont();

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	UI::SeparatorEx(defaultFontSize * 23.35f);

	
	ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
    GUI_Checkbox2("STYLE SWITCH FLUX", activeCrimsonConfig.StyleSwitchFX.Flux.enable, queuedCrimsonConfig.StyleSwitchFX.Flux.enable);
	ImGui::PopFont();

	ImGui::SameLine();
	ImGui::PushItemWidth(itemWidth);
	UI::ComboMapValue2("Type", styleSwitchTypeNames, styleSwitchTypeMap,
		activeCrimsonConfig.StyleSwitchFX.Flux.type, queuedCrimsonConfig.StyleSwitchFX.Flux.type);
	ImGui::PopItemWidth();

	for (int style = 0; style < 7; style++) {
	
		if (style > 0) {
			ImGui::SameLine();
		}
		GUI_Color2("", activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[style], queuedCrimsonConfig.StyleSwitchFX.Flux.fluxColor[style]);
		ImGui::SameLine();
		ImGui::Text(styleNamesFlux[style]);
	}

	if (activeCrimsonConfig.StyleSwitchFX.Flux.type == STYLESWITCHVFXTYPE::CRIMSON) {
		ImGui::SameLine();
		GUI_Checkbox2("Custom Swoosh Colors", activeCrimsonConfig.StyleSwitchFX.Flux.customSwooshColors,
			queuedCrimsonConfig.StyleSwitchFX.Flux.customSwooshColors);

		if (activeCrimsonConfig.StyleSwitchFX.Flux.customSwooshColors) {
			for (int style = 0; style < 7; style++) {

				if (style > 0) {
					ImGui::SameLine();
				}
				GUI_Color2("", activeCrimsonConfig.StyleSwitchFX.Flux.fluxSwooshColor[style], queuedCrimsonConfig.StyleSwitchFX.Flux.fluxSwooshColor[style]);
				ImGui::SameLine();
				ImGui::Text(styleNamesFlux[style]);
			}
		}
	}

	if (GUI_Button("Default Colors")) {
		CopyMemory(&queuedCrimsonConfig.StyleSwitchFX.Flux.fluxColor, &colorPresets.StyleSwitchFlux.defaultColors, sizeof(queuedCrimsonConfig.StyleSwitchFX.Flux.fluxColor));
		CopyMemory(&activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor, &colorPresets.StyleSwitchFlux.defaultColors, sizeof(activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor));
	}

	ImGui::SameLine();
	if (GUI_Button("DMC3 Switch")) {
		CopyMemory(&queuedCrimsonConfig.StyleSwitchFX.Flux.fluxColor, &colorPresets.StyleSwitchFlux.dMC3Switch, sizeof(queuedCrimsonConfig.StyleSwitchFX.Flux.fluxColor));
		CopyMemory(&activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor, &colorPresets.StyleSwitchFlux.dMC3Switch, sizeof(activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor));
	}

    ImGui::SameLine();
	if (GUI_Button("All Red")) {
		CopyMemory(&queuedCrimsonConfig.StyleSwitchFX.Flux.fluxColor, &colorPresets.StyleSwitchFlux.allRed, sizeof(queuedCrimsonConfig.StyleSwitchFX.Flux.fluxColor));
		CopyMemory(&activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor, &colorPresets.StyleSwitchFlux.allRed, sizeof(activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor));
	}

	
	ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
	GUI_Checkbox2("STYLE SWITCH OVERLAY", activeCrimsonConfig.StyleSwitchFX.Overlay.enable, queuedCrimsonConfig.StyleSwitchFX.Overlay.enable);
	ImGui::PopFont();

	// Fine tuning lives in the config file for release builds.
	if constexpr (debug) {
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("StyleSwitchOverlayPropertiesTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 0.5f);
			ImGui::TableNextRow(0, rowWidth * 0.1f);

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_InputDefault2<float>("Intensity", activeCrimsonConfig.StyleSwitchFX.Overlay.intensity, queuedCrimsonConfig.StyleSwitchFX.Overlay.intensity,
				defaultCrimsonConfig.StyleSwitchFX.Overlay.intensity, 0.05f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_InputDefault2<float>("Attack (s)", activeCrimsonConfig.StyleSwitchFX.Overlay.attackSeconds, queuedCrimsonConfig.StyleSwitchFX.Overlay.attackSeconds,
				defaultCrimsonConfig.StyleSwitchFX.Overlay.attackSeconds, 0.01f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_InputDefault2<float>("Fade (s)", activeCrimsonConfig.StyleSwitchFX.Overlay.releaseSeconds, queuedCrimsonConfig.StyleSwitchFX.Overlay.releaseSeconds,
				defaultCrimsonConfig.StyleSwitchFX.Overlay.releaseSeconds, 0.05f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			ImGui::EndTable();
		}
	}

	ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
    GUI_Checkbox2("STYLE SWITCH TEXT", activeCrimsonConfig.StyleSwitchFX.Text.textEnabled, queuedCrimsonConfig.StyleSwitchFX.Text.textEnabled);
	ImGui::PopFont();

	{
		const char* interruptNames[2] = { "No", "Yes" };
		constexpr bool interruptMap[2] = { false, true };
		ImGui::PushItemWidth(itemWidth * 0.45f);
		UI::ComboMapValue2("Interrupt Previous Text", interruptNames, interruptMap,
			activeCrimsonConfig.StyleSwitchFX.Text.interruptPreviousText,
			queuedCrimsonConfig.StyleSwitchFX.Text.interruptPreviousText);
		OptionHelpRecordHover("Interrupt Previous Text");
		ImGui::PopItemWidth();
		TooltipHelper("No: style texts overlap until each fades out.\nYes: a style switch replaces the previous text.");
	}

	{
		const char* orientationNames[2] = { "Camera", "Character" };
		constexpr bool orientationMap[2] = { false, true };
		ImGui::PushItemWidth(itemWidth * 0.45f);
		UI::ComboMapValue2("Text Orientation", orientationNames, orientationMap,
			activeCrimsonConfig.StyleSwitchFX.Text.followCharacterRotation,
			queuedCrimsonConfig.StyleSwitchFX.Text.followCharacterRotation);
		OptionHelpRecordHover("Text Orientation");
		ImGui::PopItemWidth();
		TooltipHelper("Camera: Sword always on screen right, Gun on the left etc, whatever angle you see Dante from.\nCharacter: sides follow Dante's facing, so they swap when he turns around.");
	}

	for (int style = 0; style < 9; style++) {
		if (style > 0) {
			ImGui::SameLine();
		}
		GUI_Color2("", activeCrimsonConfig.StyleSwitchFX.Text.color[style], queuedCrimsonConfig.StyleSwitchFX.Text.color[style]);
		ImGui::SameLine();
		ImGui::Text(styleNamesFX[style]);
	}

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;


		if (ImGui::BeginTable("StyleSwitchTextPropertiesTable", 2)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 0.5f);
			ImGui::TableNextRow(0, rowWidth * 0.1f);

            ImGui::TableNextColumn();
			
			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_InputDefault2<float>("Alpha", activeCrimsonConfig.StyleSwitchFX.Text.maxAlpha, queuedCrimsonConfig.StyleSwitchFX.Text.maxAlpha,
				defaultCrimsonConfig.StyleSwitchFX.Text.maxAlpha, 0.1f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

            ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_InputDefault2<float>("Size", activeCrimsonConfig.StyleSwitchFX.Text.size, queuedCrimsonConfig.StyleSwitchFX.Text.size,
				defaultCrimsonConfig.StyleSwitchFX.Text.size, 0.1f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			ImGui::EndTable();
		}
	}
	

	if (GUI_Button("Midnight")) {
		CopyMemory(&queuedCrimsonConfig.StyleSwitchFX.Text.color, &colorPresets.StyleSwitchText.midnight, sizeof(queuedCrimsonConfig.StyleSwitchFX.Text.color));
		CopyMemory(&activeCrimsonConfig.StyleSwitchFX.Text.color, &colorPresets.StyleSwitchText.midnight, sizeof(activeCrimsonConfig.StyleSwitchFX.Text.color));
	}

    ImGui::SameLine();
	if (GUI_Button("All White")) {
		CopyMemory(&queuedCrimsonConfig.StyleSwitchFX.Text.color, &colorPresets.StyleSwitchText.allWhite, sizeof(queuedCrimsonConfig.StyleSwitchFX.Text.color));
		CopyMemory(&activeCrimsonConfig.StyleSwitchFX.Text.color, &colorPresets.StyleSwitchText.allWhite, sizeof(activeCrimsonConfig.StyleSwitchFX.Text.color));
	}

    ImGui::SameLine();
	if (GUI_Button("Colorful Clear")) {
		CopyMemory(&queuedCrimsonConfig.StyleSwitchFX.Text.color, &colorPresets.StyleSwitchText.colorfulClear, sizeof(queuedCrimsonConfig.StyleSwitchFX.Text.color));
		CopyMemory(&activeCrimsonConfig.StyleSwitchFX.Text.color, &colorPresets.StyleSwitchText.colorfulClear, sizeof(activeCrimsonConfig.StyleSwitchFX.Text.color));
	}

	ImGui::SameLine();
	if (GUI_Button("Colorful")) {
		CopyMemory(&queuedCrimsonConfig.StyleSwitchFX.Text.color, &colorPresets.StyleSwitchText.colorful, sizeof(queuedCrimsonConfig.StyleSwitchFX.Text.color));
		CopyMemory(&activeCrimsonConfig.StyleSwitchFX.Text.color, &colorPresets.StyleSwitchText.colorful, sizeof(activeCrimsonConfig.StyleSwitchFX.Text.color));
	}

    ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
	ImGui::Text("DEVIL TRIGGER FLUX");
	ImGui::PopFont();

	for (int dt = 0; dt < 5; dt++) {
		if (dt > 0) {
			ImGui::SameLine();
		}
        GUI_Color2("", activeCrimsonConfig.Color.Aura.dante[dt], queuedCrimsonConfig.Color.Aura.dante[dt]);
		ImGui::SameLine();
		ImGui::Text(meleeWeaponNamesDante[dt]);
	}
    ImGui::SameLine();
	GUI_Color2("", activeCrimsonConfig.Color.Aura.sparda, queuedCrimsonConfig.Color.Aura.sparda);
    ImGui::SameLine();
    ImGui::Text("Sparda");

	for (int dt = 0; dt < 3; dt++) {
		if (dt > 0) {
			ImGui::SameLine();
		}
		GUI_Color2("", activeCrimsonConfig.Color.Aura.vergil[dt], queuedCrimsonConfig.Color.Aura.vergil[dt]);
		ImGui::SameLine();
		ImGui::Text(meleeWeaponNamesVergil[dt]);
	}
    ImGui::SameLine();
	GUI_Color2("", activeCrimsonConfig.Color.Aura.neroAngelo, queuedCrimsonConfig.Color.Aura.neroAngelo);
	ImGui::SameLine();
	ImGui::Text("Nelo Angelo");

	ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
	ImGui::Text("AIR HIKE");
	ImGui::PopFont();

	for (int airhike = 0; airhike < 5; airhike++) {
		if (airhike > 0) {
			ImGui::SameLine();
		}
		GUI_Color2("", activeCrimsonConfig.Color.airHike[airhike], queuedCrimsonConfig.Color.airHike[airhike]);
		ImGui::SameLine();
		ImGui::Text(meleeWeaponNamesDante[airhike]);
	}

    ImGui::Text("");

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
	ImGui::Text("OTHER MOVES");
	ImGui::PopFont();

	GUI_Color2("", activeCrimsonConfig.Color.Trickster.skyStar, queuedCrimsonConfig.Color.Trickster.skyStar);
	ImGui::SameLine();
	ImGui::Text("Sky Star");

    ImGui::SameLine();
	GUI_Color2("", activeCrimsonConfig.Color.Royalguard.ultimate, queuedCrimsonConfig.Color.Royalguard.ultimate);
	ImGui::SameLine();
	ImGui::Text("Royalguard Ultimate");

    ImGui::SameLine();
	GUI_Color2("", activeCrimsonConfig.Color.Doppelganger.clone, queuedCrimsonConfig.Color.Doppelganger.clone);
	ImGui::SameLine();
	ImGui::Text("Doppelganger");

    ImGui::SameLine();
	GUI_Color2("", activeCrimsonConfig.Color.Doppelganger.vergilClone, queuedCrimsonConfig.Color.Doppelganger.vergilClone);
	ImGui::SameLine();
	ImGui::Text("Mirage Trigger Doppelganger");


	if (GUI_Button("DMC3 Default")) {
		queuedCrimsonConfig.Color = defaultCrimsonConfig.Color;
		activeCrimsonConfig.Color = defaultCrimsonConfig.Color;
	}

    ImGui::SameLine();
	if (GUI_Button("Crimson Legacy")) {
		CopyMemory(&queuedCrimsonConfig.Color, &colorPresets.ColorCrimson, sizeof(queuedCrimsonConfig.Color));
		CopyMemory(&activeCrimsonConfig.Color, &colorPresets.ColorCrimson, sizeof(activeCrimsonConfig.Color));
	}
    

	ImGui::Text("");

	GUI_Title("CRIMSON VFX OPTIONS");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;


		if (ImGui::BeginTable("MiscVisualOptionsTable", 3)) {

			ImGui::TableSetupColumn("h1", 0, columnWidth * 2.5f);
			ImGui::TableNextRow(0, rowWidth * 0.1f);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Delayed Combo VFX / Vibration", activeCrimsonConfig.VFX.delayedComboVFX, queuedCrimsonConfig.VFX.delayedComboVFX);

			ImGui::SameLine();
			GUI_CCSRequirementButton();
			ImGui::SameLine();
			GUI_Color2("", activeCrimsonConfig.VFX.delayedComboColor, queuedCrimsonConfig.VFX.delayedComboColor);
			ImGui::SameLine();
			if (GUI_Button("D")) {
				CopyMemory(&activeCrimsonConfig.VFX.delayedComboColor, &defaultCrimsonConfig.VFX.delayedComboColor,
					sizeof(activeCrimsonConfig.VFX.delayedComboColor));
				CopyMemory(&queuedCrimsonConfig.VFX.delayedComboColor, &defaultCrimsonConfig.VFX.delayedComboColor,
					sizeof(queuedCrimsonConfig.VFX.delayedComboColor));
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("Royal Block VFX", activeCrimsonConfig.VFX.royalBlockVFX, queuedCrimsonConfig.VFX.royalBlockVFX);

			ImGui::SameLine();
			GUI_CCSRequirementButton();
			ImGui::SameLine();
			GUI_Color2("", activeCrimsonConfig.VFX.royalBlockColor, queuedCrimsonConfig.VFX.royalBlockColor);
			ImGui::SameLine();
			if (GUI_Button("D")) {
				CopyMemory(&activeCrimsonConfig.VFX.royalBlockColor, &defaultCrimsonConfig.VFX.royalBlockColor,
					sizeof(activeCrimsonConfig.VFX.royalBlockColor));
				CopyMemory(&queuedCrimsonConfig.VFX.royalBlockColor, &defaultCrimsonConfig.VFX.royalBlockColor,
					sizeof(queuedCrimsonConfig.VFX.royalBlockColor));
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("DT Explosion VFX", activeCrimsonConfig.VFX.dtExplosionVFX, queuedCrimsonConfig.VFX.dtExplosionVFX);

			ImGui::SameLine();
			GUI_CCSRequirementButton();
			ImGui::SameLine();
			GUI_Color2("", activeCrimsonConfig.VFX.dtExplosionColorDante, queuedCrimsonConfig.VFX.dtExplosionColorDante);
			ImGui::SameLine();
			GUI_Color2("", activeCrimsonConfig.VFX.dtExplosionColorVergil, queuedCrimsonConfig.VFX.dtExplosionColorVergil);
			ImGui::SameLine();
			if (GUI_Button("D")) {
				CopyMemory(&activeCrimsonConfig.VFX.dtExplosionColorDante, &defaultCrimsonConfig.VFX.dtExplosionColorDante,
					sizeof(activeCrimsonConfig.VFX.dtExplosionColorDante));
				CopyMemory(&queuedCrimsonConfig.VFX.dtExplosionColorDante, &defaultCrimsonConfig.VFX.dtExplosionColorDante,
					sizeof(queuedCrimsonConfig.VFX.dtExplosionColorDante));
				
				CopyMemory(&activeCrimsonConfig.VFX.dtExplosionColorVergil, &defaultCrimsonConfig.VFX.dtExplosionColorVergil,
					sizeof(activeCrimsonConfig.VFX.dtExplosionColorVergil));
				CopyMemory(&queuedCrimsonConfig.VFX.dtExplosionColorVergil, &defaultCrimsonConfig.VFX.dtExplosionColorVergil,
					sizeof(queuedCrimsonConfig.VFX.dtExplosionColorVergil));
			}

			ImGui::TableNextColumn();

			GUI_Checkbox2("DT Activation Vibration", activeCrimsonConfig.VFX.dtActivationVibration, queuedCrimsonConfig.VFX.dtActivationVibration);

			ImGui::SameLine();
			GUI_CCSRequirementButton();

			ImGui::PopItemWidth();

			ImGui::EndTable();
		}
	}

	GUI_Checkbox2("Doppelganger Flux", activeCrimsonConfig.VisualStyle.doppelgangerFlux, queuedCrimsonConfig.VisualStyle.doppelgangerFlux);
	if (OptionHelpHovered()) {
		OptionTooltip("%s", "Dante only. Adds sustained lightning to Dante's Doppelganger, using the delay palette shared by Dante and Vergil.\n"
			"Vergil's Mirage Trigger always uses it when active, regardless of this checkbox. VFX Colors are unaffected.\n"
			"Swatch opacity scales the lightning: 100% stock strength, 0% hidden.");
	}

	const char* fluxDelayNames[3] = { "Haste", "Medium", "Full Delay" };
	for (int delay = 0; delay < 3; ++delay) {
		ImGui::SameLine();
		if (GUI_ColorEdit4("", queuedCrimsonConfig.VFX.doppelgangerFluxColors[delay],
				ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaPreview | ImGuiColorEditFlags_AlphaBar)) {
			CopyMemory(&activeCrimsonConfig.VFX.doppelgangerFluxColors[delay],
				&queuedCrimsonConfig.VFX.doppelgangerFluxColors[delay],
				sizeof(activeCrimsonConfig.VFX.doppelgangerFluxColors[delay]));
		}
		ImGui::SameLine();
		ImGui::Text(fluxDelayNames[delay]);
	}

	ImGui::SameLine();
	if (GUI_ResetButton()) {
		CopyMemory(&activeCrimsonConfig.VFX.doppelgangerFluxColors, &defaultCrimsonConfig.VFX.doppelgangerFluxColors,
			sizeof(activeCrimsonConfig.VFX.doppelgangerFluxColors));
		CopyMemory(&queuedCrimsonConfig.VFX.doppelgangerFluxColors, &defaultCrimsonConfig.VFX.doppelgangerFluxColors,
			sizeof(queuedCrimsonConfig.VFX.doppelgangerFluxColors));
	}
	
	ImGui::Text("");


	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);


	ImGui::Text("MISC");

	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);
    

    //GUI_Color2("FluxColorTrick", activeConfig.FluxColor.trick, queuedConfig.FluxColor.trick, defaultConfig.FluxColor.trick);


	ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale;


		if (ImGui::BeginTable("MiscVisualOptionsTable", 3)) {

			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableNextRow(0, rowWidth * 0.1f);

            ImGui::TableNextColumn();

            ImGui::PushItemWidth(itemWidth * smallerComboMult);
            GUI_Checkbox2("Hide Beowulf on Dante", activeConfig.hideBeowulfDante, queuedConfig.hideBeowulfDante);
            ImGui::PopItemWidth();

            ImGui::TableNextColumn();

            ImGui::PushItemWidth(itemWidth * smallerComboMult);
            GUI_Checkbox2("Hide Beowulf on Vergil", activeConfig.hideBeowulfVergil, queuedConfig.hideBeowulfVergil);
            ImGui::PopItemWidth();

            ImGui::TableNextColumn();
		
			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			if (GUI_Checkbox2("No Devil Appearance in DT", activeConfig.noDevilForm, queuedConfig.noDevilForm)) {
				ToggleNoDevilForm(activeConfig.noDevilForm);
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_Checkbox2("Refined Cloth Physics", activeCrimsonConfig.Visual.clothPhysicsEnhancement, queuedCrimsonConfig.Visual.clothPhysicsEnhancement);
			if (OptionHelpHovered()) {
				OptionTooltip("Relaxes cloth physics slightly, giving them smoother and more natural movement,\n"
					"also reduces Dante's coat weight. Can cause more clipping.");
			}
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();

			GUI_Checkbox2("More Taunt Animations", activeCrimsonConfig.Visual.moreTauntsAnimations, queuedCrimsonConfig.Visual.moreTauntsAnimations);
			if (OptionHelpHovered()) {
				OptionTooltip("Brings several taunt animations from other DMC games. Taunts are cycled using Pseudo RNG.");
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();

			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			UI::Combo2("Dante's Amulet", danteAmuletNames, activeCrimsonConfig.Visual.danteAmulet, queuedCrimsonConfig.Visual.danteAmulet);
			OptionHelpRecordHover("Dante's Amulet");
			if (OptionHelpHovered()) {
				OptionTooltip("Keeps the amulet Dante wears with the coatless costume when he wears a coat.\n"
					"\n"
					"'Off' is the Vanilla behavior.\n"
					"'On' (default) shows it on coat costumes up to Mission 7, where the story loses it.\n"
					"'Permanent' shows it on every Dante costume.\n"
					"\n"
					"Applies the next time Dante spawns.");
			}
			ImGui::PopItemWidth();

			ImGui::SameLine();
			GUI_CCSRequirementButton();

            ImGui::TableNextRow(0, rowWidth * 0.1f);
            ImGui::TableNextColumn();
            
			ImGui::PushItemWidth(itemWidth * smallerComboMult);
            UI::Combo2("Dot Shadow", dotShadowNames, activeConfig.dotShadow, queuedConfig.dotShadow);
			ImGui::PopItemWidth();

			ImGui::TableNextColumn();
			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			if (UI::Combo2("Red-Coated Vergil Boss", dergilNames, activeConfig.dergil, queuedConfig.dergil)) {
				ToggleDergil(activeConfig.dergil);
			}
			ImGui::PopItemWidth();

			ImGui::EndTable();
		}
	}


	ImGui::Text("");

	PacAssetsSection(defaultFontSize);

    ImGui::PopFont();
    ImGui::PopStyleColor();	
}

// General gameplay options section
void GeneralGameplayOptions() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;

	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("GENERAL GAMEPLAY OPTIONS");
	ImGui::PopFont();
	UI::SeparatorEx(defaultFontSize * 23.35f);
	ImGui::Text("");

	// General Options Section
	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowHeight = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("GameplayOptionsTable", 3)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b2", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b3", 0, columnWidth * 2.0f);

			// First row
			ImGui::TableNextRow(0, rowHeight * 0.5f);
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Inertia",
				activeCrimsonGameplay.Gameplay.General.inertia,
				queuedCrimsonGameplay.Gameplay.General.inertia,
				activeCrimsonGameplayMask.Gameplay.General.inertia)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Changes how physics behave during almost all aerial moves. Spices up your combos with more aerial momentum variance.\n"
				"Enables Guardflying and Bullet Magnetism.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			//ImGui::TableNextColumn();

			//GUI_PushDisable(!activeConfig.Actor.enable);
			//if (GUI_Checkbox2("Sprint",
			//	activeCrimsonGameplay.Gameplay.General.sprint,
			//	queuedCrimsonGameplay.Gameplay.General.sprint,
			//	activeCrimsonGameplayMask.Gameplay.General.sprint)) {
			//}
			//ImGui::SameLine();
			//GUI_CCSRequirementButton();
			//ImGui::SameLine();
			//TooltipHelper("Sprints out of combat, similar to DMC4 and 5's Speed Ability.");
			//GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Expanded Movelist",
				activeCrimsonGameplay.Gameplay.General.extramoves,
				queuedCrimsonGameplay.Gameplay.General.extramoves,
				activeCrimsonGameplayMask.Gameplay.General.extramoves)) {
			}

			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Enables new moves for dante & vergil that can be purchased from the shop.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();


			if (GUI_Checkbox2("Hold To Shoot Gun",
				activeCrimsonGameplay.Gameplay.General.holdToShoot,
				queuedCrimsonGameplay.Gameplay.General.holdToShoot,
				activeCrimsonGameplayMask.Gameplay.General.holdToShoot)) {
				CrimsonPatches::HoldToAutoFire(activeCrimsonGameplay.Gameplay.General.holdToShoot);
			}

			ImGui::TableNextColumn();

			if (activeCrimsonGameplay.Gameplay.General.holdToCrazyCombo && (activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement != 3 ||
				queuedCrimsonGameplay.Gameplay.General.crazyComboMashRequirement != 3)) {
				activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement = 3;
				queuedCrimsonGameplay.Gameplay.General.crazyComboMashRequirement = 3;
				UpdateCrazyComboLevelMultiplier();
			}

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Hold To Crazy Combo",
				activeCrimsonGameplay.Gameplay.General.holdToCrazyCombo,
				queuedCrimsonGameplay.Gameplay.General.holdToCrazyCombo,
				activeCrimsonGameplayMask.Gameplay.General.holdToCrazyCombo)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(activeCrimsonGameplay.Gameplay.General.holdToCrazyCombo);
			ImGui::PushItemWidth(itemWidth * 0.8f);
			if (GUI_InputDefault2("C. Combo Mash Requirement",
				activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement,
				queuedCrimsonGameplay.Gameplay.General.crazyComboMashRequirement,
				defaultCrimsonGameplay.Gameplay.General.crazyComboMashRequirement)) {
				UpdateCrazyComboLevelMultiplier();
			}
			ImGui::PopItemWidth();
			TooltipHelper("Multiplier for how hard you need to mash to execute Crazy Combos. Less is easier.");
			GUI_PopDisable(activeCrimsonGameplay.Gameplay.General.holdToCrazyCombo);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Freeform Soft Lock",
				activeCrimsonGameplay.Gameplay.General.freeformSoftLock,
				queuedCrimsonGameplay.Gameplay.General.freeformSoftLock,
				activeCrimsonGameplayMask.Gameplay.General.freeformSoftLock)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Bypass Soft Lock On Auto Rotation when outside Lock On. Enables Bufferless Reversals.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			if (!activeCrimsonGameplay.Gameplay.General.freeformSoftLock) {
				activeCrimsonGameplay.Gameplay.General.bufferlessReversals = false;
				queuedCrimsonGameplay.Gameplay.General.bufferlessReversals = false;
			}

			GUI_PushDisable(!activeConfig.Actor.enable || !activeCrimsonGameplay.Gameplay.General.freeformSoftLock);
			if (GUI_Checkbox2("Bufferless Reversals",
				activeCrimsonGameplay.Gameplay.General.bufferlessReversals,
				queuedCrimsonGameplay.Gameplay.General.bufferlessReversals,
				activeCrimsonGameplayMask.Gameplay.General.bufferlessReversals)) {
				activeCrimsonGameplay.Gameplay.General.freeformSoftLock = true;
				queuedCrimsonGameplay.Gameplay.General.freeformSoftLock = true;
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Allows you to do Reversals without buffering a move first.");
			GUI_PopDisable(!activeConfig.Actor.enable || !activeCrimsonGameplay.Gameplay.General.freeformSoftLock);

			
			if (activeCrimsonGameplay.Gameplay.General.bufferlessReversals) {
				ImGui::TableNextColumn();

             ImGui::PushItemWidth(itemWidth * 0.8f);
				GUI_Slider2FloatDefault("Reversal Window",
					activeCrimsonGameplay.Gameplay.General.reversalWindow,
					queuedCrimsonGameplay.Gameplay.General.reversalWindow,
					defaultCrimsonGameplay.Gameplay.General.reversalWindow,
					100.0f, 300.0f, 5.0f, "%.0f");
				TooltipHelper("Time window in milliseconds to perform a Bufferless Reversal.");
				ImGui::PopItemWidth();
			}

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Improved Buffered Reversals",
				activeCrimsonGameplay.Gameplay.General.improvedBufferedReversals,
				queuedCrimsonGameplay.Gameplay.General.improvedBufferedReversals,
				activeCrimsonGameplayMask.Gameplay.General.improvedBufferedReversals)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Increased Turn Speed on Attacks for easier Buffered Reversals.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("DMC4/5 Lock On Direction",
				activeCrimsonGameplay.Gameplay.General.dmc4LockOnDirection,
				queuedCrimsonGameplay.Gameplay.General.dmc4LockOnDirection,
				activeCrimsonGameplayMask.Gameplay.General.dmc4LockOnDirection)) {
				CrimsonDetours::ToggleDMC4LockOnDirection(activeCrimsonGameplay.Gameplay.General.dmc4LockOnDirection);
			}
			TooltipHelper("Directional moves take enemy camera direction instead of player camera direction.");

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Increased Jump Cancel Hitboxes",
				activeCrimsonGameplay.Gameplay.General.increasedJCSpheres,
				queuedCrimsonGameplay.Gameplay.General.increasedJCSpheres,
				activeCrimsonGameplayMask.Gameplay.General.increasedJCSpheres)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Increased hitboxes for easier Jump Cancels.");
			GUI_PopDisable(!activeConfig.Actor.enable);


			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Disable Height Restriction",
				activeCrimsonGameplay.Gameplay.General.disableHeightRestriction,
				queuedCrimsonGameplay.Gameplay.General.disableHeightRestriction,
				activeCrimsonGameplayMask.Gameplay.General.disableHeightRestriction)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Unchecked: Crimson air attacks use Helm Breaker's minimum height, and stock attacks keep their original limits. Checked: these height limits are disabled.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Disable Jump Cancel Restriction",
				activeCrimsonGameplay.Gameplay.General.disableJCRestriction,
				queuedCrimsonGameplay.Gameplay.General.disableJCRestriction,
				activeCrimsonGameplayMask.Gameplay.General.disableJCRestriction)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Disables cooldown for Jump Cancels.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Faster Turn Rate",
				activeCrimsonGameplay.Gameplay.General.fasterTurnRate,
				queuedCrimsonGameplay.Gameplay.General.fasterTurnRate,
				activeCrimsonGameplayMask.Gameplay.General.fasterTurnRate);
			
			TooltipHelper("Increases character turn speed.");

			ImGui::TableNextColumn();
			ImGui::PushItemWidth(itemWidth * 0.7f);
			float defaultWeaponSwitchDelay = queuedConfig.Actor.enable
				? defaultCrimsonGameplay.Gameplay.General.vanillaWeaponSwitchDelay
				: CrimsonConfigGameplay::Gameplay::General::VANILLA_WEAPON_SWITCH_DELAY;
			GUI_InputDefault2("Vanilla Weapon Switch Delay", activeCrimsonGameplay.Gameplay.General.vanillaWeaponSwitchDelay,
				queuedCrimsonGameplay.Gameplay.General.vanillaWeaponSwitchDelay, 
				defaultWeaponSwitchDelay, 1.0f, "%g", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();
			TooltipHelper("Sets the cooldown for Classic Weapon Switch UI (Options > Interface) with CCS on. Does not affect the Weapon Wheel.\n"
				"Crimson Mode and Style Switcher default to 0. Changing it is optional.\n"
				"Vanilla Mode (CCS off) uses the original delay of 12 and requires that value to stay in Vanilla Mode.");

			ImGui::TableNextColumn();
			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Multiplayer Damage Scaling",
				activeCrimsonGameplay.Gameplay.General.multiplayerDamageScaling,
				queuedCrimsonGameplay.Gameplay.General.multiplayerDamageScaling,
				activeCrimsonGameplayMask.Gameplay.General.multiplayerDamageScaling)) {

				if (!activeCrimsonGameplay.Cheats.General.customDamage && 
					!queuedCrimsonGameplay.Gameplay.General.multiplayerDamageScaling) {
					queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 1.0f;
					activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 1.0f;
				}
			}
			GUI_PopDisable(!activeConfig.Actor.enable);
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Scales Enemy Damage Taken multiplier in proportion to how many Players are active in a session:\n"
				"2 Players -> 0.7\n"
				"3 Players -> 0.5\n"
				"4 Players -> 0.4");

			ImGui::TableNextColumn();
			ImGui::PushItemWidth(itemWidth * 0.5f);
			GUI_ComboVectorString2("Consecutive Directional Moves",
				ConsecutiveDirectionalMovesNames,
				activeCrimsonGameplay.Gameplay.General.consecutiveDirectionalMoves,
				queuedCrimsonGameplay.Gameplay.General.consecutiveDirectionalMoves,
				activeCrimsonGameplayMask.Gameplay.General.consecutiveDirectionalMoves);
			ImGui::PopItemWidth();
			TooltipHelper("Lets Directional Moves like Stinger be done back to back without another move in between.\n"
				"Alternating: switches between the two highest unlocked levels (e.g. Stinger Lv. 2, Lv. 1, Lv. 2). Only for moves with more than one level unlocked.\n"
				"Full: repeats the same level, works for every directional move.\n"
				"Style Switcher accepts Off or Alternating.");

			ImGui::EndTable();
		}
	}

	ImGui::Text("");

	ImGui::PopStyleColor();
	ImGui::PopFont();
}



// Dante gameplay options section
void DanteGameplayOptions() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	// Dante Options Section
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("DANTE GAMEPLAY OPTIONS");
	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowHeight = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("DanteOptionsTable", 3)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b2", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b3", 0, columnWidth * 2.0f);

			// First row
			ImGui::TableNextRow(0, rowHeight * 0.5f);
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Improved Cancels",
				activeCrimsonGameplay.Gameplay.Dante.improvedCancels,
				queuedCrimsonGameplay.Gameplay.Dante.improvedCancels,
				activeCrimsonGameplayMask.Gameplay.Dante.improvedCancels)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Enables a series of animation cancels for Dante, especially for moves between different styles.\n"
				"We have cautiously added each cancel, taking buffers and timers into account to ensure game balance is maintained.\n"
				"Check out the Patch Notes for more info. Replaces DDMK's Remove Busy Flag/Reset Motion State.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Aerial Moves Tweaks",
				activeCrimsonGameplay.Gameplay.Dante.aerialMovesTweaks,
				queuedCrimsonGameplay.Gameplay.Dante.aerialMovesTweaks,
				activeCrimsonGameplayMask.Gameplay.Dante.aerialMovesTweaks)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("This option tweaks several aerial moves at once: \n"
				"Tweaks Aerial Rave Gravity to be similar to DMC4/5, taking weights into account.\n"
				"Tweaks Air Flicker Gravity, taking weights into account. Initial windup has less gravity than vanilla.\n"
				"Tweaks E&I Air Shots Gravity slightly, taking weights into account.\n"
				"Sky Dance Part 3 is now a separate ability executed by Lock On + Forward + Style. Tweaks Sky Dance Gravity, taking weights into account.\n"
				"Nevan Air Play can be steered with the Left Stick during travel (control fades as the move goes on), and its travel can be cancelled into other moves.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Downertia",
				activeCrimsonGameplay.Gameplay.Dante.downertiaD,
				queuedCrimsonGameplay.Gameplay.Dante.downertiaD,
				activeCrimsonGameplayMask.Gameplay.Dante.downertiaD)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Makes the next move executed before 0.30 seconds of uptime on Air Flicker or Sky Dance have increased downwards inertia.\n"
				"Jump Cancelling won't interrupt this behavior.\n");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Drive Rework",
				activeCrimsonGameplay.Gameplay.Dante.driveRework,
				queuedCrimsonGameplay.Gameplay.Dante.driveRework,
				activeCrimsonGameplayMask.Gameplay.Dante.driveRework)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Drive is now inputted by Lock On + Back to Forward + Melee, can be held for more damage and is now a three part attack like DMC4/5.\n"
				"Do Quick Drive by performing Drive after a Rebellion attack.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			// Third row
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Bullet Stop",
				activeCrimsonGameplay.Gameplay.Dante.bulletStop,
				queuedCrimsonGameplay.Gameplay.Dante.bulletStop,
				activeCrimsonGameplayMask.Gameplay.Dante.bulletStop)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Shots from E&I among other moves will stop enemy movement on air.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Rainstorm Lift",
				activeCrimsonGameplay.Gameplay.Dante.rainstormLift,
				queuedCrimsonGameplay.Gameplay.Dante.rainstormLift,
				activeCrimsonGameplayMask.Gameplay.Dante.rainstormLift)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Rainstorm will elevate you slightly in the air.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Infinite Rainstorm",
				activeCrimsonGameplay.Gameplay.Dante.infiniteRainstorm,
				queuedCrimsonGameplay.Gameplay.Dante.infiniteRainstorm,
				activeCrimsonGameplayMask.Gameplay.Dante.infiniteRainstorm)) {
				ToggleEbonyIvoryInfiniteRainStorm(activeCrimsonGameplay.Gameplay.Dante.infiniteRainstorm);
			}
			TooltipHelper("Makes rainstorm last indefinitely in the air.");

			// Fourth row
			ImGui::TableNextColumn();

			if (GUI_Checkbox2("E&I Foursome Time",
				activeCrimsonGameplay.Gameplay.Dante.foursomeTime,
				queuedCrimsonGameplay.Gameplay.Dante.foursomeTime,
				activeCrimsonGameplayMask.Gameplay.Dante.foursomeTime)) {
				ToggleEbonyIvoryFoursomeTime(activeCrimsonGameplay.Gameplay.Dante.foursomeTime);
			}
			TooltipHelper("Ebony & Ivory's Twosome Time fires 2 additional shots.");

			ImGui::TableNextColumn();

			/*GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Air Stinger",
				activeCrimsonGameplay.Gameplay.Dante.airStinger,
				queuedCrimsonGameplay.Gameplay.Dante.airStinger,
				activeCrimsonGameplayMask.Gameplay.Dante.airStinger)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Rebellion: Lock On + Forward + Melee while in air.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();*/

			//GUI_PushDisable(!activeConfig.Actor.enable);
			//if (GUI_Checkbox2("Air Revolver",
			//	activeCrimsonGameplay.Gameplay.Dante.airRevolver,
			//	queuedCrimsonGameplay.Gameplay.Dante.airRevolver,
			//	activeCrimsonGameplayMask.Gameplay.Dante.airRevolver)) {
			//}
			//ImGui::SameLine();
			//GUI_CCSRequirementButton();
			//ImGui::SameLine();
			//TooltipHelper("With Cerberus: Lock On + Forward + Melee while in air.");
			//GUI_PopDisable(!activeConfig.Actor.enable);

			//// Fifth row
			//ImGui::TableNextColumn();

			/*GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Air Agni & Rudra Whirlwind",
				activeCrimsonGameplay.Gameplay.Dante.airAgniRudraWhirlwind,
				queuedCrimsonGameplay.Gameplay.Dante.airAgniRudraWhirlwind,
				activeCrimsonGameplayMask.Gameplay.Dante.airAgniRudraWhirlwind)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Agni & Rudra: LockOn + Back + Melee while in air.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();*/

			//GUI_PushDisable(!activeConfig.Actor.enable);
			//if (GUI_Checkbox2("Sky Launch Air Taunt",
			//	activeCrimsonGameplay.Gameplay.Dante.skyLaunchAirTaunt,
			//	queuedCrimsonGameplay.Gameplay.Dante.skyLaunchAirTaunt,
			//	activeCrimsonGameplayMask.Gameplay.Dante.skyLaunchAirTaunt)) {
			//}
			//ImGui::SameLine();
			//GUI_CCSRequirementButton();
			//ImGui::SameLine();
			//TooltipHelper("With any Weapon or Style: Press Taunt button while in air.");
			//GUI_PopDisable(!activeConfig.Actor.enable);

			//ImGui::TableNextColumn();

			/*GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Air Tornado",
				activeCrimsonGameplay.Gameplay.Dante.airTornado,
				queuedCrimsonGameplay.Gameplay.Dante.airTornado,
				activeCrimsonGameplayMask.Gameplay.Dante.airTornado)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Beowulf: Neutral + Style while in air. Reduces Tornado damage across the board. Carries inertia.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();*/

			GUI_PushDisable(!activeConfig.Actor.enable || !(activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES]));
			if (GUI_Checkbox2("Swap Hammer Volcano Inputs",
				activeCrimsonGameplay.Gameplay.Dante.swapHammerVocalnoInputs,
				queuedCrimsonGameplay.Gameplay.Dante.swapHammerVocalnoInputs,
				activeCrimsonGameplayMask.Gameplay.Dante.swapHammerVocalnoInputs)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Requires Air Tornado. Makes Hammer input become Air Lock On + Style + Forward,\n"
				"and Volcano input to be Air Lock On + Style + Back.\n"
				"Ground Volcano will still be Lock On + Forward + Style not to confuse with Real Impact.\n"
				"This will swap the order in which you unlock both moves.");
			GUI_PopDisable(!activeConfig.Actor.enable || !(activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES]));

			/*ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Air Rising Dragon Launch",
				activeCrimsonGameplay.Gameplay.Dante.airRisingDragonLaunch,
				queuedCrimsonGameplay.Gameplay.Dante.airRisingDragonLaunch,
				activeCrimsonGameplayMask.Gameplay.Dante.airRisingDragonLaunch)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Beowulf: LockOn + Back + Melee while in air.");
			GUI_PopDisable(!activeConfig.Actor.enable);*/

			// Sixth row
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("DMC4 Mobility",
				activeCrimsonGameplay.Gameplay.Dante.dmc4Mobility,
				queuedCrimsonGameplay.Gameplay.Dante.dmc4Mobility,
				activeCrimsonGameplayMask.Gameplay.Dante.dmc4Mobility)) {
				CrimsonGameplay::AdjustDMC4MobilitySettings();
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Air Tricking from the ground does not consume the Air Trick Count. Also sets Air Trick, Air Hike and Sky Star Count to 2 when in DT.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			/*GUI_PushDisable(!activeConfig.Actor.enable);
			if (!activeConfig.Actor.enable) {
				activeCrimsonGameplay.Gameplay.Dante.dTInfusedRoyalguard = false;
			}
			if (GUI_Checkbox2("DT Infused Royalguard",
				activeCrimsonGameplay.Gameplay.Dante.dTInfusedRoyalguard,
				queuedCrimsonGameplay.Gameplay.Dante.dTInfusedRoyalguard,
				activeCrimsonGameplayMask.Gameplay.Dante.dTInfusedRoyalguard)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Royalguard Normal Blocks will consume DT instead, until you're low on DT. This will also prevent Guard Breaks by converting them into Normal Blocks.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();*/

			// Adding Air Hike section
			if (GUI_Checkbox2("Air Hike Core Ability",
				activeCrimsonGameplay.Gameplay.Dante.airHikeCoreAbility,
				queuedCrimsonGameplay.Gameplay.Dante.airHikeCoreAbility,
				activeCrimsonGameplayMask.Gameplay.Dante.airHikeCoreAbility)) {
				ToggleAirHikeCoreAbility(activeCrimsonGameplay.Gameplay.Dante.airHikeCoreAbility);
			}
			TooltipHelper("Makes Air Hike available for all melee weapons.");

			// Seventh row - Last weapon options
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Alternate Nevan Vortex",
				activeCrimsonGameplay.Gameplay.Dante.altNevanVortex,
				queuedCrimsonGameplay.Gameplay.Dante.altNevanVortex,
				activeCrimsonGameplayMask.Gameplay.Dante.altNevanVortex)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Nevan and in DT: Lock On + Any Direction + Melee Attack while in air.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Swap Dance Pierce Inputs",
				activeCrimsonGameplay.Gameplay.Dante.swapDancePierceInputs,
				queuedCrimsonGameplay.Gameplay.Dante.swapDancePierceInputs,
				activeCrimsonGameplayMask.Gameplay.Dante.swapDancePierceInputs)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Swaps Dance Macabre to: Lock On + Forward + Style(Swordmaster)\n"
				"and Sword Pierce to: Lock On + Back + Style(Swordmaster)\n"
				"This will swap the order in which you unlock both moves.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Artemis Rework",
				activeCrimsonGameplay.Gameplay.Dante.artemisRework,
				queuedCrimsonGameplay.Gameplay.Dante.artemisRework,
				activeCrimsonGameplayMask.Gameplay.Dante.artemisRework)) {
				CrimsonDetours::ToggleArtemisInstantFullCharge(activeCrimsonGameplay.Gameplay.Dante.artemisRework);
				CrimsonPatches::ReduceArtemisProjectileDamage(activeCrimsonGameplay.Gameplay.Dante.artemisRework);
			}
			TooltipHelper("Makes Artemis' Multi-Lock and Normal Shot charge instantly.\n"
				"Reduces Artemis' Multi-Lock and Normal Shot projectile damage to 16% of normal (8 instead of 50) to compensate.");

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Artemis Fix Close Range",
				activeCrimsonGameplay.Gameplay.Dante.artemisFixCloseRange,
				queuedCrimsonGameplay.Gameplay.Dante.artemisFixCloseRange,
				activeCrimsonGameplayMask.Gameplay.Dante.artemisFixCloseRange)) {
				CrimsonDetours::ToggleArtemisFixCloseRange(activeCrimsonGameplay.Gameplay.Dante.artemisFixCloseRange);
			}
			TooltipHelper("Artemis projectiles no longer explode all at once when an enemy is right in front of you.\n"
				"They only hit once they start flying, so close range volleys look and play like a full charge.");

			ImGui::TableNextColumn();

			/*GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Ground Trick",
				activeCrimsonGameplay.Gameplay.Dante.groundTrick,
				queuedCrimsonGameplay.Gameplay.Dante.groundTrick,
				activeCrimsonGameplayMask.Gameplay.Dante.groundTrick)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Trickster: Lock On + Back to Forward + Style.\n"
				"Dante Teleports to the Ground near the enemy. Requires Trickster level 3.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();*/

			if (GUI_Checkbox2("Swap Artemis' Inputs",
				activeCrimsonGameplay.Gameplay.Dante.swapArtemisMultiLockNormalShot,
				queuedCrimsonGameplay.Gameplay.Dante.swapArtemisMultiLockNormalShot,
				activeCrimsonGameplayMask.Gameplay.Dante.swapArtemisMultiLockNormalShot)) {
				ToggleArtemisSwapNormalShotAndMultiLock(activeCrimsonGameplay.Gameplay.Dante.swapArtemisMultiLockNormalShot);
			}
			TooltipHelper("Swaps Artemis' Multi-Lock and Normal Shot inputs/funcionality.\n"
				"Multi-Lock fires from Normal Shot, and Normal Shot goes to Gunslinger.");

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Cut Nevan Air Slash Knockback",
				activeCrimsonGameplay.Gameplay.Dante.disableAirSlashKnockback,
				queuedCrimsonGameplay.Gameplay.Dante.disableAirSlashKnockback,
				activeCrimsonGameplayMask.Gameplay.Dante.disableAirSlashKnockback)) {
				CrimsonPatches::DisableAirSlashKnockback(activeCrimsonGameplay.Gameplay.Dante.disableAirSlashKnockback);
			}
			TooltipHelper("Disables the Knockback from Nevan's Air Slash pt. 1.");

			ImGui::TableNextColumn();

			GUI_Checkbox2("Charged Shotgun Launches",
				activeCrimsonGameplay.Gameplay.Dante.chargedShotgunLaunches,
				queuedCrimsonGameplay.Gameplay.Dante.chargedShotgunLaunches,
				activeCrimsonGameplayMask.Gameplay.Dante.chargedShotgunLaunches);
			TooltipHelper("Makes Charged Shots Shotgun launch enemies instead of knocking them back,"
				"\nharkening to the old DMC1 days. Makes shotgun charge slightly faster.");
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Charge Guns Without Gunslinger",
				activeCrimsonGameplay.Gameplay.Dante.freeGunCharge,
				queuedCrimsonGameplay.Gameplay.Dante.freeGunCharge,
				activeCrimsonGameplayMask.Gameplay.Dante.freeGunCharge)) {
				Actor::ToggleFreeGunCharge(activeConfig.Actor.enable);
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Allows Dante to charge guns outside of Gunslinger Style.");
			GUI_PopDisable(!activeConfig.Actor.enable);
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			GUI_Checkbox2("Adv. Doppelganger",
				activeCrimsonGameplay.Gameplay.Dante.advDoppelganger,
				queuedCrimsonGameplay.Gameplay.Dante.advDoppelganger,
				activeCrimsonGameplayMask.Gameplay.Dante.advDoppelganger);
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("(Dante Only) Makes Dante's Doppelganger a full copy of his Actor System loadout, with its own Weapons and Styles.\n"
				"In Doppelganger Style, Style Action without Lock-On cycles the clone's attack delay (1, 30 or 60 frames),\n"
				"before summoning or while the clone is out. Lock-On + Style Action summons or dismisses it.\n"
				"The chosen delay applies in every Style, persists across summons, and carries over between rooms and missions\n"
				"(stored when you save the game).\n"
				"Off uses the vanilla Doppelganger instead: the Devil Trigger button adjusts the clone's attack delay while it is out\n"
				"(Devil Trigger can't be used until it's dismissed), and summoning it cancels an active Devil Trigger.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_Checkbox2("Quick Grapple",
				activeCrimsonGameplay.Gameplay.Dante.quickGrapple,
				queuedCrimsonGameplay.Gameplay.Dante.quickGrapple,
				activeCrimsonGameplayMask.Gameplay.Dante.quickGrapple);
			TooltipHelper("Makes Dante's Grapple skip the initial windup, firing faster.");

			ImGui::EndTable();
		}
	}

	ImGui::Text("");
	ImGui::PopStyleColor();
	ImGui::PopFont();
}

void DanteCheatOptions() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	// Dante Cheats Section
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("DANTE CHEAT OPTIONS");
	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);

	ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowHeight = 40.0f * queuedConfig.globalScale;

		if (ImGui::BeginTable("DanteCheatsTable", 3)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b2", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b3", 0, columnWidth * 2.0f);

			// First row
			ImGui::TableNextRow(0, rowHeight * 0.5f);
			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Force Royal Release",
				activeCrimsonGameplay.Cheats.Dante.forceRoyalRelease,
				queuedCrimsonGameplay.Cheats.Dante.forceRoyalRelease,
				activeCrimsonGameplayMask.Cheats.Dante.forceRoyalRelease)) {
				CrimsonPatches::ToggleRoyalguardForceJustFrameRelease(activeCrimsonGameplay.Cheats.Dante.forceRoyalRelease);
			}
			TooltipHelper("Forces Royalguard Release to always be a Royal (Just Frame) Release.");

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Infinite Shredder",
				activeCrimsonGameplay.Cheats.Dante.infiniteShredder,
				queuedCrimsonGameplay.Cheats.Dante.infiniteShredder,
				activeCrimsonGameplayMask.Cheats.Dante.infiniteShredder)) {
				ToggleRebellionInfiniteShredder(activeCrimsonGameplay.Cheats.Dante.infiniteShredder);
			}
			TooltipHelper("Makes Rebellion's Shredder last for an indefinite amount of time.");

			ImGui::TableNextColumn();

			if (GUI_Checkbox2("Infinite Sword Pierce",
				activeCrimsonGameplay.Cheats.Dante.infiniteSwordPierce,
				queuedCrimsonGameplay.Cheats.Dante.infiniteSwordPierce,
				activeCrimsonGameplayMask.Cheats.Dante.infiniteSwordPierce)) {
				ToggleRebellionInfiniteSwordPierce(activeCrimsonGameplay.Cheats.Dante.infiniteSwordPierce);
			}
			TooltipHelper("Makes Rebellion's Sword Pierce last for an indefinite amount of time.");

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Shotgun Air Shot Tweaks",
				activeCrimsonGameplay.Cheats.Dante.shotgunAirShotTweaks,
				queuedCrimsonGameplay.Cheats.Dante.shotgunAirShotTweaks,
				activeCrimsonGameplayMask.Cheats.Dante.shotgunAirShotTweaks)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Tweaks Air Shotgun Gravity to be lower, making you rise less.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::EndTable();
		}
	}

	ImGui::Text("");
	ImGui::PopStyleColor();
	ImGui::PopFont();
}

// Vergil gameplay options section
void VergilGameplayOptions() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("VERGIL GAMEPLAY OPTIONS");
	ImGui::PopFont();
	UI::SeparatorEx(defaultFontSize * 23.35f);
	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowHeight = 40.0f * queuedConfig.globalScale;
		if (ImGui::BeginTable("VergilOptionsTable", 3)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b2", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b3", 0, columnWidth * 2.0f);

			// First row
			ImGui::TableNextRow(0, rowHeight * 0.5f);
			ImGui::TableNextColumn();
			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Darkslayer Tricks Cancels All",
				activeCrimsonGameplay.Gameplay.Vergil.darkslayerTrickCancels,
				queuedCrimsonGameplay.Gameplay.Vergil.darkslayerTrickCancels,
				activeCrimsonGameplayMask.Gameplay.Vergil.darkslayerTrickCancels)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Enables cancelling any move with any Darkslayer Trick at any time.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Faster DT Rapid Slash",
				activeCrimsonGameplay.Gameplay.Vergil.fasterDTRapidSlash,
				queuedCrimsonGameplay.Gameplay.Vergil.fasterDTRapidSlash,
				activeCrimsonGameplayMask.Gameplay.Vergil.fasterDTRapidSlash)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Rapid Slashes will execute faster while in DT.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Round Trip Tweaks",
				activeCrimsonGameplay.Gameplay.Vergil.roundTripTweaks,
				queuedCrimsonGameplay.Gameplay.Vergil.roundTripTweaks,
				activeCrimsonGameplayMask.Gameplay.Vergil.roundTripTweaks)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Force Edge: Lock On + Back to Forward + Melee.\nRound Trip also lasts 50% longer.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			// Second row
			ImGui::TableNextRow(0, rowHeight * 0.5f);
			ImGui::TableNextColumn();
			/*GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Air Stinger",
				activeCrimsonGameplay.Gameplay.Vergil.airStinger,
				queuedCrimsonGameplay.Gameplay.Vergil.airStinger,
				activeCrimsonGameplayMask.Gameplay.Vergil.airStinger)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Force Edge : Lock On + Forward + Melee while in air.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();*/
			/*GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Air Rising Sun",
				activeCrimsonGameplay.Gameplay.Vergil.airRisingSun,
				queuedCrimsonGameplay.Gameplay.Vergil.airRisingSun,
				activeCrimsonGameplayMask.Gameplay.Vergil.airRisingSun)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Beowulf: Lock On + Back + Melee while in air.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Air Lunar Phase",
				activeCrimsonGameplay.Gameplay.Vergil.airLunarPhase,
				queuedCrimsonGameplay.Gameplay.Vergil.airLunarPhase,
				activeCrimsonGameplayMask.Gameplay.Vergil.airLunarPhase)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Beowulf: Lock On + Forward + Melee while in air.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();*/
			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Judgement Cut Rework",
				activeCrimsonGameplay.Gameplay.Vergil.judgementCutRework,
				queuedCrimsonGameplay.Gameplay.Vergil.judgementCutRework,
				activeCrimsonGameplayMask.Gameplay.Vergil.judgementCutRework)) {

				if (activeCrimsonGameplay.Gameplay.Vergil.judgementCutRework) {
					queuedCrimsonGameplay.Cheats.Vergil.judgementCutCount[0] = 2;
					queuedCrimsonGameplay.Cheats.Vergil.judgementCutCount[1] = 3;

					activeCrimsonGameplay.Cheats.Vergil.judgementCutCount[0] = 2;
					activeCrimsonGameplay.Cheats.Vergil.judgementCutCount[1] = 3;
				}
				else {
					queuedCrimsonGameplay.Cheats.Vergil.judgementCutCount[0] = 2;
					queuedCrimsonGameplay.Cheats.Vergil.judgementCutCount[1] = 2;

					activeCrimsonGameplay.Cheats.Vergil.judgementCutCount[0] = 2;
					activeCrimsonGameplay.Cheats.Vergil.judgementCutCount[1] = 2;
				}
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Makes Judgement Cut behave like it does in 4SE/5 with Just Frame inputs.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
			/*GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Yamato Rising Star",
				activeCrimsonGameplay.Gameplay.Vergil.yamatoRisingStar,
				queuedCrimsonGameplay.Gameplay.Vergil.yamatoRisingStar,
				activeCrimsonGameplayMask.Gameplay.Vergil.yamatoRisingStar)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Yamato: During Rapid Slash HOLD Melee.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Yamato High Time",
				activeCrimsonGameplay.Gameplay.Vergil.yamatoHighTime,
				queuedCrimsonGameplay.Gameplay.Vergil.yamatoHighTime,
				activeCrimsonGameplayMask.Gameplay.Vergil.yamatoHighTime)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("With Yamato: Lock On + Back + HOLD Melee");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();*/

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Mirage Trigger",
				activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger,
				queuedCrimsonGameplay.Gameplay.Vergil.mirageTrigger,
				activeCrimsonGameplayMask.Gameplay.Vergil.mirageTrigger)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Press D-pad Left, Up or Right to summon Doppelganger with max, medium or no attack delay.\n"
			"Press a different direction while it is out to change the delay, or the same direction to dismiss it.\n"
			"Vergil's Doppelganger uses a separate resource called Mirage Gauge, indicated on his HUD as a white bar.\n"
			"Mirage Gauge refills like DT (but is separate from it), and can be turned on/off at will, without a minimum amount required.\n"
			"The clone uses Vergil's DT speed while he is transformed and benefits from Faster DT Rapid Slash when enabled.\n"
			"The clone deals 20% of Vergil's damage.\n"
			"For clone Summoned Swords, see Mirage Trigger Summoned Swords under Vergil Character Cheats.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Downertia",
				activeCrimsonGameplay.Gameplay.Vergil.downertia,
				queuedCrimsonGameplay.Gameplay.Vergil.downertia,
				activeCrimsonGameplayMask.Gameplay.Vergil.downertia)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Executing another move before about 0.35 seconds of executing Lunar Phase or Air Taunt Rising Sun will send you downwards quickly.\n"
				"Jump Cancelling won't interrupt this behavior.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
			if (GUI_Checkbox2("Trick Up When Not Locked On",
				activeCrimsonGameplay.Gameplay.Vergil.trickUpNoLockOn,
				queuedCrimsonGameplay.Gameplay.Vergil.trickUpNoLockOn,
				activeCrimsonGameplayMask.Gameplay.Vergil.trickUpNoLockOn)) {
			}
			TooltipHelper("Allows Vergil to Trick Up instead of Air Tricking when using the Style Button without Lock On.\n"
				"Similar to DMC5.");

			ImGui::TableNextColumn();
			GUI_PushDisable(!activeConfig.Actor.enable);
			ImGui::PushItemWidth(itemWidth * 0.5f);
			GUI_Checkbox2("No Air Lunar Phase Lift",
				activeCrimsonGameplay.Gameplay.Vergil.noAirLunarPhaseLift,
				queuedCrimsonGameplay.Gameplay.Vergil.noAirLunarPhaseLift,
				activeCrimsonGameplayMask.Gameplay.Vergil.noAirLunarPhaseLift);
			ImGui::PopItemWidth();
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Stops Lunar Phase from going upwards, enemy behavior intact.");
			GUI_PopDisable(!activeConfig.Actor.enable);


			ImGui::TableNextColumn();

			ImGui::PushItemWidth(itemWidth * 0.5f);
			GUI_ComboVectorString2("Sword Formations Shortcut",
				SwordFormationShortcutNames,
				activeCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut,
				queuedCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut,
				activeCrimsonGameplayMask.Gameplay.Vergil.swordFormationsShortcut);
			ImGui::PopItemWidth();
			TooltipHelper("Go directly to Blistering Swords or Storm Swords without needing Spiral Swords beforehand.\n"
				"Lock On + Forward + Shoot: Blistering Swords, Lock On + Backwards + Shoot: Storm Swords. \n"
				"Both Inputs can be inverted with this option. Makes Shoot Button Hold Time much shorter to get to any Swords Formation.");

			GUI_Checkbox2("Storm Swords Downed Enemy Fix",
			activeCrimsonGameplay.Gameplay.Vergil.stormSwordsDownedEnemyFix,
			queuedCrimsonGameplay.Gameplay.Vergil.stormSwordsDownedEnemyFix,
			activeCrimsonGameplayMask.Gameplay.Vergil.stormSwordsDownedEnemyFix);
			TooltipHelper("Fixes the radius on Storm Swords so it can properly hit downed enemies.");

			ImGui::TableNextColumn();
			GUI_Checkbox2("Damage Nerf",
				activeCrimsonGameplay.Gameplay.Vergil.damageNerf,
				queuedCrimsonGameplay.Gameplay.Vergil.damageNerf,
				activeCrimsonGameplayMask.Gameplay.Vergil.damageNerf);
			TooltipHelper("Vergil deals 20 percent less damage. Judgement Cut Rework damage and Stun/Displacement values\n are unaffected.\n");

			ImGui::EndTable();
		}
	}

	ImGui::Text("");
	ImGui::PopStyleColor();
	ImGui::PopFont();
}

void VergilCheatOptions() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("VERGIL CHEAT OPTIONS");
	ImGui::PopFont();

	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	ImGui::Text("");

	{
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowHeight = 40.0f * queuedConfig.globalScale;
		if (ImGui::BeginTable("VergilCheatsTable", 3)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b2", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("b3", 0, columnWidth * 2.0f);

			// First row
			ImGui::TableNextRow(0, rowHeight * 0.5f);
			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Quicksilver Style",
				activeCrimsonGameplay.Cheats.Vergil.quicksilverStyle,
				queuedCrimsonGameplay.Cheats.Vergil.quicksilverStyle,
				activeCrimsonGameplayMask.Cheats.Vergil.quicksilverStyle)) {
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Enables Quicksilver for Vergil. Press D-Pad Down to toggle between Quicksilver and Darkslayer.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();

			GUI_PushDisable(!activeConfig.Actor.enable);
			if (GUI_Checkbox2("Chrono Swords",
				activeCrimsonGameplay.Cheats.Vergil.chronoSwords,
				queuedCrimsonGameplay.Cheats.Vergil.chronoSwords,
				activeCrimsonGameplayMask.Cheats.Vergil.chronoSwords)) {
				ToggleChronoSwords(activeCrimsonGameplay.Cheats.Vergil.chronoSwords);
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			TooltipHelper("Summoned Swords will stand still as long as Quicksilver is active.");
			GUI_PopDisable(!activeConfig.Actor.enable);

			ImGui::TableNextColumn();
			if (GUI_Checkbox2("Infinite Round Trip",
				activeCrimsonGameplay.Cheats.Vergil.infiniteRoundTrip,
				queuedCrimsonGameplay.Cheats.Vergil.infiniteRoundTrip,
				activeCrimsonGameplayMask.Cheats.Vergil.infiniteRoundTrip)) {
				ToggleYamatoForceEdgeInfiniteRoundTrip(activeCrimsonGameplay.Cheats.Vergil.infiniteRoundTrip);
			}

			ImGui::TableNextRow(0, rowHeight * 0.5f);
			ImGui::TableNextColumn();

			const bool disableMirageTriggerSummonedSwords = !activeConfig.Actor.enable ||
				!activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger;
			GUI_PushDisable(disableMirageTriggerSummonedSwords);
			if (GUI_Checkbox2("Mirage Trigger Summoned Swords",
				activeCrimsonGameplay.Cheats.Vergil.mirageTriggerSummonedSwords,
				queuedCrimsonGameplay.Cheats.Vergil.mirageTriggerSummonedSwords,
				activeCrimsonGameplayMask.Cheats.Vergil.mirageTriggerSummonedSwords)) {
				CrimsonGameModes::TrackGameMode();
			}
			ImGui::SameLine();
			GUI_CCSRequirementButton();
			GUI_PopDisable(disableMirageTriggerSummonedSwords);
			TooltipHelper("Allows Mirage Trigger's clone to fire Summoned Swords, including Sword Formations.\n"
				"Requires Mirage Trigger. Enabling this switches the game mode to Custom Mode.");

			ImGui::EndTable();
		}
	}

	// Add special inputs for Rising Sun and Judgement Cut with HUMAN/DEVIL TRIGGER columns
	ImGui::Text("");

	auto VergilActionDataInput = [](const char* label, uint8(&active)[2], uint8(&queued)[2], uint8(&defaultVar)[2], bool disabled = false) {
		auto defaultFontSize = UI::g_UIContext.DefaultFontSize;
		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;
		float smallerComboMult = 0.7f;

		GUI_PushDisable(disabled);

		for (size_t i = 0; i < 2; ++i) {
			if (i == 0) {
				ImGui::TableNextRow(0, rowWidth);
				ImGui::TableNextColumn();
			}

			ImGui::PushItemWidth(itemWidth * smallerComboMult);
			GUI_InputDefault2("", active[i], queued[i], defaultVar[i], (uint8)1, "%u", ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::PopItemWidth();

			if (i == 0) {
				ImGui::TableNextColumn();
			} else {
				ImGui::SameLine();
				ImGui::Text(label);
				OptionHelpRecordHover(label);
				ImGui::SameLine();
				GUI_CCSRequirementButton();
			}
		}

		GUI_PopDisable(disabled);
		};

		// Get initial cursor position for manual layout
		ImVec2 initialPos = ImGui::GetCursorPos();
		const float columnWidth = 0.15f * queuedConfig.globalScale;
		const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;

		GUI_PushDisable(!activeConfig.Actor.enable);
		ImGui::SetCursorPos(initialPos);
		// Start table for Rising Sun and Judgement Cut
		if (ImGui::BeginTable("VergilActionTable", 2)) {
			ImGui::TableSetupColumn("b1", 0, columnWidth);
			ImGui::TableNextRow(0, rowWidth);
			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 0.9f]);
			ImGui::Text("HUMAN");
			ImGui::TableNextColumn();
			ImGui::Text("DEVIL TRIGGER");
			ImGui::PopFont();

			bool beowulfDisabled = !activeCrimsonGameplay.Gameplay.Vergil.airRisingSun;
			VergilActionDataInput("Air Rising Sun Count",
				activeCrimsonGameplay.Cheats.Vergil.airRisingSunCount,
				queuedCrimsonGameplay.Cheats.Vergil.airRisingSunCount,
				defaultCrimsonGameplay.Cheats.Vergil.airRisingSunCount,
				beowulfDisabled);

			VergilActionDataInput("Judgement Cut Count",
				activeCrimsonGameplay.Cheats.Vergil.judgementCutCount,
				queuedCrimsonGameplay.Cheats.Vergil.judgementCutCount,
				defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount);

			ImGui::EndTable();
		}
		GUI_PopDisable(!activeConfig.Actor.enable);

		ImGui::Text("");
		ImGui::PopStyleColor();
		ImGui::PopFont();
}

void ExtraDifficultyGameplayOptions() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
	ImU32 checkmarkColorBg = UI::SwapColorEndianness(0xFFFFFFFF);

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
	ImGui::Text("EXTRA DIFFICULTY OPTIONS");
	ImGui::PopFont();
	UI::SeparatorEx(defaultFontSize * 23.35f);

	ImGui::PushFont(UI::g_ImGuiFont_Roboto[defaultFontSize * 0.9f]);
	ImGui::PushStyleColor(ImGuiCol_CheckMark, checkmarkColorBg);
	ImGui::Text("");

	const float columnWidth = 0.5f * queuedConfig.globalScale;
	const float rowHeight = 40.0f * queuedConfig.globalScale;

	if (ImGui::BeginTable("ExtraDifficultyOptionsTable", 3)) {
		ImGui::TableSetupColumn("c1", 0, columnWidth * 2.0f);

		ImGui::TableNextRow(0, rowHeight * 0.5f);
		ImGui::TableNextColumn();

		ImGui::PushItemWidth(itemWidth * 1.0f);
		UI::ComboMapValue2("Legendary Dark Knight",
			ldkModeNames,
			ldkModes,
			activeCrimsonGameplay.Gameplay.ExtraDifficulty.ldkMode,
			queuedCrimsonGameplay.Gameplay.ExtraDifficulty.ldkMode);
		OptionHelpRecordHover("Legendary Dark Knight");
		ImGui::PopItemWidth();
		TooltipHelper("Spawns large waves of enemies like in DMC5's LDK Mode.\n"
			"Super LDK spawns even more enemies. Super LDK + Bosses duplicates some of the Bosses.");

		ImGui::TableNextColumn();

		ImGui::PushItemWidth(itemWidth * 0.8f);
		UI::Combo2("Must Style", styleRankNames, activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode, queuedCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode);
		OptionHelpRecordHover("Must Style");
		ImGui::PopItemWidth();
		TooltipHelper("Restrict your damage to only apply at specific Style Ranks. \n"
			"Being in Devil Trigger when Must Style is active will shield you from losing your Style Rank when hit.");

		ImGui::TableNextColumn();

		ImGui::PushItemWidth(itemWidth * 0.93f);
		const bool enemyDTModeChanged = UI::ComboMapValue2("Enemy DT Mode",
			enemyDTModeNames,
			enemyDTModes,
			activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode,
			queuedCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode);
		OptionHelpRecordHover("Enemy DT Mode");
		if (enemyDTModeChanged) {
			CrimsonPatches::SetEnemyDTMode(activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode);
		}
		ImGui::PopItemWidth();
		TooltipHelper("Default setting will apply Enemy DT as normal in Dante Must Die Difficulty.\n"
			"Instant Enemy DT will apply Enemy DT instantly when they spawn on DMD.\n"
		"No Enemy DT will make it so enemy DT never occurs, even on DMD.");

		//ImGui::TableNextColumn();
		//GUI_Checkbox2("Better Arkham 2",
		//	activeCrimsonGameplay.Gameplay.ExtraDifficulty.betterArkham2,
		//	queuedCrimsonGameplay.Gameplay.ExtraDifficulty.betterArkham2);
		//ImGui::TableNextColumn();
		//CrimsonBetterArkham2::DebugGui();
		
		ImGui::TableNextColumn();
		ImGui::PushItemWidth(itemWidth * 0.93f);
		UI::ComboMapValue2("Force Difficulty",
			forceDifficultyNames,
			forceDifficultyModes,
			activeCrimsonGameplay.Gameplay.ExtraDifficulty.forceDifficultyMode,
			queuedCrimsonGameplay.Gameplay.ExtraDifficulty.forceDifficultyMode);
		OptionHelpRecordHover("Force Difficulty");
		ImGui::PopItemWidth();
		TooltipHelper("This will force any difficulty you wish during the game. Useful for DMD Bloody Palace.");

		ImGui::EndTable();
	}

	ImGui::Text("");
	ImGui::PopStyleColor();
	ImGui::PopFont();
}

struct buttonRemapStruct {
	uint16_t item; // 0 dpad up
	uint16_t equip; // 1 dpad down
	uint16_t map; // 2 dpad right
	uint16_t file; // 3 dpad left
	uint16_t melee; // 4 Y
	uint16_t jump; // 5 A
	uint16_t style; // 6 B
	uint16_t shoot; // 7 X
	uint16_t dt; // 8 L1
	uint16_t gunChange; // 9 L2
	uint16_t targetChange; // A L3
	uint16_t lockOn; // B R1
	uint16_t swordChange; // C R2
	uint16_t camReset; // D R3
	uint16_t taunt; // E Select
};

const char* GetButtonNameFromValue(uint16_t value, const std::vector<std::pair<uint16_t, const char*>>& buttonPairs) {
    for (const auto& pair : buttonPairs) {
        if (pair.first == value) {
            return pair.second;
        }
    }
    return "Unknown";
}

void DrawButtonCombo(const char* label, uint16_t& current_value, const std::vector<std::pair<uint16_t, const char*>>& buttonPairs) {
    bool value_changed = false;
    const char* current_button_name = GetButtonNameFromValue(current_value, buttonPairs);
    if (ImGui::BeginCombo(label, current_button_name)) {
        for (const auto& pair : buttonPairs) {
            const bool is_selected = (current_value == pair.first);
            if (ImGui::Selectable(pair.second, is_selected)) {
                current_value = pair.first;
                value_changed = true;
            }
            if (is_selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
}

struct PlayerBindingUI {
    uint16_t source;
    uint16_t target;
    const char* name;
};

static std::vector<PlayerBindingUI> playerBindingsUI[4][2];

void InitPlayerBindingsUI() {
    const struct {
        uint16_t button;
        const char* name;
    } danteBindings[] = {
        { XINPUT_GAMEPAD_DPAD_UP,        "ITEM SCREEN (UP)" }, // XINPUT buttons are not what uint16_t, const char*>> buttonPairs uses, so this displays incorrectly atm
        { XINPUT_GAMEPAD_DPAD_DOWN,      "EQUIP SCREEN (DOWN)" },
        { XINPUT_GAMEPAD_DPAD_RIGHT,     "MAP SCREEN (RIGHT)" },
        { XINPUT_GAMEPAD_DPAD_LEFT,      "FILE SCREEN (LEFT)" },
        { XINPUT_GAMEPAD_Y,              "MELEE ATTACK" },
        { XINPUT_GAMEPAD_A,              "JUMP" },
        { XINPUT_GAMEPAD_B,              "STYLE ACTION" },
        { XINPUT_GAMEPAD_X,              "SHOOT" },
        { XINPUT_GAMEPAD_LEFT_SHOULDER,  "DEVIL TRIGGER" },
        { XINPUT_GAMEPAD_LEFT_THUMB,     "CHANGE TARGET" },
        { XINPUT_GAMEPAD_RIGHT_SHOULDER, "LOCK ON" },
        { XINPUT_GAMEPAD_RIGHT_THUMB,    "DEFAULT CAMERA" },
        { XINPUT_GAMEPAD_BACK,           "TAUNT" },
        // { XINPUT_GAMEPAD_LEFT_TRIGGER,   "GUN CHANGE" },
        // { XINPUT_GAMEPAD_RIGHT_TRIGGER,  "SWORD CHANGE" }
    };
    
    const struct {
        uint16_t button;
        const char* name;
    } vergilBindings[] = {
        { XINPUT_GAMEPAD_DPAD_UP,        "ITEM SCREEN (UP)" },
        { XINPUT_GAMEPAD_DPAD_DOWN,      "EQUIP SCREEN (DOWN)" },
        { XINPUT_GAMEPAD_DPAD_RIGHT,     "MAP SCREEN (RIGHT)" },
        { XINPUT_GAMEPAD_DPAD_LEFT,      "FILE SCREEN (LEFT)" },
        { XINPUT_GAMEPAD_Y,              "MELEE ATTACK" },
        { XINPUT_GAMEPAD_A,              "JUMP" },
        { XINPUT_GAMEPAD_B,              "DARKSLAYER ACTION" },
        { XINPUT_GAMEPAD_X,              "SUMMONED SWORD" },
        { XINPUT_GAMEPAD_LEFT_SHOULDER,  "DEVIL TRIGGER" },
        { XINPUT_GAMEPAD_LEFT_THUMB,     "CHANGE TARGET" },
        { XINPUT_GAMEPAD_RIGHT_SHOULDER, "LOCK ON" },
        { XINPUT_GAMEPAD_RIGHT_THUMB,    "DEFAULT CAMERA" },
        { XINPUT_GAMEPAD_BACK,           "TAUNT" },
        // { XINPUT_GAMEPAD_LEFT_TRIGGER,   "WEAPON CHANGE 1" },
        // { XINPUT_GAMEPAD_RIGHT_TRIGGER,  "WEAPON CHANGE 2" }
    };
    
    for (int player = 0; player < 4; player++) {
        playerBindingsUI[player][0].clear();
        playerBindingsUI[player][1].clear();
        
        for (const auto& binding : danteBindings) {
            playerBindingsUI[player][0].push_back({binding.button, binding.button, binding.name});
        }
        
        for (const auto& binding : vergilBindings) {
            playerBindingsUI[player][1].push_back({binding.button, binding.button, binding.name});
        }
    }
}

void DrawKeybindEditor(const std::vector<std::pair<uint16_t, const char*>>& buttonPairs) {
    static bool initialized = false;
    if (!initialized) {
        InitPlayerBindingsUI(); // load game binds here
        initialized = true;
    }
    
    static int currentPlayer = 0;
    static int currentCharacter = 0;

    if (ImGui::BeginTabBar("PlayerTabs")) {
        for (int i = 0; i < 4; i++) {
            char tabName[32];
            sprintf(tabName, "Player %d", i + 1);
            if (ImGui::BeginTabItem(tabName)) {
                currentPlayer = i;
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }

    if (ImGui::BeginTabBar("CharacterTabs")) {
        if (ImGui::BeginTabItem("Dante")) {
            currentCharacter = 0;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Vergil")) {
            currentCharacter = 1;
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    if (ImGui::BeginTable("playerBindingsTable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Action");
        ImGui::TableSetupColumn("Controller Button");
        ImGui::TableSetupColumn("Mapped To");
        ImGui::TableHeadersRow();
            
        for (size_t i = 0; i < playerBindingsUI[currentPlayer][currentCharacter].size(); i++) {
            auto& binding = playerBindingsUI[currentPlayer][currentCharacter][i];
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%s", binding.name);
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%s", GetButtonNameFromValue(binding.source, buttonPairs));
            ImGui::TableSetColumnIndex(2);
            char comboLabel[64];
            sprintf(comboLabel, "##playerCombo%zu", i);
            DrawButtonCombo(comboLabel, binding.target, buttonPairs);
        }
        ImGui::EndTable();
    }
    
    char resetButtonLabel[64];
    sprintf(resetButtonLabel, "Reset Player %i %s Bindings to Default", currentPlayer + 1, currentCharacter == 0 ? "Dante" : "Vergil");
    if (ImGui::Button(resetButtonLabel)) {
        const struct {
            uint16_t button;
            const char* name;
        } danteBindings[] = {
            { XINPUT_GAMEPAD_DPAD_UP,        "ITEM SCREEN (UP)" },
            { XINPUT_GAMEPAD_DPAD_DOWN,      "EQUIP SCREEN (DOWN)" },
            { XINPUT_GAMEPAD_DPAD_RIGHT,     "MAP SCREEN (RIGHT)" },
            { XINPUT_GAMEPAD_DPAD_LEFT,      "FILE SCREEN (LEFT)" },
            { XINPUT_GAMEPAD_Y,              "MELEE ATTACK" },
            { XINPUT_GAMEPAD_A,              "JUMP" },
            { XINPUT_GAMEPAD_B,              "STYLE ACTION" },
            { XINPUT_GAMEPAD_X,              "SHOOT" },
            { XINPUT_GAMEPAD_LEFT_SHOULDER,  "DEVIL TRIGGER" },
            { XINPUT_GAMEPAD_LEFT_THUMB,     "CHANGE TARGET" },
            { XINPUT_GAMEPAD_RIGHT_SHOULDER, "LOCK ON" },
            { XINPUT_GAMEPAD_RIGHT_THUMB,    "DEFAULT CAMERA" },
            { XINPUT_GAMEPAD_BACK,           "TAUNT" },
            // { XINPUT_GAMEPAD_LEFT_TRIGGER,   "GUN CHANGE" },
            // { XINPUT_GAMEPAD_RIGHT_TRIGGER,  "SWORD CHANGE" }
        };
        
        const struct {
            uint16_t button;
            const char* name;
        } vergilBindings[] = {
            { XINPUT_GAMEPAD_DPAD_UP,        "ITEM SCREEN (UP)" },
            { XINPUT_GAMEPAD_DPAD_DOWN,      "EQUIP SCREEN (DOWN)" },
            { XINPUT_GAMEPAD_DPAD_RIGHT,     "MAP SCREEN (RIGHT)" },
            { XINPUT_GAMEPAD_DPAD_LEFT,      "FILE SCREEN (LEFT)" },
            { XINPUT_GAMEPAD_Y,              "YAMATO ATTACK" },
            { XINPUT_GAMEPAD_A,              "JUMP" },
            { XINPUT_GAMEPAD_B,              "DARK SLAYER ACTION" },
            { XINPUT_GAMEPAD_X,              "SUMMON SWORDS" },
            { XINPUT_GAMEPAD_LEFT_SHOULDER,  "DEVIL TRIGGER" },
            { XINPUT_GAMEPAD_LEFT_THUMB,     "CHANGE TARGET" },
            { XINPUT_GAMEPAD_RIGHT_SHOULDER, "LOCK ON" },
            { XINPUT_GAMEPAD_RIGHT_THUMB,    "DEFAULT CAMERA" },
            { XINPUT_GAMEPAD_BACK,           "TAUNT" },
            // { XINPUT_GAMEPAD_LEFT_TRIGGER,   "WEAPON CHANGE 1" },
            // { XINPUT_GAMEPAD_RIGHT_TRIGGER,  "WEAPON CHANGE 2 }
        };
        
        playerBindingsUI[currentPlayer][currentCharacter].clear();
        
		if (currentCharacter == 0) {
			for (const auto& binding : danteBindings) {
				playerBindingsUI[currentPlayer][currentCharacter].push_back({binding.button, binding.button, binding.name});
			}
		} else {
			for (const auto& binding : vergilBindings) {
				playerBindingsUI[currentPlayer][currentCharacter].push_back({binding.button, binding.button, binding.name});
			}
		}
    }
	//Commented out because siyan said to do so -Hitch
    //ImGui::End();
}

void GameplaySection() {
 	GeneralGameplayOptions();
	DanteGameplayOptions();
	VergilGameplayOptions();
	ExtraDifficultyGameplayOptions();
}

#pragma endregion

#pragma region Indicators



void RenderMainMenuInfo(IDXGISwapChain* pSwapChain) {
	static bool wasInMenu = false;
	static bool resized = false;
	ID3D11Device* pDevice = nullptr;
	pSwapChain->GetDevice(IID_PPV_ARGS(&pDevice));
	static const Texture2DD3D11 logo(g_Image_CrimsonMainLogo.GetRGBAData(), g_Image_CrimsonMainLogo.GetWidth(), g_Image_CrimsonMainLogo.GetHeight(), pDevice);
	static const Texture2DD3D11 vanillaLogo(g_Image_VanillaLogo.GetRGBAData(), g_Image_VanillaLogo.GetWidth(), g_Image_VanillaLogo.GetHeight(), pDevice);
	if (!resized) {
		g_Image_CrimsonMainLogo.Resize(1924.0f, 509.0f);
		resized = true;
	}
	auto textColor = ImColor(LerpScreenFade(UI::ColorToImVec4(IM_COL32(255, 255, 255, 255))));
	if (g_inMainMenu != 1) {
		// Reset fade when not in menu
		wasInMenu = false;
		return;
	}

	static float fadeTimer = 0.0f;
	static const float fadeDuration = 0.7f; // seconds

	// Reset fade when menu is entered
	if (!wasInMenu) {
		fadeTimer = 0.0f;
		wasInMenu = true;

	}
	
	// Advance fade timer
	float deltaTime = ImGui::GetIO().DeltaTime;
	if (fadeTimer < fadeDuration)
		fadeTimer += deltaTime;
	float fadeProgress = (std::min)(fadeTimer / fadeDuration, 1.0f);

	// Logo Window
	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;


	auto logoWidth = (logo.GetWidth() * 0.68f) * scaleFactorY;
	const Texture2DD3D11& shownLogo = activeCrimsonConfig.GUI.titleScreen == "Classic" ? vanillaLogo : logo;
	auto logoHeight = (logoWidth * shownLogo.GetHeight()) / shownLogo.GetWidth();
	ImVec2 logoWindowSize = ImVec2(logoWidth + 50.0f, logoHeight + 50.0f);
	ImVec2 logoWindowPos = ImVec2((g_uiSize.x - (logoWidth)) * 0.5f, 310.0 * scaleFactorY);
	auto logoSize = ImVec2(logoWindowPos.x + logoWidth, logoWindowPos.y + logoHeight);

	if (!CrimsonTitleScreen::IsQuitPromptOpen()) {
		ImGui::SetNextWindowPos(logoWindowPos);
		ImGui::SetNextWindowSize(logoWindowSize);

		ImGui::Begin("LogoWindow", nullptr, windowFlags);

		// Fade from white to normal color
		ImVec4 tintColor = ImLerp(ImVec4(1, 1, 1, 1), ImVec4(1, 1, 1, 1), fadeProgress); // default is white
		tintColor = ImVec4(1, 1, 1, fadeProgress);
		tintColor = LerpScreenFade(tintColor);
		ImGui::GetWindowDrawList()->AddImage(
			shownLogo,
			logoWindowPos,
			logoSize,
			ImVec2(0, 0), ImVec2(1, 1),
			ImGui::ColorConvertFloat4ToU32(tintColor)
		);

		ImGui::End();
	}

	//// C•Team 'A Berthrage Project' window
	//float cTeamBerthrageFontSize = 30.0f;
	//int cTeamBerthrageAlpha = static_cast<int>(fadeProgress * 255.0f);
	//ImFont* berthrageFont = UI::g_ImGuiFont_RussoOne[cTeamBerthrageFontSize];
	//float scaledFontSize = berthrageFont->FontSize * scaleFactorY;
	//auto cTeamBerthrageText = u8"C•Team Presents • A Berthrage Project";

	//// Calculate text size with scaling
	//ImVec2 cTeamBerthrageTextSize = berthrageFont->CalcTextSizeA(
	//	scaledFontSize, FLT_MAX, 0.0f, (const char*)cTeamBerthrageText
	//);

	//// Calculate centered position in screen space
	//ImVec2 berthrageTitleTextScreenPos = ImVec2(
	//	(g_renderSize.x - cTeamBerthrageTextSize.x) * 0.5f,
	//	logoWindowPos.y - (40.0f * scaleFactorY) // Y position as before
	//);

	//// Setup window (make sure it's big enough, but position doesn't matter for AddText)
	//ImVec2 cTeamBerthrageTextWindowSize = ImVec2(
	//	cTeamBerthrageTextSize.x + 20.0f * scaleFactorY,
	//	cTeamBerthrageTextSize.y + 20.0f * scaleFactorY
	//);
	//ImVec2 cTeamBerthrageTextWindowPos = ImVec2(
	//	berthrageTitleTextScreenPos.x - 10.0f * scaleFactorY,
	//	berthrageTitleTextScreenPos.y - 10.0f * scaleFactorY
	//);

	//ImGui::SetNextWindowPos(cTeamBerthrageTextWindowPos);
	//ImGui::SetNextWindowSize(cTeamBerthrageTextWindowSize);
	//ImGui::Begin("CTeamBerthrageProjectWindow", nullptr, windowFlags);

	//// Draw shadow
	//ImVec2 berthrageTitleTextShadowOffset = ImVec2(2.0f * scaleFactorY, 2.0f * scaleFactorY);
	//ImGui::GetWindowDrawList()->AddText(
	//	berthrageFont,
	//	scaledFontSize,
	//	berthrageTitleTextScreenPos + berthrageTitleTextShadowOffset,
	//	IM_COL32(0, 0, 0, cTeamBerthrageAlpha),
	//	(const char*)cTeamBerthrageText
	//);

	//// Draw normal text
	//ImGui::GetWindowDrawList()->AddText(
	//	berthrageFont,
	//	scaledFontSize,
	//	berthrageTitleTextScreenPos,
	//	IM_COL32(255, 255, 255, cTeamBerthrageAlpha),
	//	(const char*)cTeamBerthrageText
	//);

	//
	//ImGui::End();

	auto onNewGame = *reinterpret_cast<float*>(appBaseAddr + 0xC0D1E0);
	if (onNewGame != 0.0f) {
		// Game Mode Text Window
		float gameModeFontSize = 55.0f;
		//ImGui::PushStyleColor(ImGuiCol_Text, *reinterpret_cast<ImVec4*>(&gameModeData.colors[activeCrimsonGameplay.GameMode.preset]));
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat256);
		std::string gameModeText = gameModeData.names[activeCrimsonGameplay.GameMode.preset];
		ImVec2 gameModeTextSize = ImGui::CalcTextSize(gameModeText.c_str());
		ImVec2 gameModeTextSizeWindowSize = ImVec2((gameModeTextSize.x + 20.0f) * scaleFactorY, 100.0f * scaleFactorY);
		ImVec2 gameModeTextSizeWindowPos = ImVec2(-5.0f * scaleFactorY, 869.0f * scaleFactorY);

		ImVec2 gameModeGradientSize = ImVec2((700.0f) * scaleFactorY, 69.0f * scaleFactorY);
		ImVec2 gameModeGradientPos = ImVec2((g_uiSize.x) * 0.0f, 869.0f * scaleFactorY);
		if (gameModeTextSizeWindowSize.x < gameModeGradientSize.x) {
			gameModeTextSizeWindowSize.x = gameModeGradientSize.x + 5.0f;
		}
		ImGui::SetNextWindowPos(gameModeTextSizeWindowPos);
		ImGui::SetNextWindowSize(gameModeTextSizeWindowSize);

		ImGui::Begin("GameModeTextWindow", nullptr, windowFlags);
		ImGui::SetWindowFontScale(scaleFactorY);
		ImDrawList* drawList = ImGui::GetWindowDrawList();
		static ImU32 styleswitchcolor = 0xE8BA18FF;
		static ImU32 vanillacolor = 0xBDC0C1FF;
		// Draw shadow
		ImU32 gradientColor = gameModeData.colors[activeCrimsonGameplay.GameMode.preset];
		if (activeCrimsonGameplay.GameMode.preset == GAMEMODEPRESETS::VANILLA) {
			gradientColor = vanillacolor;
		}
		if (activeCrimsonGameplay.GameMode.preset == GAMEMODEPRESETS::STYLE_SWITCHER) {
			gradientColor = styleswitchcolor;
		}
		ImVec2 gamemodeTextShadowOffset = ImVec2(6.0f * scaleFactorY, 6.0f * scaleFactorY);
		ImVec2 gamemodePadding = ImVec2(15.0f * scaleFactorY, 8.0f * scaleFactorY);
		auto gradientaddr = CrimsonHUD::getCrimsonGradient();
		if (gradientaddr != nullptr) {
			ImGui::GetWindowDrawList()->AddImage(
				gradientaddr->GetTexture(),
				gameModeGradientPos,
				ImVec2(gameModeGradientPos.x + gameModeGradientSize.x, gameModeGradientPos.y + gameModeGradientSize.y),
				ImVec2(0, 0), ImVec2(1, 1),
				ImColor(LerpScreenFade(UI::ColorToImVec4(gradientColor)))

			);
		}
		ImGui::GetWindowDrawList()->AddText(
			UI::g_ImGuiFont_Benguiat256,
			gameModeFontSize * scaleFactorY,
			gameModeTextSizeWindowPos + gamemodeTextShadowOffset + gamemodePadding,
			IM_COL32(0, 0, 0, 155),
			gameModeText.c_str()
		);

		ImGui::GetWindowDrawList()->AddText(
			UI::g_ImGuiFont_Benguiat256,
			gameModeFontSize * scaleFactorY,
			gameModeTextSizeWindowPos + gamemodePadding,
			ImColor(LerpScreenFade(ImVec4(1, 1, 1, 1))),
			gameModeText.c_str()
		);

		//ImGui::PopStyleColor();
		ImGui::PopFont();

		ImGui::End();
	}
	

	const float legalFontSize = 20.0f;

	// Version Text Window
	float versionFontSize = legalFontSize;
	ImFont* versionFont = UI::g_ImGuiFont_Benguiat[versionFontSize];
	float versionScaledFontSize = versionFont->FontSize * scaleFactorY;
	ImGui::PushFont(versionFont);

	const char* versionText = CrimsonVersion::Text();

	// Calculate text size
	ImVec2 versionTextSize = ImGui::CalcTextSize(versionText);
	ImVec2 versionTextSizeWindowSize = ImVec2((versionTextSize.x + 20.0f) * scaleFactorY, 100.0f * scaleFactorY);

	// Clamp the render width to a maximum of 1920.0f
	float clampedRenderWidth = (std::min)(g_uiSize.x, 1920.0f);

	// Calculate the center position for a 16:9 aspect ratio
	float aspectRatio = 16.0f / 9.0f;
	float targetHeight = clampedRenderWidth / aspectRatio; // Height based on 16:9 aspect ratio

	// Calculate the center position
	float centerX = (clampedRenderWidth / 2.0f) * scaleFactorY;
	float centerY = targetHeight / 2.0f;

	// Offset the position to align the text correctly
	ImVec2 versionTextSizeWindowPos = ImVec2(
		centerX + (800.0f * scaleFactorY), // Center horizontally
		979.0f * scaleFactorY // Center vertically
	);

	// Ensure the position stays within bounds
	versionTextSizeWindowPos.x = std::clamp(versionTextSizeWindowPos.x, 0.0f, (std::max)(0.0f, g_uiSize.x - versionTextSizeWindowSize.x));
	versionTextSizeWindowPos.y = (std::max)(0.0f, versionTextSizeWindowPos.y);

	// Set the window position and size
	ImGui::SetNextWindowPos(versionTextSizeWindowPos);
	ImGui::SetNextWindowSize(versionTextSizeWindowSize);

	ImGui::Begin("VersionTextWindow", nullptr, windowFlags);

	ImGui::SetWindowFontScale(scaleFactorY);
	ImVec2 versionTextScreenPos = ImGui::GetCursorScreenPos();
	ImVec2 versionTextShadowOffset = ImVec2(2.0f * scaleFactorY, 2.0f * scaleFactorY);
	ImDrawList* versionDrawList = ImGui::GetWindowDrawList();
	versionDrawList->AddText(
		versionFont,
		versionScaledFontSize,
		versionTextScreenPos + versionTextShadowOffset,
		IM_COL32(0, 0, 0, 255),
		versionText
	);
	versionDrawList->AddText(
		versionFont,
		versionScaledFontSize,
		versionTextScreenPos,
		ImColor(LerpScreenFade(ImVec4(0.46f, 0.46f, 0.46f, 1.0f))),
		versionText
	);


	ImGui::End();
	ImGui::PopFont();

	// GUI Hotket Text Window
	static bool guiHotkeyRun = false;
	float guiKeyFontSize = 24.0f;
	if (!guiHotkeyRun) keyBindings[0].UpdateBuffer(keyBindings[0].mainInfo, keyBindings[0].activeKeyData);
	
	float guiHotkeyFontSize = 24.0f;
	int guiHotkeyAlpha = 255; // Fixed alpha

	ImFont* guiHotkeyFont = UI::g_ImGuiFont_Benguiat[guiHotkeyFontSize];
	float guiHotkeyScaledFontSize = guiHotkeyFont->FontSize * scaleFactorY;

	auto guiHotkey = keyBindings[0].mainInfo.buffer;
	std::string guiHotkeyTextKeyboard = "" + (std::string)guiHotkey;
	std::string guiHotkeyTextComplete = guiHotkeyTextKeyboard + "/LS + RS:\nTOGGLE OVERLAY";
	std::string guiHotkeyTextKeyboardOnly = "" + (std::string)keyBindings[0].mainInfo.buffer + ":\nTOGGLE OVERLAY";
	ImVec2 guiTextSize = ImGui::CalcTextSize(guiHotkeyTextComplete.c_str());
	ImVec2 guiTextSize2 = ImGui::CalcTextSize(guiHotkeyTextKeyboardOnly.c_str());

	// Calculate text size with scaling
	ImVec2 guiHotkeyTextCompleteSize = guiHotkeyFont->CalcTextSizeA(
		guiHotkeyScaledFontSize, FLT_MAX, 0.0f, guiHotkeyTextComplete.c_str()
	);
	ImVec2 guiHotkeyTextKeyboardOnlySize = guiHotkeyFont->CalcTextSizeA(
		guiHotkeyScaledFontSize, FLT_MAX, 0.0f, guiHotkeyTextKeyboardOnly.c_str()
	);

	// Choose which text to use
	bool useKeyboardOnly = activeCrimsonConfig.GUI.disableGamepadShortcut;
	const char* guiHotkeyTextFinal = useKeyboardOnly ? guiHotkeyTextKeyboardOnly.c_str() : guiHotkeyTextComplete.c_str();
	ImVec2 guiHotkeyTextFinalSize = useKeyboardOnly ? guiHotkeyTextKeyboardOnlySize : guiHotkeyTextCompleteSize;

	// Calculate centered position in screen space
	ImVec2 guiHotkeyTextScreenPos = ImVec2(
		(g_uiSize.x - guiHotkeyTextFinalSize.x) * 0.97f,
		879.0f * scaleFactorY
	);

	// Setup window (make sure it's big enough, but position doesn't matter for AddText)
	ImVec2 guiHotkeyWindowSize = ImVec2(
		guiHotkeyTextFinalSize.x + 20.0f * scaleFactorY,
		guiHotkeyTextFinalSize.y + 20.0f * scaleFactorY
	);
	ImVec2 guiHotkeyWindowPos = ImVec2(
		guiHotkeyTextScreenPos.x - 10.0f * scaleFactorY,
		guiHotkeyTextScreenPos.y - 10.0f * scaleFactorY
	);

	ImGui::SetNextWindowPos(guiHotkeyWindowPos);
	ImGui::SetNextWindowSize(guiHotkeyWindowSize);
	ImGui::Begin("GuiKeyTextWindow", nullptr, windowFlags);

	// Draw shadow
	ImVec2 guiHotkeyTextShadowOffset = ImVec2(2.0f * scaleFactorY, 2.0f * scaleFactorY);
	ImGui::GetWindowDrawList()->AddText(
		guiHotkeyFont,
		guiHotkeyScaledFontSize,
		guiHotkeyTextScreenPos + guiHotkeyTextShadowOffset,
		IM_COL32(0, 0, 0, guiHotkeyAlpha),
		guiHotkeyTextFinal
	);

	// Draw normal text
	ImGui::GetWindowDrawList()->AddText(
		guiHotkeyFont,
		guiHotkeyScaledFontSize,
		guiHotkeyTextScreenPos,
		ImColor(LerpScreenFade(ImVec4(0.46, 0.46, 0.46, 1))),
		guiHotkeyTextFinal
	);

	ImGui::End();

	// Credits Text Window
	float creditsFontSize = 20.0f;
	float creditsCapCoFontSize = legalFontSize;
	auto OGcreditsText = u8"©CAPCOM CO., LTD. 2005, 2018 ALL RIGHTS RESERVED./ILLUSTRATIONS: Kazuma Kaneko/ATLUS";
	auto creditsText = u8"C•TEAM • PROJECT CRIMSON • DIRECTED BY BERTHRAGE • © 2025";
	auto creditsCapCo = "DEVIL MAY CRY IS A PROPERTY OF CAPCOM CO., LTD. ALL ASSETS BELONG TO THEIR RESPECTIVE OWNERS.";

	// Calculate text sizes with correct fonts
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[creditsFontSize]);
	ImVec2 OGcreditsTextSize = ImGui::CalcTextSize((const char*)OGcreditsText);
	ImVec2 creditsTextSize = ImGui::CalcTextSize((const char*)creditsText);
	ImGui::PopFont();

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[creditsCapCoFontSize]);
	ImVec2 creditsCapCoSize = ImGui::CalcTextSize(creditsCapCo);
	ImGui::PopFont();

	ImVec2 creditsWindowSize = ImVec2(
		g_uiSize.x,
		180.0f * scaleFactorY
	);
	ImVec2 creditsWindowPos = ImVec2(
		(g_uiSize.x - (creditsWindowSize.x)) * 0.5f,
		940.0f * scaleFactorY
	);

	ImGui::SetNextWindowPos(creditsWindowPos);
	ImGui::SetNextWindowSize(creditsWindowSize);

	// Main credits text (centered)

	ImGui::Begin("CreditsTextWindow", nullptr, windowFlags);

	// Main credits text (centered)
	ImFont* creditsFont = UI::g_ImGuiFont_Benguiat[creditsFontSize];
	float creditsScaledFontSize = creditsFont->FontSize * scaleFactorY;
	ImVec2 OGcreditsTextSizeScaled = creditsFont->CalcTextSizeA(
		creditsScaledFontSize, FLT_MAX, 0.0f, (const char*)OGcreditsText
	);

	ImVec2 creditsTextSizeScaled = creditsFont->CalcTextSizeA(
		creditsScaledFontSize, FLT_MAX, 0.0f, (const char*)creditsText
	);

	ImVec2 OGcreditsTextScreenPos = ImVec2(
		(g_uiSize.x - OGcreditsTextSizeScaled.x) * 0.5f,
		creditsWindowPos.y + ImGui::GetCursorPosY()
	);

	ImVec2 creditsTextScreenPos = ImVec2(
		(g_uiSize.x - creditsTextSizeScaled.x) * 0.5f,
		creditsWindowPos.y + ImGui::GetCursorPosY()+ OGcreditsTextSizeScaled.y
	);

	// Draw shadow
	ImVec2 creditsTextShadowOffset = ImVec2(2.0f * scaleFactorY, 2.0f * scaleFactorY);

	ImGui::GetWindowDrawList()->AddText(
		creditsFont,
		creditsScaledFontSize,
		OGcreditsTextScreenPos + creditsTextShadowOffset,
		IM_COL32(0, 0, 0, 255),
		(const char*)OGcreditsText
	);
	//ImGui::GetColorU32()
	// 
	// Draw main text

	ImGui::GetWindowDrawList()->AddText(
		creditsFont,
		creditsScaledFontSize,
		OGcreditsTextScreenPos,
		ImColor(LerpScreenFade(ImGui::GetStyleColorVec4(ImGuiCol_Text))),
		(const char*)OGcreditsText
	);

	ImGui::GetWindowDrawList()->AddText(
		creditsFont,
		creditsScaledFontSize,
		creditsTextScreenPos + creditsTextShadowOffset,
		IM_COL32(0, 0, 0, 255),
		(const char*)creditsText
	);
	// Draw main text
	ImGui::GetWindowDrawList()->AddText(
		creditsFont,
		creditsScaledFontSize,
		creditsTextScreenPos,
		ImColor(LerpScreenFade(ImGui::GetStyleColorVec4(ImGuiCol_Text))),
		(const char*)creditsText
	);


	// CapCo copyright (smaller, centered)
	ImFont* capcoFont = UI::g_ImGuiFont_Benguiat[creditsCapCoFontSize];
	float capcoScaledFontSize = capcoFont->FontSize * scaleFactorY;
	ImVec2 capcoTextSizeScaled = capcoFont->CalcTextSizeA(
		capcoScaledFontSize, FLT_MAX, 0.0f, creditsCapCo
	);
	ImVec2 capcoTextScreenPos = ImVec2(
		(g_uiSize.x - capcoTextSizeScaled.x) * 0.5f,
		creditsWindowPos.y + ImGui::GetCursorPosY() + OGcreditsTextSizeScaled.y + creditsTextSizeScaled.y
	);

	// Draw CapCo main text
	ImGui::GetWindowDrawList()->AddText(
		capcoFont,
		capcoScaledFontSize,
		capcoTextScreenPos,
		ImColor(LerpScreenFade(ImGui::GetStyleColorVec4(ImGuiCol_Text))),
		creditsCapCo
	);

	ImGui::End();
}

#pragma endregion

#pragma region Hotkeys

// @Move

void ReloadRoom() {
    if (!InGame()) {
        return;
    }

    auto pool_12898 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    if (!pool_12898 || !pool_12898[8]) {
        return;
    }
    auto& eventData = *reinterpret_cast<EventData*>(pool_12898[8]);

    auto pool_12959 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    if (!pool_12959 || !pool_12959[12]) {
        return;
    }
    auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_12959[12]);


    nextEventData.room     = static_cast<uint16>(eventData.room);
    nextEventData.position = static_cast<uint16>(eventData.position);


    eventData.event = EVENT::TELEPORT;
}

void FreezeEnemies() {
	if (!InGame()) {
		return;
	}
	if (activeCrimsonGameplay.Cheats.Speed.enemy != 0.0f) {
		activeCrimsonGameplay.Cheats.General.customSpeed = true;
		activeCrimsonGameplay.Cheats.Speed.enemy = 0.0f;
		cheatsPopUp.cheatText = "Toggled Freeze Enemies On";
	}
	else {
		activeCrimsonGameplay.Cheats.General.customSpeed = queuedCrimsonGameplay.Cheats.General.customSpeed;
		activeCrimsonGameplay.Cheats.Speed.enemy = queuedCrimsonGameplay.Cheats.Speed.enemy;
		cheatsPopUp.cheatText = "Toggled Freeze Enemies Off";
	}
	if (activeCrimsonConfig.GUI.sounds) FMOD_PlaySound(0, 25);
	cheatsPopUp.showPopUp = true;
}


void MoveToMainActor() {
    if (!activeConfig.Actor.enable || !InGame()) {
        return;
    }

    LogFunction();


    byte8* mainActorBaseAddr = 0;

    {
        auto& playerData = GetPlayerData(0);

        auto& characterData = GetCharacterData(0, playerData.characterIndex, ENTITY::MAIN);
        auto& newActorData  = GetNewActorData(0, playerData.characterIndex, ENTITY::MAIN);

        auto& activeCharacterData = GetCharacterData(0, playerData.activeCharacterIndex, ENTITY::MAIN);
        auto& activeNewActorData  = GetNewActorData(0, playerData.activeCharacterIndex, ENTITY::MAIN);

        auto& leadCharacterData = GetCharacterData(0, 0, ENTITY::MAIN);
        auto& leadNewActorData  = GetNewActorData(0, 0, ENTITY::MAIN);

        auto& mainCharacterData = GetCharacterData(0, playerData.characterIndex, ENTITY::MAIN);
        auto& mainNewActorData  = GetNewActorData(0, playerData.characterIndex, ENTITY::MAIN);


        mainActorBaseAddr = activeNewActorData.baseAddr;
    }

    if (!mainActorBaseAddr) {
        return;
    }
    auto& mainActorData = *reinterpret_cast<PlayerActorData*>(mainActorBaseAddr);


    old_for_each(uint8, playerIndex, 1, activeConfig.Actor.playerCount) {
        auto& playerData = GetActivePlayerData(playerIndex);

		old_for_all(uint8, characterIndex, playerData.getCharacterCount()) {
            old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                auto& playerData = GetPlayerData(playerIndex);

                auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);
                auto& newActorData  = GetNewActorData(playerIndex, characterIndex, entityIndex);

                auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
                auto& activeNewActorData  = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

                auto& leadCharacterData = GetCharacterData(playerIndex, 0, ENTITY::MAIN);
                auto& leadNewActorData  = GetNewActorData(playerIndex, 0, ENTITY::MAIN);

                auto& mainCharacterData = GetCharacterData(playerIndex, characterIndex, ENTITY::MAIN);
                auto& mainNewActorData  = GetNewActorData(playerIndex, characterIndex, ENTITY::MAIN);


                if (!newActorData.baseAddr) {
                    continue;
                }
                auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

                actorData.position = mainActorData.position;
            }
        }
    }
}


void ToggleInfiniteHealth() {

    if (activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable || activeCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable) {
		//activeCrimsonGameplay.Cheats.Training.infiniteHP = false;
		activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable = false;
		activeCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable = false;
		cheatsPopUp.cheatText = "Toggled Infinite HP Off";
    } else {
		activeCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable = true;
		activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable = true;
		cheatsPopUp.cheatText = "Toggled Infinite HP On";
    }
	if (activeCrimsonConfig.GUI.sounds) FMOD_PlaySound(0, 25); 

    //ToggleInfiniteHitPoints(activeCrimsonGameplay.Cheats.Training.infiniteHP);
	cheatsPopUp.showPopUp = true;
}

void ToggleOneHitKill() {
	static bool toggled = activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult == 9999.0f ? true : false;

	if (!toggled) {
		toggled = true;
		activeCrimsonGameplay.Cheats.General.customDamage = true;
		activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 9999.0f;
		activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable = false;
		cheatsPopUp.cheatText = "Toggled One Hit Kill On";
	} else {
		toggled = false;
		activeCrimsonGameplay.Cheats.General.customDamage = queuedCrimsonGameplay.Gameplay.General.multiplayerDamageScaling;
		activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = defaultCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult;
		//if it's on in the trainer GUI, this should toggle it back on.
		if (queuedCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable) {
			activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable = true;
		}
		//this should trigger only when the hotkey for inf hp is set.
		if (!queuedCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable && activeCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable)
			activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable = true;
		
		cheatsPopUp.cheatText = "Toggled One Hit Kill Off";
	}
	if (activeCrimsonConfig.GUI.sounds) FMOD_PlaySound(0, 25); 
	cheatsPopUp.showPopUp = true;
}

void GamepadToggleShowMain() {

	if (activeCrimsonConfig.GUI.disableGamepadShortcut) {
		return;
	}

	// Up to 4 XInput-mapped + 8 SDL controllers
	static bool gamepadCombinationMainRelease[4 + 8] = { false };

	//prevents double toggle
	bool updatinggui = false;

	auto checkPad = [&](SDL_Gamepad* pad, int releaseIndex) {
		if (!pad) return;

		bool combination = (
			CrimsonSDL::IsGamepadButtonDown(pad, SDL_GamepadButton::SDL_GAMEPAD_BUTTON_LEFT_STICK) &&
			CrimsonSDL::IsGamepadButtonDown(pad, SDL_GamepadButton::SDL_GAMEPAD_BUTTON_RIGHT_STICK) &&
			!CrimsonSDL::IsGamepadButtonDown(pad, SDL_GamepadButton::SDL_GAMEPAD_BUTTON_TOUCHPAD)
			);

		// Combination pressed and was not pressed before, toggle GUI and set window focus
		if (combination && !g_showMain && gamepadCombinationMainRelease[releaseIndex]) {
			if(!updatinggui){
				updatinggui = true;
				ToggleCrimsonGUI();
				ImGui::SetWindowFocus(DMC3C_TITLE);
			}
			gamepadCombinationMainRelease[releaseIndex] = false;
		}

		// Combination released, update release state
		if (!combination && !gamepadCombinationMainRelease[releaseIndex]) {
			gamepadCombinationMainRelease[releaseIndex] = true;
		}

		// Combination pressed, GUI shown, and was not pressed before, toggle GUI
		if (combination && g_showMain && gamepadCombinationMainRelease[releaseIndex]) {
			if (!updatinggui) {
				updatinggui = true;
				ToggleCrimsonGUI();
			}
			gamepadCombinationMainRelease[releaseIndex] = false;
		}
	};

	// Check XInput-mapped controllers (physical slots 0-3)
	for (int i = 0; i < 4; ++i) {
		checkPad(CrimsonSDL::sdlGamepadByXiSlot[i], i);
	}

	// Check SDL-only controllers (extras)
	for (size_t i = 0; i < CrimsonSDL::sdlGamepadsExtra.size() && i < 8; ++i) {
		checkPad(CrimsonSDL::sdlGamepadsExtra[i], (int)(4 + i));
	}


}

void ToggleMultiplayerCamera() {
	if (!InGame() || activeConfig.Actor.playerCount < 2) {
		return;
	}

	g_multiplayerCameraMode = (g_multiplayerCameraMode + 1) % MULTIPLAYERCAMERA::COUNT;

	cheatsPopUp.cheatText = multiplayerCameraPopUpTexts[g_multiplayerCameraMode];
	if (activeCrimsonConfig.GUI.sounds) FMOD_PlaySound(0, 25);
	cheatsPopUp.showPopUp = true;
}

std::vector<KeyBinding> keyBindings = {
    {
        "Toggle Crimson Overlay",
        activeConfig.keyData[0],
        queuedConfig.keyData[0],
        defaultConfig.keyData[0],
        ToggleCrimsonGUI,
    },
	{"Toggle Infinite Health Points", activeConfig.keyData[1], queuedConfig.keyData[1], defaultConfig.keyData[1], ToggleInfiniteHealth},
	{"Toggle One Hit Kill", activeConfig.keyData[2], queuedConfig.keyData[2], defaultConfig.keyData[2], ToggleOneHitKill},
    {"Reload Room", activeConfig.keyData[3], queuedConfig.keyData[3], defaultConfig.keyData[3], ReloadRoom},
    {"Move To Main Character", activeConfig.keyData[4], queuedConfig.keyData[4], defaultConfig.keyData[4], MoveToMainActor},
	{"Freeze Enemies", activeConfig.keyData[5], queuedConfig.keyData[5], defaultConfig.keyData[5], FreezeEnemies},
	{"Toggle Multiplayer Camera", activeConfig.keyData[6], queuedConfig.keyData[6], defaultConfig.keyData[6], ToggleMultiplayerCamera},
	{"Previous Music Switcher Song", activeConfig.keyData[7], queuedConfig.keyData[7], defaultConfig.keyData[7], MusicSwitcherPreviousSong},
	{"Next Music Switcher Song", activeConfig.keyData[8], queuedConfig.keyData[8], defaultConfig.keyData[8], MusicSwitcherSkipSong},
	
};

void HotkeysSection() {
	auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;

	GUI_Title("KEYBOARD HOTKEYS");

	ImGui::PushStyleColor(ImGuiCol_Button, UI::SwapColorEndianness(0x333642FF));

	bool condition = false;

	for_all(index, keyBindings.size()) {
		auto& keyBinding = keyBindings[index];

		if (keyBinding.showPopup) {
			condition = true;

			break;
		}
	}

	GUI_PushDisable(condition);

	ImVec2 startPos = ImGui::GetCursorScreenPos();

	// The list grew past what a 120 px row can cover, so the step shrinks with the
	// count instead of pushing the last rows out of the widget area.
	const float rowStep   = 120.0f * scaleFactorY;
	const float available = ImGui::GetContentRegionAvail().y;
	const float step      = (available > 0.0f && keyBindings.size() * rowStep > available)
		? available / (float)keyBindings.size()
		: rowStep;

	for_all(index, keyBindings.size()) {
		auto& keyBinding = keyBindings[index];

		ImGui::SetCursorScreenPos(startPos);
		keyBinding.Main();

		startPos.y += step; // <- matches ImVec2{300 * scaleFactorY, 100 * scaleFactorY} from the keybinding's button height
	}

	GUI_PopDisable(condition);
	ImGui::PopStyleColor();
}

void CommonCheatsSection() {
	TrainingSection();
	CustomDamageSection();
	CustomSpeedSection();
	CustomMobilitySection();
	MiscCheatsSection();
	//if constexpr (debug) {
	DebugSection();
	//}
	//Repair();
}

void CharacterCheatsSection() {
	DanteCheatOptions();
	VergilCheatOptions();
	LegacyDDMKCharactersSection();
}

void PreventEmptyCrimsonGUIHotkey() {
	if (queuedConfig.keyData[0].IsEmpty()) {
		queuedConfig.keyData[0] = defaultConfig.keyData[0];
	}
}

//void CloseTraining() {
//	g_showTraining = false;
//	if (g_scene == SCENE::GAME) {
//		PlayTrack("");
//	}
//}

void TrainingWindow() {
	static bool run = false;
	static std::chrono::steady_clock::time_point trainingOpenedTime;
	static bool trainingCooldownActive = false;

	//if (!g_showTraining) {
		run = false;
		trainingCooldownActive = false;
		return;
	//}
	auto& io = ImGui::GetIO();

	auto missionDataPtr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!missionDataPtr) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(missionDataPtr);
	auto& queuedMissionActorData = *reinterpret_cast<QueuedMissionActorData*>(missionDataPtr + 0xC0);
	auto& activeMissionActorData = *reinterpret_cast<ActiveMissionActorData*>(missionDataPtr + 0x16C);

	bool unlockDevilTrigger = (activeMissionActorData.maxMagicPoints >= 3000);

	if (!run) {
		// TODO: Play Divine Statue Track - Mia
		//PlayTrack("afs/sound/Jikushinzou.ogg");
		run = true;
		trainingOpenedTime = std::chrono::steady_clock::now();
		trainingCooldownActive = true;
	}

	// Check if cooldown has expired (0.2 seconds)
	if (trainingCooldownActive) {
		auto now = std::chrono::steady_clock::now();
		auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - trainingOpenedTime).count();
		if (elapsed >= 200) {
			trainingCooldownActive = false;
		}
	}

	float width = 1000 * scaleFactorY;
	float height = 900 * scaleFactorY;

	ImGui::SetNextWindowSize(ImVec2(width, height));
	ImGui::SetNextWindowPos(ImVec2(((g_uiSize.x - width) / 2), ((g_uiSize.y - height) / 2)));

	if (io.NavInputs[ImGuiNavInput_Cancel] && (io.NavInputsDownDuration[ImGuiNavInput_Cancel] == 0.0f)) {
		Log("controller back button");
		if (!io.NavVisible && !trainingCooldownActive) {
			//CloseShop();
			run = false;
			trainingCooldownActive = false;
		}
	}
	//Replace this with a map option at some point. 
	if (io.KeysDown[DI8::KEY::L] && (io.KeysDownDuration[DI8::KEY::L] == 0.0f)) {
		Log("keyboard back button");
		if (!trainingCooldownActive) {
			//CloseShop();
			run = false;
			trainingCooldownActive = false;
		}
	}

	if (ImGui::Begin("TrainingWindow", 0, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) {
		ImGui::SetWindowFontScale(scaleFactorY);
		if (GUI_Button("Close")) {
			if (!trainingCooldownActive) {
				//CloseShop();
				run = false;
				trainingCooldownActive = false;
			}
		}

		auto BACKGROUND_FADED_TEXT = u8"The Void";
		ImFont* fadedFont = UI::g_ImGuiFont_RussoOne256;
		float fadedFontSize = scaledFontSize * 4.8f;

		ImVec2 bgFadedTextSize = ImGui::CalcTextSize((const char*)BACKGROUND_FADED_TEXT,
			nullptr, false, fadedFontSize);

		// Get window position and size
		ImVec2 winPos = ImGui::GetWindowPos();
		ImVec2 winSize = ImGui::GetWindowSize();

		float rightMargin = 600.0f * scaleFactorY;

		float x = winPos.x + winSize.x - bgFadedTextSize.x - rightMargin;
		float y = winPos.y + 15.0f * scaleFactorY; // top margin

		// Only show Divinity Statue text if not in mission start scene

		ImGui::GetWindowDrawList()->AddText(
			fadedFont, fadedFontSize,
			ImVec2(x, y),
			UI::SwapColorEndianness(0xFFFFFF10),
			(const char*)BACKGROUND_FADED_TEXT
		);
		auto& defaultFontSize = UI::g_UIContext.DefaultFontSize;
		const float columnWidth = 0.5f * queuedConfig.globalScale;
		const float rowHeight = 40.0f * queuedConfig.globalScale;

		ImGui::PushFont(UI::g_ImGuiFont_RussoOne[defaultFontSize * 0.9f]);

		GUI_Title("TRAINING OPTIONS");

		{
			const float columnWidth = 0.5f * queuedConfig.globalScale;
			const float rowWidth = 40.0f * queuedConfig.globalScale * 0.5f;

			if (ImGui::BeginTable("TrainingCheatsOptionsTable", 3)) {

				ImGui::TableSetupColumn("b1", 0, columnWidth * 2.0f);
				ImGui::TableNextRow(0, rowWidth);
				ImGui::TableNextColumn();

				GUI_Checkbox2("Disable Player Damage", activeCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable, queuedCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable);
				ImGui::TableNextColumn();
				GUI_Checkbox2("Disable Enemy Damage", activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable, queuedCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable);

				ImGui::TableNextColumn();
				if (GUI_Checkbox2("Disable all damage", activeCrimsonGameplay.Cheats.Training.infiniteHP, queuedCrimsonGameplay.Cheats.Training.infiniteHP)) {
					ToggleInfiniteHitPoints(activeCrimsonGameplay.Cheats.Training.infiniteHP);
				}

				ImGui::TableNextColumn();

				if (GUI_Checkbox2("Infinite Devil Trigger", activeCrimsonGameplay.Cheats.Training.infiniteDT, queuedCrimsonGameplay.Cheats.Training.infiniteDT)) {
					ToggleInfiniteMagicPoints(activeCrimsonGameplay.Cheats.Training.infiniteDT);
				}

				ImGui::TableNextColumn();

				if (GUI_Checkbox2("Disable Regular Enemy Attacks", activeCrimsonGameplay.Cheats.Training.disableRegularEnemyAttacks, queuedCrimsonGameplay.Cheats.Training.disableRegularEnemyAttacks)) {
					CrimsonPatches::DisableRegularEnemyAttacks(activeCrimsonGameplay.Cheats.Training.disableRegularEnemyAttacks);
				}
				ImGui::SameLine();
				GUI_WIPButton();
				TooltipHelper("Does not work for all regular enemies.");

				ImGui::TableNextColumn();

				if (GUI_Checkbox2("Disable Timer", activeCrimsonGameplay.Cheats.Training.disableTimers, queuedCrimsonGameplay.Cheats.Training.disableTimers)) {
					ToggleDisableTimer(activeCrimsonGameplay.Cheats.Training.disableTimers);
				}
				ImGui::TableNextColumn();
				if (GUI_Checkbox2("Disable Soul Eater Invisibility", activeCrimsonGameplay.Cheats.Training.disableSoulEaterInvis, queuedCrimsonGameplay.Cheats.Training.disableSoulEaterInvis)) {
					CrimsonPatches::ToggleDisableSoulEaterInvis(activeCrimsonGameplay.Cheats.Training.disableSoulEaterInvis);
				}
				ImGui::TableNextColumn();
				if (GUI_Checkbox2("Increased Enemy Juggle Time", activeCrimsonGameplay.Cheats.Training.increasedEnemyJuggleTime, queuedCrimsonGameplay.Cheats.Training.increasedEnemyJuggleTime)) {
					CrimsonPatches::ToggleIncreasedEnemyJuggleTime(activeCrimsonGameplay.Cheats.Training.increasedEnemyJuggleTime);
				}
				TooltipHelper("Enemies stay in the air longer when juggled, air stagger is increased by 17%. Changes from the game mode preset are marked IJT on the Red Orb HUD and Mission Results.");
				//GUI_Checkbox("turn on void - debug, variable might be removed", CrimsonTrainingRoom::trainingRoomEnabled);
				//CrimsonTrainingRoom::DrawShopWidget();

				if (activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters) {
					ImGui::TableNextColumn();

					GUI_PushDisable(!activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters);
					if (GUI_Checkbox2("Infinite B. Lady Bullets", activeCrimsonGameplay.Cheats.Training.infiniteBossLadyBullets,
						queuedCrimsonGameplay.Cheats.Training.infiniteBossLadyBullets)) {
						ToggleInfiniteBullets(activeCrimsonGameplay.Cheats.Training.infiniteBossLadyBullets);
					}
					GUI_PopDisable(!activeCrimsonGameplay.Cheats.General.legacyDDMKCharacters);
					TooltipHelper("For Boss Lady (Legacy DDMK Character).");
				}


				ImGui::EndTable();
			}
		}

		ImGui::PopFont();

		if (ImGui::BeginTable("TeleporterTable", 2)) {
			ImGui::TableSetupColumn("c1", 0, columnWidth * 2.0f);
			ImGui::TableSetupColumn("c2", 0, columnWidth * 2.0f);

			ImGui::TableNextRow(0, rowHeight * 0.75f);
			ImGui::TableNextColumn();

			ImGui::PushFont(UI::g_ImGuiFont_RussoOne[defaultFontSize * 0.9f]);
			ImGui::Text("Room Settings");
			ImGui::PopFont();
			//CrimsonTrainingRoom::DrawRoomSelect();

			ImGui::TableNextColumn();
			ImGui::PushFont(UI::g_ImGuiFont_RussoOne[defaultFontSize * 0.9f]);
			ImGui::Text("Enemy Settings");
			ImGui::PopFont();
			if (GUI_Button("Holy Water"))
			{
				//UseHolyWater();
			}
			EnemySpawnerToolSection();
			ImGui::EndTable();

		}
		// 		for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; ++playerIndex) {
		// 			auto& gamepad = GetGamepad(playerIndex);
		// 
		// 			if ((gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION))) {
		// 				CloseShop();
		// 			}
		// 		}

		ImGui::End();
	}
}


#pragma endregion

#pragma region Main

void Main(IDXGISwapChain* pSwapChain) {
    if (!g_showMain) {
        return;
    }
    // ImGui::InputScalar("Heheheh", ImGuiDataType_U64, &g_SampleMod_ReturnAddr1);


    static bool doOnce = false;
	static std::thread versionCheckerThread;

	if (ImGuiBackFor(IMGUI_BACK::MAIN)) {
		CloseMain();
	}

    if (!doOnce) {
        doOnce = true;

        // Originally 800x725, or screenWidth / 2.4 x screenHeight / 1.4 for 1080p
		float width = (activeCrimsonConfig.System.windowSizeX != 9999.0f) ? activeCrimsonConfig.System.windowSizeX :g_uiSize.x / 1.40;
		float height = (activeCrimsonConfig.System.windowSizeY != 9999.0f) ? activeCrimsonConfig.System.windowSizeY : g_uiSize.y / 1.20;
		float xpos = (activeCrimsonConfig.System.windowPosX != 9999.0f) ? activeCrimsonConfig.System.windowPosX : g_uiSize.x *0.5f;
		float ypos = (activeCrimsonConfig.System.windowPosY != 9999.0f) ? activeCrimsonConfig.System.windowPosY : g_uiSize.y * 0.5f;


        ImGui::SetNextWindowSize(ImVec2(width, height));

        //((g_renderSize.x - width) / 3)

//         if constexpr (debug) {
//             ImGui::SetNextWindowPos(ImVec2(((g_renderSize.x) / 2), 100)); // Don't know why you'd spawn the screen that way
//         } else {
// 
        // CENTER MAIN SCREEN
		if (activeCrimsonConfig.System.windowPosX == 9999.0f && activeCrimsonConfig.System.windowPosY == 9999.0f) {
			ImGui::SetNextWindowPos(ImVec2(xpos, ypos), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
		}
		else {
			ImGui::SetNextWindowPos(ImVec2(xpos, ypos), ImGuiCond_Always, ImVec2(0.0f, 0.0f));
		}



        // ImGuiIO & io = ImGui::GetIO();
        // io.FontDefault = io.Fonts->Fonts[FONT::MAIN];
        // ImGui::PushFont(io.Fonts->Fonts[FONT::OVERLAY_8 + activeConfig.Tools.Overlay.fontSizeIndex]);

        // ImGui::SetCurrentFont(io.Fonts->Fonts[FONT::OVERLAY_8]);

		WebAPICalls::GetInstance().SetVersionCallback([&](WebAPIResult res, Version_t latestVersion) {
			    if (res == WebAPIResult::Success) {
					UI::g_UIContext.LatestVersion.Major = latestVersion.Major;
					UI::g_UIContext.LatestVersion.Minor = latestVersion.Minor;
					UI::g_UIContext.LatestVersion.PatchLetter = latestVersion.PatchLetter;

			    	UI::g_UIContext.LatestUpdateDate.Year = latestVersion.PublishTime.Local.tm_year + 1900;
			    	UI::g_UIContext.LatestUpdateDate.Month = latestVersion.PublishTime.Local.tm_mon + 1;
			    	UI::g_UIContext.LatestUpdateDate.Day = latestVersion.PublishTime.Local.tm_mday;

                    UI::g_UIContext.LatestVersionURL = latestVersion.DownloadURL;

					if (UI::g_UIContext.LatestVersion.Major > UI::g_UIContext.CurrentVersion.Major)
                    {
						UI::g_UIContext.NewVersionAvailable = true;
					}
					else if (UI::g_UIContext.LatestVersion.Major == UI::g_UIContext.CurrentVersion.Major &&
						        UI::g_UIContext.LatestVersion.Minor > UI::g_UIContext.CurrentVersion.Minor)
                    {
						UI::g_UIContext.NewVersionAvailable = true;
					}
                    else if (UI::g_UIContext.LatestVersion.Major == UI::g_UIContext.CurrentVersion.Major &&
                                UI::g_UIContext.LatestVersion.Minor == UI::g_UIContext.CurrentVersion.Minor &&
								(CrimsonVersion::previewNumber != 0 || UI::g_UIContext.LatestVersion.PatchLetter > UI::g_UIContext.CurrentVersion.PatchLetter))
                    {
                        UI::g_UIContext.NewVersionAvailable = true;
                    }
					else 
                    {
						UI::g_UIContext.NewVersionAvailable = false;
					}
                }

			    UI::versionCheckResult = res;
			}
		);

		WebAPICalls::GetInstance().SetPatronsCallback([&](WebAPIResult res, std::vector<Patron_t> patrons) {
			if (res == WebAPIResult::Success)
			{
				UI::g_UIContext.PatronsDT.clear();
				UI::g_UIContext.PatronsSDT.clear();
				UI::g_UIContext.PatronsLDK.clear();

				for (const auto &patron : patrons)
				{
					switch (patron.Tier)
					{
					case PatreonTiers_t::DT:
					{
						UI::g_UIContext.PatronsDT.push_back(patron.ShownName);

						// Set the name of the tier to be displayed
						UI::g_UIContext.TierNames[(size_t)patron.Tier] = patron.TierName;
					}
					break;

					case PatreonTiers_t::SDT:
					{
						UI::g_UIContext.PatronsSDT.push_back(patron.ShownName);

						// Set the name of the tier to be displayed
						UI::g_UIContext.TierNames[(size_t)patron.Tier] = patron.TierName;
					}
					break;

					case PatreonTiers_t::LDK:
					{
						UI::g_UIContext.PatronsLDK.push_back(patron.ShownName);

						// Set the name of the tier to be displayed
						UI::g_UIContext.TierNames[(size_t)patron.Tier] = patron.TierName;
					}
					break;

					default:
						break;
					}
				}

				UI::patronsQueueResult = res;
			}
			else
			{
				// API failed — use compiled-in data from src/patrons.json
				UI::LoadDefaultPatrons();
				UI::patronsQueueResult = WebAPIResult::Success;
			}
		}
		);

		versionCheckerThread = std::thread{
			[&] {
				WebAPICalls::GetInstance().QueueLatestRelease(60000);
                WebAPICalls::GetInstance().QueuePatrons(60000);
			}
		};
    }

    UI::DrawCrimson(pSwapChain, DMC3C_TITLE, &g_showMain);
}

static bool MainOverlayPageHasSidePanel(const UI::UIContext& context) {
	switch (context.SelectedTab) {
	case UI::UIContext::MainTabs::Player:
	case UI::UIContext::MainTabs::Quickplay:
	case UI::UIContext::MainTabs::MusicSwitcher:
		return true;

	case UI::UIContext::MainTabs::Options:
		return context.SelectedOptionsSubTab < UI::UIContext::OptionsSubTabs::Size;

	case UI::UIContext::MainTabs::CheatsAndDebug:
		return context.SelectedCheatsAndDebugSubTab < UI::UIContext::CheatsAndDebugSubTabs::Size;

	default:
		return false;
	}
}

static bool DrawOptionHelpBody() {
	if (!OptionHelpHasText()) {
		return false;
	}

	ImGui::TextWrapped("%s", OptionHelpGetText());
	return true;
}

static void DrawOptionHelpHeading(const char* defaultHeading, size_t fontSize) {
	OptionHelpApplyPending();
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[fontSize]);
	if (OptionHelpHasText() && OptionHelpHasHeading()) {
		ImGui::TextWrapped("%s", OptionHelpGetHeading());
	} else {
		ImGui::Text("%s", defaultHeading);
	}
	ImGui::PopFont();
}

void DrawMainContent(ID3D11Device* pDevice, UI::UIContext& context) {
	ImGuiWindow* cntWindow = ImGui::GetCurrentWindow();
	const ImRect cntRegion = cntWindow->Rect();
	const ImGuiStyle& style = ImGui::GetStyle();
	float scaleFactorY = ImGui::GetIO().DisplaySize.y / 1080;
	
	float scaledFontSize = context.DefaultFontSize * scaleFactorY;

	// Calculate base font size once - don't multiply by scale factor since that's handled by SetWindowFontScale
	float baseFontSize = context.DefaultFontSize;
	constexpr ImGuiWindowFlags widgetAreaFlags = ImGuiWindowFlags_AlwaysUseWindowPadding | ImGuiWindowFlags_VerticalScrollbarLeft;
	using OverlayPage = std::tuple<UI::UIContext::MainTabs, UI::UIContext::OptionsSubTabs, UI::UIContext::CheatsAndDebugSubTabs>;
	const OverlayPage overlayPage{
		context.SelectedTab,
		context.SelectedTab == UI::UIContext::MainTabs::Options ? context.SelectedOptionsSubTab : UI::UIContext::OptionsSubTabs::None,
		context.SelectedTab == UI::UIContext::MainTabs::CheatsAndDebug ? context.SelectedCheatsAndDebugSubTab : UI::UIContext::CheatsAndDebugSubTabs::None,
	};
	static OverlayPage previousOverlayPage{ UI::UIContext::MainTabs::None, UI::UIContext::OptionsSubTabs::None, UI::UIContext::CheatsAndDebugSubTabs::None };
	const bool pageChanged = overlayPage != previousOverlayPage;
	previousOverlayPage = overlayPage;
	OptionHelpBeginPanel(MainOverlayPageHasSidePanel(context), pageChanged);

	static bool uiElementsInitialized = false;
	if (!uiElementsInitialized) {
		size_t mainLogoWidth = size_t(scaledFontSize * 37.0f);

		g_Image_CrimsonMainLogo.ResizeByRatioW((uint32_t)mainLogoWidth);
		g_Image_VanillaLogo.ResizeByRatioW((uint32_t)mainLogoWidth);
		g_Image_StyleSwitcherLogo.ResizeByRatioW((uint32_t)mainLogoWidth);
		g_Image_SocialIcons.ResizeByRatioW(size_t(scaledFontSize * 10.0f));
		g_Image_SocialsTwitch.ResizeByRatioW(size_t(scaledFontSize * 10.0f));
		g_Image_SocialsBluesky.ResizeByRatioW(size_t(scaledFontSize * 10.0f));

		uiElementsInitialized = true;
	}

	

	switch (context.SelectedTab) {
	case UI::UIContext::MainTabs::GameMode:
	{
		// Reset font scaling for this tab since SetWindowFontScale was applied outside
		ImGui::SetWindowFontScale(1.0f);

		constexpr float align = 0.5f; // Center = 0.5f

		constexpr const char* MODE_SELECTION_TEXT = "Choose your desired Devil May Cry 3 version! GAME MODES govern your style of gameplay.\n"
			"This will affect the entire Gameplay Options globally and tag you at the Mission Result screen.\n\n"
			"If Gameplay Options diverge too much from any preset, the 'CUSTOM MODE' Game Mode will be selected instead automatically.\n";

		float width = ImGui::CalcTextSize(MODE_SELECTION_TEXT).x;

		ImGui::Text("");
		ImGui::Text("");

		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - width) * align);
		ImVec2 spacing = ImGui::GetStyle().ItemSpacing;
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(spacing.x, 0.3f * scaleFactorY));
		ImGui::TextWrapped(MODE_SELECTION_TEXT);
		ImGui::PopStyleVar();
		ImGui::Text("");

		// Use the base font size but apply the scale factor directly to compensate for the reset
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[baseFontSize * 1.7f]);

		float comboBoxWidth = width * 0.8f;

		struct GameModeEntry {
			std::string label;
			uint8 kind;
			uint8 mainMode;
			int savedIndex;
		};

		const auto& savedModes = CrimsonGameModes::GetSavedCustomModes();
		std::vector<GameModeEntry> gameModeEntries;
		gameModeEntries.reserve(3 + savedModes.size() + 1);

		for (uint8 i = 0; i < 3; ++i) {
			gameModeEntries.push_back({ gameModeData.names[i], 0, i, -1 });
		}
		for (int i = 0; i < static_cast<int>(savedModes.size()); ++i) {
			gameModeEntries.push_back({ CrimsonGameModes::GetCustomModeDisplayName(i), 1, 0, i });
		}

		const uint8 activeGameMode = activeCrimsonGameplay.GameMode.preset;
		const int activeCustomSlot = CrimsonGameModes::GetActiveCustomSlot();
		const bool savedCustomActive = activeGameMode == GAMEMODEPRESETS::CUSTOM
			&& activeCustomSlot >= 0
			&& activeCustomSlot < static_cast<int>(savedModes.size());

		if (activeGameMode == GAMEMODEPRESETS::CUSTOM && !savedCustomActive) {
			gameModeEntries.push_back({ gameModeData.names[GAMEMODEPRESETS::CUSTOM], 2, 0, -1 });
		}

		int selectedGameModeEntry = -1;
		if (activeGameMode < GAMEMODEPRESETS::CUSTOM) {
			selectedGameModeEntry = activeGameMode;
		} else if (savedCustomActive) {
			selectedGameModeEntry = 3 + activeCustomSlot;
		} else if (activeGameMode == GAMEMODEPRESETS::CUSTOM) {
			selectedGameModeEntry = static_cast<int>(gameModeEntries.size()) - 1;
		}

		ImGui::SetNextItemWidth(comboBoxWidth);

		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - comboBoxWidth) * align);

		ImU32 frameBG = 0;
		ImU32 frameBGHovered = 0;
		ImU32 textColor = 0;

		switch (context.SelectedGameMode) {
		case UI::UIContext::GameModes::Vanilla:
		{
			frameBG = UI::SwapColorEndianness(0xFFFFFFFF);
			frameBGHovered = UI::SwapColorEndianness(0xFFFFFFAA);
			textColor = ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_WindowBgText]);
		}
		break;

		case UI::UIContext::GameModes::StyleSwitcher:
		{
			frameBG = UI::SwapColorEndianness(0xE8BA18FF);
			frameBGHovered = UI::SwapColorEndianness(0xE8BA18AA);
			textColor = ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_WindowBgText]);
		}
		break;

		case UI::UIContext::GameModes::Crimson:
		{
			frameBG = UI::SwapColorEndianness(0xDA1B53FF);
			frameBGHovered = UI::SwapColorEndianness(0xDA1B53AA);
			textColor = UI::SwapColorEndianness(0xFFFFFFFF);
		}
		break;

		case UI::UIContext::GameModes::Custom:
		{
			frameBG = UI::SwapColorEndianness(0x4050FFFF);
			frameBGHovered = UI::SwapColorEndianness(0x4050FFAA);
			textColor = UI::SwapColorEndianness(0xFFFFFFFF);
		}
		break;

		default:
		{
			frameBG = UI::SwapColorEndianness(0xFFFFFFFF);
			frameBGHovered = UI::SwapColorEndianness(0xFFFFFFAA);
			textColor = ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_WindowBgText]);
		}
		break;
		}

		ImGui::PushStyleColor(ImGuiCol_FrameBg, frameBG);
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, frameBGHovered);
		ImGui::PushStyleColor(ImGuiCol_Text, textColor);;

		context.SelectedGameMode = (UI::UIContext::GameModes)activeCrimsonGameplay.GameMode.preset;
		const std::string previewString = (selectedGameModeEntry >= 0 && selectedGameModeEntry < static_cast<int>(gameModeEntries.size()))
			? gameModeEntries[selectedGameModeEntry].label
			: std::string("CUSTOM MODE");
		const char* previewValue = previewString.c_str();

		if (UI::BeginCombo("##Game Mode", previewValue, { 0.5f, 0.5f }, 0.9f)) {
			ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, { 0.5f, 0.5f });

			for (size_t i = 0; i < gameModeEntries.size(); i++) {
				ImU32 headerColor = 0;
				ImU32 headerHoveredColor = 0;
				ImU32 headerActiveColor = 0;
				ImU32 headerTextColor = 0;

				if (gameModeEntries[i].kind == 0) {
					switch (UI::UIContext::GameModes(gameModeEntries[i].mainMode)) {
					case UI::UIContext::GameModes::Vanilla:
					{
						headerColor = UI::SwapColorEndianness(0x979797FF);
						headerHoveredColor = UI::SwapColorEndianness(0x979797CC);
						headerActiveColor = UI::SwapColorEndianness(0x979797FF);
						headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
					}
					break;

					case UI::UIContext::GameModes::StyleSwitcher:
					{
						headerColor = UI::SwapColorEndianness(0x856E1CFF);
						headerHoveredColor = UI::SwapColorEndianness(0x856E1CCC);
						headerActiveColor = UI::SwapColorEndianness(0x856E1CFF);
						headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
					}
					break;

					case UI::UIContext::GameModes::Crimson:
					{
						headerColor = UI::SwapColorEndianness(0x821031FF);
						headerHoveredColor = UI::SwapColorEndianness(0x821031CC);
						headerActiveColor = UI::SwapColorEndianness(0x821031FF);
						headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
					}
					break;

					default:
					{
						headerColor = UI::SwapColorEndianness(0xB7B7B7FF);
						headerHoveredColor = UI::SwapColorEndianness(0xB7B7B7CC);
						headerActiveColor = UI::SwapColorEndianness(0xB7B7B7FF);
						headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
					}
					break;
					}
				} else {
					headerColor = UI::SwapColorEndianness(0x4050FFFF);
					headerHoveredColor = UI::SwapColorEndianness(0x4050FFCC);
					headerActiveColor = UI::SwapColorEndianness(0x4050FFFF);
					headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
				}

				ImGui::PushStyleColor(ImGuiCol_Header, headerColor);
				ImGui::PushStyleColor(ImGuiCol_HeaderHovered, headerHoveredColor);
				ImGui::PushStyleColor(ImGuiCol_HeaderActive, headerActiveColor);
				ImGui::PushStyleColor(ImGuiCol_Text, headerTextColor);

				bool isSelected = selectedGameModeEntry == static_cast<int>(i);

				if (ImGui::Selectable(gameModeEntries[i].label.c_str(), isSelected)) {
					s_gameModeCodeUi.actionError.clear();
					ClearGameModeActionFeedback();
					if (gameModeEntries[i].kind == 0) {
						const uint8 mainMode = gameModeEntries[i].mainMode;
						CrimsonGameModes::SetGameModePreset(mainMode);
						CrimsonGameplay::AdjustDMC4MobilitySettings();
						if (activeCrimsonConfig.VisualStyle.tieVisualStyleToGameMode) {
							CrimsonVisualStyle::SetVisualStylePreset(mainMode); // maps Vanilla->Classic, SS->Hybrid, Crimso->Modern
						}
						::GUI::save = true;
					} else if (gameModeEntries[i].kind == 1) {
						CrimsonGameModes::ApplyCustomMode(gameModeEntries[i].savedIndex);
						::GUI::save = true;
					}
				}

				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}

				ImGui::PopStyleColor(4);
			}

			ImGui::PopStyleVar();

			ImGui::EndCombo();
		}

		ImGui::PopStyleColor(3);
		ImGui::PopFont(); // Pop Benguiat[baseFontSize * 1.7f] from the Game Mode section above

		if (s_gameModeCodeUi.openNamePopup) {
			ImGui::OpenPopup("##GameModeNamePopup");
			s_gameModeCodeUi.openNamePopup = false;
		}

		if (ImGui::IsPopupOpen("##GameModeNamePopup")) {
			ImGui::SetNextWindowPos(ImVec2(g_uiSize.x * 0.5f, g_uiSize.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		}

		if (ImGui::BeginPopupModal("##GameModeNamePopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
			ImGui::SetWindowFontScale(scaleFactorY);
			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[baseFontSize * 1.1f]);
			ImGui::TextUnformatted(s_gameModeCodeUi.nameAction == GameModeNameAction::Rename ? "RENAME CUSTOM MODE" : "SAVE CUSTOM MODE");
			ImGui::PopFont();
			ImGui::Separator();
			ImGui::PushFont(UI::g_ImGuiFont_Roboto[baseFontSize * 0.9f]);
			ImGui::TextUnformatted("Name (without MODE):");
			ImGui::PushItemWidth(280.0f * scaleFactorY);
			if (ImGui::InputText("##CustomModeName", s_gameModeCodeUi.nameBuffer, sizeof(s_gameModeCodeUi.nameBuffer))) {
				s_gameModeCodeUi.nameError.clear();
			}
			ImGui::PopItemWidth();
			if (!s_gameModeCodeUi.nameError.empty()) {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.35f, 0.35f, 1.0f));
				ImGui::TextUnformatted(s_gameModeCodeUi.nameError.c_str());
				ImGui::PopStyleColor();
			}
			ImGui::Spacing();
			ImGui::PopFont();

			if (GUI_Button("SAVE")) {
				std::string error;
				bool saved = false;
				switch (s_gameModeCodeUi.nameAction) {
				case GameModeNameAction::SaveCurrent:
					saved = CrimsonGameModes::SaveCurrentAsCustomMode(s_gameModeCodeUi.nameBuffer, &error);
					break;
				case GameModeNameAction::SavePreview:
					saved = CrimsonGameModes::SaveCustomModeFromResult(s_gameModeCodeUi.nameBuffer, s_gameModeCodeUi.savedPreview, &error);
					break;
				case GameModeNameAction::Rename:
					saved = CrimsonGameModes::RenameCustomMode(s_gameModeCodeUi.renameSlot, s_gameModeCodeUi.nameBuffer, &error);
					break;
				default:
					break;
				}
				if (saved) {
					ImGui::CloseCurrentPopup();
				} else {
					s_gameModeCodeUi.nameError = error.empty() ? "Could not save custom mode." : error;
				}
			}
			ImGui::SameLine();
			if (GUI_Button("CANCEL")) {
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}

		if (s_gameModeCodeUi.openPastePopup) {
			ImGui::OpenPopup("##GameModePastePopup");
			s_gameModeCodeUi.openPastePopup = false;
		}

		if (ImGui::IsPopupOpen("##GameModePastePopup")) {
			ImGui::SetNextWindowPos(ImVec2(g_uiSize.x * 0.5f, g_uiSize.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		}

		if (ImGui::BeginPopupModal("##GameModePastePopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
			ImGui::SetWindowFontScale(scaleFactorY);
			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[baseFontSize * 1.1f]);
			ImGui::TextUnformatted("PASTE MODE CODE");
			ImGui::PopFont();
			ImGui::Separator();
			ImGui::PushFont(UI::g_ImGuiFont_Roboto[baseFontSize * 0.9f]);

			const bool hasHeader = s_gameModeCodeUi.pasteResult.ok
				|| s_gameModeCodeUi.pasteResult.checksumFailed
				|| s_gameModeCodeUi.pasteResult.unknownVersion;

			if (s_gameModeCodeUi.pasteResult.checksumFailed) {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.35f, 0.35f, 1.0f));
				ImGui::TextUnformatted("Checksum failed");
				ImGui::PopStyleColor();
			}
			if (s_gameModeCodeUi.pasteResult.unknownVersion) {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.35f, 0.35f, 1.0f));
				ImGui::Text("Unknown version (%u)", static_cast<unsigned int>(s_gameModeCodeUi.pasteResult.version));
				ImGui::PopStyleColor();
			}
			if (s_gameModeCodeUi.pasteResult.invalidFormat) {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.35f, 0.35f, 1.0f));
				ImGui::TextUnformatted("Invalid mode code");
				ImGui::PopStyleColor();
			}
			if (hasHeader) {
				ImGui::Text("Base mode: %s", CrimsonGameModeCodes::GetBaseModeName(s_gameModeCodeUi.pasteResult.baseMode));
			}
			if (s_gameModeCodeUi.pasteResult.ok) {
				if (!s_gameModeCodeUi.pasteResult.customName.empty()) {
					ImGui::Text("Name: %s", s_gameModeCodeUi.pasteResult.customName.c_str());
				}
				ImGui::Text("Changed settings: %u", static_cast<unsigned int>(s_gameModeCodeUi.pasteResult.changedCount));
				if (s_gameModeCodeUi.pasteResult.unknownCount > 0) {
					ImGui::Text("%u settings not recognized", static_cast<unsigned int>(s_gameModeCodeUi.pasteResult.unknownCount));
				}
				if (s_gameModeCodeUi.pasteResult.outOfRangeCount > 0) {
					ImGui::Text("%u values out of range", static_cast<unsigned int>(s_gameModeCodeUi.pasteResult.outOfRangeCount));
				}
			}

			ImGui::Spacing();
			ImGui::PopFont();

			GUI_PushDisable(!s_gameModeCodeUi.pasteResult.ok);
			if (GUI_Button("APPLY")) {
				CrimsonGameModes::ApplyDecodedGameMode(s_gameModeCodeUi.pasteResult);
				if (activeCrimsonConfig.VisualStyle.tieVisualStyleToGameMode
					&& activeCrimsonGameplay.GameMode.preset < GAMEMODEPRESETS::CUSTOM) {
					CrimsonVisualStyle::SetVisualStylePreset(activeCrimsonGameplay.GameMode.preset);
				}
				::GUI::save = true;
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (GUI_Button("SAVE AS CUSTOM MODE")) {
				s_gameModeCodeUi.savedPreview = s_gameModeCodeUi.pasteResult;
				s_gameModeCodeUi.nameAction = GameModeNameAction::SavePreview;
				s_gameModeCodeUi.renameSlot = -1;
				std::snprintf(
					s_gameModeCodeUi.nameBuffer,
					sizeof(s_gameModeCodeUi.nameBuffer),
					"%s",
					s_gameModeCodeUi.pasteResult.customName.c_str());
				s_gameModeCodeUi.nameError.clear();
				s_gameModeCodeUi.openNamePopup = true;
				ImGui::CloseCurrentPopup();
			}
			GUI_PopDisable(!s_gameModeCodeUi.pasteResult.ok);
			ImGui::SameLine();
			if (GUI_Button("CANCEL")) {
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}

		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[baseFontSize * 0.9f]);
		float visualStyleComboBoxWidth = width * 0.4f;

		// Visual Style dropdown
		{
			// Preview images for Visual Styles tooltips
			static const Texture2DD3D11 vsClassicPreview((std::string(Paths::visualStylesPreviews) + "\\Classic.png").c_str(), pDevice);
			static const Texture2DD3D11 vsHybridPreview((std::string(Paths::visualStylesPreviews) + "\\Hybrid.png").c_str(), pDevice);
			static const Texture2DD3D11 vsModernPreview((std::string(Paths::visualStylesPreviews) + "\\Modern.png").c_str(), pDevice);

			std::array<const char*, 3> visualModes{ "CLASSIC VISUAL STYLE", "HYBRID VISUAL STYLE", "MODERN VISUAL STYLE" };
			std::array<const char*, 4> visualModesWCustom{ "CLASSIC VISUAL STYLE", "HYBRID VISUAL STYLE", "MODERN VISUAL STYLE", "CUSTOM VISUAL STYLE" };

			uint8 currentPreset = activeCrimsonConfig.VisualStyle.preset;
			auto previewValue = (currentPreset == VISUALSTYLEPRESETS::CUSTOM)
				? visualModesWCustom[size_t(currentPreset)]
				: visualModes[size_t(currentPreset)];

			ImGui::SetNextItemWidth(visualStyleComboBoxWidth);
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - visualStyleComboBoxWidth) * align);

			ImU32 vsFrameBG, vsFrameBGHovered, vsTextColor;
			switch (currentPreset) {
			case VISUALSTYLEPRESETS::CLASSIC:
				vsFrameBG = UI::SwapColorEndianness(0xFFFFFFFF);
				vsFrameBGHovered = UI::SwapColorEndianness(0x979797AA);
				vsTextColor = ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_WindowBgText]);
				break;
			case VISUALSTYLEPRESETS::HYBRID:
				vsFrameBG = UI::SwapColorEndianness(0xE8BA18FF);
				vsFrameBGHovered = UI::SwapColorEndianness(0xE8BA18AA);
				vsTextColor = ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_WindowBgText]);
				break;
			case VISUALSTYLEPRESETS::MODERN:
				vsFrameBG = UI::SwapColorEndianness(0xDA1B53FF);
				vsFrameBGHovered = UI::SwapColorEndianness(0xDA1B53AA);
				vsTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
				break;
			case VISUALSTYLEPRESETS::CUSTOM:
			default:
				vsFrameBG = UI::SwapColorEndianness(0x4050FFFF);
				vsFrameBGHovered = UI::SwapColorEndianness(0x4050FFAA);
				vsTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
				break;
			}

			ImGui::PushStyleColor(ImGuiCol_FrameBg, vsFrameBG);
			ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, vsFrameBGHovered);
			ImGui::PushStyleColor(ImGuiCol_Text, vsTextColor);

			GUI_PushDisable(activeCrimsonConfig.VisualStyle.tieVisualStyleToGameMode);

			if (UI::BeginCombo("##Visual Style", previewValue, { 0.5f, 0.5f }, 0.9f)) {
				ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, { 0.5f, 0.5f });

				for (size_t i = 0; i < visualModes.size(); i++) {
					ImU32 headerColor, headerHoveredColor, headerTextColor, headerActiveColor;
					switch ((int)i) {
					case VISUALSTYLEPRESETS::CLASSIC:
						headerColor = UI::SwapColorEndianness(0x6B6B6BFF);
						headerHoveredColor = UI::SwapColorEndianness(0x6B6B6BCC);
						headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
						headerActiveColor = UI::SwapColorEndianness(0x6B6B6BFF);
						break;
					case VISUALSTYLEPRESETS::HYBRID:
						headerColor = UI::SwapColorEndianness(0x856E1CFF);
						headerHoveredColor = UI::SwapColorEndianness(0x856E1CCC);
						headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
						headerActiveColor = UI::SwapColorEndianness(0x856E1CFF);
						break;
					case VISUALSTYLEPRESETS::MODERN:
						headerColor = UI::SwapColorEndianness(0x821031FF);
						headerHoveredColor = UI::SwapColorEndianness(0x821031CC);
						headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
						headerActiveColor = UI::SwapColorEndianness(0x821031FF);
						break;
					default:
						headerColor = UI::SwapColorEndianness(0xB7B7B7FF);
						headerHoveredColor = UI::SwapColorEndianness(0xB7B7B7CC);
						headerTextColor = UI::SwapColorEndianness(0xFFFFFFFF);
						headerActiveColor = UI::SwapColorEndianness(0xB7B7B7FF);
						break;
					}

					ImGui::PushStyleColor(ImGuiCol_Header, headerColor);
					ImGui::PushStyleColor(ImGuiCol_HeaderHovered, headerHoveredColor);
					ImGui::PushStyleColor(ImGuiCol_Text, headerTextColor);
					ImGui::PushStyleColor(ImGuiCol_HeaderActive, headerActiveColor);

					bool isSelected = size_t(currentPreset) == i;

					if (ImGui::Selectable(visualModes[i], isSelected)) {
						CrimsonVisualStyle::SetVisualStylePreset((uint8)i);
						::GUI::save = true;
					}

					if (ImGui::IsItemHovered()) {
						ImGui::BeginTooltip();
						ImGui::SetWindowFontScale(scaleFactorY);
						const Texture2DD3D11* previewTex = nullptr;
						if (i == VISUALSTYLEPRESETS::CLASSIC) previewTex = &vsClassicPreview;
						else if (i == VISUALSTYLEPRESETS::HYBRID) previewTex = &vsHybridPreview;
						else if (i == VISUALSTYLEPRESETS::MODERN) previewTex = &vsModernPreview;
						ImGui::Text("Preview");
						if (i == VISUALSTYLEPRESETS::CLASSIC) {
							ImGui::PushTextWrapPos(400.0f * scaleFactorY);
							ImGui::Text("Turns off most Crimson-only VFX/SFX extras for a closer to Vanilla feel.");
							ImGui::PopTextWrapPos();
						}
						if (previewTex && previewTex->IsValid()) {
							ImVec2 tipSize = ImVec2(400.0f * scaleFactorY, 225.0f * scaleFactorY);
							ImGui::Image(*previewTex, tipSize);
						}
						ImGui::EndTooltip();
					}

					if (isSelected) {
						ImGui::SetItemDefaultFocus();
					}

					ImGui::PopStyleColor(4);
				}

				ImGui::PopStyleVar();
				ImGui::EndCombo();
			}

			GUI_PopDisable(activeCrimsonConfig.VisualStyle.tieVisualStyleToGameMode);

			ImGui::PopStyleColor(3);
			ImGui::PopFont(); // Pop Benguiat[baseFontSize * 0.9f] from the Visual Style section above

			ImGui::SameLine();
			ImGui::PushFont(UI::g_ImGuiFont_Roboto[baseFontSize]);
			if (GUI_Checkbox2("Tie Visual Style to Game Mode", activeCrimsonConfig.VisualStyle.tieVisualStyleToGameMode, 
				queuedCrimsonConfig.VisualStyle.tieVisualStyleToGameMode)) {
				if (activeCrimsonConfig.VisualStyle.tieVisualStyleToGameMode) {
					CrimsonVisualStyle::SetVisualStylePreset(activeCrimsonGameplay.GameMode.preset);
					::GUI::save = true;
				}
			}
			ImGui::PopFont();
		}

		float logoBottomY = 0.0f;
		const Texture2DD3D11* pMainLogo = nullptr;
		{
			static const Texture2DD3D11 vanillaLogo(g_Image_VanillaLogo.GetRGBAData(), g_Image_VanillaLogo.GetWidth(), g_Image_VanillaLogo.GetHeight(), pDevice);
			static const Texture2DD3D11 styleSwitcherLogo(g_Image_StyleSwitcherLogo.GetRGBAData(), g_Image_StyleSwitcherLogo.GetWidth(), g_Image_StyleSwitcherLogo.GetHeight(), pDevice);
			static const Texture2DD3D11 crimsonLogo(g_Image_CrimsonMainLogo.GetRGBAData(), g_Image_CrimsonMainLogo.GetWidth(), g_Image_CrimsonMainLogo.GetHeight(), pDevice);

			float heightOffset = 0.0f;

			switch (context.SelectedGameMode) {
			case UI::UIContext::GameModes::Vanilla:
				pMainLogo = &vanillaLogo;
				heightOffset = baseFontSize * scaleFactorY * 2.0f;
				break;

			case UI::UIContext::GameModes::StyleSwitcher:
				pMainLogo = &styleSwitcherLogo;
				heightOffset = -(baseFontSize * scaleFactorY * 3.2f);
				break;

			case UI::UIContext::GameModes::Crimson:
				pMainLogo = &crimsonLogo;
				heightOffset = baseFontSize * scaleFactorY * 2.0f;
				break;

			default:
				pMainLogo = &vanillaLogo;
				break;
			}

			ImGui::SetCursorPos(ImGui::GetCursorPos() + ImVec2{ (cntRegion.GetWidth() - pMainLogo->GetWidth()) * align, heightOffset });

			ImGui::Image(*pMainLogo, pMainLogo->GetSize());
			logoBottomY = ImGui::GetItemRectMax().y - cntWindow->Pos.y + ImGui::GetScrollY();
		}

		// Bottom text
		{
			constexpr auto MODE_INFO_TEXT_VANILLA = "Experience the game how it was originally made.";
			constexpr auto MODE_INFO_TEXT_SW_LINE1 = "This is DMC3 as you are probably familiar with. Closer to how the Switch Version and DDMK plays.";
			constexpr auto MODE_INFO_TEXT_SW_LINE2 = "Vanilla + Style / Full Weapon Switching.";
			constexpr auto MODE_INFP_TEXT_CRIMSON = "Enjoy the ultimate DMC3 experience! All new Gameplay Improvements and Expansions enabled.";

			auto descriptionVanilla =
				u8"• No Style Switching\n"
				u8"• Weapons Slots Restricted (2-Slots).\n";
			
			auto descriptionStyleSwitcher =
				u8"• Style Switching\n"
				u8"• Weapon Wheel (up to 5-Slots)\n"
				u8"• Improved Cancels\n";

			auto descriptionCrimson =
				u8"• Style Switching\n"
				u8"• Inertia / Guardflying\n"
				u8"• Expanded Moveset (Dante & Vergil)\n"
				u8"• Mirage Trigger\n"
				u8"• Increased Jump Cancel Hitboxes\n"
				u8"• Aerial Combat Changes\n"
				u8"• Small Enemy Alterations\n"
				u8"• Weapon Wheel (up to 5-Slots)\n"
				u8"• Improved Cancels\n";

			ImGui::PushFont(UI::g_ImGuiFont_Roboto[baseFontSize]);

			const float vanillaWidth = ImGui::CalcTextSize(MODE_INFO_TEXT_VANILLA).x;
			const float swWidthLine1 = ImGui::CalcTextSize(MODE_INFO_TEXT_SW_LINE1).x;
			const float swWidthLine2 = ImGui::CalcTextSize(MODE_INFO_TEXT_SW_LINE2).x;
			const float crimsonWidth = ImGui::CalcTextSize(MODE_INFP_TEXT_CRIMSON).x;
			const float descriptionVanillaWidth = ImGui::CalcTextSize((const char*)descriptionVanilla).x;
			const float descriptionStyleSwitcherWidth = ImGui::CalcTextSize((const char*)descriptionStyleSwitcher).x;
			const float descriptionCrimsonWidth = ImGui::CalcTextSize((const char*)descriptionCrimson).x;

			switch (context.SelectedGameMode) {
			case UI::UIContext::GameModes::Vanilla:
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - vanillaWidth) * align);
				ImGui::Text(MODE_INFO_TEXT_VANILLA);
				ImGui::Text("");
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - descriptionVanillaWidth) * align);
				ImGui::Text((const char*)descriptionVanilla);
				break;

			case UI::UIContext::GameModes::StyleSwitcher:
				ImGui::SetCursorPosY(ImGui::GetCursorPosY() - baseFontSize * scaleFactorY * 3.0f);

				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - swWidthLine1) * align);
				ImGui::Text(MODE_INFO_TEXT_SW_LINE1);
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - swWidthLine2) * align);
				ImGui::Text(MODE_INFO_TEXT_SW_LINE2);
				ImGui::Text("");
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - descriptionStyleSwitcherWidth) * align);
				ImGui::Text((const char*)descriptionStyleSwitcher);
				break;

			case UI::UIContext::GameModes::Crimson:
				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + baseFontSize * scaleFactorY * 1.0f);
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - crimsonWidth) * align);
				ImGui::Text(MODE_INFP_TEXT_CRIMSON);
				ImGui::Text("");
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - descriptionCrimsonWidth) * align);
				ImGui::Text((const char*)descriptionCrimson);
				break;

			default:
				break;
			}

			ImGui::PopFont();
		}

		{
			if (ImGui::GetCursorPosY() < logoBottomY) {
				ImGui::SetCursorPosY(logoBottomY);
			}

			// GUI_Button forces its own 1.1x font, so keep the smaller font and match its ID/save behavior here
			auto GameModeActionButton = [](const char* label) {
				UI::PushID();
				const bool clicked = ImGui::Button(label);
				UI::PopID();
				if (clicked) {
					::GUI::save = true;
				}
				return clicked;
			};

			ImGui::PushFont(UI::g_ImGuiFont_Benguiat[baseFontSize * 0.85f]);
			const ImVec2 actionPadding(style.FramePadding.x * 0.75f, style.FramePadding.y);
			const ImVec2 actionSpacing(spacing.x * 0.75f, spacing.y * 0.5f);
			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, actionPadding);
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, actionSpacing);

			auto actionButtonWidth = [&](const char* label) {
				return ImGui::CalcTextSize(label).x + actionPadding.x * 2.0f;
			};

			{
				const char* copyLabel = "COPY CODE";
				const char* pasteLabel = "PASTE CODE";
				const float rowWidth = actionButtonWidth(copyLabel) + actionButtonWidth(pasteLabel) + actionSpacing.x;
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - rowWidth) * align);

				if (GameModeActionButton(copyLabel)) {
					ClearGameModeActionFeedback();
					std::string customName;
					const int activeSlot = CrimsonGameModes::GetActiveCustomSlot();
					if (activeCrimsonGameplay.GameMode.preset == GAMEMODEPRESETS::CUSTOM && activeSlot >= 0) {
						customName = CrimsonGameModes::GetSavedCustomModes()[activeSlot].name;
					}
					const std::string code = CrimsonGameModeCodes::EncodeForSharing(activeCrimsonGameplay, customName);
					if (code.empty()) {
						s_gameModeCodeUi.actionError = "Could not encode mode code.";
					} else {
						s_gameModeCodeUi.actionError.clear();
						ImGui::SetClipboardText(code.c_str());
					}
				}
				ImGui::SameLine();
				if (GameModeActionButton(pasteLabel)) {
					ClearGameModeActionFeedback();
					const char* clipboard = ImGui::GetClipboardText();
					s_gameModeCodeUi.pasteCode = clipboard ? clipboard : "";
					s_gameModeCodeUi.pasteResult = CrimsonGameModeCodes::Decode(s_gameModeCodeUi.pasteCode);
					s_gameModeCodeUi.openPastePopup = true;
				}
			}
			{
				const uint8 activeMode = activeCrimsonGameplay.GameMode.preset;
				const int activeSlot = CrimsonGameModes::GetActiveCustomSlot();
				std::vector<const char*> labels;

				if (activeMode < GAMEMODEPRESETS::CUSTOM) {
					labels.push_back("RESET OPTIONS");
				} else if (activeSlot >= 0) {
					labels.push_back("RENAME");
					labels.push_back("OVERWRITE");
					labels.push_back("DELETE");
				} else {
					labels.push_back("SAVE CUSTOM MODE");
				}

				if (!labels.empty()) {
					float rowWidth = 0.0f;
					for (size_t i = 0; i < labels.size(); ++i) {
						if (i > 0) {
							rowWidth += actionSpacing.x;
						}
						rowWidth += actionButtonWidth(labels[i]);
					}
					ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - rowWidth) * align);

					for (size_t i = 0; i < labels.size(); ++i) {
						if (i > 0) {
							ImGui::SameLine();
						}
						if (GameModeActionButton(labels[i])) {
							s_gameModeCodeUi.actionError.clear();
							ClearGameModeActionFeedback();
							if (activeMode < GAMEMODEPRESETS::CUSTOM) {
								CrimsonGameModes::ResetGameModeOptions(activeMode);
								::GUI::save = true;
							} else if (activeSlot >= 0) {
								if (i == 0) {
									s_gameModeCodeUi.nameAction = GameModeNameAction::Rename;
									s_gameModeCodeUi.renameSlot = activeSlot;
									const auto& saved = CrimsonGameModes::GetSavedCustomModes();
									std::snprintf(s_gameModeCodeUi.nameBuffer, sizeof(s_gameModeCodeUi.nameBuffer), "%s", saved[activeSlot].name.c_str());
									s_gameModeCodeUi.nameError.clear();
									s_gameModeCodeUi.openNamePopup = true;
								} else if (i == 1) {
									std::string error;
									const std::string previousCode = CrimsonGameModes::GetSavedCustomModes()[activeSlot].code;
									if (!CrimsonGameModes::OverwriteCustomMode(activeSlot, &error)) {
										s_gameModeCodeUi.actionError = error.empty() ? "Could not overwrite custom mode." : error;
									} else if (CrimsonGameModes::GetSavedCustomModes()[activeSlot].code != previousCode) {
										s_gameModeCodeUi.actionFeedback = "New settings for " + CrimsonGameModes::GetCustomModeDisplayName(activeSlot) + " saved successfully.";
										s_gameModeCodeUi.actionFeedbackUntil = ImGui::GetTime() + 4.0;
									}
								} else {
									std::string error;
									if (!CrimsonGameModes::DeleteCustomMode(activeSlot, &error)) {
										s_gameModeCodeUi.actionError = error.empty() ? "Could not delete custom mode." : error;
									}
								}
							} else {
								s_gameModeCodeUi.nameAction = GameModeNameAction::SaveCurrent;
								s_gameModeCodeUi.renameSlot = -1;
								s_gameModeCodeUi.nameBuffer[0] = '\0';
								s_gameModeCodeUi.nameError.clear();
								s_gameModeCodeUi.openNamePopup = true;
							}
						}
					}
				}
			}
			if (!s_gameModeCodeUi.actionError.empty()) {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.35f, 0.35f, 1.0f));
				ImGui::TextUnformatted(s_gameModeCodeUi.actionError.c_str());
				ImGui::PopStyleColor();
			}
			if (!s_gameModeCodeUi.actionFeedback.empty()) {
				if (ImGui::GetTime() < s_gameModeCodeUi.actionFeedbackUntil) {
					const float feedbackWidth = ImGui::CalcTextSize(s_gameModeCodeUi.actionFeedback.c_str()).x;
					ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cntRegion.GetWidth() - feedbackWidth) * align);
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 1.0f, 0.35f, 1.0f));
					ImGui::TextUnformatted(s_gameModeCodeUi.actionFeedback.c_str());
					ImGui::PopStyleColor();
				} else {
					ClearGameModeActionFeedback();
				}
			}
			ImGui::PopStyleVar(2);
			ImGui::PopFont();
		}

		// Restore window scale for other tabs
		ImGui::SetWindowFontScale(scaleFactorY);
	}
	break;

	case UI::UIContext::MainTabs::Player:
	{
		// Widget area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
			const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
									 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
			ImGui::PopStyleVar();
			{
                CharacterSection(context.DefaultFontSize);
			}
			ImGui::EndChild();
		}

		// Tooltip area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
			const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
									 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

			cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

			ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
			ImGui::PopStyleVar();
			{
                constexpr auto ACTOR_SYSTEM_INTRO = u8"Custom Character Creation and Spawning System primarily developed by DDMK's Serpentiem (Formerly 'Actor System').";
                constexpr auto FEATURE_STYLE_SWITCH = u8"   • Style Switching;";
                constexpr auto FEATURE_WEAPONS = u8"   • Custom Weapon Loadouts;";
                constexpr auto FEATURE_CHAR_SWITCH = u8"   • Character Switching;";
                constexpr auto FEATURE_MULTIPLAYER = u8"   • Local Multiplayer;";
                constexpr auto FEATURE_DOPPEL_TWEAKS = u8"   • Doppelganger Tweaks;";

				DrawOptionHelpHeading("CRIMSON CHARACTER SYSTEM", size_t(context.DefaultFontSize * 1.0f));


				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
				ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

				if (!DrawOptionHelpBody()) {
                    ImGui::TextWrapped((const char*) ACTOR_SYSTEM_INTRO);
                    ImGui::TextWrapped("Essential for enabling most gameplay options.");
                    ImGui::TextWrapped("");
                    ImGui::TextWrapped("Features:");
                    ImGui::TextWrapped((const char*) FEATURE_STYLE_SWITCH);
                    ImGui::TextWrapped((const char*) FEATURE_WEAPONS);
                    ImGui::TextWrapped((const char*) FEATURE_CHAR_SWITCH);
                    ImGui::TextWrapped((const char*) FEATURE_MULTIPLAYER);
                    ImGui::TextWrapped((const char*) FEATURE_DOPPEL_TWEAKS);
                    ImGui::TextWrapped("");
                    ImGui::TextWrapped("");
                    ImGui::TextWrapped("Required for Crimson and Style Switcher modes.");
                    ImGui::TextWrapped("Note: Changes the Divinity Statue (Shop) UI.");
					ImGui::TextWrapped("Automatically disables itself during Battle of Brothers and End Credits for stability.");
                }

				ImGui::PopFont();
			}
			ImGui::EndChild();
		}
	}
	break;

	case UI::UIContext::MainTabs::Quickplay:
	{
		// Widget area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
			const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
									 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
			ImGui::PopStyleVar();
            {
                ArcadeSection(context.DefaultFontSize);
                BossRushSection(context.DefaultFontSize);
            }
			ImGui::EndChild();
		}

		// Tooltip area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
			const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
									 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

			cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

			ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
			ImGui::PopStyleVar();
			{
				DrawOptionHelpHeading("ARCADE", size_t(context.DefaultFontSize * 1.0f));
				

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
                ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

				if (!DrawOptionHelpBody()) {
					ImGui::TextWrapped("Jumps you directly to a specific point in the game, triggered in the Main Menu. \n\nThis will tag you at the Mission End Screen.");
				}
                ImGui::PopFont();
			}
			ImGui::EndChild();
		}
	}
	break;

	case UI::UIContext::MainTabs::MusicSwitcher:
	{
		// Widget area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
			const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
									 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
			ImGui::PopStyleVar();
			{
				MusicSwitcherSection();
			}
			ImGui::EndChild();
		}

		// Tooltip area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
			const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
									 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

			cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
			ImGui::PopStyleVar();
			{
				DrawOptionHelpHeading("MUSIC SWITCHER", size_t(context.DefaultFontSize * 1.0f));


				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
				ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

				if (!DrawOptionHelpBody()) {
					ImGui::TextWrapped("Replaces the game's battle themes with your own music.\n\n"
						"Put .mp3, .ogg, .wav or .flac files in Crimson\\musicswitcher, then build playlists "
						"here. Boss themes are not replaced yet. Turn on Include Original Game Songs to use "
						"the tracks already shipped with the game.\n\n"
						"PREVIEW on a row auditions a random 5 seconds of that song.");

					const char* resolvedPlaylist = CrimsonMusicSwitcher::ResolvedPlaylistName();
					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::TextWrapped("ACTIVE PLAYLIST: %s", (resolvedPlaylist[0] != '\0') ? resolvedPlaylist : "None");

					const bool playing = CrimsonMusicSwitcher::IsPlaying();
					ImGui::TextWrapped("PLAYING: %s", playing ? CrimsonMusicSwitcher::PlayingFileName() : "Nothing");
				}
				ImGui::PopFont();
			}
			ImGui::EndChild();
		}
	}
	break;

	case UI::UIContext::MainTabs::Options:
	{
        if (context.SelectedOptionsSubTab == UI::UIContext::OptionsSubTabs::Gameplay) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						//GamepadClose(visibleMain, lastVisibleMain, CloseMain);

						GameplaySection();
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
            {
                const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
                const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
                                         cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

                cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

                ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
                ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
                ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PopStyleVar();
                {
                    DrawOptionHelpHeading("GAMEPLAY OPTIONS", size_t(context.DefaultFontSize * 1.0f));


                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
                    ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

                    if (!DrawOptionHelpBody()) {
                        ImGui::TextWrapped("These options will largely affect your gameplay experience and govern the Game Modes.\n\n"
							"Some Gameplay Options are optional for each Game Mode to stay active, and some are not.");
                    }
                    ImGui::PopFont();
                }
                ImGui::EndChild();
            }
        }
        else if (context.SelectedOptionsSubTab == UI::UIContext::OptionsSubTabs::Camera) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
                        CameraSection(context.DefaultFontSize);
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("CAMERA OPTIONS", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Settings related to camera behaviour.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
        }
        else if (context.SelectedOptionsSubTab == UI::UIContext::OptionsSubTabs::Hotkeys) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						HotkeysSection();
					}
				}
				ImGui::EndChild();
			}

			//Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("HOTKEY OPTIONS", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Set various settings to keyboard shortcuts.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
        }
        else if (context.SelectedOptionsSubTab == UI::UIContext::OptionsSubTabs::Interface) {
            CrimsonFiles::GetHUDsDirectories();
			CrimsonFiles::GetStyleRanksDirectories();
			CrimsonFiles::GetStyleRanksAccoladesDirectories();

			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						InterfaceSection(context.DefaultFontSize, pDevice);
					}
				}
				ImGui::EndChild();
			}

			//Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("GUI OPTIONS", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Change Crimson GUI's settings.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
        }
        else if (context.SelectedOptionsSubTab == UI::UIContext::OptionsSubTabs::Sound) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						SoundSection(context.DefaultFontSize);
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("SOUND OPTIONS", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Settings related to Sound.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
        }
        else if (context.SelectedOptionsSubTab == UI::UIContext::OptionsSubTabs::Visual) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						VisualSection(context.DefaultFontSize);
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("VISUAL OPTIONS", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Settings related to various Visual Effects.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
        }
        else if (context.SelectedOptionsSubTab == UI::UIContext::OptionsSubTabs::System) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						SystemSection(context.DefaultFontSize);
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("SYSTEM OPTIONS", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Settings related to the program's behavior.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
        }


	}
	break;

	case UI::UIContext::MainTabs::CheatsAndDebug:
	{
		if (context.SelectedCheatsAndDebugSubTab == UI::UIContext::CheatsAndDebugSubTabs::CommonCheats) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						CommonCheatsSection();
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("COMMON CHEATS", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Various Cheats for you to customize the game to your liking.\n"
							"This can tag you at the Mission Result screen, and possibly change your Game Mode to 'Custom Mode'.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
		}
		else if (context.SelectedCheatsAndDebugSubTab == UI::UIContext::CheatsAndDebugSubTabs::CharacterCheats) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						CharacterCheatsSection();
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("CHARACTER CHEAT OPTIONS", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Cheats for several Character-based Gameplay changes.\n"
							"This can tag you at the Mission Result screen, and possibly change your Game Mode to 'Custom Mode'.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
		}
		else if (context.SelectedCheatsAndDebugSubTab == UI::UIContext::CheatsAndDebugSubTabs::Teleporter) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						TeleporterToolSection();
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("TELEPORTER TOOL", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Teleport anywhere.\nEnabling this will tag you at the Mission Result screen.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}

		}
		else if (context.SelectedCheatsAndDebugSubTab == UI::UIContext::CheatsAndDebugSubTabs::EnemySpawner) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						EnemySpawnerToolSection();
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("ENEMY SPAWNER TOOL", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Spawn new enemies at your leisure.\nEnabling this will tag you at the Mission Result screen.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
		}
		else if (context.SelectedCheatsAndDebugSubTab == UI::UIContext::CheatsAndDebugSubTabs::FMODJukebox) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					{
						FMODJukeboxSection();
					}
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImVec2 padding{ context.DefaultFontSize * 0.8f, context.DefaultFontSize * 0.8f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("FMOD JUKEBOX TOOL", size_t(context.DefaultFontSize * 1.0f));


					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Play songs from the original game at your heart's content, using the original game's audio system (FMOD).");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
		}
#ifndef NDEBUG
		else if (context.SelectedCheatsAndDebugSubTab == UI::UIContext::CheatsAndDebugSubTabs::MemlimitIncrease) {
			// Widget area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.7f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Widget Area", cntWindow->GetID("Widget Area"), areaSize, false, widgetAreaFlags);
				ImGui::PopStyleVar();
				{
					MemlimitIncreaseSection();
				}
				ImGui::EndChild();
			}

			// Tooltip area
			{
				const ImVec2 areaSize = cntWindow->Size * ImVec2{ 0.3f, 0.98f };
				const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x - areaSize.x - 0.1f * context.DefaultFontSize,
										 cntWindow->Pos.y + context.DefaultFontSize * 0.1f };

				cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x585152FF));

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { context.DefaultFontSize * 0.4f, context.DefaultFontSize * 0.4f });
				ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
				ImGui::BeginChildEx("Tooltip Area", cntWindow->GetID("Tooltip Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
				ImGui::PopStyleVar();
				{
					DrawOptionHelpHeading("MEMLIMIT INCREASE", size_t(context.DefaultFontSize * 1.0f));

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + context.DefaultFontSize * 0.8f);
					ImGui::PushFont(UI::g_ImGuiFont_Roboto[size_t(context.DefaultFontSize * 0.9f)]);

					if (!DrawOptionHelpBody()) {
						ImGui::TextWrapped("Turns individual memory limit patches off for troubleshooting. They are applied while the game starts, so a restart is required.");
					}
					ImGui::PopFont();
				}
				ImGui::EndChild();
			}
		}
#endif
	}
	break;

	case UI::UIContext::MainTabs::None:
	{
		// If none of the tabs are selected, draw the about page
		static const Texture2DD3D11 socialIcons(g_Image_SocialIcons.GetRGBAData(), g_Image_SocialIcons.GetWidth(), g_Image_SocialIcons.GetWidth(), pDevice);
		static const Texture2DD3D11 socialsTwitch(g_Image_SocialsTwitch.GetRGBAData(), g_Image_SocialsTwitch.GetWidth(), g_Image_SocialsTwitch.GetWidth(), pDevice);
		static const Texture2DD3D11 socialsBluesky(g_Image_SocialsBluesky.GetRGBAData(), g_Image_SocialsBluesky.GetWidth(), g_Image_SocialsBluesky.GetWidth(), pDevice);

		const float areaPaddingXRation = 0.326f;
		const float areaPaddingX = (1.0f - 3.0f * (areaPaddingXRation)) * 0.25f * cntWindow->Size.x;

		// C Team area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ areaPaddingXRation, 1.0f };
			const ImVec2 areaMin{ cntWindow->Pos.x + areaPaddingX,
									 cntWindow->Pos.y + scaledFontSize * 0.1f };

			//cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x00FF00FF));

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { scaledFontSize * 0.4f, scaledFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			   // Make the C Team Area child window auto-scroll vertically, show scroll bar, pause on user scroll, linger at start/end
			   static float creditsScroll = 0.0f;
			   static double lastTime = ImGui::GetTime();
			   static float pauseTimer = 0.0f;
			   static float lingerStart = 1.5f; // seconds to linger at start
			   static float lingerEnd = 1.5f;   // seconds to linger at end
			   static bool atStart = true;
			   static bool atEnd = false;

			   double currentTime = ImGui::GetTime();
			   float delta = float(currentTime - lastTime);
			   lastTime = currentTime;
			   float scrollSpeed = 25.0f; // pixels per second, adjust as needed

			   ImGui::BeginChildEx("C Team Area", cntWindow->GetID("C Team Area"), ImVec2(areaSize.x, 650 * scaleFactorY), false,
				   ImGuiWindowFlags_AlwaysUseWindowPadding | ImGuiWindowFlags_AlwaysVerticalScrollbar);

			   float maxScroll = ImGui::GetScrollMaxY();
			   float userScroll = ImGui::GetScrollY();

			   if (fabsf(userScroll - creditsScroll) > 1.0f) {
				   // User scrolled, pause auto-scroll for 2 seconds
				   pauseTimer = 2.0f;
				   creditsScroll = userScroll;
			   }

			   if (pauseTimer > 0.0f) {
				   pauseTimer -= delta;
			   } else {
				   if (creditsScroll <= 0.0f) {
					   if (!atStart) { pauseTimer = lingerStart; atStart = true; }
				   } else if (creditsScroll >= maxScroll) {
					   if (!atEnd) { pauseTimer = lingerEnd; atEnd = true; }
				   } else {
					   atStart = false;
					   atEnd = false;
				   }
				   if (pauseTimer <= 0.0f && !atEnd) {
					   creditsScroll += scrollSpeed * delta;
					   if (creditsScroll > maxScroll) {
						   creditsScroll = maxScroll;
					   }
				   }
				   if (atEnd && pauseTimer <= 0.0f) {
					   creditsScroll = 0.0f;
					   atStart = true;
					   atEnd = false;
					   pauseTimer = lingerStart;
				   }
			   }

			   ImGui::SetScrollY(creditsScroll);
			ImGui::PopStyleVar();
			{
				auto window = ImGui::GetCurrentWindow();
				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 1.4f)]);
				ImGui::Text("CREDITS");
				ImGui::PopFont();
				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.2f);
				ImGui::PushFont(UI::g_ImGuiFont_RussoOne[uint64_t(context.DefaultFontSize * 1.4f)]);
				ImGui::Text((const char*)u8"C•Team");
				ImGui::PopFont();

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				auto fnDrawSocialButton = [window](const void* id, const size_t socialID, const ImVec2 size, const char* tooltip = nullptr) -> bool {
					const auto bbTuple = g_Image_SocialIcons.GetUVRect(socialID);

					const ImRect bbUV{
						ImVec2{ std::get<0>(std::get<0>(bbTuple)), std::get<1>(std::get<0>(bbTuple)) },
						ImVec2{ std::get<0>(std::get<1>(bbTuple)), std::get<1>(std::get<1>(bbTuple)) }
					};

					bool clicked = false;

					ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
					//ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.f, 0.f, 0.f, 0.f));
					{
						ImGui::PushID(id); // Ensure unique ID context for each button
						const ImGuiID calcedID = window->GetID("#socialButton");

						clicked = ImGui::ImageButtonEx(calcedID, socialIcons.GetTexture(), size,
							bbUV.Min, bbUV.Max, ImVec2{ 2.0f, 2.0f },
							ImVec4{ 0.0f, 0.0f, 0.0f, 0.0f }, ImVec4{ 1.0f , 1.0f, 1.0f, 1.0f });

						if (tooltip != nullptr && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
							ImGui::SetTooltip(tooltip);
						}
						ImGui::PopID(); // Pop after button creation to maintain correct ID scope
					}
					//ImGui::PopStyleColor();
					ImGui::PopStyleVar();

					return clicked;
					};

				auto fnDrawSocialButtonNonUV = [window](const void* id, const Texture2DD3D11& texture, const ImVec2 size, const char* tooltip = nullptr) -> bool {
					bool clicked = false;

					ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
					{
						ImGui::PushID(id);
						const ImGuiID calcedID = window->GetID("#socialButton");
						ImGui::PopID();

						clicked = ImGui::ImageButtonEx(
							calcedID,
							texture.GetTexture(),
							size,
							ImVec2{ 0.0f, 0.0f }, ImVec2{ 1.0f, 1.0f },
							ImVec2{ 2.0f, 2.0f },
							ImVec4{ 0.0f, 0.0f, 0.0f, 0.0f },
							ImVec4{ 1.0f, 1.0f, 1.0f, 1.0f }
						);

						if (tooltip != nullptr && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
							ImGui::SetTooltip("%s", tooltip);
						}
					}
					ImGui::PopStyleVar();

					return clicked;
					};

				auto fnDrawSocialBluesky = [window](const void* id, const ImVec2 size, const char* tooltip = nullptr) -> bool {
					bool clicked = false;

					ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
					{
						ImGui::PushID(id);
						const ImGuiID calcedID = window->GetID("#socialButton");
						ImGui::PopID();

						// Use the full image, so UVs are (0,0) to (1,1)
						clicked = ImGui::ImageButtonEx(
							calcedID,
							socialsBluesky.GetTexture(),
							size,
							ImVec2{ 0.0f, 0.0f }, ImVec2{ 1.0f, 1.0f },
							ImVec2{ 2.0f, 2.0f },
							ImVec4{ 0.0f, 0.0f, 0.0f, 0.0f },
							ImVec4{ 1.0f, 1.0f, 1.0f, 1.0f }
						);

						if (tooltip != nullptr && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
							ImGui::SetTooltip("%s", tooltip);
						}
					}
					ImGui::PopStyleVar();

					return clicked;
					};

				// Mia
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.8f)]);
					{
						ImGui::Text("Project Director, Lead Programmer, Game Design, Reverse Engineering");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("Berthrage");

						ImGui::SameLine();

						const ImVec2 socialsBBFrameSize{ 6.0f * 4.0f + 6.0f * ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
						const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

						ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

						if (fnDrawSocialButton("miatwitter", SocialsIcons::ID_Twitter, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://twitter.com/Berthrage", 0, 0, SW_SHOW);
						}

						ImGui::SameLine(0.0f, 0.0f);

						if (fnDrawSocialButton("miagithub", SocialsIcons::ID_Github, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://github.com/berthrage", 0, 0, SW_SHOW);
						}

						ImGui::SameLine(0.0f, 0.0f);

						if (fnDrawSocialButton("miayt", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://www.youtube.com/@Berthrage", 0, 0, SW_SHOW);
						}

						ImGui::SameLine(0.0f, 0.0f);

						if (fnDrawSocialButton("miareddit", SocialsIcons::ID_Reddit, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://www.reddit.com/user/Berthrage", 0, 0, SW_SHOW);
						}

						ImGui::SameLine(0.0f, 0.0f);

						if (fnDrawSocialButton("miadiscord", SocialsIcons::ID_Discord, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() }, "@miaberth")) {
							// TODO:: Copy
						}

						ImGui::SameLine(0.0f, 0.0f);

						if (fnDrawSocialButton("mianexus", SocialsIcons::ID_Nexusmods, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://www.nexusmods.com/users/95598128", 0, 0, SW_SHOW);
						}
					}
					ImGui::PopFont();
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				// Sarah
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.8f)]);
					{
						ImGui::Text("Reverse Engineering, Lead Gameplay Programmer, Q&A, Testing");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("Siyan");
					}
					ImGui::PopFont();

					ImGui::SameLine();

					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);

					const float socialIconSize = ImGui::GetFontSize();
					const float kofiBtnWidth = ImGui::CalcTextSize("KO-FI").x + ImGui::GetStyle().FramePadding.x * 2.0f;
					const float totalBtnWidth = socialIconSize + 4.0f + kofiBtnWidth + 4.0f;
					const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

					ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - totalBtnWidth, currentCursorPos.y });

					if (fnDrawSocialButton("sarahtwitter", SocialsIcons::ID_Twitter, ImVec2{ socialIconSize, socialIconSize })) {
						ShellExecute(0, 0, "https://twitter.com/SSSiyan", 0, 0, SW_SHOW);
					}

					ImGui::SameLine(0.0f, 0.0f);

					if (ImGui::Button("KO-FI", ImVec2{ kofiBtnWidth, socialIconSize + 4.0f })) {
						ShellExecute(0, 0, "https://ko-fi.com/sssiyan", 0, 0, SW_SHOW);
					}

					ImGui::PopFont();
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				// Deep
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("Reverse Engineering, Tooling, General Programmer");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("deepdarkkapustka");
					}
					ImGui::PopFont();

					ImGui::SameLine();

					const ImVec2 socialsBBFrameSize{ 4.0f * 2.0f + 2.0f * ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
					const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

					ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

					if (fnDrawSocialButton("deepgit", SocialsIcons::ID_Github, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://github.com/muhopensores", 0, 0, SW_SHOW);
					}

					ImGui::SameLine(0.0f, 0.0f);

					if (fnDrawSocialButton("deepyt", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://www.youtube.com/@mstislavcapusta7573", 0, 0, SW_SHOW);
					}
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				// My smooth shiny bald ass
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("Backend, DevOps, General Programmer, Reverse Engineering");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("Darkness");
					}
					ImGui::PopFont();

					ImGui::SameLine();

					const ImVec2 socialsBBFrameSize{ 4.0f * 2.0f + 2.0f * ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
					const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

					ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

					if (fnDrawSocialButton("darknesstwitter", SocialsIcons::ID_Twitter, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://twitter.com/Darknes30239448", 0, 0, SW_SHOW);
					}

					ImGui::SameLine(0.0f, 0.0f);

					if (fnDrawSocialButton("darknessgithub", SocialsIcons::ID_Github, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://github.com/amir-120", 0, 0, SW_SHOW);
					}
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				// Charlie
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("Community Manager, Testing, Q&A, Game Design");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("Charlie");
					}
					ImGui::PopFont();

					ImGui::SameLine();

					const ImVec2 socialsBBFrameSize{ 4.0f * 2.0f + 2.0f * ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
					const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

					ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

					if (fnDrawSocialButton("charlieyoutube", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://www.youtube.com/@DMC_Charlie", 0, 0, SW_SHOW);
					}

					ImGui::SameLine(0.0f, 0.0f);

					if (fnDrawSocialButtonNonUV("charlietwitch", socialsTwitch, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://www.twitch.tv/charlie_decker", 0, 0, SW_SHOW);
					}
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);


				// Hitchhiker
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("General Programmer, Reverse Engineering, Game Design");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("The Hitchhiker");
					}
					ImGui::PopFont();

					ImGui::SameLine();

					const ImVec2 socialsBBFrameSize{ 4.0f * 2.0f + 3.0f * ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
					const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

					ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });


					if (fnDrawSocialButton("hitchyoutube", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://www.youtube.com/@TheHitchhiker", 0, 0, SW_SHOW);
					}

					ImGui::SameLine(0.0f, 0.0f);

					if (fnDrawSocialButtonNonUV("hitchtwitch", socialsTwitch, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://www.twitch.tv/hitchhikingthrough", 0, 0, SW_SHOW);
					}

					ImGui::SameLine(0.0f, 0.0f);

					if (fnDrawSocialButtonNonUV("hitchbluesky", socialsBluesky, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://bsky.app/profile/the-hitchhiker.bsky.social", 0, 0, SW_SHOW);
					}
				
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				// RaccMoon
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("Testing, Q&A");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("RaccMoon");
					}
					ImGui::PopFont();

					ImGui::SameLine();

					const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
					const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

					ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

					if (fnDrawSocialButton("raccyoutube", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
						ShellExecute(0, 0, "https://www.youtube.com/@rakunuki3565", 0, 0, SW_SHOW);
					}
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("Lead 2D Artist");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("Lenam Lorbington");
					}
					ImGui::PopFont();

				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("3D & 2D Artist, Animation");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("Airdragon");

						ImGui::SameLine();

						const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
						const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

						ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

						if (fnDrawSocialButton("airdragongithub", SocialsIcons::ID_Github, ImVec2{ ImGui::GetFontSize() + 2, ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://github.com/Airdragon50", 0, 0, SW_SHOW);
						}

						ImGui::SameLine();

						if (fnDrawSocialButton("airdragonnexus", SocialsIcons::ID_Nexusmods, ImVec2{ ImGui::GetFontSize() + 2, ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://www.nexusmods.com/profile/Airdragon50/mods", 0, 0, SW_SHOW);
						}
					}
					ImGui::PopFont();
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("Lead VFX Artist");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("ZippoIG");

						ImGui::SameLine();

						const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
						const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

						ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

						if (fnDrawSocialButton("zippoigtwitter", SocialsIcons::ID_Twitter, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://x.com/ZippoIG", 0, 0, SW_SHOW);
						}
					}
					ImGui::PopFont();
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
					{
						ImGui::Text("3D & 2D Artist, Animation");
					}
					ImGui::PopFont();

					ImGui::Separator();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Text("Vainiuss1");

						ImGui::SameLine();

						const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
						const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

						ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

						if (fnDrawSocialButton("vainiusstwitter", SocialsIcons::ID_Twitter, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://x.com/vainiuss1", 0, 0, SW_SHOW);
						}

						ImGui::SameLine();

						if (fnDrawSocialButton("vainiussnexus", SocialsIcons::ID_Nexusmods, ImVec2{ ImGui::GetFontSize() + 2, ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://www.nexusmods.com/profile/vainiuss1/mods", 0, 0, SW_SHOW);
						}
					}
					ImGui::PopFont();
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.9f);

				// Additional Work
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 1.2f)]);
					{
						ImGui::Text("With Additional Work By");
					}
					ImGui::PopFont();

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Video Producer, Promoter, Consultant");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("Dany Sterkhov");

							ImGui::SameLine();

							const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
							const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

							ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

							if (fnDrawSocialButton("danycuhrayzeeyoutube", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://www.youtube.com/@Cuhrayzee", 0, 0, SW_SHOW);
							}

							ImGui::SameLine();

							if (fnDrawSocialButton("danycuhrayzeetwitter", SocialsIcons::ID_Twitter, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://x.com/cuhrayzeee", 0, 0, SW_SHOW);
							}

						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Animation & Texturing Work, Mod Tooling, Consultant");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("Che");
						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Artist");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("Garlic Goblin");

							ImGui::SameLine();

							const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
							const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

							ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

							if (fnDrawSocialButton("garlicgoblinlinktree", socialsBluesky, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://linktr.ee/thegarlicgoblin", 0, 0, SW_SHOW);
							}
						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Artist");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("Cynuma");

							ImGui::SameLine();

							const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
							const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

							ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

							if (fnDrawSocialButton("cynumatwitter", SocialsIcons::ID_Twitter, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://x.com/Cynumaa", 0, 0, SW_SHOW);
							}
						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("3D Artist");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("Omar Nabelse");

						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Programmer");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("adil");

							ImGui::SameLine();

							const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
							const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

							ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

							if (fnDrawSocialButton("adilgithub", SocialsIcons::ID_Github, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://github.com/adilahmeddev", 0, 0, SW_SHOW);
							}
						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Sound Producer");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("Tihan");

							ImGui::SameLine();

							const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
							const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

							ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

							if (fnDrawSocialButton("tihantwitter", SocialsIcons::ID_Twitter, ImVec2{ ImGui::GetFontSize() + 2, ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://x.com/t1h4n", 0, 0, SW_SHOW);
							}
						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Programmer");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("mos9527");

							ImGui::SameLine();

							const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
							const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

							ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

							if (fnDrawSocialButton("mos9527github", SocialsIcons::ID_Github, ImVec2{ ImGui::GetFontSize() + 2, ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://github.com/mos9527", 0, 0, SW_SHOW);
							}
						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Programmer");
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Text("projectxsent");
						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.9f);

					// PlayTesters
					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 1.2f)]);
						{
							ImGui::Text("PlayTesters");
						}
						ImGui::PopFont();

						ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Separator();

							ImGui::Text("Akaragitsune");
						}
						ImGui::PopFont();

						ImGui::SameLine();

						const ImVec2 socialsBBFrameSize{ 4.0f * 2.0f + 2.0f * ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
						const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

						ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

						if (fnDrawSocialButton("akaragitsunetwitter", SocialsIcons::ID_Twitter, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://x.com/Akaragitsune", 0, 0, SW_SHOW);
						}

						ImGui::SameLine(0.0f, 0.0f);

						if (fnDrawSocialButton("akaragitsuneyoutube", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://www.youtube.com/@akaragitsune", 0, 0, SW_SHOW);
						}

						ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Separator();

							ImGui::Text("Danliam");

							ImGui::SameLine();

							const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
							const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

							ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

							if (fnDrawSocialButton("danliamyoutube", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://www.youtube.com/@danliamdmc", 0, 0, SW_SHOW);
							}
						}
						ImGui::PopFont();

						ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Separator();

							ImGui::Text("Nelo47Angelo");

							ImGui::SameLine();

							const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
							const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

							ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

							if (fnDrawSocialButton("nelo47angeloyoutube", SocialsIcons::ID_YouTube, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
								ShellExecute(0, 0, "https://www.youtube.com/channel/UCiwtZmUDGGuEP0Ze2KsBSSQ", 0, 0, SW_SHOW);
							}
						}
						ImGui::PopFont();

						ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
						{
							ImGui::Separator();

							ImGui::Text("Jessie");
						}
						ImGui::PopFont();
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

					{
						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 0.9f)]);
						{
							ImGui::Text("Thanks to Spritzkrieg for the express permission\n"
								"to airdragon50 to use and modify his Original PS2 \n"
								"Textures Pack and Subtitle Alignment and Grammar Fix.");
						}
						ImGui::PopFont();
					}
				}


				ImGui::Text("");

				// Serp
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 1.2f)]);
					{
						ImGui::Text("Original DDMK Developer");
					}
					ImGui::PopFont();

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.2f);

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Separator();

						ImGui::Text("serpentiem");

						ImGui::SameLine();

						const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
						const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

						ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

						if (fnDrawSocialButton("serpgithub", SocialsIcons::ID_Github, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://github.com/serpentiem", 0, 0, SW_SHOW);
						}
					}
					ImGui::PopFont();
				}

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.8f);

				// Lyall
				{
					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 1.2f)]);
					{
						ImGui::Text("DMCHDFix Developer");
					}
					ImGui::PopFont();

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.2f);

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						ImGui::Separator();

						ImGui::Text("Lyall");

						ImGui::SameLine();

						const ImVec2 socialsBBFrameSize{ 4.0f + ImGui::GetFontSize(), 4.0f + ImGui::GetFontSize() };
						const ImVec2 currentCursorPos = ImGui::GetCursorScreenPos();

						ImGui::SetCursorScreenPos(ImVec2{ window->ContentRegionRect.Max.x - socialsBBFrameSize.x, currentCursorPos.y });

						if (fnDrawSocialButton("lyallgithub", SocialsIcons::ID_Github, ImVec2{ ImGui::GetFontSize(), ImGui::GetFontSize() })) {
							ShellExecute(0, 0, "https://github.com/serpentiem", 0, 0, SW_SHOW);
						}
					}
					ImGui::PopFont();
				}
			}
			ImGui::EndChild();
		}

		// Patrons area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ areaPaddingXRation, 0.8f };
			const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x * areaPaddingXRation + areaPaddingX * 2.0f,
									 cntWindow->Pos.y + scaledFontSize * 0.1f };

			//cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x00FF00FF));

			ImVec2 padding{ scaledFontSize * 0.8f, scaledFontSize * 0.8f };

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { scaledFontSize * 0.4f, scaledFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			   // Auto-scroll logic for Patrons Area
			   static float patronsScroll = 0.0f;
			   static double patronsLastTime = ImGui::GetTime();
			   static float patronsPauseTimer = 0.0f;
			   static float patronsLingerStart = 1.5f; // seconds to linger at start
			   static float patronsLingerEnd = 1.5f;   // seconds to linger at end
			   static bool patronsAtStart = true;
			   static bool patronsAtEnd = false;

			   double patronsCurrentTime = ImGui::GetTime();
			   float patronsDelta = float(patronsCurrentTime - patronsLastTime);
			   patronsLastTime = patronsCurrentTime;
			   float patronsScrollSpeed = 25.0f;

			   ImGui::BeginChildEx("Patrons Area", cntWindow->GetID("Patrons Area"), areaSize, false,
				   ImGuiWindowFlags_AlwaysUseWindowPadding | ImGuiWindowFlags_AlwaysVerticalScrollbar);

			   float patronsMaxScroll = ImGui::GetScrollMaxY();
			   float patronsUserScroll = ImGui::GetScrollY();

			   if (fabsf(patronsUserScroll - patronsScroll) > 1.0f) {
				   // User scrolled, pause auto-scroll for 4 seconds
				   patronsPauseTimer = 2.0f;
				   patronsScroll = patronsUserScroll;
			   }

			   if (patronsPauseTimer > 0.0f) {
				   patronsPauseTimer -= patronsDelta;
			   } else {
				   if (patronsScroll <= 0.0f) {
					   if (!patronsAtStart) { patronsPauseTimer = patronsLingerStart; patronsAtStart = true; }
				   } else if (patronsScroll >= patronsMaxScroll) {
					   if (!patronsAtEnd) { patronsPauseTimer = patronsLingerEnd; patronsAtEnd = true; }
				   } else {
					   patronsAtStart = false;
					   patronsAtEnd = false;
				   }
				   if (patronsPauseTimer <= 0.0f && !patronsAtEnd) {
					   patronsScroll += patronsScrollSpeed * patronsDelta;
					   if (patronsScroll > patronsMaxScroll) {
						   patronsScroll = patronsMaxScroll;
					   }
				   }
				   if (patronsAtEnd && patronsPauseTimer <= 0.0f) {
					   patronsScroll = 0.0f;
					   patronsAtStart = true;
					   patronsAtEnd = false;
					   patronsPauseTimer = patronsLingerStart;
				   }
			   }

			   ImGui::SetScrollY(patronsScroll);
			   ImGui::PopStyleVar();
			   {
				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 1.4f)]);
				{
					ImGui::Text("PATREON SUPPORTERS");
					ImGui::Separator();
				}
				ImGui::PopFont();

				if (UI::patronsQueueResult == WebAPIResult::Success || UI::patronsQueueResult == WebAPIResult::Awaiting)
				{
					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.5f);

					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[context.DefaultFontSize]);
					{
						ImGui::Text(UI::g_UIContext.TierNames[(size_t)PatreonTiers_t::LDK].c_str());
					}
					ImGui::PopFont();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						for (const auto &richAF : context.PatronsLDK)
						{
							ImGui::Text(richAF.c_str());
						}
					}
					ImGui::PopFont();

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.5f);

					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[context.DefaultFontSize]);
					{
						ImGui::Text(UI::g_UIContext.TierNames[(size_t)PatreonTiers_t::SDT].c_str());
					}
					ImGui::PopFont();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						for (const auto &rich : context.PatronsSDT)
						{
							ImGui::Text(rich.c_str());
						}
					}
					ImGui::PopFont();

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.5f);

					ImGui::PushFont(UI::g_ImGuiFont_Benguiat[context.DefaultFontSize]);
					{
						ImGui::Text(UI::g_UIContext.TierNames[(size_t)PatreonTiers_t::DT].c_str());
					}
					ImGui::PopFont();

					ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
					{
						for (const auto &rich : context.PatronsDT)
						{
							ImGui::Text(rich.c_str());
						}
					}
					ImGui::PopFont();
				}
			}
			ImGui::EndChild();
		}

		// Special Thanks area
		{
			const ImVec2 areaSize = cntWindow->Size * ImVec2{ areaPaddingXRation, 0.8f };
			const ImVec2 areaMin{ cntWindow->Pos.x + cntWindow->Size.x * areaPaddingXRation * 2.0f + areaPaddingX * 3.0f,
									 cntWindow->Pos.y + scaledFontSize * 0.1f };

			//cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x00FF00FF));

			ImVec2 padding{ context.DefaultFontSize * 0.8f, scaledFontSize * 0.8f };

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { scaledFontSize * 0.4f, scaledFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Special Thanks Area", cntWindow->GetID("Special Thanks Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
			ImGui::PopStyleVar();
			{
				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[uint64_t(context.DefaultFontSize * 1.4f)]);
				{
					ImGui::Text("SPECIAL THANKS");
					ImGui::Separator();
				}
				ImGui::PopFont();

				ImGui::SetCursorPosY(ImGui::GetCursorPosY() + scaledFontSize * 0.5f);

				ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 1.0f)]);
				{
					for (const auto& name : context.SpecialThanksNames) {
						ImGui::Text(name);
					}
				}
				ImGui::PopFont();
			}
			ImGui::EndChild();
		}

		// Footer area
		{
			const ImVec2 areaSize{ cntWindow->Size.x - areaPaddingX * 2.0f, scaledFontSize * 4.4f };
			const ImVec2 areaMin{ cntWindow->Pos.x + areaPaddingX,
									 cntWindow->Pos.y + cntWindow->Size.y - cntWindow->Size.y * 0.18f };

			//cntWindow->DrawList->AddRect(areaMin, areaMin + areaSize, UI::SwapColorEndianness(0x00FF00FF));

			ImVec2 padding{ context.DefaultFontSize * 0.8f, scaledFontSize * 0.8f };

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { scaledFontSize * 0.4f, scaledFontSize * 0.4f });
			ImGui::SetNextWindowPos(areaMin, ImGuiCond_Always);
			ImGui::BeginChildEx("Footer Area", cntWindow->GetID("Footer Area"), areaSize, false, ImGuiWindowFlags_AlwaysUseWindowPadding);
			ImGui::PopStyleVar();
			{
				auto window = ImGui::GetCurrentWindow();
				constexpr const char* THX_TEXT = "Thank you all for playing and supporting the project!";
				constexpr const char* LICENSE_BUTTON_TEXT = "LICENSE";
				constexpr const char* COPYRIGHT_TEXT = "Copyright (c) 2026 Berthrage";
				static bool showLicense = false;

				{
					const float thxTextWidth = ImGui::CalcTextSize(THX_TEXT).x;
					window->DrawList->AddText(ImVec2{ areaMin.x + (areaSize.x - thxTextWidth) * 0.5f, areaMin.y + scaledFontSize * 0.6f }, 0xFFFFFFFF, THX_TEXT);
				}

				ImGui::PushFont(UI::g_ImGuiFont_Benguiat[context.DefaultFontSize]);
				{
					const float licenseButtonWidth = ImGui::CalcTextSize(LICENSE_BUTTON_TEXT).x + style.FramePadding.x * 2.0f;

					ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
					ImGui::SetCursorScreenPos(ImVec2{ areaMin.x + (areaSize.x - licenseButtonWidth) * 0.5f, areaMin.y + scaledFontSize * 2.0f });
					if (ImGui::Button(LICENSE_BUTTON_TEXT)) {
						showLicense = !showLicense;
					}
					ImGui::PopStyleVar();
				}
				ImGui::PopFont();

				// License popup window
				if (showLicense) {
					const float licenseScaleFactor = (scaleFactorY + (ImGui::GetIO().DisplaySize.x / 1920.0f)) * 0.5f;
					const float licW = 650.0f * licenseScaleFactor;
					const float licH = 500.0f * licenseScaleFactor;
					const float licCenterX = (g_uiSize.x - licW) * 0.5f;
					const float licCenterY = (g_uiSize.y - licH) * 0.5f;

					ImGui::SetNextWindowSize(ImVec2(licW, licH));
					ImGui::SetNextWindowPos(ImVec2(licCenterX, licCenterY));

					ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f * licenseScaleFactor, 20.0f * licenseScaleFactor));
					ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 20.0f * licenseScaleFactor);
					ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
					ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0, 0));

					ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.85f));

					if (ImGui::Begin("LicenseWindow", &showLicense, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) {
						ImGui::SetWindowFontScale(licenseScaleFactor);

						ImGui::PushFont(UI::g_ImGuiFont_Benguiat[context.DefaultFontSize * 1.2f]);
						ImGui::Text("LICENSE");
						ImGui::SameLine();

						const float xBtnSize = 24.0f * licenseScaleFactor;
						ImGui::SetCursorPosX(ImGui::GetContentRegionMax().x - xBtnSize);
						if (ImGui::Button("X", ImVec2(xBtnSize, xBtnSize))) {
							showLicense = false;
						}
						ImGui::PopFont();

						ImGui::Separator();

						ImGui::PushFont(UI::g_ImGuiFont_Roboto[context.DefaultFontSize * 0.85f]);

						ImVec2 childSize = ImGui::GetContentRegionAvail();
						ImGui::BeginChild("LicenseTextArea", childSize, false, ImGuiWindowFlags_AlwaysVerticalScrollbar);
						ImGui::SetWindowFontScale(licenseScaleFactor);

						ImGui::PushTextWrapPos(0.0f);
						ImGui::TextUnformatted(g_LicenseText);
						ImGui::PopTextWrapPos();

						ImGui::EndChild();
						ImGui::PopFont();
					}
					ImGui::End();

					ImGui::PopStyleColor();
					ImGui::PopStyleVar(4);
				}

				ImGui::PushFont(UI::g_ImGuiFont_Roboto[uint64_t(context.DefaultFontSize * 0.8f)]);
				{
					const float crTextWidth = ImGui::CalcTextSize(COPYRIGHT_TEXT).x;
					window->DrawList->AddText(ImVec2{ areaMin.x + (areaSize.x - crTextWidth) * 0.5f, areaMin.y + scaledFontSize * 3.5f }, 0xFFFFFFFF, COPYRIGHT_TEXT);
				}
				ImGui::PopFont();
			}
			ImGui::EndChild();
		}
	}
	break;

	default:
		context.SelectedTab = UI::UIContext::MainTabs::None;
		break;
	}

	OptionHelpEndPanel();
}

#pragma endregion


void ExperimentalInputUpdate() {
	static bool hasEnteredMainScene = false;
	auto pool_C90E10 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_C90E10 || !pool_C90E10[5]) {
		return;
	}
	auto& eventData = *reinterpret_cast<CSceneGameMain*>(pool_C90E10[5]);
	if (eventData.event == EVENT::MAIN) {
		hasEnteredMainScene = true;
	}
	if (hasEnteredMainScene) {
		for (uint8 playerIndex = 0; playerIndex < 4; playerIndex++) {
			CrimsonReversedCalls::InputsUpdate_sub_14032CFE0(0x140D54A10, playerIndex, 0);
		}
	}
}

void GUI_Render(IDXGISwapChain* pSwapChain) {
	OptionHelpResetFrame();
    if (g_scene != SCENE::GAME) {
        devilTriggerReadyPlayed = !activeConfig.playDTReadySFXAtMissionStart;
    }
	g_inMainMenu = TitleScreenShown();
	CrimsonOnTick::ReconcileVergilUnlockAtTitle();

	UI::ResetID(0);

	PreventEmptyCrimsonGUIHotkey();
    AdjustBackgroundColorAndTransparency();

	if (g_scene == SCENE::MAIN && s_titleShown && g_inMainMenu && !g_inGameCutscene && !InCutscene()) {
		if (activeCrimsonConfig.Onboarding.welcomeStage == 0) {
			Welcome();
		} else {
			CrimsonOnboarding::Run(pSwapChain);
		}
	}
	StoreHDCKeybinds();
	OverrideHDCKeybinds();
	UpdateImGuiBack();
    Main(pSwapChain);
    Shop::ShopWindow();
	ShowButtonConfigWindow();
	RenderMainMenuInfo(pSwapChain);

	ActorWindow();
	EventDataWindow();
	ExpWindow();
	FileDataWindow();
	MissionDataWindow();
	RegionDataWindow();
	SoundWindow();
	if (showDarkslayerAerialCleaveWindow && activeCrimsonGameplay.Debug.debugTools) {
		// CrimsonDarkslayer::AerialCleaveDebugWindow(showDarkslayerAerialCleaveWindow);
	}
	if (showDanteAerialTweaksWindow && activeCrimsonGameplay.Debug.debugTools) {
		CrimsonAerialTweaks::DrawDanteDebugWindow(showDanteAerialTweaksWindow);
	}
	if (showVergilAerialTweaksWindow && activeCrimsonGameplay.Debug.debugTools) {
		CrimsonGameplay::VergilAerialTweaksWindow(showVergilAerialTweaksWindow);
	}
	/*
	if (showDarkslayerDimensionSlashWindow && activeCrimsonGameplay.Debug.debugTools) {
		CrimsonDarkslayer::DimensionSlashDebugWindow(showDarkslayerDimensionSlashWindow);
	}
	if (showShootingStarWindow && activeCrimsonGameplay.Debug.debugTools) {
		CrimsonShootingStar::DebugWindow(showShootingStarWindow);
	}
	if (showEcstasyWindow && activeCrimsonGameplay.Debug.debugTools) {
		CrimsonGameplay::EcstasyDebugWindow(showEcstasyWindow);
	}
	*/
	if (showButtonPromptsWindow && activeCrimsonGameplay.Debug.debugTools) {
		CrimsonButtonPromptsDebug::Window(showButtonPromptsWindow);
	}
	if (showSplitscreenHudWindow) {
		CrimsonSplitscreen::HudTuningWindow(&showSplitscreenHudWindow);
	}
	if (showDanteHUD2Window) {
		CrimsonHUD::DanteHUD2TuningWindow(&showDanteHUD2Window);
	}
	if (showDanteHUD2SplitWindow) {
		CrimsonHUD::DanteHUD2SplitTuningWindow(&showDanteHUD2SplitWindow);
	}
	if (showBossHUD2Window) {
		CrimsonHUD::BossHUD2TuningWindow(&showBossHUD2Window);
	}
	if (showReviveTuningWindow) {
		// CrimsonRevive::DrawTuningWindow(&showReviveTuningWindow);
	}
	if (showSinglePlayerHudWindow) {
		HUD_SinglePlayerWindow(&showSinglePlayerHudWindow);
	}
	if (showMultiplayerHudWindow) {
		HUD_MultiplayerWindow(&showMultiplayerHudWindow);
	}
	if (showLockOnHudWindow) {
		HUD_LockOnWindow(&showLockOnHudWindow);
	}
	if (showMultiplayerBarsWindow) {
		CrimsonMultiplayerBars::DrawTuningWindow(&showMultiplayerBarsWindow);
	}
	scaleFactorX = ImGui::GetIO().DisplaySize.x / 1920;
	scaleFactorY = ImGui::GetIO().DisplaySize.y / 1080;
	scaleFactor = (scaleFactorX + scaleFactorY) / 2.0f;
	scaledFontSize = UI::g_UIContext.DefaultFontSize * scaleFactorY;
	itemWidth = scaledFontSize * 8.0f;

    PauseWhenGUIOpened();
    GamepadToggleShowMain();
	if (activeConfig.debugOverlayData.enable) {
		DebugOverlayWindow(UI::g_UIContext.DefaultFontSize);
	}
    MissionOverlayWindow(UI::g_UIContext.DefaultFontSize);
    BossLadyActionsOverlayWindow();
    BossVergilActionsOverlayWindow();
    
	// Calling this from GUI Render is the safest way to ensure this will run on-tick properly
	// outside of In Game.32CFE0
	//ExperimentalInputUpdate();

	CrimsonOnTick::FrameResponsiveGameSpeed();
	CrimsonMenuAnimation::OnTick();
	CrimsonOnTick::LevelFullyLoadedDelay();
	CrimsonBetterArkham2::OnTick();
    // TIMERS
    CrimsonTimers::CallAllTimers();

    MultiplayerBars(pSwapChain);
    CrimsonHUD::RenderRevivePrompts();
	PreloadSpriteTextures(pSwapChain);
	PreloadWeaponWheels(pSwapChain);
	WeaponWheels1PController(pSwapChain);
	WeaponWheelsMultiplayerController(pSwapChain);
	WorldSpaceWeaponWheels1PController(pSwapChain);
	WorldSpaceWeaponWheelsController(pSwapChain);
	CrimsonHUD::RedOrbCounterWindow();
	CrimsonBetterArkham2::BlackoutArkham2OriginalScene();
	CrimsonHUD::CheatsHUDIndicatorWindow();
	CrimsonHUD::CheatHotkeysPopUpWindow();
	CrimsonHUD::NowPlayingBannerWindow();
	CrimsonHUD::StyleMeterWindows();
	CrimsonHUD::StylishPointsWindow();
	CrimsonHUD::MissionTimerDisplay();
	CrimsonHUD::LockOnWindows();
	CrimsonHUD::StunDisplacementLockOnWindows();
	CrimsonHUD::ShieldLockOnWindows();
	CrimsonHUD::StyleDisplayWindow();
	CrimsonHUD::StyleTextDisplayWindow();
	CrimsonHUD::StyleLvlDispWindow();
	CrimsonHUD::StyleEXPDisplayWindow();
	CrimsonHUD::RoyalGaugeDispWindow();
	CrimsonHUD::MirageGaugeMainPlayer();
	CrimsonHUD::DanteHUD2Render();
	CrimsonHUD::BossHUD2Render(showBossHUD2Window);

	UI::g_UIContext.SelectedGameMode = (UI::UIContext::GameModes)activeCrimsonGameplay.GameMode.preset;
	RenderMissionResultGameModeStats();
	RenderMissionResultVersionDisplay();
	RenderMissionResultCheatsUsed();
	//CrimsonGameModes::TrackGameMode();
	//CrimsonGameModes::TrackCheats();
	//CrimsonGameModes::TrackMissionResultGameMode();
	//CrimsonOnTick::CrimsonMissionClearSong();
	//CrimsonOnTick::DivinityStatueSong();
	//CrimsonSDL::ReduceMusicVolumeInPause();

	//CrimsonSDL::CheckAndOpenControllers();
	//CrimsonSDL::UpdateJoysticks();


    HandleKeyBindings(keyBindings.data(), keyBindings.size());


    if (g_shopTimer > 0) {
        g_shopTimer -= 1.0f;
    }

    HandleSaveTimer(g_FrameRate);
    ImGui::PopStyleColor();
    // static bool enable = true;
    // ImGui::ShowDemoWindow(&enable);
}

void GUI_Init() {
    LogFunction();

    //BuildFonts();

    UpdateGlobalScale();

    UI::SetStyleCrimson();
	UI::BuildFontsCrimson();

    Actor_UpdateIndices();
    Arcade_UpdateIndices();
}
