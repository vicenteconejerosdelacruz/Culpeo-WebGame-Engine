
// #include <imgui.h>
// #include <imgui_impl_win32.h>
// #include <imgui_impl_dx12.h>
// #include <IconsFontAwesome5.h>
// #include <ImGuizmo.h>
#include <Editor.h>
#include <SceneObject.h>
// #include <LoadingProgress.h>
#include <BillboardRegistry.h>
// #include <GizmoInteraction.h>
// #include <PhysicsDrawState.h>
#include <Renderer.h>
// #include <DeviceUtils/CommandsProcessor/CommandsProcessor.h>
// #include <DeviceUtils/RenderPass/SwapChainPass.h>
// #include <Game.h>
#include <Scene.h>
#include <Camera/Camera.h>
// #include <Level.h>
// #include <Yaml2Json.h>
// #include <DeviceUtils/Resources/Resources.h>
// #include <Templates.h>
#include <EditorMouseCamera.h>
#include <MousePicking.h>
// #include <RightPanelComponent.h>
// //Modals & Popus
// #include <CreatorModal.h>
// #include <DeletePrompt.h>
// #include <AnimationSequencerModal.h>
// #include <YesNoCancelModal.h>
// #include <SceneObjectPopup.h>
// #include <Modals/ScriptEditModal.h>
// #include <Modals/ScriptBindingModal.h>
// #include <Modals/BuildModal.h>
#include <emscripten/bind.h>
#include <emscripten/val.h>
#include <emscripten/html5.h>
#include <algorithm>
#include <cmath>

extern std::unique_ptr<JRenderer> renderer;

namespace Editor
{
	// //workbench & loading
	// nlohmann::json workbench;
	// std::string workbenchSelectedLevel;
	// LoadingProgress loadingProgress;

	// bool templatesModified = false;
	// std::mutex templatesTreeMutex;

	MouseGameAreaMode currentMouseMode = MOUSE_GAMEAREA_MODE_NONE;
	MousePicking mousePicking;
	EditorMouseCamera mouseCamera;

	//SceneUnits/levels
	SceneUnitId currentSceneUnitId=0ULL;
	// std::vector<std::tuple<SceneUnitId, std::string>> currentLevelName;
	// std::unordered_map<SceneUnitId, bool> levelModified;
	// std::unordered_map<SceneUnitId, bool> defaultLevel;
	// //Gizmos
	// std::unordered_map<SceneUnitId, GizmoInteraction> gizmos;
	//SceneObject selection
	std::unordered_map<SceneUnitId, std::set<SceneObjectID>> selectedSceneObjects;
	//Game Interaction
	std::unordered_map<SceneUnitId, bool> isPlaying;
	std::unordered_map<SceneUnitId, bool> isPaused;
	// std::unordered_map<SceneUnitId, std::string> editorPrePlayDump;
	//BoundingBox
	std::unordered_map<SceneUnitId, SceneObjectID> boundingBox;
	//Editor Camera
	std::unordered_map<SceneUnitId, SceneObjectID> levelCameraUUID;
	std::unordered_map<SceneUnitId, SceneObjectID> editorCameraUUID;
	//Billboards
	std::unordered_map<SceneUnitId, BillboardRegistry> billboards;
	//scene hierarchy
	std::unordered_map<SceneUnitId, nlohmann::json> hierarchy;
	std::unordered_map<SceneUnitId, bool> hierarchy_modified;
// 	//Physics Objects Draw
// 	std::unordered_map<SceneUnitId, PhysicsDrawState> drawStaticBodies;
// 	std::unordered_map<SceneUnitId, PhysicsDrawState> drawDynamicBodies;
// 	std::unordered_map<SceneUnitId, PhysicsDrawState> drawCharacters;
// 	std::unordered_map<SceneUnitId, PhysicsDrawState> drawTriggers;

// 	//Modals
// 	CreatorModal<SceneObjectType> sceneObjectModal;
// 	CreatorModal<TemplateType> templateModal;
// 	DeletePrompt deletePrompt;
// 	AnimationSequencerModal animationSequencer;
// 	YesNoCancelModal yesNoCancelModal;
// 	SceneObjectPopup sceneObjectPopup;
// 	ScriptEditModal scriptEditModal;
// 	ScripBindingModal scriptBindingModal;
// 	BuildModal buildModal;

// 	void CreateSceneUnitGizmos(SceneUnitId id)
// 	{
// 		gizmos.insert_or_assign(id, GizmoInteraction());
// 	}

	void CreateSceneUnitGameController(SceneUnitId id)
	{
		isPlaying.insert_or_assign(id, false);
		isPaused.insert_or_assign(id, false);
	}

// 	void CreateSceneUnitPhysicsController(SceneUnitId id)
// 	{
// 		if (!drawStaticBodies.contains(id)) drawStaticBodies.insert_or_assign(id, PhysicsDrawState());
// 		if (!drawDynamicBodies.contains(id)) drawDynamicBodies.insert_or_assign(id, PhysicsDrawState());
// 		if (!drawCharacters.contains(id)) drawCharacters.insert_or_assign(id, PhysicsDrawState());
// 		if (!drawTriggers.contains(id)) drawTriggers.insert_or_assign(id, PhysicsDrawState());
// 	}

	void CreateSceneUnitEditorIndependentCamera(SceneUnitId id)
	{
		if (GetCountFromMouseCameras(id) > 0ULL)
		{
			if (editorCameraUUID.contains(id)) return;

			CameraID levelCam = *GetMouseCameras(id).begin();
			levelCameraUUID[id] = levelCam->sceneObject;
			editorCameraUUID[id] = SceneObjectID(id, getUUID());
		
			//make a patch for the uuid and clone the camera
			nlohmann::json parameters = {
				{ "uuid", editorCameraUUID[id].uuid() },
				{ "name", "editorCamera" },
				{ "hidden", true },
				{ "systemCreated", true },
			};
			CreateSceneObject(id, parameters);

			editorCameraUUID[id]->controllers_insert("camera", levelCam());
			CameraID editorCam(editorCameraUUID[id]->at("controllers").at("camera"));
			
			//step out a little bit of the scene, we can came up with a better number eventually
			editorCam->sceneObject = editorCameraUUID[id];
			editorCam->MoveForward(cameraEditorDistance);
			editorCam->sceneObject = levelCameraUUID[id];
		}
		else
		{
		
		}
	}

	void DeleteSceneUnitEditorIndependentCamera(SceneUnitId id)
	{
		levelCameraUUID.erase(id);
		editorCameraUUID.erase(id);
	}

	void SwitchToSceneUnitEditorCamera(SceneUnitId id)
	{
		CameraID editorCam(editorCameraUUID[id]->at("controllers").at("camera"));
		editorCam->sceneObject = editorCameraUUID[id];
	}

	void SwitchToSceneUnitEditorPlayCamera(SceneUnitId id)
	{
		CameraID editorCam(editorCameraUUID[id]->at("controllers").at("camera"));
		editorCam->sceneObject = levelCameraUUID[id];
	}

	// void DeleteSceneUnitLevel(SceneUnitId id)
	// {
	// 	for (auto it = currentLevelName.begin(); it != currentLevelName.end();)
	// 	{
	// 		if (std::get<0>(*it) == id)
	// 		{
	// 			currentLevelName.erase(it);
	// 			break;
	// 		}
	// 		it++;
	// 	}
	// 	levelModified.erase(id);
	// 	defaultLevel.erase(id);
	// 	sceneObjectEdition.erase(id);
	// }

	// void DeleteSceneUnitGizmos(SceneUnitId id)
	// {
	// 	gizmos.erase(id);
	// }

	// void DeleteSceneUnitSelection(SceneUnitId id)
	// {
	// 	selectedSceneObjects.erase(id);
	// }

	// void DeleteSceneUnitGameController(SceneUnitId id)
	// {
	// 	isPlaying.erase(id);
	// 	isPaused.erase(id);
	// 	editorPrePlayDump.erase(id);
	// }

	// void DeleteSceneUnitPhysicsController(SceneUnitId id)
	// {
	// 	drawStaticBodies.erase(id);
	// 	drawDynamicBodies.erase(id);
	// 	drawCharacters.erase(id);
	// 	drawTriggers.erase(id);
	// }

	// void DeleteSceneUnitBoundingBox(SceneUnitId id)
	// {
	// 	boundingBox.erase(id);
	// }

	// void DeleteSceneUnitBillboards(SceneUnitId id)
	// {
	// 	billboards.erase(id);
	// }

	// void MarkSceneUnitAsModified(SceneUnitId id)
	// {
	// 	if (levelModified.contains(id))
	// 		levelModified.at(id) = true;
	// }

	//Editor LifeCycle
	void InitEditor()
	{
		CreateMouseProcessingCallbacks();
		// initialized = true;
		// loadingProgress.loadSceneUnitModal = true;
		// LoadWorkbench();
		// 
		// commandListProcessor = std::make_unique<CommandsProcessor>(renderer->d3dDevice, JRenderer::numFrames, 0xed1704);
		// commandListPickingPassProcessor = std::make_unique<CommandsProcessor>(renderer->d3dDevice, JRenderer::numFrames, 0x91c39455);
		// 
		// // Setup Dear ImGui context
		// IMGUI_CHECKVERSION();
		// ImGui::CreateContext();
		// ImGuiIO& io = ImGui::GetIO();
		// io.Fonts->AddFontDefault();
		// io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;     // Disable Keyboard Controls
		// io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;      // Disable Gamepad Controls
		// 
		// float baseFontSize = 13.0f;
		// float iconFontSize = baseFontSize * 2.0f / 3.0f;
		// 
		// static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
		// ImFontConfig icons_config;
		// icons_config.MergeMode = true;
		// icons_config.PixelSnapH = true;
		// icons_config.GlyphMinAdvanceX = iconFontSize;
		// std::filesystem::path fontPath("Fonts");
		// fontPath /= FONT_ICON_FILE_NAME_FAS;
		// io.Fonts->AddFontFromFileTTF(fontPath.string().c_str(), iconFontSize, &icons_config, icons_ranges);
		// 
		// // Setup Dear ImGui style
		// ImGui::StyleColorsDark();
		// //ImGui::StyleColorsLight();
		// 
		// // Setup Platform/Renderer backends
		// ImGui_ImplWin32_Init(hWnd);
		// 
		// init_info.Device = renderer->d3dDevice;
		// init_info.CommandQueue = renderer->commandQueue;
		// init_info.NumFramesInFlight = renderer->numFrames;
		// init_info.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
		// init_info.DSVFormat = DXGI_FORMAT_UNKNOWN;
		// 
		// // Allocating SRV descriptors (for textures) is up to the application, so we provide callbacks.
		// // (current version of the backend will only allocate one descriptor, future versions will need to allocate more)
		// init_info.SrvDescriptorHeap = DeviceUtils::GetCSUDescriptorHeap();
		// init_info.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE* out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE* out_gpu_handle)
		// 	{
		// 		::CD3DX12_CPU_DESCRIPTOR_HANDLE cpu_xhandle;
		// 		::CD3DX12_GPU_DESCRIPTOR_HANDLE gpu_xhandle;
		// 		DeviceUtils::AllocCSUDescriptor(cpu_xhandle, gpu_xhandle);
		// 		out_cpu_handle->ptr = cpu_xhandle.ptr;
		// 		out_gpu_handle->ptr = gpu_xhandle.ptr;
		// 	};
		// init_info.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE gpu_handle)
		// 	{
		// 		CD3DX12_CPU_DESCRIPTOR_HANDLE cpu_xhandle(cpu_handle);
		// 		CD3DX12_GPU_DESCRIPTOR_HANDLE gpu_xhandle(gpu_handle);
		// 		DeviceUtils::FreeCSUDescriptor(cpu_xhandle, gpu_xhandle);
		// 		cpu_handle.ptr = 0;
		// 		gpu_handle.ptr = 0;
		// 	};
		// ImGuiImplRenderInit();
		// SetupImGuiStyle();
	}

	/*
	void LoadWorkbench()
	{
		if (!std::filesystem::exists("workbench.json"))
		{
			workbench = { { "levels", {} } };
			return;
		}

		std::ifstream file("workbench.json");
		bool isOpen = file.is_open();
		workbench = nlohmann::json::parse(file);
	}
	*/

	/*
	void SaveWorkbench(std::string topItem)
	{
		nlohmann::json newWorkbench = { { "levels", {} } };
		if (!topItem.empty())
		{
			newWorkbench["levels"].push_back(topItem);
		}
		for (int i = 0; i < workbench["levels"].size(); i++)
		{
			if (workbench["levels"][i] == topItem) continue;
			newWorkbench["levels"].push_back(workbench["levels"][i]);
		}
		workbench = newWorkbench;

		//then create the json level file
		std::string workbenchDump = workbench.dump(2);
		std::ofstream file("workbench.json");
		file.write(workbenchDump.c_str(), workbenchDump.size());
		file.close();
	}
	*/

	/*
	void LevelLoadingProgress(std::string asset, unsigned int count, unsigned int total)
	{
		loadingProgress.asset = asset;
		loadingProgress.count = count;
		loadingProgress.total = total;
	}
	*/

	void OnLevelLoaded(SceneUnitId id)
	{
		using namespace Scene;
		// std::lock_guard<std::mutex> lock(levelLoadMutex);
		currentSceneUnitId = id;
		MarkSceneHierarchyModified(id);
		CreateSceneUnitSelection(id);

		/*
		currentLevelName.push_back(std::make_tuple(id, loadingProgress.levelName));
		levelModified.insert_or_assign(id, false);
		defaultLevel.insert_or_assign(id, loadingProgress.defaultLevel);
		AddSceneUnitToEditor(id);
		MarkScenePanelAssetsAsDirty();
		BindPickingRenderables(id);
		ResetRenderableScenes();
		EnableSceneUnitRendering(id);
		CreateSceneUnitGizmos(id);
		CreateSceneUnitGameController(id);
		loadingProgress.Reset();
		*/
	}

	void MarkSceneHierarchyModified(SceneUnitId id)
	{
		nlohmann::json h = WriteSceneHierarchy(id);
		hierarchy[id] = h;
		hierarchy_modified[id] = true;
	}


	/*
	void CloseScene(SceneUnitId id, std::function<void()> onCloseScene)
	{
		if (!levelModified.contains(id)) return;

		if (levelModified.at(id) && !defaultLevel.at(id))
		{
			yesNoCancelModal.Init(
				"Save the scene?", "Do you wish to save " + GetLevelName(id) + " before closing the scene?",
				[=] {
					SaveLevelToFile(id, GetLevelName(id));
					yesNoCancelModal.Hide();
					CloseScene(id, onCloseScene);
				},
				[=] {
					levelModified.at(id) = false;
					CloseScene(id, onCloseScene);
					yesNoCancelModal.Hide();
				},
				[] {
					yesNoCancelModal.Hide();
				}
			);
			yesNoCancelModal.Show();
		}
		else
		{
			auto& scene = GetSceneUnit(id);
			SceneUnitId nextSceneUnitId = currentSceneUnitId;
			if (GetSceneUnitsCount() > 0ULL && currentSceneUnitId == id)
			{
				nextSceneUnitId = GetNextSceneUnitId(currentSceneUnitId);
			}
			scene->MarkForDelete([=]
				{
					if (GetSceneUnitsCount() == 1ULL)
					{
						loadingProgress.loadSceneUnitModal = true;
						currentSceneUnitId = 0ULL;
					}
					else
					{
						currentSceneUnitId = nextSceneUnitId;
					}

					Isolate* isolate = Scripting::GetIsolate();
					v8::Locker locker(isolate);
					v8::Isolate::Scope isolate_scope(isolate);
					v8::HandleScope handle_scope(isolate);
					isolate->LowMemoryNotification();

					onCloseScene();
				}
			);
		}
	}
	*/

