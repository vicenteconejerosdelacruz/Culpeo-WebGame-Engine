#pragma once
#include <nlohmann/json.hpp>
#include <Controller.h>
// #include <Scene.h>
// #include <SceneObject.h>
#include "Projections/Perspective.h"
#include "Projections/Orthographic.h"
#include <DeviceUtils/UniformBuffer/UniformBuffer.h>
#include <RenderPass/RenderPass.h>
#include <SceneControllerDecl.h>
#include <Renderable/Renderable.h>
#include <Material/Material.h>

enum ProjectionsTypes {
	PROJ_Orthographic,
	PROJ_Perspective
};

inline static std::vector<std::string> ProjectionsTypesStr = {
	"Orthographic",
	"Perspective"
};

inline static std::unordered_map<ProjectionsTypes, std::string> ProjectionsTypesToString = {
	{ PROJ_Orthographic, "Orthographic" },
	{ PROJ_Perspective, "Perspective" }
};

inline static std::unordered_map<std::string, ProjectionsTypes> StringToProjectionsTypes = {
	{ "Orthographic", PROJ_Orthographic },
	{ "Perspective", PROJ_Perspective }
};

struct CameraAttributes {
	XMMATRIX view;
	XMMATRIX viewProjection;
	XMFLOAT4 eyePosition;
	XMFLOAT4 eyeForward;
	XMFLOAT4 eyeUp;
	XMFLOAT4 eyeRight;
	XMFLOAT4 widthHeight;
	float white;
	float IBLNumEnvLevels;
	float _pad0;                         //  4 bytes
    float _pad1;                         //  4 bytes
};

inline void DumpCameraAttributes(CameraAttributes& atts)
{
	MatrixDump("view",atts.view);
	MatrixDump("viewProjection",atts.viewProjection);
	PrintXMFloat4(atts.eyePosition,"eyePosition");
    PrintXMFloat4(atts.eyeForward,"eyeForward");
    PrintXMFloat4(atts.eyeUp,"eyeUp");
    PrintXMFloat4(atts.eyeRight,"eyeRight");
    PrintXMFloat4(atts.widthHeight,"widthHeight");
	std::cout << "white:" << atts.white << std::endl;
	std::cout << "IBLNumEnvLevels:" << atts.IBLNumEnvLevels << std::endl;
}

using namespace Scene::CameraProjections;
using namespace Game;
using namespace DeviceUtils;

namespace Scene {
#if defined(_EDITOR)
#include <Attributes/JOrder.h>
#include "CameraAtt.h"
#include <JEnd.h>

// #include <Editor/JDrawersDecl.h>
// #include "CameraAtt.h"
// #include <JEnd.h>

// #include <Editor/JPreviewDecl.h>
// #include "CameraAtt.h"
// #include <JEnd.h>

// #include <Creator/JRequired.h>
// #include "CameraAtt.h"
// #include <JEnd.h>

// #include <Creator/JJsonDecl.h>
// #include "CameraAtt.h"
// #include <JEnd.h>

// #include <Creator/JDrawersDecl.h>
// #include "CameraAtt.h"
// #include <JEnd.h>

// #include <Creator/JValidatorDecl.h>
// #include "CameraAtt.h"
// #include <JEnd.h>

#endif

	using namespace Game;
	struct Camera : Controller
	{
#include <Attributes/JFlags.h>
#include "CameraAtt.h"
#include <JEnd.h>

#include <Attributes/JStr2Flag.h>
#include "CameraAtt.h"
#include <JEnd.h>

#include <Attributes/JDecl.h>
#include "CameraAtt.h"
#include <JEnd.h>

		static std::string GetControllerName() { return "camera"; }
		DEF_STRING2FLAGS_FUNC(Camera, Controller);

		Camera(nlohmann::json& json);
		~Camera() { 
			//Destroy();
		}

		void Map(SUUUID so) override;
		void Unmap() override;
#if defined(_EDITOR)
		// void DropJsonMoldAttributes(nlohmann::json& j) override;
#endif

		XMVECTOR forward();
		XMVECTOR up();
		XMVECTOR right();
		XMMATRIX world();
		XMMATRIX view();
		XMMATRIX projection();
		void CopyProjection(CameraID cam);
		std::tuple<unsigned int, unsigned int, bool> Project(XMVECTOR world_pos);
		std::pair<XMVECTOR, XMVECTOR> UnprojectRay(float screenX, float screenY);

		float projectionWidth();
		float projectionRight();
		float projectionBottom();
		float projectionHeight();
		float projectionNearZ();
		float projectionFarZ();
		float projectionfovAngleY();

		void CreateRenderPasses();
		// RenderPassJsonID GetRenderPassTemplateFromInstanceIndex(unsigned int passIndex);
		RenderPassInstanceID CreateRenderPass(RenderPassJsonID pass, unsigned int passIndex);
		// void CreateRenderPassAtIndex(RenderPassJsonID pass, unsigned int passIndex);
		// void DeleteRenderPassAtIndex(unsigned int passIndex);
		// void SwapRenderPassAtIndex(RenderPassJsonID pass, unsigned int passIndex);
		// void RearrangeRenderPassesAfter(unsigned int passIndex);
		// void DestroyRenderPasses();
		// void ResizeReleasePasses();
		// void ResizePasses(unsigned int width, unsigned int height);
		void UpdateProjection();

