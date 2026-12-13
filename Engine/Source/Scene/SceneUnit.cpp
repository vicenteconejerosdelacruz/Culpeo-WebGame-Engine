#include "SceneUnit.h"
#include <Renderer.h>
#include <Scene.h>
// #include <Renderable/Renderable.h>
// #include <SceneObject.h>
// #include <Scripting.h>
#if defined(_EDITOR)
#include <Editor.h>
#include <MousePicking.h>
#endif

extern std::unique_ptr<JRenderer> renderer;

#if defined(_EDITOR)
namespace Editor
{
	extern std::unordered_map<SceneUnitId, SceneObjectID> editorCameraUUID;
	extern MousePicking mousePicking;
}
#endif

static std::mutex preRenderMutex;

namespace Scene
{
	// extern void RenderSceneCameras(SceneUnitId id);
	// extern SceneObject* GetSceneObjectPointer(SceneUnitId id, JUUID uuid);
	// extern void MoveSceneObjectUnit(JUUID uuid, SceneUnitId fromId, SceneUnitId toId);

	SceneUnit::SceneUnit(SceneUnitId unit, std::string name)
	{
		id = unit;
		unitName = name;
		markedForDelete = false;
		frame = 0U;
// 		beingCreated = true;
// 		beingDestroyed = false;
// 		deleteCallback = nullptr;
		isolated = false;
		binder.unit = unit;
// #if defined(_EDITOR)
// 		canBuildAssetsTree = std::make_unique<std::atomic_uint>(0U);
// #else
// 		isPaused = false;
// #endif
// 		CreateShadowMapResources(id);
	}

	SceneUnit::~SceneUnit()
	{
		// DestroyShadowMapResources(id);
	}

	SceneUnitId SceneUnit::Id() const
	{
		return id;
	}

// 	void SceneUnit::MarkForDelete(std::function<void()> cb)
// 	{
// 		markedForDelete = true;
// 		deleteCallback = cb;
// 	}

	bool SceneUnit::MarkedForDelete()
	{
		return markedForDelete;
	}

// 	bool SceneUnit::BeingCreated()
// 	{
// 		return beingCreated;
// 	}

// 	bool SceneUnit::BeingDestroyed()
// 	{
// 		return beingDestroyed;
// 	}

// 	unsigned int SceneUnit::DeleteFrames()
// 	{
// 		return deleteFrames;
// 	}

// 	void SceneUnit::DecreaseDeleteFrames()
// 	{
// 		deleteFrames--;
// 	}

// 	void SceneUnit::CallDeleteCallback()
// 	{
// 		if (deleteCallback)
// 			deleteCallback();
// 	}

	void SceneUnit::SetIsolated(bool value)
	{
		isolated = value;
	}

	bool SceneUnit::IsIsolated()
	{
		return isolated;
	}

// 	void SceneUnit::DestroySceneObjects()
// 	{
// 		DestroyTriggers(id);
// 		DestroyBoundaries(id);
// 		DestroyRenderables(id);
// 		DestroySoundEffects(id);
// 		DestroyLights(id);
// 		DestroyCameras(id);
// 		DestroyPhysicScenes(id);
// 		DestroySceneControllers(id);
// 	}

// 	std::unordered_map<JUUID, SceneObjectType>& SceneUnit::GetSceneObjectTypes()
// 	{
// 		return sceneObjectsTypes;
// 	}

// 	std::unordered_map<SceneObjectType, std::set<JUUID>>& SceneUnit::GetSceneObjects()
// 	{
// 		return sceneObjects;
// 	}

// 	std::set<JUUID>& SceneUnit::GetUnboundedSceneObjects()
// 	{
// 		return unboundedSceneObjects;
// 	}

// 	void SceneUnit::InitFrame2FrameProcessor(CComPtr<ID3D12Device2> d3dDevice, size_t capacity, size_t id)
// 	{
// 		commandsProcessor = std::make_unique<CommandsProcessor>(d3dDevice, capacity, id);
// 	}

// 	void SceneUnit::InitComputeProcessor(CComPtr<ID3D12Device2> d3dDevice, size_t capacity, size_t id)
// 	{
// 		computeProcessor = std::make_unique<CommandsProcessor>(d3dDevice, capacity, id);
// 	}

	void SceneUnit::Bind(JUUID uuidA, JUUID uuidB)
	{
		binder.insert(uuidA, uuidB);
	}

	void SceneUnit::Unbind(JUUID uuid)
	{
		binder.erase(uuid);
	}

	void SceneUnit::Unbind(JUUID uuidA, JUUID uuidB)
	{
		binder.erase(uuidA, uuidB);
	}

	bool SceneUnit::IsBound(JUUID uuid)
	{
		//return sceneObjectsTypes.contains(uuid) && !unboundedSceneObjects.contains(uuid);
		return !unboundedSceneObjects.contains(uuid);
	}

	void SceneUnit::AddSceneObjectToUnboundPool(JUUID uuid)
	{
		unboundedSceneObjects.insert(uuid);
	}

	void SceneUnit::RemoveSceneObjectFromUnboundPool(JUUID uuid)
	{
		if (unboundedSceneObjects.contains(uuid))
			unboundedSceneObjects.insert(uuid);
	}

// 	//F2F
// 	CComPtr<ID3D12GraphicsCommandList2>& SceneUnit::GetCommandList()
// 	{
// 		return commandsProcessor->GetCommandList();
// 	}

// 	void SceneUnit::ResetCommandList()
// 	{
// 		commandsProcessor->ResetCommandList();
// 	}

// 	void SceneUnit::NextCommandList()
// 	{
// 		commandsProcessor->Next();
// 	}