	/*
	void LoadGameLevel(std::string levelName, std::function<void(SceneUnitId id)> onLevelLoaded, std::function<void(std::string asset, unsigned int count, unsigned int total)> onProgress)
	{
		using namespace Scene::Level;

		workbenchSelectedLevel = levelName;
		loadingProgress.LoadLevel(false, workbenchSelectedLevel);
		loadingProgress.loadSceneUnitModal = false;
		LoadLevelIntoSceneUnit(workbenchSelectedLevel, []() { return GetLevelFromFile(workbenchSelectedLevel); },
			[=](SceneUnitId id)
			{
				OnLevelLoaded(id);
				isPlaying.insert_or_assign(id, true);
				isPaused.insert_or_assign(id, true);
				onLevelLoaded(id);
			},
			[=](std::string asset, unsigned int count, unsigned int total)
			{
				LevelLoadingProgress(asset, count, total);
				onProgress(asset, count, total);
			}
		);
	}
	*/

	/*
	void QuitEditor()
	{
		if (currentLevelName.size() > 0)
		{
			CloseScene(std::get<0>(currentLevelName[0]), QuitEditor);
		}
		else if (Editor::templatesModified)
		{
			loadingProgress.loadSceneUnitModal = false;
			yesNoCancelModal.Init("Save Templates?", "Templates has been modified, do you wish to save these modifications?",
				[] {
					SaveTemplates();
					yesNoCancelModal.Hide();
					QuitEditor();
				},
				[] {
					Editor::templatesModified = false;
					yesNoCancelModal.Hide();
					QuitEditor();
				},
				[] {
					yesNoCancelModal.Hide();
				}
			);
			yesNoCancelModal.Show();
		}
		else
		{
			PostMessageA(hWnd, WM_QUIT, 0, 0);
		}
	}
	*/

	/*
	void DestroyEditor()
	{
		using namespace Scene;

		initialized = false;
		if (sceneObjectEdition.contains(currentSceneUnitId))
		{
			for (auto& uuid : sceneObjectEdition.at(currentSceneUnitId).editables)
			{
				SendEditorDestroyPreview(uuid, [](JUUID uuid) { return GetSceneObjectPointer(currentSceneUnitId, uuid); });
			}
		}
		for (auto& uuid : templateEdition.editables)
		{
			SendEditorDestroyPreview(uuid, GetJTemplatePointer);
		}

		auto sceneIds = GetSceneUnitIds();
		for (auto& id : sceneIds)
		{
			ClearSceneObjectsSelection(id);
		}
		for (auto& [id, _] : sceneObjectEdition)
		{
			sceneObjectEdition.at(id).Destroy();
		}
		templateEdition.Destroy();

		// Cleanup
		ImGui_ImplDX12_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
	}
	*/

	void EditorStep()
	{
		if(currentSceneUnitId==0ULL)
			return;

		if(hierarchy.contains(currentSceneUnitId) && hierarchy_modified.contains(currentSceneUnitId) && hierarchy_modified.at(currentSceneUnitId)==true)
		{
			UpdateSceneHierarchy(hierarchy[currentSceneUnitId]);
			hierarchy_modified[currentSceneUnitId] = false;
			UpdateTemplates();
		}

		UpdateBoundingBox(currentSceneUnitId);
		// UpdateBillboards(currentSceneUnitId);
	}

	/*
	std::set<std::string> GetOpenedScenes(bool skipDefault)
	{
		std::set<std::tuple<SceneUnitId, std::string>> openedScenes;
		std::copy_if(currentLevelName.begin(), currentLevelName.end(), std::inserter(openedScenes, openedScenes.begin()), [=](auto& tup)
			{
				return !defaultLevel.contains(std::get<0>(tup)) && skipDefault;
			}
		);
		std::set<std::string> sceneNames;
		std::transform(openedScenes.begin(), openedScenes.end(), std::inserter(sceneNames, sceneNames.begin()), [](auto& tup)
			{
				return std::get<1>(tup);
			}
		);
		return sceneNames;
	}
	*/

	/*
	std::set<SceneUnitId> GetOpenedSceneUnitIds(bool skipDefault)
	{
		std::set<std::tuple<SceneUnitId, std::string>> openedScenes;
		std::copy_if(currentLevelName.begin(), currentLevelName.end(), std::inserter(openedScenes, openedScenes.begin()), [=](auto& tup)
			{
				return !defaultLevel.contains(std::get<0>(tup)) && skipDefault;
			}
		);
		std::set<SceneUnitId> sceneUnitIds;
		std::transform(openedScenes.begin(), openedScenes.end(), std::inserter(sceneUnitIds, sceneUnitIds.begin()), [](auto& tup)
			{
				return std::get<0>(tup);
			}
		);
		return sceneUnitIds;
	}
	*/

	/*
	void ResizeEditorResources(unsigned int width, unsigned int height)
	{
		if (animationSequencer.showing)
		{
			ImVec2 WorkSize(static_cast<float>(width), static_cast<float>(height));
			ImVec2 seqPos = ImVec2(WorkSize.x / sequencerAdjustment, WorkSize.y / sequencerAdjustment);
			ImVec2 seqSize = ImVec2(WorkSize.x * (1.0f - (2.0f / sequencerAdjustment)), WorkSize.y * (1.0f - (2.0f / sequencerAdjustment)));
			animationSequencer.Resize(seqPos, seqSize);
		}
	}
	*/

	/*
	void AddSceneUnitToEditor(SceneUnitId unit)
	{
		auto& scene = GetSceneUnit(unit);
		sceneObjectEdition.insert_or_assign(unit,
			RightPanelComponent(
				"sceneObjects",
				{ "hidden", "uuid" },
				{ "Scene Objects", "Details" },
				{ "Scene Objects" }
			)
		);
	}
	*/

	/*
	void SetCurrentSceneUnit(SceneUnitId unit)
	{
		currentSceneUnitId = unit;
	}
	*/

	//Editor Drawing
	/*
	void DrawEditor()
	{
		using namespace Scene;

		if (inSizeMove) return;

		unsigned int backBufferIndex = renderer->GetBackBufferIndex();
		RenderPassInstanceID renderPass = renderer->swapChainPass;
		SwapChainPassID pass = renderPass->swapChainPass;
		auto backBuffer = pass->renderTargets[backBufferIndex];
		commandListProcessor->ResetCommandList();
		auto& commandList = commandListProcessor->GetCommandList();
		TransitionResource(commandList, backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);

#if defined(_DEVELOPMENT)
		{
			PIXScopedEvent(commandList.p, 0, L"Draw Editor");
#endif
			commandList->RSSetViewports(1, &renderer->screenViewport);
			commandList->RSSetScissorRects(1, &renderer->scissorRect);

			CD3DX12_CPU_DESCRIPTOR_HANDLE rtv(pass->rtvDescriptorHeap->descriptorHeap->GetCPUDescriptorHandleForHeapStart(), backBufferIndex, pass->rtvDescriptorHeap->descriptorSize);
			commandList->OMSetRenderTargets(1, &rtv, false, nullptr);
			if (GetSceneUnitsCount() == 0ULL)
			{
				XMVECTORF32 clearColor = DirectX::Colors::Black;
				commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
			}

			// Start the Dear ImGui frame
			ImGui_ImplDX12_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();
			ImGuizmo::BeginFrame();

			Editor::NonGameMode = false;

			if (currentSceneUnitId != 0 && sceneObjectEdition.contains(currentSceneUnitId) && sceneObjectEdition.at(currentSceneUnitId).selectedNextFrame != "")
			{
				OpenSceneObject(sceneObjectEdition.at(currentSceneUnitId).selectedNextFrame);
				sceneObjectEdition.at(currentSceneUnitId).selectedNextFrame = "";
			}

			if (templateEdition.selectedNextFrame != "")
			{
				OpenTemplate(templateEdition.selectedNextFrame);
				templateEdition.selectedNextFrame = "";
			}

			DrawApplicationBar();
			DrawLevelSelectorModal();
			DrawGameController();
			DrawPhysicsController();
			DrawLevelsTabs();

			if (!!currentSceneUnitId && !IsPlaying(currentSceneUnitId))
			{
				DrawRightPanel();

				SwitchToSceneUnitEditorCamera(currentSceneUnitId);
				DrawPickedObjectsGizmo(currentSceneUnitId, MAKESUUUID(Editor::currentSceneUnitId, *GetSwapChainCameras(currentSceneUnitId).begin()));
				SwitchToSceneUnitEditorPlayCamera(currentSceneUnitId);

				if (sceneObjectModal.creating)
					sceneObjectModal.DrawCreationPopup(SceneObjectsTypePanelMenuItems.at(sceneObjectModal.type));
				if (templateModal.creating)
					templateModal.DrawCreationPopup(TemplateTypePanelMenuItems.at(templateModal.type));
				if (deletePrompt.showing)
					deletePrompt.DrawPrompt("Delete Template");
				if (animationSequencer.showing)
				{
					animationSequencer.DrawSequencer("Animation Sequencer");
				}
				if (animationSequencer.destroying)
				{
					animationSequencer.DestroyStep();
				}
				else if (animationSequencer.initializing)
				{
					animationSequencer.DrawLoading();
				}
				sceneObjectPopup.Draw();
				scriptEditModal.Draw();
				scriptBindingModal.Draw();
				buildModal.Draw();
			}
			if (yesNoCancelModal.Showing())
			{
				yesNoCancelModal.Draw();
			}

			// Rendering
			ImGui::Render();

			// Render Dear ImGui graphics
			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);

#if defined(_DEVELOPMENT)
		}
#endif

		TransitionResource(commandList, backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);

		commandListProcessor->CloseCommandList();
		commandListProcessor->ExecuteCommandList();
		commandListProcessor->Next();
	}
	*/

	/*
	void DrawLevelSelectorModal()
	{
		using namespace Game;
		using namespace Scene::Level;

		if (!loadingProgress.loadSceneUnitModal) return;

		std::string title = "Open Level";

		ImGui::OpenPopup(title.c_str());

		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImVec2 modalSize = ImVec2(300.0f, 200.0f);
		ImVec2 modalPos = ImVec2(viewport->WorkSize.x * 0.5f - modalSize.x * 0.5f, viewport->WorkSize.y * 0.5f - modalSize.y * 0.5f);
		ImGui::SetNextWindowPos(modalPos);
		ImGui::SetNextWindowSize(modalSize);

		if (ImGui::BeginPopupModal(title.c_str(), nullptr,
			ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
		))
		{
			ImVec2 listBoxSize = ImVec2(modalSize.x - 15, modalSize.y - (loadingProgress.loading ? 100 : 60));
			ImGui::BeginListBox("##", listBoxSize);
			{
				nlohmann::json& levels = workbench.at("levels");
				for (unsigned int i = 0; i < levels.size(); i++)
				{
					std::string option = levels.at(i);
					bool selected = option == workbenchSelectedLevel;
					if (ImGui::Selectable(option.c_str(), &selected))
					{
						workbenchSelectedLevel = option;
					}
					if (!loadingProgress.loading && ImGui::IsItemClicked() && ImGui::IsMouseDoubleClicked(ImGuiPopupFlags_MouseButtonLeft))
					{
						loadingProgress.LoadLevel(false, workbenchSelectedLevel);

						LoadLevelIntoSceneUnit(workbenchSelectedLevel,
							[&]()
							{
								return GetLevelFromFile(workbenchSelectedLevel);
							},
							[=](SceneUnitId id)
							{
								SaveWorkbench(workbenchSelectedLevel);
								OnLevelLoaded(id);
							},
							LevelLoadingProgress
						);
					}
				}
				ImGui::EndListBox();
			}

			if (loadingProgress.loading)
			{
				ImGui::Text(loadingProgress.asset.c_str());
				float progress = static_cast<float>(loadingProgress.count) / static_cast<float>(loadingProgress.total);
				ImGui::ProgressBar(progress, ImVec2(-1.0f, 0.0f), "");
			}

			ImVec2 cursorPos = ImGui::GetCursorPos();
			if (ImGui::Button("Exit"))
			{
				QuitEditor();
			}

			cursorPos.x += 55.0f;
			ImGui::SetCursorPos(cursorPos);
			ImGui::DrawItemWithEnabledState([&]
				{
					if (ImGui::Button("Open"))
					{
						ImGui::OpenFile([&](std::filesystem::path p)
							{
								std::filesystem::path absfilepath = std::filesystem::current_path().append(defaultLevelsFolder);
								std::filesystem::path rel = std::filesystem::relative(p, absfilepath);
								workbenchSelectedLevel = rel.generic_string();
								loadingProgress.LoadLevel(false, workbenchSelectedLevel);
								SaveWorkbench(workbenchSelectedLevel);
								LoadLevelIntoSceneUnit(workbenchSelectedLevel, [&]() { return GetLevelFromFile(workbenchSelectedLevel); }, OnLevelLoaded, LevelLoadingProgress);
							}, defaultLevelsFolder);
					}
				}, !loadingProgress.loading);

			ImGui::SameLine();
			ImGui::DrawItemWithEnabledState([&]
				{
					if (ImGui::Button("Default Level"))
					{
						loadingProgress.LoadLevel(true, "default");
						LoadLevelIntoSceneUnit("default", GetDefaultLevel, OnLevelLoaded, LevelLoadingProgress);
					}
				},
				!loadingProgress.loading
			);

			ImGui::SameLine();
			ImGui::DrawItemWithEnabledState([&]
				{
					if (ImGui::Button("Load Level"))
					{
						loadingProgress.LoadLevel(false, workbenchSelectedLevel);
						SaveWorkbench(workbenchSelectedLevel);
						LoadLevelIntoSceneUnit(workbenchSelectedLevel, [&]() { return GetLevelFromFile(workbenchSelectedLevel); }, OnLevelLoaded, LevelLoadingProgress);
					}
				},
				!workbenchSelectedLevel.empty() && !loadingProgress.loading
			);

			ImGui::EndPopup();
		}
	}
	*/

