#pragma once

#include <string>
#include <vector>

namespace CrimsonTitleScreen {

// The entries of the title screen combo
extern std::vector<std::string> names;

// Copies our id900 pacs into the game's loose folder, the game only finds them there
void CopyFiles();

// Points the title resource at the selected pac, leaving it unchanged and returning false when unavailable
bool Apply(const std::string& name);

// True when the original title step has to be skipped this frame
bool OnTitleStep(void* titleStep);

}
