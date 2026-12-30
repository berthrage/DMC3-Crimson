#pragma once

namespace CrimsonMenuInput {

// Menus, messages and cutscene skips only read pad 0; with several players every player's pad drives them.
void InitHooks();

// True when a menu reader asked for a pad word since the last call, resets it.
bool ConsumeMenuActivity();

// True when the options toggles page read its up/down word since the last call, resets it.
bool ConsumeOptionsPageActivity();

// True while the wrong weapon hint typewriter text is live, not a menu.
bool IsWrongWeaponHintActive();

}