	/*
	void DrawPhysicsController()
	{
		if (!currentSceneUnitId || GetCountFromPhysicScenes(currentSceneUnitId) == 0ULL) return;

		RECT r = GetPhysicsControllerRect();
		ImVec2 controllerPos(static_cast<float>(r.left), static_cast<float>(r.top));
		ImVec2 controllerSize(static_cast<float>(r.right - r.left), static_cast<float>(r.bottom - r.top));

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, controllerSize);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
		ImGui::PushStyleColor(ImGuiCol_Border, 0);
		ImGui::SetNextWindowPos(controllerPos, ImGuiCond_Always);
		ImGui::SetNextWindowSize(controllerSize, ImGuiCond_Always);
		ImGui::Begin(
			"physicscontroller",
			(bool*)1,
			ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
			ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings
		);
		{
			PhysicSceneID scene = MAKESUUUID(currentSceneUnitId, *(GetPhysicScenes(currentSceneUnitId).begin()));
			auto drawToggle = [&](auto& drawHolder, std::string title, auto& toggle, std::string attribute, size_t updateFlag)
				{
					XMFLOAT4 color = ToXMFLOAT4(scene->at(attribute));
					ImGui::PushID(attribute.c_str());
					if (ImGui::ColorEdit4("##", &color.x, ImGuiColorEditFlags_NoInputs))
					{
						scene->at(attribute) = FromXMFLOAT4(color);
						scene->flag(updateFlag);
					}
					ImGui::PopID();
					ImGui::SameLine();
					bool value = drawHolder.at(currentSceneUnitId).draw;
					if (ImGui::Checkbox(title.c_str(), &value))
					{
						toggle(currentSceneUnitId);
					}
				};
			drawToggle(drawStaticBodies, "Static", SwitchStaticBodiesDrawing, "staticColor", PhysicScene::Update_staticColor);
			drawToggle(drawDynamicBodies, "Dynamic", SwitchDynamicBodiesDrawing, "dynamicColor", PhysicScene::Update_dynamicColor);
			drawToggle(drawCharacters, "Characters", SwitchCharactersDrawing, "characterColor", PhysicScene::Update_characterColor);
			drawToggle(drawTriggers, "Triggers", SwitchTriggersDrawing, "triggerColor", PhysicScene::Update_triggerColor);
		}
		ImGui::End();
		ImGui::PopStyleColor(2);
		ImGui::PopStyleVar(3);
	}
	*/

	/*
	void DrawLevelsTabs()
	{
		if (currentLevelName.empty()) return;

		const ImGuiViewport* viewport = ImGui::GetMainViewport();

		// 1. Configurar la posición y tamaño de la ventana contenedora
		float height = 25.0f; // Un poco más de los 22 que usabas para dar margen
		ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x, viewport->WorkPos.y + viewport->WorkSize.y - height));
		ImGui::SetNextWindowSize(ImVec2(viewport->WorkSize.x, height));

		ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar;

		if (ImGui::Begin("tabsBarWindow", nullptr, window_flags))
		{
			ImGuiIO& io = ImGui::GetIO();
			ImDrawList* draw_list = ImGui::GetWindowDrawList();

			// 2. La posición inicial relativa a la ventana actual
			ImVec2 selectorPos = ImGui::GetCursorScreenPos();

			for (auto& [unit, name] : currentLevelName)
			{
				std::string tabS = ((unit == currentSceneUnitId) ? "*" : "") + name;
				ImVec2 nameSize = ImGui::CalcTextSize(tabS.c_str());

				// Definir rectángulos de interacción
				ImRect selectorRect(selectorPos, ImVec2(selectorPos.x + nameSize.x + 40.0f, selectorPos.y + height));
				ImRect closeButtonRect(ImVec2(selectorRect.Max.x - 20.0f, selectorPos.y), selectorRect.Max);

				// Lógica de colores (simplificada para el ejemplo)
				ImU32 filledColor = rgba(52, 67, 96, 0.8);
				if (selectorRect.Contains(io.MousePos)) {
					filledColor = (unit == currentSceneUnitId) ? rgba(20, 86, 218, 0.8) : rgba(138, 107, 164, 0.8);
					if (ImGui::IsMouseClicked(0) && !closeButtonRect.Contains(io.MousePos)) {
						PauseSounds(currentSceneUnitId);
						SetCurrentSceneUnit(unit);
						ResetRenderableScenes();
						EnableSceneUnitRendering(unit);
					}
				}

				// Dibujar fondo
				draw_list->AddRectFilled(selectorRect.Min, selectorRect.Max, filledColor);

				// Dibujar Texto
				ImGui::SetCursorScreenPos(ImVec2(selectorPos.x + 5.0f, selectorPos.y + 2.0f));
				ImGui::TextUnformatted(tabS.c_str());

				// Botón de cierre (integrado en el flujo de ImGui para que funcione el clic)
				ImGui::SameLine();
				ImGui::SetCursorScreenPos(ImVec2(selectorRect.Max.x - 18.0f, selectorPos.y + 2.0f));
				ImGui::PushID(std::to_string(unit).c_str());
				if (ImGui::SmallButton("x")) {
					CloseScene(unit);
				}
				ImGui::PopID();

				// Avanzar posición para la siguiente pestaña
				selectorPos.x = selectorRect.Max.x + 2.0f;
			}
		}
		ImGui::End();
	}
	*/

	/*
	void SaveLevelAs()
	{
		std::thread saveAs([]()
			{
				//first create the directory if needed
				std::filesystem::path directory(nostd::StringToWString(defaultLevelsFolder));
				std::filesystem::create_directory(directory);

				std::wstring path = L"";
				COMDLG_FILTERSPEC filters[] = { {.pszName = L"YAML files. (*.yaml)", .pszSpec = L"*.yaml" } };
				std::pair<COMDLG_FILTERSPEC*, int> filter_info = std::make_pair<COMDLG_FILTERSPEC*, int>(filters, _countof(filters));
				if (!SaveFileDialog(path, std::filesystem::absolute(directory), L"", &filter_info)) return;
				if (path.empty()) return;

				std::filesystem::path jsonFilePath = path;
				jsonFilePath.replace_extension(".yaml");

				SaveLevelToFile(currentSceneUnitId, nostd::WStringToString(jsonFilePath.filename()));
				SaveWorkbench(nostd::WStringToString(jsonFilePath.filename()));
			}
		);
		saveAs.detach();
	}
	*/

	/*
	bool SaveFileDialog(std::wstring& path, std::wstring defaultDirectory, std::wstring defaultFileName, std::pair<COMDLG_FILTERSPEC*, int>* pFilterInfo)
	{
		IFileSaveDialog* p_file_save = nullptr;
		bool are_all_operation_success = false;
		while (!are_all_operation_success)
		{
			HRESULT hr = CoCreateInstance(CLSID_FileSaveDialog, NULL, CLSCTX_ALL,
				IID_IFileSaveDialog, reinterpret_cast<void**>(&p_file_save));
			if (FAILED(hr))
				break;

			if (!pFilterInfo)
			{
				COMDLG_FILTERSPEC save_filter[1];
				save_filter[0].pszName = L"All files";
				save_filter[0].pszSpec = L"*.*";
				hr = p_file_save->SetFileTypes(1, save_filter);
				if (FAILED(hr))
					break;
				hr = p_file_save->SetFileTypeIndex(1);
				if (FAILED(hr))
					break;
			}
			else
			{
				hr = p_file_save->SetFileTypes(pFilterInfo->second, pFilterInfo->first);
				if (FAILED(hr))
					break;
				hr = p_file_save->SetFileTypeIndex(1);
				if (FAILED(hr))
					break;
			}

			if (!defaultDirectory.empty()) {
				IShellItem* pCurFolder = NULL;
				hr = SHCreateItemFromParsingName(defaultDirectory.c_str(), NULL, IID_PPV_ARGS(&pCurFolder));
				if (FAILED(hr))
					break;
				p_file_save->SetFolder(pCurFolder);
				pCurFolder->Release();
			}

			if (!defaultFileName.empty())
			{
				hr = p_file_save->SetFileName(defaultFileName.c_str());
				if (FAILED(hr))
					break;
			}

			hr = p_file_save->Show(NULL);
			if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED)) // No item was selected.
			{
				are_all_operation_success = true;
				break;
			}
			else if (FAILED(hr))
				break;

			IShellItem* p_item;
			hr = p_file_save->GetResult(&p_item);
			if (FAILED(hr))
				break;

			PWSTR item_path;
			hr = p_item->GetDisplayName(SIGDN_FILESYSPATH, &item_path);
			if (FAILED(hr))
				break;
			path = item_path;
			CoTaskMemFree(item_path);
			p_item->Release();

			are_all_operation_success = true;
		}

		if (p_file_save)
			p_file_save->Release();
		return are_all_operation_success;
	}
	*/

	/*
	std::string GetLevelString(SceneUnitId id)
	{
		using namespace nlohmann;
		using namespace Scene;

		nlohmann::json level;

		level[SceneObjectTypeJsonContainer.at(SO_Renderables)] = json::array();
		level[SceneObjectTypeJsonContainer.at(SO_Lights)] = json::array();
		level[SceneObjectTypeJsonContainer.at(SO_Cameras)] = json::array();
		level[SceneObjectTypeJsonContainer.at(SO_SoundEffects)] = json::array();
		level[SceneObjectTypeJsonContainer.at(SO_PhysicScenes)] = json::array();
		level[SceneObjectTypeJsonContainer.at(SO_Triggers)] = json::array();
		level[SceneObjectTypeJsonContainer.at(SO_Boundaries)] = json::array();
		level[SceneObjectTypeJsonContainer.at(SO_SceneControllers)] = json::array();

		WriteRenderablesJson(id, level[SceneObjectTypeJsonContainer.at(SO_Renderables)]);
		WriteLightsJson(id, level[SceneObjectTypeJsonContainer.at(SO_Lights)]);
		WriteCamerasJson(id, level[SceneObjectTypeJsonContainer.at(SO_Cameras)]);
		WriteSoundFXsJson(id, level[SceneObjectTypeJsonContainer.at(SO_SoundEffects)]);
		WritePhysicSceneJson(id, level[SceneObjectTypeJsonContainer.at(SO_PhysicScenes)]);
		WriteTriggersJson(id, level[SceneObjectTypeJsonContainer.at(SO_Triggers)]);
		WriteBoundariesJson(id, level[SceneObjectTypeJsonContainer.at(SO_Boundaries)]);
		WriteSceneControllersJson(id, level[SceneObjectTypeJsonContainer.at(SO_SceneControllers)]);

		std::string levelString = level.dump(4);

		return levelString;
	}
	*/

	/*
	std::string GetLevelName(SceneUnitId id)
	{
		for (auto& v : currentLevelName)
		{
			if (std::get<0>(v) == id)
				return std::get<1>(v);
		}
		assert(!!!"level name not found in vector");
		return "";
	}
	*/

	/*
	void ChangeLevelName(SceneUnitId id, std::string levelFileName)
	{
		for (auto& v : currentLevelName)
		{
			if (std::get<0>(v) == id)
			{
				std::get<1>(v) = levelFileName;
				return;
			}
		}
	}
	*/

	/*
	void SaveLevelToFile(SceneUnitId id, std::string levelFileName)
	{
		using namespace nlohmann;

		nlohmann::json json = json::parse(GetLevelString(id));
		std::string levelString = yaml_to_string(json_to_yaml(json));

		const std::string levelsRootFolder = "Levels/";
		const std::string filename = levelsRootFolder + levelFileName;

		//first create the directory if needed
		std::filesystem::path directory(levelsRootFolder);
		std::filesystem::create_directory(directory);

		//then create the json level file
		std::filesystem::path path(filename);
		path.replace_extension(".yaml");
		std::string pathStr = path.generic_string();
		std::ofstream file;
		file.open(pathStr);
		file.write(levelString.c_str(), levelString.size());
		file.close();

		ChangeLevelName(id, levelFileName);
		levelModified.at(id) = false;
		defaultLevel.at(id) = false;
	}
	*/

	/*
	void SaveTemplates()
	{
		//using namespace Templates;
		Templates::SaveTemplates(defaultTemplatesFolder, Shader::templateName, WriteShadersJson);
		Templates::SaveTemplates(defaultTemplatesFolder, Material::templateName, WriteMaterialsJson);
		Templates::SaveTemplates(defaultTemplatesFolder, Model3D::templateName, WriteModel3DsJson);
		Templates::SaveTemplates(defaultTemplatesFolder, Sound::templateName, WriteSoundsJson);
		Templates::SaveTemplates(defaultTemplatesFolder, Texture::templateName, WriteTexturesJson);
		Templates::SaveTemplates(defaultTemplatesFolder, RenderPass::templateName, WriteRenderPasssJson);
		Templates::SaveTemplates(defaultTemplatesFolder, PhysicGeometry::templateName, WritePhysicGeometrysJson);
		Templates::SaveTemplates(defaultTemplatesFolder, HtmlUI::templateName, WriteHtmlUIsJson);
		Templates::SaveTemplates(defaultTemplatesFolder, Mold::templateName, WriteMoldsJson);
		templatesModified = false;
	}
	*/

	//float separatorFactor = 0.0f;
	//const float panelMinHeight = 47.0f;
	/*
	void DrawRightPanel()
	{
		if (!currentSceneUnitId) return;

		auto matchSceneObjectsAttributes = []()
			{
				sceneObjectEdition.at(currentSceneUnitId).CreateEditableAttributesToMatch<SceneObjectType>(
					[](JUUID uuid) { return GetSceneObjectType(currentSceneUnitId, uuid); },
					[](JUUID uuid) { return GetSceneObjectPointer(currentSceneUnitId, uuid); },
					GetSceneObjectAttributes,
					GetSceneObjectDrawers,
					GetSceneObjectPreviewers
				);
			};

		auto matchTemplatesAttributes = []()
			{
				templateEdition.CreateEditableAttributesToMatch<TemplateType>(
					GetTemplateType,
					GetJTemplatePointer,
					GetTemplateAttributes,
					GetTemplateDrawers,
					GetTemplatePreviewers
				);
			};

		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImVec2 panPos = ImVec2(viewport->WorkSize.x - panW, viewport->WorkPos.y);
		ImVec2 panSize = ImVec2(panW, viewport->WorkSize.y);

		ImGui::SetNextWindowPos(panPos);
		ImGui::SetNextWindowSize(panSize);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(2, 0));
		ImGui::Begin("Right panel", (bool*)1, panFlags);
		{
			float halfY = panSize.y * 0.5f;

			float soPanelH = std::max(halfY * (1.0f - separatorFactor) - 2.5f, panelMinHeight);
			ImVec2 soPos = ImVec2(panPos.x, panPos.y);
			ImVec2 soSize = ImVec2(panSize.x, soPanelH);

			if (currentSceneUnitId != 0)
			{
				sceneObjectEdition.at(currentSceneUnitId).DrawPanel(soPos, soSize, SceneObjectsTypePanelMenuItems,
					GetSceneObjectsTypesList,
					[](JUUID uuid) { return GetSceneObjectPointer(currentSceneUnitId, uuid); },
					OnChangeSceneObjectTab,
					matchSceneObjectsAttributes,
					[](JUUID uuid, bool selected) { SetSceneObjectSelection(currentSceneUnitId, uuid, selected); },
					[](JUUID uuid) { SendEditorPreview(uuid, [](JUUID uuid) { return GetSceneObjectPointer(currentSceneUnitId, uuid); }, sceneObjectEdition.at(currentSceneUnitId).drawers); },
					[](SceneObjectType type) { StartSceneObjectCreation(type); },
					[](JUUID uuid) { DeleteSceneObjectFromEditor(currentSceneUnitId, uuid); },
					[](JUUID uuid) { OpenPopupForSceneObject(currentSceneUnitId, uuid, sceneObjectEdition.at(currentSceneUnitId).selected); },
					[] { ClearSceneObjectsSelection(currentSceneUnitId); }
				);
			}

			ImGui::Button("DragableSeparator", ImVec2(-1, 5));
			if (ImGui::IsItemActive())
			{
				float deltaY = ImGui::GetMouseDragDelta().y;
				separatorFactor -= deltaY / halfY;
				float hi = 1.0f - panelMinHeight / halfY;
				float low = -1.0f + panelMinHeight / halfY;
				if (separatorFactor < hi && separatorFactor > low)
					ImGui::ResetMouseDragDelta(); // Reset delta for continuous dragging
				separatorFactor = std::clamp(separatorFactor, low, hi);
			}

			float tePanelH = std::max(panSize.y - soPanelH - 5.0f, panelMinHeight);
			ImVec2 tePos = ImVec2(panPos.x, soSize.y + 5.0f);
			ImVec2 teSize = ImVec2(panSize.x, tePanelH);

			templateEdition.DrawPanel(tePos, teSize, TemplateTypePanelMenuItems,
				GetTemplatesTypesList,
				[](JUUID uuid) { return GetJTemplatePointer(uuid); },
				OnChangeTemplateTab,
				matchTemplatesAttributes,
				[](JUUID uuid, bool selected) {},
				[](JUUID uuid) { SendEditorPreview(uuid, GetJTemplatePointer, templateEdition.drawers); },
				[](TemplateType type) { StartTemplateCreation(type); },
				[](JUUID uuid) { DeleteTemplate(uuid); },
				[](JUUID uuid) { OpenPopupForTemplate(uuid); },
				[] {}
			);
		}
		ImGui::End();
		ImGui::PopStyleVar();
	}
	*/

