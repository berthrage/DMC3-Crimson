#pragma once

namespace CrimsonExePatcher {

enum class Result {
    Continue,
    Relaunching,
    Unsupported,
};

// From Crimson DllMain, before anything else touches the game.
Result Run();

}