		// void Initialize() override;
		// virtual void SetInitialConditions();
		void BindToScene() override;
		void Bind(JUUID uuid) override;
		void BindRenderable(RenderableID renderable);
		void BindLight(LightID light);
		void BindLightWithShadowMap(LightID light);
		void UnbindFromScene() override;
		void Unbind(JUUID uuid) override;
		void UnbindRenderable(RenderableID renderable);
		void UnbindLight(LightID light);
		void UnbindLightWithShadowMap(LightID light);

		bool ResolvesToSwapChain();
		bool RenderReady();
		void RenderReady(bool value);
		void Render(wgpu::CommandEncoder& encoder);

		//Bounding Frustum
		void CalculateBoundingFrustum();
		//Adjust
		void LookAt(XMVECTOR target);
		void LookAtBoundingBox(BoundingBox bb, float scale = 1.0f);
		bool IsLookingAt(XMVECTOR targetPos, float epsilonDegrees = 1.0f);

		// void Destroy();

		void CreateUniformsBuffer();
		void WriteUniformsBuffer(unsigned int frame);
		void MoveAlongFwAxis(float dz);
		void MovePerpendicularFwAxis(float dx, float dy);
		void Rotate(float dx, float dy);
		// void UpdateLightPosition();
		// void UpdateLightRotation();
		void MoveForward(float step);
		void MoveBack(float step);
		void MoveLeft(float step);
		void MoveRight(float step);

		//Lighting
		void CreateLightsUniformBuffer();
		void DestroyLightsUniformBuffer();
		UniformBufferID GetLightsUniformBuffer() const { return lightsUb; }
		void WriteLightsUniformBuffer(unsigned int frame);

		//ShadowMaps
		void CreateShadowMapsUniformBuffer();
		void DestroyShadowMapsUniformBuffer();
		UniformBufferID GetShadowMapsUniformBuffer() const { return shadowMapsUb; }
		void WriteShadowMapsUniformBuffer(unsigned int frame);
		bool SceneHasShadowMaps() const { return !lightsWithShadowMaps.empty(); }

		//IBL
		TextureUsageInstanceMap iblTextures;
		bool HasIBL();
		// void CreateIBLTextures();
		// void CreateIBLIrradianceTexture();
		// void CreateIBLPreFilteredEnvironmentTexture();
		// void CreateIBLBRDFLUTTexture();

		// void DestroyIBLTextures();
		// void SetIBLRootDescriptorTables(CComPtr<ID3D12GraphicsCommandList2>& commandList, unsigned int& cbvSlot);
#if defined(_EDITOR)
		// virtual void EditorPreview(size_t flags);
		// virtual void DestroyEditorPreview();
		RenderableID CreateBillboard(CameraID camera) override;
		void UpdateBillboard(RenderableID r) override;
		// virtual void UpdateBillboard(RenderableID renderable);
		BoundingBox GetBoundingBox() override;

		// //Gizmo
		// virtual bool CanInteractWithGizmo(ImGuizmo::OPERATION operation) { return true; }
		void WriteJson(nlohmann::json& j) override;
		void WriteEditorJson(nlohmann::json& j) override;
		void EditorStep() override;
		// static void GatherFiles(nlohmann::json& json, std::set<std::filesystem::path>& filesToCopy, std::set<JUUID>& templates, ThreadSafeStream& logStream);
		// virtual std::map<std::string, ScriptBinding> GetScriptBindingOptions();
#endif

		//State
		// DeleteHook markedForDelete;
		//Render
		bool renderReady = false;
		//render passes instances
		std::vector<RenderPassInstanceID> renderPassesUUID;
		//this camera attributes
		UniformBufferID cameraUb;
		//renderables
		std::set<RenderableID> renderables;
		//lights
		UniformBufferID lightsUb;
		std::vector<LightID> lights;
		//lights shadowmaps
		UniformBufferID shadowMapsUb;
		std::set<LightID> lightsWithShadowMaps;
		//projection
		CameraProjections::Perspective perspectiveProjection;
		CameraProjections::Orthographic orthographicProjection;
		//Bounding Frustum
		BoundingFrustum boundingFrustum;
#if defined(_EDITOR)
		// unsigned int previewRenderPassIndex = 0U;
		// unsigned int previewRenderToTextureIndex = 0U;
#endif
	};

	CONTROLLER_DECL_FULL(Camera);

#include <TrackUUID/JDecl.h>
#include "CameraAtt.h"
#include <JEnd.h>

// 	void CamerasStep(SceneUnitId id);
// 	void DestroyCameras();
// 	void DestroyCameras(SceneUnitId id);
// 	void DeleteCamera(SceneUnitId id, JUUID uuid);
// #if defined(_EDITOR)
// 	void WriteCamerasJson(SceneUnitId id, nlohmann::json& json);
// #endif
};