	/*
	void PromptTemplateDeletion(std::vector<nlohmann::json> references, std::function<void(std::vector<nlohmann::json>)> OnDelete, std::function<void()> OnCancel)
	{
		deletePrompt.showing = true;
		deletePrompt.references = references;
		deletePrompt.OnDelete = OnDelete;
		deletePrompt.OnCancel = OnCancel;
	}
	*/

	/*
	void CloseDeletionPrompt()
	{
		deletePrompt.showing = false;
	}
	*/

	/*
	void BuildAssetsTree()
	{
		using namespace Scene;
		for (auto& [id, panel] : sceneObjectEdition)
		{
			if (IsPlaying(id) || !SceneUnitRenderingExists(id) || !SceneCanBuildAssetsTree(id))
				continue;

			panel.BuildAssetsTree(
				[&]() {return GetSceneObjectsTypesList(id); },
				[&](JUUID uuid) {return GetSceneObjectPointer(id, uuid); }
			);
		}
		std::lock_guard<std::mutex> lock(Editor::templatesTreeMutex);
		templateEdition.BuildAssetsTree(GetTemplatesTypesList, GetJTemplatePointer);
	}
	*/

	/*
	void OpenPopupForSceneObject(SceneUnitId id, JUUID uuid, std::set<std::string> selected_uuids)
	{
		SceneObjectType type = GetSceneObjectType(id, uuid);
		SceneObject* object = GetSceneObjectPointer(id, uuid);

		sceneObjectPopup.show = true;
		sceneObjectPopup.openedCollapsableItem = 0;
		sceneObjectPopup.moldTreeSelection = false;
		sceneObjectPopup.pos = ImGui::GetMousePos();
		sceneObjectPopup.pos.x -= 200;
		sceneObjectPopup.name = std::string(object->at("name")) + "_copy";
		sceneObjectPopup.id = id;
		sceneObjectPopup.uuid = uuid;
		sceneObjectPopup.type = type;
		sceneObjectPopup.selected_uuids = selected_uuids;
	}
	*/

	/*
	void OpenPopupForTemplate(JUUID uuid)
	{}
	*/

	//SceneObjects Panel
	/*
	void OnChangeSceneObjectTab(std::string newTab)
	{
		sceneObjectEdition.at(currentSceneUnitId).selectedTab = newTab;
		sceneObjectEdition.at(currentSceneUnitId).editables = sceneObjectEdition.at(currentSceneUnitId).selected;

		if (newTab == sceneObjectEdition.at(currentSceneUnitId).detailAbleTabs.at(1))
		{
			sceneObjectEdition.at(currentSceneUnitId).CreateEditableAttributesToMatch<SceneObjectType>(
				[](JUUID uuid) { return GetSceneObjectType(currentSceneUnitId, uuid); },
				[](JUUID uuid) { return GetSceneObjectPointer(currentSceneUnitId, uuid); },
				GetSceneObjectAttributes,
				GetSceneObjectDrawers,
				GetSceneObjectPreviewers
			);
			for (auto& uuid : sceneObjectEdition.at(currentSceneUnitId).editables)
			{
				SendEditorPreview(uuid, [](JUUID uuid) { return GetSceneObjectPointer(currentSceneUnitId, uuid); }, sceneObjectEdition.at(currentSceneUnitId).drawers);
			}
		}
		else
		{
			for (auto& uuid : sceneObjectEdition.at(currentSceneUnitId).editables)
			{
				SendEditorDestroyPreview(uuid, [](JUUID uuid) { return GetSceneObjectPointer(currentSceneUnitId, uuid); });
			}
		}
	}
	*/

	/*
	void OpenSceneObject(JUUID uuid)
	{
		if (currentSceneUnitId == 0) return;
		sceneObjectEdition.at(currentSceneUnitId).selected = { uuid };
		OnChangeSceneObjectTab(templateEdition.detailAbleTabs.at(1));
	}
	*/

	/*
	void OpenSceneObjectOnNextFrame(JUUID uuid)
	{
		if (currentSceneUnitId == 0) return;
		sceneObjectEdition.at(currentSceneUnitId).selectedNextFrame = uuid;
	}
	*/

	/*
	void MarkScenePanelAssetsAsDirty()
	{
		if (currentSceneUnitId == 0) return;
		sceneObjectEdition.at(currentSceneUnitId).dirtyAssetsTree = true;
	}
	*/

	//Templates Panel
	/*
	void OnChangeTemplateTab(std::string newTab)
	{
		templateEdition.selectedTab = newTab;
		templateEdition.editables = templateEdition.selected;

		if (newTab == templateEdition.detailAbleTabs.at(1))
		{
			templateEdition.CreateEditableAttributesToMatch<TemplateType>(
				GetTemplateType,
				GetJTemplatePointer,
				GetTemplateAttributes,
				GetTemplateDrawers,
				GetTemplatePreviewers
			);
			for (auto& uuid : templateEdition.editables)
			{
				SendEditorPreview(uuid, GetJTemplatePointer, templateEdition.drawers);
			}
		}
		else
		{
			for (auto& uuid : templateEdition.editables)
			{
				SendEditorDestroyPreview(uuid, GetJTemplatePointer);
			}
		}
	}
	*/

	/*
	void OpenTemplate(JUUID uuid)
	{
		templateEdition.selected = { uuid };
		OnChangeTemplateTab(templateEdition.detailAbleTabs.at(1));
	}
	*/

	/*
	void OpenTemplateOnNextFrame(JUUID uuid)
	{
		templateEdition.selectedNextFrame = uuid;
	}
	*/

	/*
	void MarkTemplatesPanelAssetsAsDirty()
	{
		templateEdition.dirtyAssetsTree = true;
		templatesModified = true;
	}
	*/

	/*
	void RemoveFromTemplateSelection(std::set<JUUID> uuids)
	{
		for (auto uuid : uuids)
		{
			if (templateEdition.selected.contains(uuid))
			{
				templateEdition.selected.erase(uuid);
			}
			if (templateEdition.editables.contains(uuid))
			{
				templateEdition.editables.erase(uuid);
			}
		}
	}
	*/

	//JObject's Preview Panel
	/*
	void SendEditorPreview(JUUID uuid, auto GetJObject, auto drawers)
	{
		size_t flags = 0;
		JObject* j = GetJObject(uuid);
		for (auto& [attribute, _] : drawers)
		{
			if (!j->UpdateFlagsMap.contains(attribute)) continue;
			auto& tp = j->UpdateFlagsMap.at(attribute);
			if (!std::get<1>(tp)) continue;
			flags |= std::get<0>(tp);
		}
		j->EditorPreview(flags);
	}
	*/

	/*
	void SendEditorDestroyPreview(JUUID uuid, auto GetJObject)
	{
		JObject* j = GetJObject(uuid);
		j->DestroyEditorPreview();
	}
	*/

	//Model3D Animation Sequencer
	/*
	void OpenAnimationSequencer(JUUID uuid)
	{
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImVec2 seqPos = ImVec2(viewport->WorkSize.x / sequencerAdjustment, viewport->WorkSize.y / sequencerAdjustment);
		ImVec2 seqSize = ImVec2(viewport->WorkSize.x * (1.0f - (2.0f / sequencerAdjustment)), viewport->WorkSize.y * (1.0f - (2.0f / sequencerAdjustment)));
		animationSequencer.Initialize(seqPos, seqSize, uuid);
	}
	*/

	//Gizmos
	/*
	void ResetGizmoVariableWorkers(SceneUnitId id)
	{
		gizmos.at(id).gizmoApplyOp = false;
		gizmos.at(id).soRotation.clear();
		gizmos.at(id).soScale.clear();
		gizmos.at(id).so2bb.clear();
		gizmos.at(id).bb2gizmo.clear();
		gizmos.at(id).gizmoRotation = XMFLOAT3();
		gizmos.at(id).gizmoPosition = XMFLOAT3();
		gizmos.at(id).gizmoScale = XMFLOAT3(1.0f, 1.0f, 1.0f);
	}
	*/

	/*
	bool InteractWithGizmos(SceneUnitId id, std::set<SceneObject*>& objects2Gizmo)
	{
		std::set<SceneObject*> objects;
		std::transform(selectedSceneObjects.at(id).begin(), selectedSceneObjects.at(id).end(), std::inserter(objects, objects.begin()), [&](JUUID uuid)
			{
				return GetSceneObjectPointer(id, uuid);
			}
		);

		std::copy_if(objects.begin(), objects.end(), std::inserter(objects2Gizmo, objects2Gizmo.begin()), [&](auto so)
			{
				return so->CanInteractWithGizmo(gizmos.at(id).gizmoOperation);
			}
		);
		return !objects2Gizmo.empty();
	}
	*/

