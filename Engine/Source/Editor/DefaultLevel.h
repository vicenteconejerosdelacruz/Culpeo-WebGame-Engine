#pragma once
#include <nlohmann/json.hpp>

// #if defined(_EDITOR)

namespace Editor::DefaultLevel {
	nlohmann::json GetDefaultLevel();
	void GetDefaultLevelAsync(std::function<void(nlohmann::json)> onComplete);
}

// #endif