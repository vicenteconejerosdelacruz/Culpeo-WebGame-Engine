#pragma once

#include <unordered_map>
#include <set>
#include <string>
#include <functional>
#include <SimpleMath.h>
#include <nlohmann/json.hpp>
#include <JObject.h>
#include <Controller.h>
// #include <JTypes.h>
// #include <Scripting.h>
// #include <SceneObjectDecl.h>
// #include <SceneObjectDef.h>
// #if defined(_EDITOR)
// #include <IconsFontAwesome5.h>
// #endif

// inline const std::unordered_map<SceneObjectType, std::string> SceneObjectTypeToString = {
// 	{ SO_Renderables, "Renderables" },
// 	{ SO_Lights,	"Lights" },
// 	{ SO_Cameras, "Cameras" },
// 	{ SO_SoundEffects, "SoundEffects" },
// 	{ SO_PhysicScenes, "PhysicScenes" },
// 	{ SO_Triggers, "Triggers" },
// 	{ SO_Boundaries, "Boundaries" },
// 	{ SO_SceneControllers, "SceneControllers" },
// };

// inline const std::unordered_map<std::string, SceneObjectType> StringToSceneObjectType = {
// 	{ "Renderables", SO_Renderables },
// 	{ "Lights", SO_Lights },
// 	{ "Cameras", SO_Cameras },
// 	{ "SoundEffects", SO_SoundEffects },
// 	{ "PhysicScenes", SO_PhysicScenes },
// 	{ "Triggers", SO_Triggers },
// 	{ "Boundaries", SO_Boundaries },
// 	{ "SceneControllers", SO_SceneControllers },
// };

// #if defined(_EDITOR)
// inline const std::unordered_map<SceneObjectType, const char*> SceneObjectsTypePanelMenuItems = {
// 	{ SO_Renderables, ICON_FA_SNOWMAN "Renderables" },
// 	{ SO_Lights, ICON_FA_LIGHTBULB "Lights" },
// 	{ SO_Cameras, ICON_FA_CAMERA "Cameras" },
// 	{ SO_SoundEffects, ICON_FA_MUSIC "SoundEffects" },
// 	{ SO_PhysicScenes, ICON_FA_IGLOO "PhysicScenes" },
// 	{ SO_Triggers, ICON_FA_IGLOO "Triggers" },
// 	{ SO_Boundaries, ICON_FA_IGLOO "Boundaries" },
// 	{ SO_SceneControllers, ICON_FA_IGLOO "SceneControllers" },
// };
// #endif

// inline const std::unordered_map<SceneObjectType, std::string> SceneObjectTypeJsonContainer =
// {
// 	{ SO_Renderables, "renderables" },
// 	{ SO_Lights, "lights" },
// 	{ SO_Cameras, "cameras" },
// 	{ SO_SoundEffects, "sounds" },
// 	{ SO_PhysicScenes, "physicScenes" },
// 	{ SO_Triggers, "triggers" },
// 	{ SO_Boundaries, "boundaries" },
// 	{ SO_SceneControllers, "sceneControllers" },
// };

// inline const std::unordered_map<std::string, std::string> JsonContainerToString =
// {
// 	{ "renderables", "Renderables" },
// 	{ "lights", "Lights" },
// 	{ "cameras", "Cameras" },
// 	{ "sounds", "SoundEffects" },
// 	{ "physicScenes", "PhysicScenes" },
// 	{ "triggers", "Triggers" },
// 	{ "boundaries", "Boundaries" },
// 	{ "sceneControllers", "SceneControllers" },
// };

// inline const std::unordered_map<std::string, std::string> StringToJsonContainer =
// {
// 	{ "Renderables", "renderables" },
// 	{ "Lights", "lights" },
// 	{ "Cameras", "cameras" },
// 	{ "SoundEffects", "sounds" },
// 	{ "PhysicScenes", "physicScenes" },
// 	{ "Triggers", "triggers" },
// 	{ "Boundaries", "boundaries" },
// 	{ "SceneControllers", "sceneControllers" },
// };

template <typename T>
using SceneObjectsContainer = std::map<JUUID, T>;

using namespace Game;

namespace Scene
{
	// struct Renderable;
#if defined(_EDITOR)

#include <Attributes/JOrder.h>
#include "SceneObjectAtt.h"
#include <JEnd.h>

#endif
	struct SceneObject : JObject
	{
		#include <Attributes/JFlags.h>
		#include "SceneObjectAtt.h"
		#include <JEnd.h>