	/*
	void DrawPickedObjectsGizmo(SceneUnitId id, CameraID camera)
	{
		ImGuiIO& io = ImGui::GetIO();
		if (!gizmos.contains(id) || io.WantCaptureKeyboard || io.WantTextInput || io.WantCaptureMouseUnlessPopupClose) return;

		if (ImGui::IsKeyPressed(ImGuiKey_T)) // t ky
		{
			gizmos.at(id).gizmoOperation = ImGuizmo::OPERATION::TRANSLATE;
			gizmos.at(id).gizmoMode = ImGuizmo::MODE::WORLD;
			ResetGizmoVariableWorkers(id);
		}
		if (ImGui::IsKeyPressed(ImGuiKey_R)) // r key
		{
			gizmos.at(id).gizmoOperation = ImGuizmo::OPERATION::ROTATE;
			gizmos.at(id).gizmoMode = ImGuizmo::MODE::WORLD;
			ResetGizmoVariableWorkers(id);
		}
		if (ImGui::IsKeyPressed(ImGuiKey_S)) // s Key
		{
			gizmos.at(id).gizmoOperation = ImGuizmo::OPERATION::SCALE;
			gizmos.at(id).gizmoMode = ImGuizmo::MODE::LOCAL;
			ResetGizmoVariableWorkers(id);
		}

		std::set<SceneObject*> objects2Gizmo;
		if (!InteractWithGizmos(id, objects2Gizmo))
			return;

		auto translateObjects = [&](XMFLOAT4X4 view, XMFLOAT4X4 proj)
			{
				if (!gizmos.at(id).gizmoApplyOp)
				{
					gizmos.at(id).gizmoCentroidMx = GetBoundindBoxesCentroid(objects2Gizmo);
				}
				XMFLOAT4X4 delta;
				ImGuizmo::Manipulate(*view.m, *proj.m, gizmos.at(id).gizmoOperation, gizmos.at(id).gizmoMode, *gizmos.at(id).gizmoCentroidMx.m, *delta.m, NULL, NULL, NULL);
				XMMATRIX XMdelta = XMLoadFloat4x4(&delta);
				XMVECTOR XMtranslation, XMrotation, XMscale;
				XMMatrixDecompose(&XMscale, &XMrotation, &XMtranslation, XMdelta);

				XMVECTOR len = XMVector3Length(XMtranslation);
				if (len.m128_f32[0] < g_XMEpsilon.f[0])
					return;

				gizmos.at(id).gizmoApplyOp = true;
				for (auto& o : objects2Gizmo)
				{
					if (!o->contains("position")) continue;
					XMFLOAT3 p = ToXMFLOAT3(o->at("position"));
					p.x += XMtranslation.m128_f32[0];
					p.y += XMtranslation.m128_f32[1];
					p.z += XMtranslation.m128_f32[2];
					nlohmann::json patch = { {"position", FromXMFLOAT3(p) } };
					o->JUpdate(patch);
				}
			};
		auto rotateObjects = [&](XMFLOAT4X4 view, XMFLOAT4X4 proj)
			{
				//if the rotation gizmo has not been initialized, create a map of the initial rotations
				//vector from the bounding box to the object's position
				//and vector from the bounding box to the gizmo position
				if (!gizmos.at(id).gizmoApplyOp)
				{
					gizmos.at(id).gizmoCentroidMx = GetBoundindBoxesCentroid(objects2Gizmo);
					gizmos.at(id).gizmoPosition = { gizmos.at(id).gizmoCentroidMx._41, gizmos.at(id).gizmoCentroidMx._42, gizmos.at(id).gizmoCentroidMx._43 };
					gizmos.at(id).gizmoApplyOp = true;

					for (auto& o : objects2Gizmo)
					{
						XMFLOAT3 p = ToXMFLOAT3(o->at("position"));
						XMFLOAT3 r = o->contains("rotation") ? ToXMFLOAT3(o->at("rotation")) : XMFLOAT3();
						BoundingBox bb = o->GetBoundingBox();

						gizmos.at(id).soRotation.insert_or_assign(o, r);
						gizmos.at(id).so2bb.insert_or_assign(o, p - bb.Center);
						gizmos.at(id).bb2gizmo.insert_or_assign(o, bb.Center - gizmos.at(id).gizmoPosition);
					}
				}

				XMFLOAT4X4 delta;
				ImGuizmo::Manipulate(*view.m, *proj.m, gizmos.at(id).gizmoOperation, gizmos.at(id).gizmoMode, *gizmos.at(id).gizmoCentroidMx.m, *delta.m, NULL, NULL, NULL);
				XMMATRIX XMdelta = XMLoadFloat4x4(&delta);
				XMVECTOR XMtranslation, XMrotation, XMscale;
				XMMatrixDecompose(&XMscale, &XMrotation, &XMtranslation, XMdelta);

				gizmos.at(id).gizmoRotation.x += XMConvertToDegrees(2.0f * XMrotation.m128_f32[0]);
				gizmos.at(id).gizmoRotation.y += XMConvertToDegrees(2.0f * XMrotation.m128_f32[1]);
				gizmos.at(id).gizmoRotation.z += XMConvertToDegrees(2.0f * XMrotation.m128_f32[2]);

				XMVECTOR rotQ = XMQuaternionRotationRollPitchYaw(
					XMConvertToRadians(gizmos.at(id).gizmoRotation.x),
					XMConvertToRadians(gizmos.at(id).gizmoRotation.y),
					XMConvertToRadians(gizmos.at(id).gizmoRotation.z)
				);

				auto rotateXM3 = [](XMFLOAT3 v, XMVECTOR q)
					{
						XMMATRIX R = XMMatrixRotationQuaternion(q);
						XMMATRIX T = XMMatrixTranslation(v.x, v.y, v.z);
						XMMATRIX TR = XMMatrixMultiply(T, R);
						XMVECTOR s, r, t;
						XMMatrixDecompose(&s, &r, &t, TR);
						XMFLOAT3 nv;
						XMStoreFloat3(&nv, t);
						return nv;
					};

				for (auto& o : objects2Gizmo)
				{
					XMFLOAT3 s2b = gizmos.at(id).so2bb.at(o);
					XMFLOAT3 b2g = gizmos.at(id).bb2gizmo.at(o);

					XMFLOAT3 ds2b = rotateXM3(s2b, rotQ);
					XMFLOAT3 db2g = rotateXM3(b2g, rotQ);

					XMFLOAT3 p = gizmos.at(id).gizmoPosition + ds2b + db2g;
					XMFLOAT3 r = gizmos.at(id).soRotation.at(o) + gizmos.at(id).gizmoRotation;

					nlohmann::json patch = { { "position", FromXMFLOAT3(p) } };
					if (o->contains("rotation"))
						patch["rotation"] = FromXMFLOAT3(r);

					o->JUpdate(patch);
				}
			};
		auto scaleObjects = [&](XMFLOAT4X4 view, XMFLOAT4X4 proj)
			{
				if (!gizmos.at(id).gizmoApplyOp)
				{
					gizmos.at(id).gizmoCentroidMx = GetBoundindBoxesCentroid(objects2Gizmo);
				}
				XMFLOAT4X4 delta;
				ImGuizmo::Manipulate(*view.m, *proj.m, gizmos.at(id).gizmoOperation, gizmos.at(id).gizmoMode, *gizmos.at(id).gizmoCentroidMx.m, *delta.m, NULL, NULL, NULL);
				XMMATRIX XMdelta = XMLoadFloat4x4(&delta);
				XMVECTOR XMtranslation, XMrotation, XMscale;
				XMMatrixDecompose(&XMscale, &XMrotation, &XMtranslation, XMdelta);

				XMVECTOR len = XMVector3Length(XMscale);
				if (len.m128_f32[0] < g_XMEpsilon.f[0])
					return;

				if (!gizmos.at(id).gizmoApplyOp)
				{
					gizmos.at(id).gizmoApplyOp = true;
					gizmos.at(id).gizmoPosition = { gizmos.at(id).gizmoCentroidMx._41, gizmos.at(id).gizmoCentroidMx._42, gizmos.at(id).gizmoCentroidMx._43 };

					for (auto& o : objects2Gizmo)
					{
						XMFLOAT3 p = ToXMFLOAT3(o->at("position"));
						XMFLOAT3 s = o->contains("scale") ? ToXMFLOAT3(o->at("scale")) : XMFLOAT3(1.0f, 1.0f, 1.0f);
						BoundingBox bb = o->GetBoundingBox();

						gizmos.at(id).soScale.insert_or_assign(o, s);
						gizmos.at(id).so2bb.insert_or_assign(o, p - bb.Center);
						gizmos.at(id).bb2gizmo.insert_or_assign(o, bb.Center - gizmos.at(id).gizmoPosition);
					}
				}

				gizmos.at(id).gizmoScale.x *= XMscale.m128_f32[0];
				gizmos.at(id).gizmoScale.y *= XMscale.m128_f32[1];
				gizmos.at(id).gizmoScale.z *= XMscale.m128_f32[2];

				auto scaleXM3 = [](XMFLOAT3 v, XMFLOAT3 s)
					{
						XMMATRIX S = XMMatrixScaling(s.x, s.y, s.z);
						XMMATRIX T = XMMatrixTranslation(v.x, v.y, v.z);
						XMMATRIX TS = XMMatrixMultiply(T, S);
						XMVECTOR sc, r, t;
						XMMatrixDecompose(&sc, &r, &t, TS);
						XMFLOAT3 nv;
						XMStoreFloat3(&nv, t);
						return nv;
					};

				for (auto& o : objects2Gizmo)
				{
					XMFLOAT3 s2b = gizmos.at(id).so2bb.at(o);
					XMFLOAT3 b2g = gizmos.at(id).bb2gizmo.at(o);

					XMFLOAT3 ds2b = scaleXM3(s2b, gizmos.at(id).gizmoScale);
					XMFLOAT3 db2g = scaleXM3(b2g, gizmos.at(id).gizmoScale);

					XMFLOAT3 p = gizmos.at(id).gizmoPosition + ds2b + db2g;
					XMFLOAT3 s = gizmos.at(id).soScale.at(o) * gizmos.at(id).gizmoScale;

					nlohmann::json patch = { { "position", FromXMFLOAT3(p) } };
					if (o->contains("scale"))
						patch["scale"] = FromXMFLOAT3(s);

					o->JUpdate(patch);
				}
			};

		std::unordered_map<ImGuizmo::OPERATION, std::function<void(XMFLOAT4X4, XMFLOAT4X4)>> operators =
		{
			{ ImGuizmo::OPERATION::TRANSLATE, translateObjects },
			{ ImGuizmo::OPERATION::ROTATE, rotateObjects},
			{ ImGuizmo::OPERATION::SCALE, scaleObjects }
		};

		BeginGizmoInteraction(camera, [&](XMFLOAT4X4 view, XMFLOAT4X4 proj)
			{
				operators.at(gizmos.at(id).gizmoOperation)(view, proj);
			}
		);
	}
	*/

	/*
	void BeginGizmoInteraction(CameraID camera, std::function<void(XMFLOAT4X4 view, XMFLOAT4X4 proj)> interaction)
	{
		ImGuizmo::BeginFrame();
		ImGuizmo::SetOrthographic(false);
		ImGuizmo::AllowAxisFlip(false);

		ImGuiIO& io = ImGui::GetIO();
		ImGuizmo::SetRect(0, 0, io.DisplaySize.x, io.DisplaySize.y);

		ImGuizmo::SetID(0);

		XMFLOAT4X4 view;
		XMFLOAT4X4 proj;
		XMStoreFloat4x4(&view, camera->view());
		XMStoreFloat4x4(&proj, camera->perspectiveProjection.projectionMatrix);

		interaction(view, proj);
	}
	*/

	//SceneObject Selection
	

	/*
	void SelectRenderable(RenderableID renderable)
	{
		ToggleSceneObjectFromSelection(FROMSUUUID(renderable()));
	}
	*/

	/*
	void SelectLight(LightID light)
	{
		ToggleSceneObjectFromSelection(FROMSUUUID(light()));
	}
	*/

	/*
	void SelectCamera(CameraID camera)
	{
		ToggleSceneObjectFromSelection(FROMSUUUID(camera()));
	}
	*/

	/*
	void SelectSoundEffect(SoundFXID soundfx)
	{
		ToggleSceneObjectFromSelection(FROMSUUUID(soundfx()));
	}
	*/

	/*
	void SelectTrigger(TriggerID trigger)
	{
		ToggleSceneObjectFromSelection(FROMSUUUID(trigger()));
	}
	*/

	/*
	void SelectBoundary(BoundaryID boundary)
	{
		ToggleSceneObjectFromSelection(FROMSUUUID(boundary()));
	}
	*/

	/*
	void ToggleSceneObjectFromSelection(SceneUnitId unit, JUUID uuid)
	{
		if (!sceneObjectEdition.at(unit).selected.contains(uuid))
		{
			InsertSceneObjectToSelection(unit, uuid);
		}
		else
		{
			EraseSceneObjectFromSelection(unit, uuid);
		}
		ResetGizmoVariableWorkers(unit);
	}
	*/

	/*
	void SetSceneObjectSelection(SceneUnitId unit, JUUID uuid, bool selected)
	{
		if (selected)
		{
			selectedSceneObjects.at(unit).insert(uuid);
		}
		else
		{
			selectedSceneObjects.at(unit).erase(uuid);

		}
		gizmos.at(unit).gizmoApplyOp = false;
	}
	*/

	/*
	void InsertSceneObjectToSelection(SceneUnitId unit, JUUID uuid)
	{
		sceneObjectEdition.at(unit).selected.insert(uuid);
		SetSceneObjectSelection(unit, uuid, true);
	}
	*/

	/*
	void EraseSceneObjectFromSelection(SceneUnitId unit, JUUID uuid)
	{
		if (!sceneObjectEdition.contains(unit)) return;
		sceneObjectEdition.at(unit).selected.erase(uuid);
		SetSceneObjectSelection(unit, uuid, false);
	}
	*/

	/*
	void ClearSceneObjectsSelection(SceneUnitId unit)
	{
		selectedSceneObjects.at(unit).clear();
		ResetGizmoVariableWorkers(unit);
	}
	*/
	
	//Mouse Processing
	void CreateMouseProcessingCallbacks()
	{
		emscripten_set_mousemove_callback("#canvas", nullptr, EM_TRUE, OnMouseMove);
		emscripten_set_mousedown_callback("#canvas", nullptr, EM_TRUE, OnMouseDown);
		emscripten_set_mouseup_callback("#canvas",   nullptr, EM_TRUE, OnMouseUp);
		emscripten_set_wheel_callback("#canvas",     nullptr, EM_TRUE, OnWheel);
	}

	EM_BOOL OnMouseMove(int eventType, const EmscriptenMouseEvent* e, void* userData)
	{
		// std::cout << "Mouse Move: " << e->movementX << ", " << e->movementY << std::endl;
		mouseCamera.UpdateMouseXY(mouseCamera.mouseX + e->movementX, mouseCamera.mouseY + e->movementY);

		double cssWidth = 0.0;
		double cssHeight = 0.0;
		int canvasWidth = 0;
		int canvasHeight = 0;

		if (emscripten_get_element_css_size("#canvas", &cssWidth, &cssHeight) == EMSCRIPTEN_RESULT_SUCCESS &&
			emscripten_get_canvas_element_size("#canvas", &canvasWidth, &canvasHeight) == EMSCRIPTEN_RESULT_SUCCESS &&
			cssWidth > 0.0 && cssHeight > 0.0 && canvasWidth > 0 && canvasHeight > 0)
		{
			// e->targetX / e->targetY son relativos al elemento del evento;
			// si necesitas offset respecto al viewport, usa EM_JS con getBoundingClientRect()
			double scaleX = static_cast<double>(canvasWidth) / cssWidth;
			double scaleY = static_cast<double>(canvasHeight) / cssHeight;

			uint32_t px = static_cast<uint32_t>(std::clamp(
				std::floor(static_cast<double>(e->targetX) * scaleX),
				0.0,
				static_cast<double>(canvasWidth - 1)
			));

			uint32_t py = static_cast<uint32_t>(std::clamp(
				std::floor(static_cast<double>(e->targetY) * scaleY),
				0.0,
				static_cast<double>(canvasHeight - 1)
			));

			mousePicking.SetCoords(px, py);
		}
		return EM_TRUE;
	}

	EM_BOOL OnMouseDown(int eventType, const EmscriptenMouseEvent* e, void* userData)
	{
		if (e->button == 0)
		{
			mouseCamera.LeftClick(e->clientX, e->clientY);
		}
		else if (e->button == 2)
		{
			mouseCamera.RightClick(e->clientX, e->clientY);
		}
		return EM_TRUE;
	}

	EM_BOOL OnMouseUp(int eventType, const EmscriptenMouseEvent* e, void* userData)
	{
		if (e->button == 0)
		{
			mouseCamera.LeftButton(false);
		}
		else if (e->button == 2)
		{
			mouseCamera.RightButton(false);
		}
		return EM_TRUE;
	}

	EM_BOOL OnWheel(int eventType, const EmscriptenWheelEvent* e, void* userData)
	{
		mouseCamera.CaptureWheel(-e->deltaY);
		return EM_TRUE;
	}

	void HandleEditorMouseMovements(SceneUnitId id)
	{
		if (currentSceneUnitId != id) return;

		if (GetCountFromMouseCameras(id) > 0ULL)
		{
			GameAreaMouseProcessing(*GetMouseCameras(id).begin());
		}
	}

	/*
	void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
	{
		if (button == GLFW_MOUSE_BUTTON_RIGHT)
		{
			if (action == GLFW_PRESS)
			{
				double xpos, ypos;
            	glfwGetCursorPos(window, &xpos, &ypos);
				mouseCamera.RickClick(xpos,ypos);
			}
			else if (action == GLFW_RELEASE)
			{
				mouseCamera.RightButton(false);
			}
		}
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			if (action == GLFW_PRESS)
			{
				double xpos, ypos;
            	glfwGetCursorPos(window, &xpos, &ypos);
				mouseCamera.LeftClick(xpos,ypos);
			}
			else if (action == GLFW_RELEASE)
			{
				mouseCamera.LeftButton(false);
			}
		}
	}
	*/

	/*
	void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
	{
		//if(currentMouseMode != MOUSE_GAMEAREA_MODE_CAMERA)
		//{
			mouseCamera.UpdateMouseXY(xpos,ypos);
		//}
	}
	*/

	/*
	void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
	{
		mouseCamera.CaptureWheel(yoffset);
	}
	*/

	/*
	bool AnyModalShowing()
	{
		return loadingProgress.loadSceneUnitModal || sceneObjectModal.creating || templateModal.creating || deletePrompt.showing ||
			animationSequencer.showing || sceneObjectPopup.show || scriptEditModal.showing || scriptBindingModal.showing || buildModal.showing;
	}
	*/

	/*
	bool MouseIsInGameArea(std::unique_ptr<DirectX::Mouse>& mouse)
	{
		auto coordsInArea = [](int x, int y, RECT area)
			{
				return (x > area.left && x<area.right && y > area.top && y < area.bottom);
			};

		const ImGuiViewport* viewport = ImGui::GetMainViewport();

		RECT gameArea;
		ZeroMemory(&gameArea, sizeof(gameArea));
		gameArea.top = ApplicationBarBottom + 1L;
		gameArea.bottom = static_cast<LONG>(viewport->Size.y);
		gameArea.right = static_cast<LONG>(viewport->Size.x - panW);
		int x = mouse->GetState().x;
		int y = mouse->GetState().y;

		RECT controllersArea = GetGameControllerRect();

		return coordsInArea(x, y, gameArea) && !coordsInArea(x, y, controllersArea);
	}
	*/

