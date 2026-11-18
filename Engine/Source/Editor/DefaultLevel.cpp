#include "DefaultLevel.h"
#include <Utils/AssetStream.h>

// #if defined(_EDITOR)

namespace Editor::DefaultLevel {

  nlohmann::json GetDefaultLevel()
  {
    nlohmann::json level;
    // Lanzamos un hilo en segundo plano usando std::thread (se convierte en un Web Worker)
    std::thread([&level]() {
      try {

        AssetStream assetStream(defaultLevelsFolder + "default_level.yaml");
        auto& file = assetStream.get();
        YAML::Node level_yaml = YAML::Load(file);
        level = yaml_to_json(level_yaml);

      } catch (const std::exception& e) {
        std::cerr << "[CRITICAL] Excepción en hilo de default level: " << e.what() << std::endl;
      } catch (...) {
        std::cerr << "[CRITICAL] Excepción desconocida en hilo de default level." << std::endl;
      }
    }).join();

    return level;
  }
}

// #endif