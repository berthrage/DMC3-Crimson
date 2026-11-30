#pragma once

#include <string>
#include <vector>

struct GfxTexture;

namespace CrimsonButtonPrompts {

// The folders under Paths::buttons
extern std::vector<std::string> names;

// Rescans Paths::buttons, every folder with both prompt files becomes an entry
void Scan();

// Points the loaded font/menu textures at the selected DDS files
bool Apply(const std::string& name);
extern "C" void ButtonPromptTextureLoad(GfxTexture* texture);

}