	void GameAreaMouseProcessing(CameraID camera)
	{
		auto resetMouseProcessing = []()
			{
				currentMouseMode = MOUSE_GAMEAREA_MODE_NONE;
				mousePicking.Reset();
				mouseCamera.Reset();
			};

		switch (currentMouseMode)
		{
		case MOUSE_GAMEAREA_MODE_NONE:
		{
			if(mouseCamera.LeftButton())
			{
				currentMouseMode = MOUSE_GAMEAREA_MODE_PICKING;
				mousePicking.pickX = mousePicking.x;
				mousePicking.pickY = mousePicking.y;
				// std::cout << "to picking mode" << std::endl;
				// mousePicking.StartPicking();
			}
			if (mouseCamera.RightButton())
			{
				currentMouseMode = MOUSE_GAMEAREA_MODE_CAMERA;
			}
			if(mouseCamera.GetWheel()!=0.0)
			{
				currentMouseMode = MOUSE_GAMEAREA_MODE_CAMERA;
			}
		}
		break;
		case MOUSE_GAMEAREA_MODE_PICKING:
		{
			if (mouseCamera.RightButton())
			{
				resetMouseProcessing();
			}
			else
			{
				if (mouseCamera.LeftButton())
				{
					if(mousePicking.MouseMoved())
					{
						// std::cout << "left button mouse moved" << std::endl;
						currentMouseMode = MOUSE_GAMEAREA_MODE_CAMERA;
						mouseCamera.ResetSxSy();
						mousePicking.Reset();
					}
				}
				else
				{
					// std::cout << "not left button" << std::endl;
					if(!mousePicking.MouseMoved())
					{
						// std::cout << "start picking" << std::endl;
						mousePicking.StartPicking();
						currentMouseMode = MOUSE_GAMEAREA_MODE_NONE;
					}
					else
					{
						// std::cout << "not start picking" << std::endl;	
						resetMouseProcessing();
					}
				}
			}
		}
		break;
		case MOUSE_GAMEAREA_MODE_GIZMO:
		{
		}
		break;
		case MOUSE_GAMEAREA_MODE_CAMERA:
		{
			double wheelDelta = mouseCamera.GetWheel();
			if(wheelDelta != 0.0)
			{
				float fwMovement = wheelDelta > 0 ? 1.0f : -1.0f;
				camera->MoveAlongFwAxis(fwMovement);
				mouseCamera.CaptureWheel(0.0);
			}
			else if (mouseCamera.LeftButton())
			{
				float dx = static_cast<float>(mouseCamera.GetMouseSx()) * 0.3f;
				float dy = static_cast<float>(mouseCamera.GetMouseSy()) * 0.3f;
				mouseCamera.ResetSxSy();
				camera->Rotate(dx, dy);
			}
			else if(mouseCamera.RightButton())
			{
				float dx = -static_cast<float>(mouseCamera.GetMouseSx()) * 0.01f;
				float dy = -static_cast<float>(mouseCamera.GetMouseSy()) * 0.01f;
				mouseCamera.ResetSxSy();
				camera->MovePerpendicularFwAxis(dx, dy);
			}
			else
			{
				resetMouseProcessing();
			}
		}
		break;
		}
	}

	//SceneObject Picking
	bool PickingPassExists(SceneUnitId id)
	{
		return mousePicking.pickingPass.contains(id);
	}

	void CreatePickingPass(SceneUnitId id)
	{
		#if !defined(_EDITOR_PICKINGPASS)
		return;
		#endif
		if (mousePicking.pickingPass.contains(id)) return;
		CameraID cam(editorCameraUUID.at(id));
		mousePicking.pickingPass.insert_or_assign(id, CreateRenderPassInstance(id, cam, GetRenderPassUUIDByName("PickingPass"), 0, HWNDWIDTH, HWNDHEIGHT));
	}

	/*
	void BindPickingRenderables(SceneUnitId id)
	{
		for (auto uuid : GetRenderables(id))
		{
			BindRenderableToPickingPass(MAKESUUUID(id, uuid));
		}
	}
	*/
	//static std::mutex pickPassBinding;
	
	void BindRenderableToPickingPass(RenderableID r)
	{
#if !defined(_EDITOR_PICKINGPASS)
		return;
#endif

		auto rp = mousePicking.pickingPass.at(r->unit);
		r->CreateRenderPassMaterialsInstances(rp);
		r->CreateRenderPassUniformBuffersInstances(rp);
		r->CreateRenderPassBindGroups(rp);
		r->CreateRenderPassPipelines(rp);

		CameraID cam(editorCameraUUID.at(r->unit));

		GetSceneUnit(r->unit)->PushToPreRender([rp,cam,r] {
			std::tuple<CameraID, RenderPassInstanceID> key = std::make_tuple(cam, rp);
			std::vector<std::vector<BindGroupSetter>> setters = r->CreateRenderPassRenderMethods(rp);
			r->bindGroupRenders[key] = setters;
		});
	}

	/*
	void UnbindRenderableFromPickingPass(RenderableID r)
	{
#if !defined(_EDITOR_PICKINGPASS)
		return;
#endif
		auto pass = mousePicking.pickingPass.at(r.unit());
		r->DestroyRenderPassMaterialsInstances(pass);
		r->DestroyRenderPassConstantsBuffersInstances(pass);
		r->DestroyRenderPassRootSignatures(pass);
		r->DestroyRenderPassPipelineStates(pass);
	}
	*/

	void RenderPickingPass(SceneUnitId id, CameraID camera, wgpu::CommandEncoder& encoder)
	{
		unsigned int frame = renderer->GetBackBufferIndex();

		#if !defined(_EDITOR_PICKINGPASS)
		return;
		#endif

		if (!camera ||
			#if !defined(_EDITOR_PICKINGPASS_EVERY_FRAME)
			!mousePicking.doPicking ||
			#endif
			!mousePicking.pickingPass.contains(id) || !mousePicking.pickingPass.at(id) || currentSceneUnitId != id
			) return;

		mousePicking.pickingPass.at(id)->renderToTexturePass->Pass(id, encoder, [&](SceneUnitId unit, wgpu::RenderPassEncoder& passEncoder)
			{
				auto rp = mousePicking.pickingPass.at(id);

				unsigned int objectId = 1U;
				RenderableID bbr = boundingBox.contains(id) ? RenderableID(boundingBox.at(id)) : RenderableID();
				for (RenderableID r : GetRenderables(id))
				{
					if (!r->visible()
						#if defined(_EDITOR_BOUNDINGBOX)
						|| bbr() == r()
						#endif
						) continue;

					r->WriteUniformObjectId(rp, objectId, frame);
					r->Render(id, passEncoder, rp, camera);
					objectId++;
				}
			}
		);
	}

	void PickFromScene(SceneUnitId id)
	{
#if !defined(_EDITOR_PICKINGPASS)
		return;
#endif

		if(!mousePicking.Picking() || !mousePicking.pickingPass.contains(id) || currentSceneUnitId != id)
			return;

		mousePicking.Reset();

		auto device = renderer->GetDevice();
		auto queue = renderer->GetQueue();
		auto instance = renderer->GetInstance();
		auto& pickingTexture = mousePicking.pickingPass.at(id)->renderToTexturePass->renderToTexture.at(0)->texture;

		// 1. Crear staging buffer (256 bytes alineados para CopyTextureToBuffer)
		wgpu::BufferDescriptor stagingDesc = {};
		stagingDesc.size = 256;
		stagingDesc.usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead;
		stagingDesc.mappedAtCreation = false;
		mousePicking.stagingBuffer = device.CreateBuffer(&stagingDesc);

		// 2. Copiar 1x1 píxel en (px, py)
		wgpu::CommandEncoder encoder = device.CreateCommandEncoder();

		wgpu::TexelCopyTextureInfo src = {};
		src.texture = pickingTexture;
		src.mipLevel = 0;
		src.origin = { mousePicking.pickX, mousePicking.pickY, 0 };
		src.aspect = wgpu::TextureAspect::All;

		wgpu::TexelCopyBufferInfo dst = {};
		dst.buffer = mousePicking.stagingBuffer;
		dst.layout.offset = 0;
		dst.layout.bytesPerRow = 256;       // Requisito mínimo de alineación en WebGPU
		dst.layout.rowsPerImage = 1;

		wgpu::Extent3D copySize = { 1, 1, 1 };
		encoder.CopyTextureToBuffer(&src, &dst, &copySize);

		wgpu::CommandBuffer commands = encoder.Finish();
		queue.Submit(1, &commands);

		mousePicking.stagingBuffer.MapAsync(wgpu::MapMode::Read, 0, 256, wgpu::CallbackMode::AllowProcessEvents,
			[id](wgpu::MapAsyncStatus status, wgpu::StringView) {
				if (status == wgpu::MapAsyncStatus::Success)
				{
					uint32_t pickedId = 0;
					const void* mappedPtr = mousePicking.stagingBuffer.GetConstMappedRange(0, 256);
					if (mappedPtr)
					{
						std::memcpy(&pickedId, mappedPtr, sizeof(uint32_t));
						PickSceneObject(id, pickedId);
					}
					mousePicking.stagingBuffer.Unmap();
				}
			}
		);
	}

	void PickSceneObject(SceneUnitId id, unsigned int pickedObjectId)
	{
		if (pickedObjectId == 0U)
		{
			// SelectSceneObject(id, "");
			return;
		}

		unsigned int objectId = 1U;
		RenderableID bbr = boundingBox.contains(id) ? RenderableID(boundingBox.at(id)) : RenderableID();
		for (RenderableID r : GetRenderables(id))
		{
			if (!r->visible()
#if defined(_EDITOR_BOUNDINGBOX)
				|| r() == bbr()
#endif
				) continue;

			if (pickedObjectId == objectId)
			{
				SelectSceneObject(id, r->uuid());
				break;
			}
			objectId++;
		}
	}

	//SceneObject Selection
	void CreateSceneUnitSelection(SceneUnitId id)
	{
		selectedSceneObjects.insert_or_assign(id, std::set<SceneObjectID>());
	}

	void SelectSceneObject(SceneUnitId id, RenderableID r)
	{
		RenderableID bbr = boundingBox.contains(id) ? RenderableID(boundingBox.at(id)) : RenderableID();

		if (!r
#if defined(_EDITOR_BOUNDINGBOX)
			|| bbr() == r()
#endif
			)
		{
			return;
		}

		if(r->OnPick)
			r->OnPick();
	}

	void SelectSceneObject(SceneObjectID sceneObject)
	{
		auto& selectionSet = selectedSceneObjects.at(sceneObject.unit());
		if(selectionSet.contains(sceneObject))
		{
			selectionSet.erase(sceneObject);
		}
		else
		{
			selectionSet.insert(sceneObject);
		}

		// ResetGizmoVariableWorkers(unit);
	}

	//BoundingBox
	void CreateSceneUnitBoundingBox(SceneUnitId id)
	{
#if !defined(_EDITOR_BOUNDINGBOX)
		return;
#endif
		if (boundingBox.contains(id)) return;

		JUUID uuid = getUUID();
		boundingBox[id] = SceneObjectID(id, uuid);
		CameraID camera = *GetSwapChainCameras(id).begin();
		
		nlohmann::json parameters = {
			{ "hidden" , true},
			{ "systemCreated", true },
			{ "name" , "EditorBoundingBox" },
			{ "uuid" , uuid },
			{ "position" , { 0.0f, 0.0f, 0.0f} },
			{ "rotation" , { 0.0, 0.0, 0.0 } },
			{ "scale" , { 1.0f, 1.0f, 1.0f } },
			{ "controllers",
				{
					{ "renderable",
						{
							{
								"meshMaterial",
								{
									{ "material", GetMaterialUUIDByName("BoundingBox") },
									{ "mesh",
										{
											{ "primitive", GetMeshUUIDByName("boxlines") }
										}
									}
								}
							},
							{ "castShadows", false },
							{ "shadowed", false },
							{ "topology", "LINELIST"},
							{ "skipMeshes" , {}},
							{ "cameras", { camera->sceneObject.uuid() }},
							{ "checkBoundingBox", false },
							{ "visible" , false},
						}
					}
				}
			}
		};

		CreateSceneObject(id, parameters);

		MapControllers(id);
		
		RenderableID renderable(boundingBox[id]);
		renderable->BindToScene();
	}

	void UpdateBoundingBox(SceneUnitId id)
	{
#if !defined(_EDITOR_BOUNDINGBOX)
		return;
#endif
		if (!selectedSceneObjects.contains(id)) return;
		RenderableID bbr = boundingBox.contains(id) ? RenderableID(boundingBox.at(id)) : RenderableID();

		if (selectedSceneObjects.at(id).size() == 0ULL || IsPlaying(id))
		{
			if (boundingBox.at(id))
			{
				bbr->visible(false);
			}
			return;
		}

		// std::set<SceneObject*> objects;
		// std::transform(selectedSceneObjects.at(id).begin(), selectedSceneObjects.at(id).end(), std::inserter(objects, objects.begin()), [&](JUUID uuid) { return GetSceneObjectPointer(id, uuid); });

		auto& selectionSet = selectedSceneObjects.at(id);
		BoundingBox bb = GetContainedBoundingBox(selectionSet);
		if (boundingBox.at(id))
		{
			bbr->visible(true);
			boundingBox.at(id)->scale(bb.Extents);
			boundingBox.at(id)->position(bb.Center);
			bbr->WriteUniformBuffer(renderer->GetBackBufferIndex());
		}
	}

	//JObjects Creation
	/*
	void StartSceneObjectCreation(SceneObjectType type)
	{
		using namespace Scene;
		sceneObjectModal.json = GetSceneObjectJson(type);
		sceneObjectModal.atts = GetSceneObjectRequiredAttributes(type);
		sceneObjectModal.drawers = GetSceneObjectCreatorDrawers(type);
		sceneObjectModal.validators = GetSceneObjectValidators(type);
		sceneObjectModal.type = type;
		sceneObjectModal.unit = currentSceneUnitId;
		sceneObjectModal.creating = true;
		sceneObjectModal.onCreate = CreateSceneObject;
	}
	*/

	/*
	void StartTemplateCreation(TemplateType type)
	{
		using namespace Templates;
		templateModal.json = GetTemplateJson(type);
		templateModal.modalProperties = GetTemplateCreationModalProperties(type);
		templateModal.atts = GetTemplateRequiredAttributes(type);
		templateModal.drawers = GetTemplateCreatorDrawers(type);
		templateModal.validators = GetTemplateValidators(type);
		templateModal.type = type;
		templateModal.creating = true;
		templateModal.onCreate = [](SceneUnitId id, TemplateType t, nlohmann::json json) { CreateTemplate(t, json); };
	}
	*/

	//Billboards
	void CreateSceneUnitBillboards(SceneUnitId id)
	{
		if (billboards.contains(id)) return;
		billboards.insert_or_assign(id, BillboardRegistry());
	}

