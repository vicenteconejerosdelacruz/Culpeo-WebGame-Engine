#pragma once

#include <unordered_map>
#include <set>
#include <string>
#include <functional>
#include <SimpleMath.h>
#include <nlohmann/json.hpp>
#include <JObject.h>
#include <Controller.h>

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

		std::set<JUUID> ControllersUUIDs()
		{
			std::set<JUUID> ctrls;
			for (auto& el : at("controllers").items()) {
  				ctrls.insert(el.value());
			}
			return ctrls;
		}

		void MapControllers();

		//transformations
		void rotation(XMVECTOR r);
		XMVECTOR rotationQ();
		void rotationQ(XMVECTOR Q);
		void updateRotationQ();
		void position(XMVECTOR p);
		XMVECTOR positionV();
		void scale(XMVECTOR s);
		XMVECTOR scaleV();

		// //boundingbox
		BoundingBox GetBoundingBox();

		// //datatypes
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

	SceneObjectID CreateSceneObject(SceneUnitId id, nlohmann::json& json);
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
