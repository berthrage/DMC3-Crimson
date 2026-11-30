#pragma once

#include <string>
#include <vector>

namespace CrimsonButtonPrompts {

// Xbox or PlayStation, the folders under Paths::buttons
extern std::vector<std::string> names;

// Copies the variant into the game folder and swaps the DDS in whatever the game already has loaded
void Apply(const std::string& name);

}
