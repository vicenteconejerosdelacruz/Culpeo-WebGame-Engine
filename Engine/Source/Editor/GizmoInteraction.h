#pragma once
#include <SceneObject.h>
#include <tiny-gizmo.hpp>
#include <Renderer/VertexFormats.h>

using namespace tinygizmo;

struct GizmoInteraction
{
	enum class GizmoOperation { Translate, Rotate, Scale };

	GizmoInteraction();

	void CreateShadersInstances(SceneUnitId id);
	bool ShadersReady() const;
	void CreateBindGroup(CameraID camera);
	void CreatePipeline();
	void UpdateVertexBuffer();
	void UpdateIndexBuffer();
	void RebuildMeshFromContext();
	void ResetGizmoTransformation();
	void SetGizmoTransformation(const std::set<SceneObjectID>& sceneObjects);
	void SetGizmoState(CameraID camera, float mouseX, float mouseY, bool mouseLeftPressed, bool modifierActive);
	void ApplyGizmoTranslation(const std::set<SceneObjectID>& sceneObjects, rigid_transform gizmoTransform);
	void ApplyGizmoRotation(const std::set<SceneObjectID>& sceneObjects, rigid_transform gizmoTransform);
	void ApplyGizmoScale(const std::set<SceneObjectID>& sceneObjects, rigid_transform gizmoTransform);
	void Update(const std::set<SceneObjectID>& sceneObjects, CameraID camera, float mouseX, float mouseY, bool mouseLeftPressed, bool modifierActive);
	void Render(SceneUnitId id, wgpu::CommandEncoder& encoder);

	//tinygizmo internals
	gizmo_application_state gizmoState;
    gizmo_context gizmoCtx;

	//replace this for a dynamic able VertexBufferID
	size_t vertexBufferCapacity;
	std::vector<VertexPosNormalColor4> vertices;
	wgpu::Buffer vertexBuffer;
	
	//replace this for a dynamic able IndexBufferID
	size_t indexBufferCapacity;
	std::vector<uint32_t> indices;
	wgpu::Buffer indexBuffer;
	
	//bindgroup and pipeline for gizmo rendering
	bool pipelineReady;
	wgpu::BindGroupLayout bindGroupLayout;
	wgpu::BindGroup cameraBindGroup;
	wgpu::RenderPipeline pipeline;
	
	//operations & gizmos
	bool applyOp;
	GizmoOperation gizmoOperation;
	std::map<SceneObjectID, XMVECTOR> soRotation;
	std::map<SceneObjectID, XMVECTOR> soScale;
	std::map<SceneObjectID, XMVECTOR> so2bb;
	std::map<SceneObjectID, XMVECTOR> bb2gizmo;
	XMVECTOR gizmoPosition;
	XMVECTOR gizmoRotationQ;
	XMVECTOR gizmoScale;

	//mouse interaction
	bool overGizmo;
};