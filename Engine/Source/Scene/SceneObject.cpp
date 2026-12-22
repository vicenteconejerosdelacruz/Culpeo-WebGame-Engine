#include "SceneObject.h"
#include <memory>
#include <mutex>
#include <SimpleMath.h>
#include <Controller.h>
#include <StepTimer.h>
#include <Renderable.h>
#if defined(_EDITOR)
#include <Editor.h>
#endif

extern StepTimer timer;

namespace Scene
{
	//using namespace Graphics;
	using namespace DirectX;
	typedef std::tuple<JNAME, std::unique_ptr<SceneObject>> SceneObjectTuple;
	typedef SceneObjectsContainer<SceneObjectTuple> SceneObjects;
	std::map<SceneUnitId, SceneObjects> SUSceneObjects;

	SceneObject::SceneObject(SceneUnitId id, nlohmann::json& json) :JObject(json)
	{
		unit = id;
		soName = json.at("name");
		
		#include <Attributes/JInit.h>
		#include "SceneObjectAtt.h"
		#include <JEnd.h>

		#include <Attributes/JUpdate.h>
		#include "SceneObjectAtt.h"
		#include <JEnd.h>

		// #include <Attributes/JV8Att.h>
		// #include "RenderableAtt.h"
		// #include <JEnd.h>
	}

#if defined(_EDITOR)
	void SceneObject::WriteJson(nlohmann::json& j)
	{
		#include <Editor/JWriteJson.h>
		#include "SceneObjectAtt.h"
		#include <JEnd.h>
	}

	void SceneObject::WriteEditorJson(nlohmann::json& j)
	{
		#include <Editor/JWriteEditorJson.h>
		#include "SceneObjectAtt.h"
		#include <JEnd.h>

		#include <Editor/JWriteMeta.h>
		#include "SceneObjectAtt.h"
		#include <JEnd.h>
	}
#endif

	void SceneObject::create_rotation(XMFLOAT3 v)
	{
		if (!contains("rotation"))
		{
			rotation(v);
		}
		updateRotationQ();
	}

	void SceneObject::rotation(XMFLOAT3 v)
	{
		(*this)["rotation"] = FromXMFLOAT3(v);
		updateRotationQ();
	}

	void SceneObject::rotation(XMVECTOR r)
	{
		XMFLOAT3 mr{};
        XMStoreFloat3(&mr, r);
		rotation(mr);
	}

	void SceneObject::Initialize()
	{
	}

	void SceneObject::JUpdate(nlohmann::json p)
	{
// #if defined(_EDITOR)
// 		Editor::MarkSceneUnitAsModified(unit);
// #endif
		JObject::JUpdate(p);
	}

	void SceneObject::JPatch(nlohmann::json p)
	{
// #if defined(_EDITOR)
// 		Editor::MarkSceneUnitAsModified(unit);
// #endif
		JObject::JPatch(p);
	}

	void SceneObject::MapControllers()
	{
		SceneObjectID so(unit,uuid());
		for(auto& cuid:ControllersUUIDs())
		{
			GetController(cuid)->Map(so());
		}
	}

	void SceneObject::Destroy()
	{
		// for (auto& cb : destroyCallbacks)
		// {
		// 	cb();
		// }
	}

	XMVECTOR SceneObject::rotationQ()
	{
		return rotationQuaternion;
	}

	void SceneObject::rotationQ(XMVECTOR Q)
	{
		rotationQuaternion = Q;
	}

	void SceneObject::updateRotationQ()
	{
		XMFLOAT3 v = rotation();
		rotationQuaternion = XMQuaternionRotationRollPitchYaw(
			XMConvertToRadians(v.x),
			XMConvertToRadians(v.y),
			XMConvertToRadians(v.z)
		);
	}

	void SceneObject::position(XMVECTOR p)
	{
		XMFLOAT3 pos{};
        XMStoreFloat3(&pos, p);
		position(pos);
	}

	XMVECTOR SceneObject::positionV()
	{
		XMFLOAT3 pos = position();
		return XMLoadFloat3(&pos);
	}

	void SceneObject::scale(XMVECTOR s)
	{
		XMFLOAT3 sc{};
        XMStoreFloat3(&sc, s);
		scale(sc);
	}

	XMVECTOR SceneObject::scaleV()
	{
		XMFLOAT3 pos = scale();
		return XMLoadFloat3(&pos);
	}

	BoundingBox SceneObject::GetBoundingBox()
	{
		if(!contains("controllers") || at("controllers").empty())
			return BoundingBox(position(), { 0.1f,0.1f,0.1f });
		
		std::set<Controller*> controllers;
		for(auto& [name, uuid]:at("controllers").items())
		{
			auto controller = GetController<Controller>(uuid);
			if(controller)
				controllers.insert(controller);
		}			

		if(controllers.empty())
			return BoundingBox(position(), { 0.1f,0.1f,0.1f });

		return GetContainedBoundingBox(controllers);
	}

// #if defined(_EDITOR)
// 	std::map<std::string, ScriptBinding> SceneObject::GetScriptBindingOptions()
// 	{
// 		return {
// 			{ at("name"), ScriptBinding(std::string(at("uuid"))) }
// 		};
// 	}
// #endif