		#include <Attributes/JStr2Flag.h>
		#include "SceneObjectAtt.h"
		#include <JEnd.h>

		#include <Attributes/JDecl.h>
		#include "SceneObjectAtt.h"
		#include <JEnd.h>

		DEF_STRING2FLAGS_FUNC(SceneObject,JObject);

// #if defined(_EDITOR)
// 		virtual void DropJsonMoldAttributes(nlohmann::json& j) { j.at("uuid") = ""; }
// #endif

		//lifecycle
		SceneObject(SceneUnitId id, nlohmann::json& json);

#if defined(_EDITOR)
		void WriteJson(nlohmann::json& j) override;
		void WriteEditorJson(nlohmann::json& j) override;
#endif

		//static std::string GetClassName() { return "SceneObject"; }
		//std::string GetJClassName() override { return GetClassName(); }

		SceneUnitId Unit() override { return unit; }
		virtual void Initialize();
		// virtual void SetInitialConditions() {};
		// virtual void BindToScene() {};
		// virtual void Bind(JUUID uuid) {}
		// virtual void UnbindFromScene() {};
		// virtual void Unbind(JUUID uuid) {}
		virtual void Destroy();

		template<typename T>
		T* ControllerPtr()
		{
			return GetController<T>(at("controllers").at(T::GetControllerName()));
		}

		template<typename T>
		JUUID ControllerUUID()
		{
			return at("controllers").at(T::GetControllerName());
		}

		//transformations
		void rotation(XMVECTOR r);
		XMVECTOR rotationQ();
		void rotationQ(XMVECTOR Q);
		void updateRotationQ();
		void position(XMVECTOR p);
		XMVECTOR positionV();
		void scale(XMVECTOR s);
		XMVECTOR scaleV();
		// XMVECTOR positionV();
		// void updateRotationQ();
		// XMVECTOR rotationQ();
		// virtual XMVECTOR rotationQ() { return XMQuaternionIdentity(); }
		// virtual XMMATRIX world() { return XMMatrixIdentity(); }

		// //boundingbox
		// virtual BoundingBox GetBoundingBox() { return BoundingBox(); };
		BoundingBox GetBoundingBox();

		// //datatypes
		// virtual SceneObjectType JType() { return SO_None; }
		JUUID Juuid() { return JUUID(at("uuid")); }
		SUUUID SUuuid() { return std::make_tuple(unit, Juuid()); }
		std::string SUuuid_str() { return std::to_string(unit) + "/" + Juuid(); }

		//json patching
		void JUpdate(nlohmann::json p) override;
		void JPatch(nlohmann::json p) override;

// 		//Scripting
// 		virtual std::vector<ScriptBinding> GetScriptBindings() { return {}; }

#if defined(_EDITOR)
		//Billboard
		// RenderableID CreateBillboard(CameraID camera);
		// void UpdateBillboard(RenderableID renderable);

// 		//Gizmos
// 		virtual bool CanInteractWithGizmo(ImGuizmo::OPERATION operation) { return false; }
// 		virtual std::map<std::string, ScriptBinding> GetScriptBindingOptions();
#endif
// 		//lifecycle
// 		std::unique_ptr<std::atomic_bool> lifecycleState;

		//scene unit for which this scene object belongs
		SceneUnitId unit;
		std::string soName;
		std::vector<std::function<void()>> destroyCallbacks;
		//Transformation
		XMVECTOR rotationQuaternion;
	};

	void CreateSceneObject(SceneUnitId id, nlohmann::json& json);
	bool SceneObjectExists(SUUUID suid);
	bool SceneObjectExists(SceneObjectID so);
	bool SceneObjectExists(SceneUnitId, JUUID uuid);
	std::unique_ptr<SceneObject>& GetSceneObject(SceneUnitId id, JUUID uuid);
	nlohmann::json WriteJson(SceneUnitId id);
	nlohmann::json WriteEditorJson(SceneUnitId id);
	nlohmann::json WriteSceneHierarchy(SceneUnitId id);
	void SceneUnitsSteps();
	void SceneObjectStep(SceneUnitId id);
};

// using namespace Scene;
// using SceneObjectID = TSUUUID<SceneObject, GetSceneObject>;