	RenderableID CreateBillboardFromMaterials(SceneUnitId id, CameraID camera, std::string name, std::string material, std::string pickingMaterial)
	{
#if !defined(_EDITOR_BILLBOARD)
		return RenderableID();
#endif
		std::string jname = name;
		jname += "-billboard";
		JUUID uuid = getUUID();

		nlohmann::json parameters = {
			{ "hidden", true },
			{ "systemCreated", true },
			{ "uuid", uuid },
			{ "name", jname },
			{ "position" , { 0.0f, 0.0f, 0.0f} },
			{ "rotation" , { 0.0, 0.0, 0.0 } },
			{ "scale" , { 1.0f, 1.0f, 1.0f } },
			{ "controllers",
				{
					{ "renderable",
						{
							{
								"meshMaterial",
								{
									{ "material", GetMaterialUUIDByName(material) },
									{ "mesh",
										{
											{ "primitive", GetMeshUUIDByName("decal") }
										}
									}
								}
							},
							{ "castShadows", false },
							{ "shadowed", false },
							{ "topology", "TRIANGLELIST"},
							{ "skipMeshes" , {}},
							{ "visible" , true},
							{ "cameras", { camera->sceneObject.uuid() }},
							{ "passMaterialOverrides",
								{
									{
										{ "meshIndex", 0 },
										{ "renderPass", GetRenderPassUUIDByName("PickingPass") },
										{ "material", GetMaterialUUIDByName(pickingMaterial) }
									}
								}
							}
						}
					}
				}
			}
		};
		
		CreateSceneObject(id, parameters);
		SceneObjectID sceneObject(id,uuid);

		MapControllers(id);
		
		RenderableID renderable(sceneObject);
		renderable->BindToScene();

		return renderable;
	}

	void RegisterBillboard(JUUID controllerId)
	{
#if !defined(_EDITOR_BILLBOARD)
		return;
#endif
		auto& controller = GetController(controllerId);
		billboards.at(controller->unit).billboardRegistry.insert_or_assign(controllerId, "");
	}

	/*
	std::set<RenderableID> GetBillboards(SceneUnitId id)
	{
		std::set<RenderableID> billboardset;
		if (!billboards.contains(id))
			return billboardset;

		std::transform(
			billboards.at(id).billboardRegistry.begin(),
			billboards.at(id).billboardRegistry.end(),
			std::inserter(billboardset, billboardset.begin()),
			[](auto& pair) { return pair.second; }
		);
		std::erase_if(billboardset, [](auto r) { return !r; });
		return billboardset;
	}
	*/

	/*
	RenderableID GetBillboard(SceneUnitId id, JUUID sceneObject)
	{
#if !defined(_EDITOR_BILLBOARD)
		RenderableID r;
		return r;
#endif
		return billboards.at(id).billboardRegistry.contains(sceneObject) ? billboards.at(id).billboardRegistry.at(sceneObject) : RenderableID();
	}
	*/

	/*
	void DestroyBillboard(SceneUnitId id, JUUID sceneObject)
	{
#if !defined(_EDITOR_BILLBOARD)
		return;
#endif
		RenderableID billboard = GetBillboard(id, sceneObject);
		if (billboard.empty())
			return;

		billboards.at(id).billboardsToDestroy.insert(billboard);
		billboards.at(id).billboardRegistry.erase(sceneObject);
	}
	*/

	void CreateRegisteredBillboards(SceneUnitId id)
	{
#if !defined(_EDITOR_BILLBOARD)
		return;
#endif

		if (!PendingBillboards(id)) return;

		auto& reg = billboards.at(id).billboardRegistry;

		//CameraID camera(editorCameraUUID.at(id)->at("controllers").at("camera"));
		CameraID camera(levelCameraUUID.at(id)->at("controllers").at("camera"));

		for (auto it = reg.begin(); it != reg.end(); it++)
		{
			if (!it->second.empty()) continue;

			auto& controller = GetController(it->first);
			auto so = controller->sceneObject;
			if (so->contains("hidden") && so->at("hidden") == true) continue;

			it->second = controller->CreateBillboard(camera);
			/*
			it->second = so->CreateBillboard(camera);
			*/
			if (!it->second.empty())
			{
				/*
				auto& bb = it->second;
				bb->BindToScene();
				BindRenderableToPickingPass(bb);
				so->UpdateBillboard(bb);
				*/
			}
		}
	}

	bool PendingBillboards(SceneUnitId id)
	{
		if (!billboards.contains(id)) return false;

		auto& reg = billboards.at(id).billboardRegistry;

		return std::any_of(reg.begin(), reg.end(), [](auto& pair) { return pair.second.empty(); });
	}

	/*
	void ShowBillboards(SceneUnitId id)
	{
		if (!billboards.contains(id))
			return;

		auto& reg = billboards.at(id).billboardRegistry;

		for (auto it = reg.begin(); it != reg.end(); it++)
		{
			if (it->second.empty()) continue;

			ShowBillboard(it->second);
		}
	}
	*/

	/*
	void ShowBillboard(RenderableID billboard)
	{
		billboard->visible(true);
	}
	*/

	/*
	void HideBillboards(SceneUnitId id)
	{
		if (!billboards.contains(id))
			return;

		auto& reg = billboards.at(id).billboardRegistry;

		for (auto it = reg.begin(); it != reg.end(); it++)
		{
			if (it->second.empty()) continue;

			HideBillboard(it->second);
		}
	}
	*/

	/*
	void HideBillboard(RenderableID billboard)
	{
		billboard->visible(false);
	}
	*/

	/*
	void UpdateBillboards()
	{
		if (!currentSceneUnitId || GetCountFromMouseCameras(currentSceneUnitId) == 0ULL) return;

		auto& reg = billboards.at(currentSceneUnitId).billboardRegistry;

		for (auto it = reg.begin(); it != reg.end(); it++)
		{
			if (it->second.empty()) continue;

			auto so = GetSceneObjectPointer(currentSceneUnitId, it->first);
			so->UpdateBillboard(it->second);
		}
	}
	*/

	/*
	void DestroyPendingBillboards()
	{
		if (!currentSceneUnitId || GetCountFromMouseCameras(currentSceneUnitId) == 0ULL) return;

		auto& reg = billboards.at(currentSceneUnitId).billboardsToDestroy;

		for (auto b : reg)
		{
			UnbindRenderableFromPickingPass(b);
			EraseRenderableFromRenderables(b.unit(), b.uuid());
			DeleteRenderableSceneObject(b);
		}
		reg.clear();
	}
	*/

	bool IsPlaying(SceneUnitId id)
	{
		return isPlaying.contains(id) && isPlaying.at(id);
	}

	/*
	bool IsPaused(SceneUnitId id)
	{
		return isPaused.contains(id) && isPaused.at(id);
	}
	*/

	/*
	void SwitchToPlayMode(SceneUnitId id)
	{
		using namespace Scene;
		isPlaying.at(id) = true;
		editorPrePlayDump.at(id) = GetLevelString(id);
		HideBillboards(id);
		PlaySounds(id);
		drawStaticBodies.at(id).PlayMode();
		drawDynamicBodies.at(id).PlayMode();
		drawCharacters.at(id).PlayMode();
		drawTriggers.at(id).PlayMode();

		std::map<unsigned int, std::set<JUUID>> prioritySet = GetControllersPrioritySet(id, true);

		for (auto& [_, uuidset] : prioritySet)
		{
			for (auto& uuid : uuidset)
			{
				GetController(uuid)->SwitchToPlayMode();
			}
		}
	}
	*/

	/*
	void SwitchToPauseMode(SceneUnitId id)
	{
		using namespace Scene;
		isPaused.at(id) = true;
		Scene::PauseSounds(id);
	}
	*/

	/*
	void SwitchToUnPausedMode(SceneUnitId id)
	{
		using namespace Scene;
		isPaused.at(id) = false;
		ResumeSounds(id);
	}
	*/

	/*
	void SwitchToNonPlayMode(SceneUnitId id)
	{
		using namespace Scene;
		using namespace nlohmann;
		restoringPlayMode = true;

		nlohmann::json current = json::parse(GetLevelString(id));
		nlohmann::json initial = json::parse(editorPrePlayDump.at(id));

		//initial vs current
		std::map<SceneObjectType, std::set<JUUID>> initialObjects =
		{
			{ SO_Renderables, std::set<JUUID>() },
			{ SO_Lights, std::set<JUUID>() },
			{ SO_Cameras, std::set<JUUID>() },
			{ SO_SoundEffects, std::set<JUUID>() },
			{ SO_PhysicScenes, std::set<JUUID>() },
			{ SO_Triggers, std::set<JUUID>() },
			{ SO_Boundaries, std::set<JUUID>() },
			{ SO_SceneControllers, std::set<JUUID>() },
		};
		std::map<SceneObjectType, std::set<JUUID>> currentObjects =
		{
			{ SO_Renderables, std::set<JUUID>() },
			{ SO_Lights, std::set<JUUID>() },
			{ SO_Cameras, std::set<JUUID>() },
			{ SO_SoundEffects, std::set<JUUID>() },
			{ SO_PhysicScenes, std::set<JUUID>() },
			{ SO_Triggers, std::set<JUUID>() },
			{ SO_Boundaries, std::set<JUUID>() },
			{ SO_SceneControllers, std::set<JUUID>() },
		};
		//delete
		std::map<SceneObjectType, std::set<JUUID>> toDelete =
		{
			{ SO_Renderables, std::set<JUUID>() },
			{ SO_Lights, std::set<JUUID>() },
			{ SO_Cameras, std::set<JUUID>() },
			{ SO_SoundEffects, std::set<JUUID>() },
			{ SO_PhysicScenes, std::set<JUUID>() },
			{ SO_Triggers, std::set<JUUID>() },
			{ SO_Boundaries, std::set<JUUID>() },
			{ SO_SceneControllers, std::set<JUUID>() },
		};
		//create
		std::map<SceneObjectType, std::set<JUUID>> toCreate =
		{
			{ SO_Renderables, std::set<JUUID>() },
			{ SO_Lights, std::set<JUUID>() },
			{ SO_Cameras, std::set<JUUID>() },
			{ SO_SoundEffects, std::set<JUUID>() },
			{ SO_PhysicScenes, std::set<JUUID>() },
			{ SO_Triggers, std::set<JUUID>() },
			{ SO_Boundaries, std::set<JUUID>() },
			{ SO_SceneControllers, std::set<JUUID>() },
		};
		std::map<SceneObjectType, std::map<JUUID, nlohmann::json&>> toCreateRefs =
		{
			{ SO_Renderables, std::map<JUUID,nlohmann::json&>() },
			{ SO_Lights, std::map<JUUID,nlohmann::json&>() },
			{ SO_Cameras, std::map<JUUID,nlohmann::json&>() },
			{ SO_SoundEffects, std::map<JUUID,nlohmann::json&>() },
			{ SO_PhysicScenes, std::map<JUUID,nlohmann::json&>() },
			{ SO_Triggers, std::map<JUUID,nlohmann::json&>() },
			{ SO_Boundaries, std::map<JUUID,nlohmann::json&>() },
			{ SO_SceneControllers, std::map<JUUID,nlohmann::json&>() },
		};
		//replacement
		std::map<SceneObjectType, std::map<JUUID, nlohmann::json&>> initialRefs =
		{
			{ SO_Renderables, std::map<JUUID,nlohmann::json&>() },
			{ SO_Lights, std::map<JUUID,nlohmann::json&>() },
			{ SO_Cameras, std::map<JUUID,nlohmann::json&>() },
			{ SO_SoundEffects, std::map<JUUID,nlohmann::json&>() },
			{ SO_PhysicScenes, std::map<JUUID,nlohmann::json&>() },
			{ SO_Triggers, std::map<JUUID,nlohmann::json&>() },
			{ SO_Boundaries, std::map<JUUID,nlohmann::json&>() },
			{ SO_SceneControllers, std::map<JUUID,nlohmann::json&>() },
		};
		std::map<SceneObjectType, std::map<JUUID, nlohmann::json&>> currentRefs =
		{
			{ SO_Renderables, std::map<JUUID,nlohmann::json&>() },
			{ SO_Lights, std::map<JUUID,nlohmann::json&>() },
			{ SO_Cameras, std::map<JUUID,nlohmann::json&>() },
			{ SO_SoundEffects, std::map<JUUID,nlohmann::json&>() },
			{ SO_PhysicScenes, std::map<JUUID,nlohmann::json&>() },
			{ SO_Triggers, std::map<JUUID,nlohmann::json&>() },
			{ SO_Boundaries, std::map<JUUID,nlohmann::json&>() },
			{ SO_SceneControllers, std::map<JUUID,nlohmann::json&>() },
		};

		auto gatherUUIDs = [](nlohmann::json& j, std::string so_type_name, std::set<JUUID>& uuids)
			{
				if (!j.contains(so_type_name)) return;

				nlohmann::json& jarr = j.at(so_type_name);
				for (unsigned int i = 0; i < jarr.size(); i++)
				{
					uuids.insert(jarr.at(i).at("uuid"));
				}
			};
		auto gatherUUIDsNotPresentInSecond = [](auto& first, auto& second, auto& uuidset)
			{
				for (auto uuid : first)
				{
					if (!second.contains(uuid))
						uuidset.insert(uuid);
				}
			};
		auto gatherRefs = [&](nlohmann::json& j, SceneObjectType type, std::string so_type_name, std::map<JUUID, nlohmann::json&>& refs, std::function<bool(JUUID)> reject)
			{
				if (!j.contains(so_type_name)) return;

				nlohmann::json& jarr = j.at(so_type_name);
				for (unsigned int i = 0; i < jarr.size(); i++)
				{
					JUUID uuid = jarr.at(i).at("uuid");
					if (reject(uuid))
						continue;
					refs.insert_or_assign(uuid, jarr.at(i));
				}
			};
		auto dump = [](std::map<JUUID, nlohmann::json&>& objects)
			{
				nlohmann::json arr = nlohmann::json::array();
				for (auto& [_, ref] : objects)
				{
					arr.push_back(ref);
				}
				return arr;
			};

		for (auto [type, name] : SceneObjectTypeJsonContainer)
		{
			gatherUUIDs(current, name, currentObjects.at(type));
			gatherUUIDs(initial, name, initialObjects.at(type));
		}

		//create the delete list
		for (auto& [type, uuidset] : toDelete)
		{
			gatherUUIDsNotPresentInSecond(currentObjects.at(type), initialObjects.at(type), uuidset);
		}

		//create the create list
		for (auto& [type, uuidset] : toCreate)
		{
			gatherUUIDsNotPresentInSecond(initialObjects.at(type), currentObjects.at(type), uuidset);
		}
		for (auto& [type, refMap] : toCreateRefs)
		{
			gatherRefs(initial, type, SceneObjectTypeJsonContainer.at(type), refMap, [&](JUUID uuid) { return !toCreate.at(type).contains(uuid); });
		}

		//create the replace list
		for (auto& [type, refMap] : initialRefs)
		{
			gatherRefs(initial, type, SceneObjectTypeJsonContainer.at(type), refMap, [&](JUUID uuid) {return toCreate.at(type).contains(uuid) || toDelete.at(type).contains(uuid); });
		}
		for (auto& [type, refMap] : currentRefs)
		{
			gatherRefs(current, type, SceneObjectTypeJsonContainer.at(type), refMap, [&](JUUID uuid) {return toCreate.at(type).contains(uuid) || toDelete.at(type).contains(uuid); });
		}

		//make the replacements patches
		std::map<JUUID, nlohmann::json> toReplace;
		std::map<JUUID, nlohmann::json> toReplaceController;
		std::map<JUUID, nlohmann::json> toReplacePhysicObject;
		for (auto& [type, initialRefMap] : initialRefs)
		{
			auto& currentRefMap = currentRefs.at(type);
			for (auto& [uuid, initialJ] : initialRefMap)
			{
				assert(currentRefMap.contains(uuid));

				auto& currentJ = currentRefMap.at(uuid);

				json diff = json::diff(currentJ, initialJ);

				if (diff.size() == 0ULL) continue;

				for (int i = 0; i < diff.size(); i++)
				{
					nlohmann::json& j = diff.at(i);
					assert(j.at("op") == "replace");
					auto parts = nostd::split(j.at("path"), "/");
					std::string attribute = parts.at(1);

					nlohmann::json patch;
					if (toReplace.contains(uuid))
					{
						patch = toReplace.at(uuid);
					}
					if (!std::set<std::string>({ "controllers","physicObject" }).contains(attribute))
					{
						patch[attribute] = initialJ.at(attribute);
						toReplace.insert_or_assign(uuid, patch);
					}
					else if ("physicObject" == attribute)
					{
						SceneObject* so = GetSceneObjectPointer(id, uuid);
						assert(so->contains("physicObject"));

						int index = std::atoi(parts.at(2).c_str());
						std::string phAttribute = parts.at(3);

						JUUID phOUUID = so->at("physicObject").at(index);

						if (!toReplacePhysicObject.contains(phOUUID))
						{
							toReplacePhysicObject[phOUUID] = {
								{ phAttribute , initialJ.at(attribute).at(index).at(phAttribute) }
							};
						}
						else
						{
							toReplacePhysicObject[phOUUID][phAttribute] = initialJ.at(attribute).at(index).at(phAttribute);
						}
					}
					else if ("controllers" == attribute)
					{
						SceneObject* so = GetSceneObjectPointer(id, uuid);
						assert(so->contains("controllers"));

						std::string controllerName = parts.at(2);
						std::string controllerAttribute = parts.at(3);

						JUUID controllerUUID = so->at("controllers").at(controllerName);

						if (!toReplaceController.contains(controllerUUID))
						{
							toReplaceController[controllerUUID] = {
								{ controllerAttribute, initialJ.at(attribute).at(controllerName).at(controllerAttribute) }
							};
						}
						else
						{
							toReplaceController[controllerUUID][controllerAttribute] = initialJ.at(attribute).at(controllerName).at(controllerAttribute);
						}
					}
				}
			}
		}

		//no more sounds and now we can display the billboards again
		FetchPhysicsScenesResults(timer);
		Physics::RemoveFromSimulatingScenes(id);
		StopSounds(id);
		ShowBillboards(id);
		renderer->Flush();

		for (auto& [uuid, patch] : toReplacePhysicObject)
		{
			PhysicObjectID phO(uuid);
			phO->merge_patch(patch);
			for (auto& el : patch.items())
			{
				phO->flag(el.key());
			}
		}

		//apply the replacements and reset the controllers and physic objects states
		for (auto& [uuid, patch] : toReplace)
		{
			SceneObject* so = GetSceneObjectPointer(id, uuid);
			so->merge_patch(patch);
			for (auto& el : patch.items())
			{
				so->flag(el.key());
			}

			so->SetInitialConditions();
			for (PhysicObjectID phO : GetPhysicsObjectsBySceneObjectUUID(so->SUuuid()))
			{
				phO->SetInitialConditions();
			}
		}

		//delete the scene objects
		for (auto& [type, uuidset] : toDelete)
		{
			for (auto& uuid : uuidset)
			{
				DeleteSceneObjectFromEditor(id, uuid);
			}
		}

		std::map<unsigned int, std::set<JUUID>> prioritySet = GetControllersPrioritySet(id, true);

		for (auto& [_, uuidset] : prioritySet)
		{
			for (auto& uuid : uuidset)
			{
				auto& controller = GetController(uuid);
				if (toReplaceController.contains(uuid))
				{
					controller->merge_patch(toReplaceController.at(uuid));
					for (auto& el : toReplaceController.at(uuid).items())
					{
						controller->flag(el.key());
					}
				}
				controller->Map(GetControllerSUUUID(uuid));
			}
		}

		auto restoreEditorMode = [id]
			{
				MarkScenePanelAssetsAsDirty();
				sceneObjectEdition.at(currentSceneUnitId).selectedTab = sceneObjectEdition.at(currentSceneUnitId).detailAbleTabs.at(0);
				isPlaying.at(id) = false;
				isPaused.at(id) = false;
				restoringPlayMode = false;
			};

		bool delayedEditorMode = false;
		//create the missing objects
		if (std::any_of(toCreate.begin(), toCreate.end(), [](auto& pair) { return pair.second.size() != 0; }))
		{
			nlohmann::json level = {};
			for (auto& [type, _] : toCreateRefs)
			{
				level[SceneObjectTypeJsonContainer.at(type)] = dump(toCreateRefs.at(type));
			}

			delayedEditorMode = true;
			AttachLevelIntoScene(id, "restore-objects-to-editor", level, [restoreEditorMode](SceneUnitId)
				{
					restoreEditorMode();
				}
			);
		}

		drawStaticBodies.at(id).EditorMode();
		drawDynamicBodies.at(id).EditorMode();
		drawCharacters.at(id).EditorMode();
		drawTriggers.at(id).EditorMode();

		if (!delayedEditorMode)
			restoreEditorMode();
	}
	*/

