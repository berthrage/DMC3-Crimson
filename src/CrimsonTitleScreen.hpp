#pragma once

#include <string>
#include <vector>

#include "Core/DataTypes.hpp"

namespace CrimsonTitleScreen {

// The entries of the title screen combo
extern std::vector<std::string> names;

// Copies our id900 pacs into the game's loose folder, the game only finds them there
void CopyFiles();

// Points the title resource at the selected pac, leaving it unchanged and returning false when unavailable
bool Apply(const std::string& name);

// True when the original title step has to be skipped this frame
bool OnTitleStep(void* titleStep);

// True while the quit prompt is up, the title mouse selection has to stay out of the way
bool IsQuitPromptOpen();

// True during the quit prompt's native update while its Back latch is still waiting for release
bool ShouldSuppressQuitPromptBack();

// True when the original title menu update has to be skipped this frame
bool OnTitleMenuUpdate(byte8* title);

}