	static inline std::mutex sceneObjectMutex;
	SceneObjectID CreateSceneObject(SceneUnitId id, nlohmann::json& json)
	{
		std::lock_guard<std::mutex> lock(sceneObjectMutex);
		JUUID uuid = json.at("uuid");
		JNAME name = json.at("name");

		if(!SUSceneObjects.contains(id))
			SUSceneObjects[id] = SceneObjects();

		auto& uuidSceneObjects = SUSceneObjects.at(id);
		if (uuidSceneObjects.contains(uuid))
		{
			assert(!!!"creation collision");
		}

		//build
		std::unique_ptr<SceneObject> jT = std::make_unique<SceneObject>(id, json);
		uuidSceneObjects.insert_or_assign(uuid, std::make_tuple(name, std::move(jT)));
		std::get<1>(uuidSceneObjects.at(uuid))->Initialize();
		return SceneObjectID(id,uuid);
	}

	bool SceneObjectExists(SUUUID suid)
	{
		return SceneObjectExists(std::get<0>(suid), std::get<1>(suid));
	}

	bool SceneObjectExists(SceneObjectID so)
	{
		return SceneObjectExists(so.unit(), so.uuid());
	}

	bool SceneObjectExists(SceneUnitId id, JUUID uuid)
	{
		if(!SUSceneObjects.contains(id)) return false;
		auto& uuidSceneObjects = SUSceneObjects.at(id);
		return uuidSceneObjects.contains(uuid);
	}

	std::unique_ptr<SceneObject>& GetSceneObject(SceneUnitId id, JUUID uuid)
	{
		auto& uuidSceneObjects = SUSceneObjects.at(id);
		return std::get<1>(uuidSceneObjects.at(uuid));
	}

	nlohmann::json WriteJson(SceneUnitId id)
	{
		nlohmann::json j = nlohmann::json::array();

		if(!SUSceneObjects.contains(id)) return j;
		auto& uuidSceneObjects = SUSceneObjects.at(id);

		for(auto& [uuid, tup]:uuidSceneObjects)
		{
			std::unique_ptr<SceneObject>& so = std::get<1>(tup);
			if(so->contains("hidden") && so->at("hidden")==true)
				continue;

			nlohmann::json soJ;
			so->WriteJson(soJ);
			j.push_back(soJ);
		}

		return j;
	}

	nlohmann::json WriteEditorJson(SceneUnitId id)
	{
		nlohmann::json j = nlohmann::json::array();

		if(!SUSceneObjects.contains(id)) return j;
		auto& uuidSceneObjects = SUSceneObjects.at(id);

		for(auto& [uuid, tup]:uuidSceneObjects)
		{
			std::unique_ptr<SceneObject>& so = std::get<1>(tup);
			if(so->contains("hidden") && so->at("hidden")==true)
				continue;

			nlohmann::json soJ;
			so->WriteEditorJson(soJ);
			j.push_back(soJ);
		}

		return j;
	}

	nlohmann::json WriteSceneHierarchy(SceneUnitId id)
	{
		nlohmann::json j = nlohmann::json::array();

		if(!SUSceneObjects.contains(id)) return j;
		auto& uuidSceneObjects = SUSceneObjects.at(id);

		for(auto& [uuid, tup]:uuidSceneObjects)
		{
			auto& so = std::get<1>(tup);
			if(so->contains("hidden") && so->at("hidden")==true) continue;

			nlohmann::json p;
			p["uuid"] = uuid;
			p["name"] = std::get<0>(tup);
			j.push_back(p);
		}
		return j;
	}

	void SceneUnitsSteps()
	{
		for(auto& [id,_]:SUSceneObjects)
		{
			SceneObjectStep(id);
		}
	}

	void SceneObjectStep(SceneUnitId id)
	{
		#if defined(_EDITOR)
		using namespace Game;
		using namespace Editor;

		ControllersEditorStep(id);
		#endif

		AnimableStep(id, timer.GetDeltaSeconds());
		
		auto& uuidSceneObjects = SUSceneObjects.at(id);

		for(auto& [uuid, tup]:uuidSceneObjects)
		{
			std::unique_ptr<SceneObject>& so = std::get<1>(tup);
			size_t fromEditor = 0ULL;

			fromEditor = 0ULL;
			if(so->dirty(SceneObject::SceneObject_UpdateFlags::Update_position, &fromEditor))
			{
				so->clean(SceneObject::SceneObject_UpdateFlags::Update_position);
				if(fromEditor)
					ResetGizmoForSceneObject(so->SUuuid());
			}

			fromEditor = 0ULL;
			if(so->dirty(SceneObject::SceneObject_UpdateFlags::Update_rotation, &fromEditor))
			{
				so->updateRotationQ();
				so->clean(SceneObject::SceneObject_UpdateFlags::Update_rotation);
				if(fromEditor)
					ResetGizmoForSceneObject(so->SUuuid());
			}

			fromEditor = 0ULL;
			if(so->dirty(SceneObject::SceneObject_UpdateFlags::Update_scale, &fromEditor))
			{
				so->clean(SceneObject::SceneObject_UpdateFlags::Update_scale);
				if(fromEditor)
					ResetGizmoForSceneObject(so->SUuuid());
			}

			if(so->dirty(SceneObject::SceneObject_UpdateFlags::Update_name))
			{
				Editor::Call("UpdateSceneHierarchySceneObjectName",so->uuid(), so->name());
				so->clean(SceneObject::SceneObject_UpdateFlags::Update_name);
			}
		}
	}
}