	// unsigned int SceneUnit::Frame() const
	// {
	// 	return frame;
// 		return commandsProcessor->frame;
	// }

// 	void SceneUnit::CloseCommandList()
// 	{
// 		commandsProcessor->CloseCommandList();
// 	}

// 	void SceneUnit::SubmitCommandList()
// 	{
// 		commandsProcessor->ExecuteCommandList();
// 	}

	void SceneUnit::Render()
	{
		using namespace Scene;

#if defined(_EDITOR)
		using namespace Editor;
		bool canSwapCamera = !IsPlaying(id) && !IsIsolated();
		bool sceneCamera = true;
		auto swapCam=[&]{
			if(!canSwapCamera) return;
			if(sceneCamera)
				SwitchToSceneUnitEditorCamera(id);
			else
				SwitchToSceneUnitEditorPlayCamera(id);
			sceneCamera=!sceneCamera;
		};
#endif

		PreRender();

		#if defined(_EDITOR)
		swapCam();
		#endif
		
// 		bool processRendering = commandsProcessor && renderer->GetBackBufferIndex() == Frame();
		bool processRendering = true;
		if (!IsIsolated())
			processRendering &= GetCountFromSwapChainCameras(id) > 0;

		wgpu::CommandEncoder encoder = renderer->GetDevice().CreateCommandEncoder();

		if (processRendering)
		{
			#if defined(_EDITOR)
			CameraID camera(editorCameraUUID.at(id));
			if (!IsPlaying(id))
				HandleEditorMouseMovements(id);
			#endif
			WriteUniformBuffers(id);

			#if defined(_EDITOR)
			if (GetCountFromSwapChainCameras(id) > 0 && editorCameraUUID.contains(id))
			{
				RenderPickingPass(id, camera, encoder);
			}
			#endif

			RenderSceneShadowMaps(id, encoder);
			RenderSceneCameras(id, encoder);
			#if defined(_EDITOR)
			RenderGizmos(id, camera, encoder);
			#endif
		}

		wgpu::CommandBuffer commands = encoder.Finish();
		renderer->GetDevice().GetQueue().Submit(1, &commands);

		#if defined(_EDITOR)
		PickFromScene(id);
		#endif

		#if defined(_EDITOR)
		swapCam();
		#endif
	}

	void SceneUnit::PushToPreRender(std::function<void()> cb, std::string name)
	{
		std::lock_guard<std::mutex> lock(preRenderMutex);
		preRenderCallbacks.push_back(std::make_tuple(cb,name));
	}

	void SceneUnit::PreRender()
	{
		std::lock_guard<std::mutex> lock(preRenderMutex);

		if(preRenderCallbacks.empty())
			return;

		for(auto& [cb,name]:preRenderCallbacks)
		{
			// if(!name.empty())
			// 	std::cout << "executing preRenderCallback(" << name << ")" << std::endl;
			cb();
		}
		preRenderCallbacks.clear();
		preRenderCallbacks.shrink_to_fit();
	}

// 	void SceneUnit::PostRender()
// 	{
// #if defined(_EDITOR)
// 		using namespace Editor;
// 		PickFromScene(id);
// #endif
// 	}

// 	CComPtr<ID3D12GraphicsCommandList2>& SceneUnit::GetComputeCommandList()
// 	{
// 		return computeProcessor->GetCommandList();
// 	}

// 	void SceneUnit::ResetComputeCommandList()
// 	{
// 		computeProcessor->ResetCommandList();
// 	}

// 	void SceneUnit::CloseComputeCommandList()
// 	{
// 		computeProcessor->CloseCommandList();
// 	}

// 	void SceneUnit::SubmitComputeCommandList()
// 	{
// 		computeProcessor->ExecuteCommandList();
// 	}

// 	void SceneUnit::NextComputeCommandList()
// 	{
// 		computeProcessor->Next();
// 	}

// 	void SceneUnit::RunComputeShaders()
// 	{
// 		using namespace Scene;
// 		ResetComputeCommandList();
// 		//RunBoundingBoxComputeShaders(id);
// 	}

// 	void SceneUnit::SolveComputeShaders()
// 	{
// 		using namespace Scene;
// 		//RunBoundingBoxComputeShadersSolution(id);
// 		CloseSubmitAndNextComputeCommandList();
// 	}
// #if defined(_EDITOR)
// 	bool SceneUnit::CanBuildAssetsTree()
// 	{
// 		return canBuildAssetsTree->load() == 0U;
// 	}

// 	void SceneUnit::SetCanBuildAssetsTree(bool value)
// 	{
// 		if (!value)
// 		{
// 			canBuildAssetsTree->fetch_add(1U);
// 		}
// 		else
// 		{
// 			unsigned int prev = canBuildAssetsTree->fetch_sub(1U);
// 			assert(prev != 0);
// 		}
// 	}
// #else
// 	bool SceneUnit::IsPaused() const
// 	{
// 		return isPaused;
// 	}

// 	void SceneUnit::SetPaused(bool value)
// 	{
// 		isPaused = value;
// 	}
// #endif

};