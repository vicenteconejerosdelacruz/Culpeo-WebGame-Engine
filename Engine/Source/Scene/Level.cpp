#include <Level.h>
#include <SceneUnit.h>
#include <fstream>
#include <SceneObject.h>
#include <Light/ShadowMap.h>
#if defined(_EDITOR)
#include <Editor.h>
#include <DefaultLevel.h>
#endif

namespace Scene
{
	extern void BindSceneObjects(SceneUnitId id);
};

namespace Scene::Level
{
	using namespace Scene;
	// using namespace Physics;

	std::filesystem::path levelToLoad;
#if defined(_EDITOR)
	bool loadDefaultLevel = false;
#endif

	void SetLevelToLoad(std::string levelName)
	{
		levelToLoad = levelName;
	}

#if defined(_EDITOR)
	void SetDefaultLevelToLoad()
	{
		loadDefaultLevel = true;
	}
#endif

	bool PendingLevelToLoad()
	{
#if defined(_EDITOR)
		return !levelToLoad.empty() || loadDefaultLevel;
#else
		return !levelToLoad.empty();
#endif
	}

	nlohmann::json GetLevelFromFile(std::filesystem::path filename)
	{
		// std::string pathStr = "" + (std::filesystem::exists(filename) ? filename.generic_string() : (defaultLevelsFolder + filename.generic_string() + (filename.has_extension() ? "" : ".yaml")));
		// OutputDebugStringA(std::string("Loading level: " + pathStr + "\n").c_str());

		// std::ifstream file(pathStr);

		// YAML::Node level_yaml = YAML::Load(file);
		nlohmann::json level;// = yaml_to_json(level_yaml);

		// file.close();

		return level;
	}


	void LoadSceneObjects(std::unique_ptr<SceneUnit>& scene, nlohmann::json& data, std::function<void(std::string, unsigned int, unsigned int)> progress)
	{
		for(unsigned int idx=0U ; idx<data.size() ; idx++)
		{
			CreateSceneObject(scene->Id(), data.at(idx));
		}
	}

	static std::mutex loadLevelMutex;
	void LoadLevel(std::unique_ptr<SceneUnit>& scene, std::string filename, nlohmann::json data, std::function<void(std::string, unsigned int, unsigned int)> progress, bool initPhysX)
	{

		#if defined(_EDITOR)
		using namespace Editor;
		#endif
		std::lock_guard<std::mutex> lock(loadLevelMutex);
		using namespace Scene;
		SceneUnitId id = scene->Id();

		#if defined(_EDITOR)
		if (!scene->IsIsolated())
		{
			CreateSceneUnitBillboards(id);
 			// CreateSceneUnitPhysicsController(id);
 			// AttachPhysicsAvatars(id, data);
		}
		// #elif defined(_DEVELOPMENT)
 		//AttachPhysicsAvatars(id, data);
		#endif

		LoadSceneObjects(scene, data, progress);

		MapControllers(id);
		CreateLightsShadowMaps(id);

		#if defined(_EDITOR)
		if (!scene->IsIsolated())
		{
			CreateSceneUnitEditorIndependentCamera(id);
			CreatePickingPass(id);
		}
		#endif
		
		BindSceneObjects(id);
	
		// if (initPhysX)
		// {
		//		CreatePhysicsObjectsBehaviors(id);
		// }
		// else
		// {
		// 		pendingPhysicsCreation.insert(id);
		// }
		//leave this to last

		#if defined(_EDITOR)
		if (!scene->IsIsolated())
		{
			// CreateSceneUnitEditorIndependentCamera(id);
			// CreatePickingPass(id);
			CreateSceneUnitGameController(id);
			// CreateSceneUnitBoundingBox(id);
			CreateRegisteredBillboards(id);
		}
		#endif
	}
}