	//Physics Objects drawing
	//Register
	/*
	bool StaticBodiesSceneUnitRegistered(SceneUnitId id)
	{
		return drawStaticBodies.contains(id);
	}
	*/

	/*
	bool DynamicBodiesSceneUnitRegistered(SceneUnitId id)
	{
		return drawDynamicBodies.contains(id);
	}
	*/

	/*
	bool CharactersSceneUnitRegistered(SceneUnitId id)
	{
		return drawCharacters.contains(id);
	}
	*/

	/*
	bool TriggersSceneUnitRegistered(SceneUnitId id)
	{
		return drawTriggers.contains(id);
	}
	*/

	//Should Draw
	/*
	bool TriggersShouldDraw(SceneUnitId id)
	{
		return drawTriggers.at(id).draw;
	}
	*/

	/*
	bool StaticBodiesShouldDraw(SceneUnitId id)
	{
		return drawStaticBodies.at(id).draw;
	}
	*/

	/*
	bool DynamicBodiesShouldDraw(SceneUnitId id)
	{
		return drawDynamicBodies.at(id).draw;
	}
	*/

	/*
	bool CharactersShouldDraw(SceneUnitId id)
	{
		return drawCharacters.at(id).draw;
	}
	*/

	//Switch drawing state
	/*
	void SwitchStaticBodiesDrawing(SceneUnitId id)
	{
		drawStaticBodies.at(id).SwitchDraw();
	}
	*/

	/*
	void SwitchDynamicBodiesDrawing(SceneUnitId id)
	{
		drawDynamicBodies.at(id).SwitchDraw();
	}
	*/

	/*
	void SwitchCharactersDrawing(SceneUnitId id)
	{
		drawCharacters.at(id).SwitchDraw();
	}
	*/

	/*
	void SwitchTriggersDrawing(SceneUnitId id)
	{
		drawTriggers.at(id).SwitchDraw();
	}
	*/

	//Physics Objects registration
	/*
	void RegisterStaticBody(PhysicObjectID phO)
	{
		drawStaticBodies.at(phO->unit()).levelPhysicObjects.insert(phO);
	}
	*/

	/*
	void RegisterDynamicBody(PhysicObjectID phO)
	{
		drawDynamicBodies.at(phO->unit()).levelPhysicObjects.insert(phO);
	}
	*/

	/*
	void RegisterCharacter(PhysicObjectID phO)
	{
		drawCharacters.at(phO->unit()).levelPhysicObjects.insert(phO);
	}
	*/

	/*
	void RegisterTrigger(PhysicObjectID phO)
	{
		drawTriggers.at(phO->unit()).levelPhysicObjects.insert(phO);
	}
	*/

	//Physics Objects unregistration
	/*
	void UnRegisterStaticBody(PhysicObjectID phO)
	{
		if (drawStaticBodies.at(phO->unit()).levelPhysicObjects.contains(phO))
			drawStaticBodies.at(phO->unit()).levelPhysicObjects.erase(phO);
	}
	*/

	/*
	void UnRegisterDynamicBody(PhysicObjectID phO)
	{
		if (drawDynamicBodies.at(phO->unit()).levelPhysicObjects.contains(phO))
			drawDynamicBodies.at(phO->unit()).levelPhysicObjects.erase(phO);
	}
	*/

	/*
	void UnRegisterCharacter(PhysicObjectID phO)
	{
		if (drawCharacters.at(phO->unit()).levelPhysicObjects.contains(phO))
			drawCharacters.at(phO->unit()).levelPhysicObjects.erase(phO);
	}
	*/

	/*
	void UnRegisterTrigger(PhysicObjectID phO)
	{
		if (drawTriggers.at(phO->unit()).levelPhysicObjects.contains(phO))
			drawTriggers.at(phO->unit()).levelPhysicObjects.erase(phO);
	}
	*/

	//Physics Objects list
	/*
	std::set<PhysicObjectID> GetStaticBodies(SceneUnitId id)
	{
		return drawStaticBodies.at(id).levelPhysicObjects;
	}
	*/

	/*
	std::set<PhysicObjectID> GetDynamicBodies(SceneUnitId id)
	{
		return drawDynamicBodies.at(id).levelPhysicObjects;
	}
	*/

	/*
	std::set<PhysicObjectID> GetCharacters(SceneUnitId id)
	{
		return drawCharacters.at(id).levelPhysicObjects;
	}
	*/

	/*
	std::set<PhysicObjectID> GetTriggers(SceneUnitId id)
	{
		return drawTriggers.at(id).levelPhysicObjects;
	}
	*/

	//Script Editor
	/*
	void StartScriptEdition(JObject* object, std::string attribute)
	{
		scriptEditModal.Init(object, attribute);
	}
	*/

	/*
	void StartScriptEdition(std::string att, std::string script, std::function<void(std::string)> writer)
	{
		scriptEditModal.Init(att, script, writer);
	}
	*/

	/*
	void OpenScriptBindingSelector(JObject* object, std::string attribute, int index, ScriptBinding sb)
	{
		using namespace Scene;

		JObject* selected = nullptr;
		if (!sb.uuid.empty())
		{
			selected = Scene::GetSceneObjectPointer(Editor::currentSceneUnitId, sb.uuid);
		}
		scriptBindingModal.Init(
			sb,
			selected,
			[]() { return GetSceneObjectsTypesList(currentSceneUnitId); },
			[](JUUID uuid) { return GetSceneObjectPointer(currentSceneUnitId, uuid); },
			[=](nlohmann::json json)
			{
				MarkSceneUnitAsModified(currentSceneUnitId);
				if (index == -1)
				{
					object->at(attribute).push_back(json);
				}
				else
				{
					object->at(attribute).at(index) = json;
				}
			}
		);
	}
	*/

	/*
	void OpenBuildModal()
	{
		buildModal.Init();
	}
	*/

	void OnEditorPlay()
	{

	}

	void OnEditorPause()
	{

	}

	void OnEditorStop()
	{

	}

	void OnCanvasResize(int width, int height)
	{
		renderer->ResizeSwapChain(width, height);
	}

	void OpenSceneObject(JUUID uuid)
	{
		SceneObjectID so(currentSceneUnitId, uuid);
		nlohmann::json j;
		so->WriteEditorJson(j);
		std::string dump = j.dump();

		Call("OpenSceneObject", dump);
	}

	void OnObjectAttributeUpdate(JUUID uuid, JNAME attName, std::string payload)
	{
		using namespace Scene;
		using namespace Game;
		using namespace Templates;

		nlohmann::json patch;
		patch[attName] = nlohmann::json::parse(payload);

		if(SceneObjectExists(currentSceneUnitId, uuid))
		{
			SceneObjectID so(currentSceneUnitId, uuid);
			so->merge_patch(patch);
			so->flag(attName);
		}
		else if(ControllerExists(uuid))
		{
			std::unique_ptr<Controller>& controller = GetController(uuid);
			controller->merge_patch(patch);
			controller->flag(attName);
		}
		else if(TemplateExists(uuid))
		{

		}
	}

	void OnDeleteController(JUUID uuid)
	{
		if(!ControllerExists(uuid))
			return;

		std::unique_ptr<Controller>& controller = GetController(uuid);
		SceneObjectID so(controller->sceneObject);

		if(!so->contains("controllers"))
			return;

		for(auto it = so->at("controllers").begin() ; it != so->at("controllers").end(); )
		{
			if(it.value() != uuid)
				it++;
			else
			{
				so->at("controllers").erase(it);
				break;
			}
		}

		DestroyController(uuid);
		OpenSceneObject(so.uuid());
	}

	void UpdateSceneHierarchy(nlohmann::json hierarchy)
	{
		std::string hierarchyJson = hierarchy.dump();
		Call("UpdateSceneHierarchy", hierarchyJson);
	}

	void UpdateTemplates()
	{
		nlohmann::json templatesWithPath = nlohmann::json::array({});
		
		auto writeTemplates = [&templatesWithPath](std::string templateName, auto fn)
		{
			nlohmann::json templates;
			templates[templateName] = nlohmann::json::array({});
			fn(templates[templateName]);
			std::transform(templates[templateName].begin(), templates[templateName].end(), std::back_inserter(templatesWithPath), [templateName](auto j)
			{
				j["name"] = templateName + "/" + std::string(j["name"]);
				return j;
			});
		};

		writeTemplates("Textures", WriteTexturesEditorJson);
		writeTemplates("HtmlUIs", WriteHtmlUIsEditorJson);
		writeTemplates("Sounds", WriteSoundsEditorJson);
		writeTemplates("Shaders", WriteShadersEditorJson);
		writeTemplates("RenderPasses", WriteRenderPasssEditorJson);
		writeTemplates("Molds", WriteMoldsEditorJson);
		writeTemplates("Model3Ds", WriteModel3DsEditorJson);
		writeTemplates("Materials", WriteMaterialsEditorJson);

		Call("UpdateTemplates", templatesWithPath.dump());
	}

	EMSCRIPTEN_BINDINGS(CulpeoEditorBindings) {
		emscripten::function("OnEditorPlay", &Editor::OnEditorPlay);
		emscripten::function("OnEditorPause", &Editor::OnEditorPause);
		emscripten::function("OnEditorStop", &Editor::OnEditorStop);
		emscripten::function("OnCanvasResize", &Editor::OnCanvasResize);
		emscripten::function("OpenSceneObject", &Editor::OpenSceneObject);
		emscripten::function("OnDeleteController", &Editor::OnDeleteController);
		emscripten::function("OnObjectAttributeUpdate", &Editor::OnObjectAttributeUpdate);
	}
};

