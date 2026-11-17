#include "Light.h"
#include "ShadowMap.h"
#include <Scene.h>
#include <SceneObject.h>
// #include <DeviceUtils/RenderPass/RenderToTexturePass.h>
#include <RenderPass/RenderPass.h>
#include <Renderer.h>
#include <Camera/Camera.h>
#include <Renderable/Renderable.h>
#if defined(_EDITOR)
#include <Editor.h>
#endif

extern std::unique_ptr<JRenderer> renderer;

using namespace DeviceUtils;
using namespace Templates;
namespace Scene
{
	// std::map<SceneUnitId, std::set<unsigned int>> usedShadowMapSlots;
	std::map<SceneUnitId, ShadowAtlasPacker> shadowAtlasPacker;
	std::map<SceneUnitId, std::vector<LightID>> shadowAtlasSortedLights;
	std::map<SceneUnitId, RenderPassInstanceID> shadowAtlasRenderPass;
	std::map<SceneUnitId, TextureInstanceID> shadowAtlasTexture;
	// std::map<SceneUnitId, UniformBufferID> shadowAtlasUniformBuffers;
	//std::map<SceneUnitId, RenderToTexturePassID> shadowAtlasRenderPass;

	bool ShadowAtlasPacker::Pack(std::vector<LightID>& requests)
	{
		root.Reset(0, 0, atlasSize, atlasSize);

		for (auto& req : requests) {
			// Limpiar rectángulos anteriores de esta luz para evitar duplicados por frame
			req->shadowMapAtlasRects.clear(); 

			unsigned int numRects = 1U;
			if(req->lightType() == LT_Point) numRects = 6U;
			if(req->lightType() == LT_Directional) numRects = ARRAYSIZE(cascadePartitionsZeroToOne) - 1U;
			
			// Almacenar temporalmente los nodos para asegurarnos de que la luz entera quepa
			std::vector<ShadowNode*> allocatedNodes;
			bool lightFit = true;

			for (unsigned int i = 0; i < numRects; i++) {
				ShadowNode* node = root.Insert(req->shadowMapSize(), req->shadowMapSize());
				if (!node) {
					lightFit = false;
					break; // No hay espacio suficiente para todas las caras de esta luz
				}
				allocatedNodes.push_back(node);
			}

			if (!lightFit) {
				std::cerr << "[ShadowAtlas] Error: El atlas se ha quedado sin espacio para la luz: " << req->sceneObject->name() << std::endl;
				// Nota: Idealmente tu estructura de nodos debería permitir "deshacer" o hacer rollback 
				// de los nodos insertados parcialmente para que no queden huecos basura en el árbol.
				return false;
			}

			// Si todas las caras cupieron con éxito, las guardamos formalmente en la luz
			for (auto* node : allocatedNodes) {
				req->shadowMapAtlasRects.push_back({ node->x, node->y, node->width, node->height });
			}
		}
		return true;
	}

	void CreateLightsShadowMaps(SceneUnitId id)
	{
		auto lsm = GetShadowMapLights(id);

		if(!shadowAtlasSortedLights.contains(id))
		{
			shadowAtlasSortedLights.insert_or_assign(id, std::vector<LightID>());
		}

		std::vector<LightID>& sortedDesc = shadowAtlasSortedLights.at(id);
		sortedDesc.clear();
		std::transform(lsm.begin(),lsm.end(), std::back_inserter(sortedDesc), [](auto a){ return a;});
		std::sort(sortedDesc.begin(), sortedDesc.end(), [](auto l1,auto l2) { return l1->shadowMapSize() > l2->shadowMapSize(); });

		if(!shadowAtlasPacker.contains(id))
		{
			shadowAtlasPacker.insert_or_assign(id, ShadowAtlasPacker(shadowMapAtlasSize));
		}
		shadowAtlasPacker.at(id).Pack(sortedDesc);
		
		if(!shadowAtlasRenderPass.contains(id))
		{
			shadowAtlasRenderPass.insert_or_assign(id, CreateRenderPassInstance(id, CameraID(), GetRenderPassUUIDByName("ShadowMap"), 0, shadowMapAtlasSize, shadowMapAtlasSize));
		}

		if(!shadowAtlasTexture.contains(id))
		{
			JUUID atlasTexture = getUUID();
			GetSceneUnit(id)->PushToPreRender([id, atlasTexture]{
				RenderToTexturePassID rtt = shadowAtlasRenderPass.at(id)->renderToTexturePass;
				CreateTextureInstance(atlasTexture, [&] {
					return std::make_unique<TextureInstance>(rtt->depthTexture, rtt->depthTextureView);
				});
			});
			shadowAtlasTexture.insert_or_assign(id, atlasTexture);
		}

		// if(!shadowAtlasUniformBuffers.contains(id))
		// {
		// 	shadowAtlasUniformBuffers.insert_or_assign(id, CreateUniformBuffer(id, sizeof(ShadowMapAttributes)*MaxLights, true, true, "shadowMapUb"));
		// }

		for(auto l:sortedDesc)
		{
			l->CreateShadowMap();
		}
	}

	RenderPassInstanceID GetShadowMapAtlasRenderPass(SceneUnitId id)
	{
		return shadowAtlasRenderPass.contains(id) ? shadowAtlasRenderPass.at(id) : RenderPassInstanceID();
	}

	TextureInstanceID GetShadowMapAtlasTexture(SceneUnitId id)
	{
		return shadowAtlasTexture.contains(id) ? shadowAtlasTexture.at(id) : TextureInstanceID();
	}

	// UniformBufferID GetShadowMapAtlasUniformBuffer(SceneUnitId id)
	// {
	// 	return shadowAtlasUniformBuffers.contains(id) ? shadowAtlasUniformBuffers.at(id) : UniformBufferID();
	// }

	void WriteAtlasUniformBuffer(SceneUnitId id, unsigned int frame)
	{
		//write the properties of the cameras which are used for rendering the shadow maps
		auto& lights = shadowAtlasSortedLights.at(id);
		for (LightID light : lights)
		{
			for (CameraID cam : light->shadowMapCameras)
			{
				cam->WriteUniformsBuffer(frame);
			}
		}

		/*
		UniformBufferID shadowMapsUb = GetShadowMapAtlasUniformBuffer(id);
		size_t offset = shadowMapsUb->alignedBufferSize * frame;
		ShadowMapAttributes* atts = (ShadowMapAttributes*)(shadowMapsUb->mappedBuffer.data() + offset);

		for (LightID light : lights)
		{
			// if (!lightsWithShadowMaps.contains(light))
				// continue;

			light->WriteUniformBufferShadowMapAttributes(*atts);
			atts++;
		}
		shadowMapsUb->sync(frame);
		*/
	}

	/*
	void DumpDescriptorHandles(SceneUnitId unit)
	{
		OutputDebugStringA(std::string(std::string(__FUNCTION__) + ":" + std::to_string(unit) + "\n").c_str());
		for (UINT i = 0; i < MaxLights; i++)
		{
			OutputDebugStringA(std::string(std::string("cpu") + ":" + std::to_string(shadowMapSrvCpuDescriptorHandle[unit][i].ptr) +
				std::string(", gpu") + ":" + std::to_string(shadowMapSrvGpuDescriptorHandle[unit][i].ptr) + "\n").c_str());
		}
	}
	*/

	void Light::BindRenderablesToShadowMapCamera()
	{
		auto lvCams = cameras();
		std::set<CameraID> lCams;
		std::transform(lvCams.begin(), lvCams.end(), std::inserter(lCams, lCams.begin()), [&](auto uuid){
			return SceneObjectID(unit, uuid)->ControllerUUID<Camera>();
		});

		for (RenderableID r : GetShadowCasts(unit))
		{
			auto rvCams = r->cameras();
			std::set<CameraID> rCams;
			std::transform(rvCams.begin(), rvCams.end(), std::inserter(rCams, rCams.begin()), [&](auto uuid){
				return SceneObjectID(unit, uuid)->ControllerUUID<Camera>();
			});

			if(!std::any_of(rCams.begin(), rCams.end(), [&lCams](auto uuid) { return lCams.contains(uuid); }))
				continue;

			for (auto& cam : shadowMapCameras)
			{
				Scene::BindToScene(unit, cam(), r());
				// cam->Bind(r());
			}

			//auto rvCams = r->cameras();
			//auto lvCams = cameras();

			/*
			
			std::set<CameraID> rCams;
			std::transform(rvCams.begin(), rvCams.end(), std::inserter(rCams, rCams.begin()), [&](JUUID c) { return c; });
			std::set<CameraID> lCams;
			std::transform(lvCams.begin(), lvCams.end(), std::inserter(lCams, lCams.begin()), [&](JUUID c) { return c; });
			bool mkbind = std::any_of(rCams.begin(), rCams.end(), [&lCams](auto uuid)
				{
					return lCams.contains(uuid);
				}
			);
			if (!mkbind)
				continue;

			std::cout << __FUNCTION__ << " shadowMapCameras.size()==" << shadowMapCameras.size() << std::endl;

			for (auto& cuuid : shadowMapCameras)
			{
				Scene::BindToScene(unit, cuuid(), r());
			}
			*/
		}
	}

	/*
	void Light::UnbindRenderablesFromShadowMapCameras()
	{
		for (auto& r : GetShadowCasts(unit))
		{
			for (auto& cuuid : shadowMapCameras)
			{
				Scene::UnbindFromScene(unit, cuuid.uuid(), r);
			}
		}
	}
	*/

	/*
	void Light::UnbindRenderableFromShadowMapCamera(RenderableID r)
	{
		for (auto& cam : shadowMapCameras)
		{
			cam->UnbindRenderable(r);
			Scene::UnbindFromScene(unit, cam.uuid(), r.uuid());
		}
	}
	*/

	/*
	void Light::LoadShadowMap()
	{
		InsertLightIntoShadowMapLights(unit, uuid());

#if defined(_EDITOR)
		EditorPreview(1 << Light::Update_hasShadowMaps);
#endif

		std::set<Light::Light_UpdateFlags> smAttributes =
		{
			Light::Update_coneAngle, Light::Update_shadowMapWidth, Light::Update_shadowMapHeight,
			Light::Update_viewWidth, Light::Update_viewHeight, Light::Update_nearZ, Light::Update_farZ,
			Light::Update_position, Light::Update_rotation, Light::Update_dirDist
		};
		for (auto f : smAttributes)
		{
			dirty(1ULL << f);
		}
	}
	*/

	void Light::CreateShadowMap()
	{
		switch (lightType())
		{
		case LT_Directional:
		{
			CreateDirectionalLightShadowMap();
		}
		break;
		case LT_Spot:
		{
			CreateSpotLightShadowMap();
		}
		break;
		case LT_Point:
		{
			CreatePointLightShadowMap();
		}
		break;
		default:
		{
			assert(lightType() != LT_Directional || lightType() != LT_Spot || lightType() != LT_Point);
		}
		break;
		}
	}

	nlohmann::json Light::CreateDirectionalShadowMapCameraJson(unsigned camIndex)
	{
		std::string lname = sceneObject->name();
		XMFLOAT3 pos = sceneObject->position();
		XMFLOAT3 rot = sceneObject->rotation();
		JUUID luuid = sceneObject.uuid();
		nlohmann::json j = {
			{ "uuid", luuid + "-cam-" + std::to_string(camIndex)},
			{ "name", lname + ".cam." + std::to_string(camIndex)},
			{ "position", { pos.x, pos.y, pos.z }},
			{ "rotation", { rot.x, rot.y, rot.z }},
			{ "hidden", true },
			{ "controllers",
				{
					{ "camera",
						{
							{ "fitWindow", false },
							{ "projectionType", ProjectionsTypesToString.at(PROJ_Orthographic) },
							{ "orthographic", {
								{ "nearZ", nearZ() },
								{ "farZ", farZ() },
								{ "viewLeft", viewWidth() },
								{ "viewRight", viewRight() },
								{ "viewBottom", viewBottom() },
								{ "viewTop", viewHeight() },
							}},
							{ "shadowMapLight", uuid()},
						}
					}
				}
			}
		};
		return j;
	}

	nlohmann::json Light::CreateSpotShadowMapCameraJson()
	{
		float spotDim = 2.0f * sinf(XMConvertToRadians(coneAngle())) * farZ();

		std::string lname = sceneObject->name();
		XMFLOAT3 pos = sceneObject->position();
		XMFLOAT3 rot = sceneObject->rotation();
		JUUID luuid = sceneObject.uuid();

		nlohmann::json j = {
			{ "uuid", luuid + "-cam"},
			{ "name", lname + ".cam"},
			{ "position", { pos.x, pos.y, pos.z }},
			{ "rotation", { rot.x, rot.y, rot.z }},
			{ "hidden", true },
			{ "controllers",
				{
					{ "camera",
						{
							{ "fitWindow", false },
							{ "projectionType", ProjectionsTypesToString.at(PROJ_Perspective) },
							{ "perspective", {
								{ "nearZ", nearZ() },
								{ "farZ", farZ() },
								{ "fovAngleY", coneAngle() * 2.0f },
								{ "width", spotDim },
								{ "height", spotDim }
							}},
							{ "shadowMapLight", uuid()},
						}
					}
				}
			}
		};

		return j;
	}

	nlohmann::json Light::CreatePointShadowMapCameraJson(unsigned camIndex)
	{
		float fDim = static_cast<float>(shadowMapSize());

		std::string lname = sceneObject->name();
		XMFLOAT3 pos = sceneObject->position();
		XMFLOAT3 rot = sceneObject->rotation();
		JUUID luuid = sceneObject.uuid();

		nlohmann::json j = {
			{ "uuid", luuid + "-cam-" + std::to_string(camIndex)},
			{ "name", lname + ".cam." + std::to_string(camIndex)},
			{ "position", { pos.x, pos.y, pos.z }},
			{ "rotation", { rot.x, rot.y, rot.z }},
			{ "hidden", true },
			{ "controllers",
				{
					{ "camera",
						{
							{ "fitWindow", false },
							{ "projectionType", ProjectionsTypesToString.at(PROJ_Perspective) },
							{ "perspective", {
								{ "nearZ", nearZ() },
								{ "farZ", farZ() },
								{ "fovAngleY", 90.0f },
								{ "width", fDim },
								{ "height", fDim }
							}},
							{ "shadowMapLight", uuid()},
						}
					}
				}
			}
		};

		return j;
	}

	void Light::CreateDirectionalLightShadowMap()
	{
		for (unsigned int i = 0; i < (ARRAYSIZE(cascadePartitionsZeroToOne) - 1ULL); i++)
		{
			nlohmann::json parameters = CreateDirectionalShadowMapCameraJson(i);
			JUUID uuid = parameters.at("uuid");

			CreateSceneObject(unit, parameters);

			MapControllers(unit);
		
			CameraID cam(SceneObjectID(unit, uuid));
			cam->renderPassesUUID.push_back(CloneRenderPassInstance(shadowAtlasRenderPass.at(unit)));
			cam->renderPassesUUID.back()->camera = cam;
			cam->BindToScene();

			shadowMapCameras.push_back(cam);
		}
		UpdateShadowMapCameraProperties();
	}

	void Light::CreateSpotLightShadowMap()
	{
		nlohmann::json parameters = CreateSpotShadowMapCameraJson();
		JUUID uuid = parameters.at("uuid");

		CreateSceneObject(unit, parameters);

		MapControllers(unit);
	
		CameraID cam(SceneObjectID(unit, uuid));
		cam->renderPassesUUID.push_back(CloneRenderPassInstance(shadowAtlasRenderPass.at(unit)));
		cam->renderPassesUUID.back()->camera = cam;
		cam->BindToScene();

		shadowMapCameras.push_back(cam);
		
		UpdateShadowMapCameraProperties();
	}

	void Light::CreatePointLightShadowMap()
	{
		for (unsigned int i = 0U; i < 6U; i++)
		{
			nlohmann::json parameters = CreatePointShadowMapCameraJson(i);
			JUUID uuid = parameters.at("uuid");

			CreateSceneObject(unit, parameters);
			MapControllers(unit);
		
			CameraID cam(SceneObjectID(unit, uuid));
			cam->renderPassesUUID.push_back(CloneRenderPassInstance(shadowAtlasRenderPass.at(unit)));
			cam->renderPassesUUID.back()->camera = cam;
			cam->BindToScene();

			shadowMapCameras.push_back(cam);
		}
		UpdateShadowMapCameraProperties();
	}

	/*
	void Light::UnloadShadowMap()
	{
		EraseLightFromShadowMapLights(unit, uuid());
		DestroyShadowMap();
		UnbindRenderablesFromShadowMapCameras();
		auto cams = cameras();
		for (auto& uuid : cams)
		{
			CameraID cam = MAKESUUUID(unit, uuid);
			cam->UnbindLightWithShadowMap(SUuuid());
		}
#if defined(_EDITOR)
		DestroyEditorPreview();
#endif
	}
	*/

	/*
	void Light::DestroyShadowMap()
	{
		DestroyShadowMapCameras();

		unsigned int numShadowMaps = static_cast<unsigned int>(usedShadowMapSlots[unit].size());
		FreeShadowMapSlot(unit, shadowMapIndex);

		//this is tricky hence worth of explaining, if there are more than one shadowmap we need to shift left the CPU/GPU handles representing the textures adresses
		if (numShadowMaps > 1)
		{
			//get how many lights are needed to shift left
			unsigned int numHandlesToShift = numShadowMaps - shadowMapIndex - 1;
			unsigned int shiftFrom = shadowMapIndex + 1;
			unsigned int shiftTo = shadowMapIndex;

			if (numHandlesToShift > 0)
			{
				//reasign the index of each light which shadow map index is greather than the this light shadow map index to a one less index value
				std::set<LightID> lightsToShift;
				for (JUUID c : cameras())
				{
					CameraID cam = MAKESUUUID(unit, c);
					for (LightID light : cam->lightsWithShadowMaps)
					{
						if (!LightSceneObjectExist(light) || light->shadowMapIndex <= shadowMapIndex || light->shadowMapIndex == 0 || light->shadowMapIndex == 0xFFFFFFFF) continue;
						lightsToShift.insert(light);
					}
				}
				for (LightID light : lightsToShift)
				{
					light->shadowMapIndex--;
					light->CreateShadowMapShaderResourceView();
				}

				AllocShadowMapSlot(unit, shadowMapIndex);
				FreeShadowMapSlot(unit, numShadowMaps - 1);
			}
		}

		//destroy the render pass
		DeleteRenderToTexturePass(shadowMapRenderPass());
		//and make the shadowmap index FFF...
		shadowMapIndex = 0xFFFFFFFF;
	}
	*/

	/*
	void Light::DestroyShadowMapCameras()
	{
		for (auto cam : shadowMapCameras)
		{
			cam->DestroyRenderPasses();
			DestroyConstantsBuffer(cam->cameraCb);
			DeleteCameraSceneObject(cam);
		}
		shadowMapCameras.clear();
	}
	*/

	void Light::UpdateShadowMapCameraProperties()
	{
		if (shadowMapCameras.empty()) return;

		switch (lightType())
		{
		case LT_Directional:
		{
			UpdateDirectionalShadowMapCameraProperties();
		}
		break;
		case LT_Spot:
		{
			UpdateSpotShadowMapCameraProperties();
		}
		break;
		case LT_Point:
		{
			UpdatePointShadowMapCameraProperties();
		}
		break;
		default:
		{
			assert(lightType() != LT_Directional || lightType() != LT_Spot || lightType() != LT_Point);
		}
		break;
		}
	}

	void Light::UpdateDirectionalShadowMapCameraProperties()
	{
		float fDim = static_cast<float>(shadowMapSize());
		// long lDim = static_cast<long>(shadowMapWidth());

		// shadowMapScissorRect.clear();
		shadowMapViewport.clear();
		for (unsigned int i = 0U; i < (ARRAYSIZE(cascadePartitionsZeroToOne) - 1ULL); i++)
		{
			// shadowMapScissorRect.push_back({ 0, static_cast<long>(i) * lDim, lDim, static_cast<long>(i + 1U) * lDim });
			//shadowMapViewport.push_back({ 0.0f, static_cast<float>(i) * fDim, fDim, fDim, 0.0f, 1.0f });
			//shadowMapViewport.push_back({ 0.0f, 0.0f, fDim, fDim, 0.0f, 1.0f });
			JRect& rect = shadowMapAtlasRects.at(i);
			shadowMapViewport.push_back({
				static_cast<float>(rect.left),
				static_cast<float>(rect.top),
				static_cast<float>(rect.right),
				static_cast<float>(rect.bottom),
				0.0f, 1.0f
			});
		}
	}

	BoundingFrustum GetCascadeViewCameraBoundingFrustum(CameraID cam, unsigned int cascadeId, std::vector<std::tuple<float, float>>& shadowMapNearFarPlanes)
	{
		XMMATRIX camWorld = cam->world();
		float nearFarRange = cam->projectionFarZ() - cam->projectionNearZ();

		float nearPlane = cam->projectionNearZ();
		if (cascadeId > 0)
			nearPlane += (nearFarRange * cascadePartitionsZeroToOne[cascadeId - 1]);
		float farPlane = cam->projectionFarZ() * cascadePartitionsZeroToOne[cascadeId];

		Perspective cascadePerspectiveProjection = cam->perspectiveProjection;
		cascadePerspectiveProjection.nearZ = nearPlane;
		cascadePerspectiveProjection.farZ = farPlane;
		cascadePerspectiveProjection.updateProjectionMatrix();
	
		BoundingFrustum boundingFrustum;
		BoundingFrustum(cascadePerspectiveProjection.projectionMatrix).Transform(boundingFrustum, camWorld);

		//store the near and far plane in the vector
		shadowMapNearFarPlanes.push_back(std::make_tuple(nearPlane, farPlane));

		//the boundingFrustum is in world space
		return boundingFrustum;
	}

	void Light::CreateDirectionalCascadeShadowMapViewProjectionMatrices()
	{
		using namespace Scene::CameraProjections;

		shadowMapNearFarPlanes.clear();

		SceneObjectID viewObj = SceneObjectID(unit,*cameras().begin());
		CameraID viewCamera = CameraID(viewObj);
#if defined(_EDITOR)
		if (!Editor::IsPlaying(unit) && !SceneIsIsolated(unit))
		{
			viewObj = Editor::GetSceneUnitEditorCamera(unit);
			viewCamera = CameraID(viewObj);
		}
#endif

		for (unsigned int i = 0U; i < (ARRAYSIZE(cascadePartitionsZeroToOne) - 1ULL); i++)
		{
			CameraID lightCamera(shadowMapCameras.at(i));
			XMMATRIX lightViewMatrix = lightCamera->view();

			BoundingFrustum worldSpaceBoundingFrustum = GetCascadeViewCameraBoundingFrustum(viewCamera, i, shadowMapNearFarPlanes);
			BoundingFrustum lightViewSpaceBoundingFrustum;
			worldSpaceBoundingFrustum.Transform(lightViewSpaceBoundingFrustum, lightViewMatrix);

			XMFLOAT3 cornersLightViewSpace[8];
			lightViewSpaceBoundingFrustum.GetCorners(cornersLightViewSpace);

			BoundingBox lightSpaceCascadeAABB;
			BoundingBox::CreateFromPoints(lightSpaceCascadeAABB, ARRAYSIZE(cornersLightViewSpace), cornersLightViewSpace, sizeof(cornersLightViewSpace[0]));

			CameraID cascadeLightCamera = shadowMapCameras.at(i);
			auto& csmProj = cascadeLightCamera->orthographicProjection;

			csmProj.viewLeft = lightSpaceCascadeAABB.Center.x - lightSpaceCascadeAABB.Extents.x;
			csmProj.viewRight = lightSpaceCascadeAABB.Center.x + lightSpaceCascadeAABB.Extents.x;
			csmProj.viewBottom = lightSpaceCascadeAABB.Center.y - lightSpaceCascadeAABB.Extents.y;
			csmProj.viewTop = lightSpaceCascadeAABB.Center.y + lightSpaceCascadeAABB.Extents.y;
			csmProj.nearZ = lightSpaceCascadeAABB.Center.z - lightSpaceCascadeAABB.Extents.z;
			csmProj.farZ = lightSpaceCascadeAABB.Center.z + lightSpaceCascadeAABB.Extents.z;
			csmProj.updateProjectionMatrix();
		}
	}

	void Light::UpdateSpotShadowMapCameraProperties()
	{
		float spotDim = 2.0f * sinf(XMConvertToRadians(coneAngle())) * farZ();
		// shadowMapScissorRect.push_back({ 0, 0, static_cast<long>(shadowMapWidth()), static_cast<long>(shadowMapHeight()) });
		shadowMapViewport.push_back({ 0.0f , 0.0f, static_cast<float>(shadowMapSize()), static_cast<float>(shadowMapSize()), 0.0f, 1.0f });
		shadowMapTexelInvSize = { 1.0f / static_cast<float>(shadowMapSize()), 1.0f / static_cast<float>(shadowMapSize()) };
		auto& cam = shadowMapCameras.at(0);
		cam->perspectiveProjection.fovAngleY = coneAngle() * 2.0f;
		cam->perspectiveProjection.updateProjectionMatrix(spotDim, spotDim);
	}

	void Light::UpdatePointShadowMapCameraProperties()
	{
		float fDim = static_cast<float>(shadowMapSize());
		// long lDim = static_cast<long>(shadowMapWidth());

		// shadowMapScissorRect.clear();
		shadowMapViewport.clear();
		for (unsigned int i = 0U; i < 6U; i++)
		{
			// shadowMapScissorRect.push_back({ 0, static_cast<long>(i) * lDim, lDim, static_cast<long>(i + 1U) * lDim });
			shadowMapViewport.push_back({ 0.0f, static_cast<float>(i) * fDim, fDim, fDim, 0.0f, 1.0f });
		}

		for (unsigned int i = 0U; i < 6U; i++)
		{
			auto& cam = shadowMapCameras.at(i);
			cam->perspectiveProjection.updateProjectionMatrix(fDim, fDim);
		}
	}

	void Light::UpdateShadowMapCameraTransformation()
	{
		if (shadowMapCameras.empty()) return;

		switch (lightType())
		{
		case LT_Directional:
		{
			UpdateDirectionalShadowMapCameraTransformation();
		}
		break;
		case LT_Spot:
		{
			UpdateSpotShadowMapCameraTransformation();
		}
		break;
		case LT_Point:
		{
			UpdatePointShadowMapCameraTransformation();
		}
		break;
		default:
		{
			assert(lightType() != LT_Directional || lightType() != LT_Spot || lightType() != LT_Point);
		}
		break;
		}
	}

	void Light::UpdateDirectionalShadowMapCameraTransformation()
	{
		XMVECTOR rot = sceneObject->rotationQ();
		std::for_each(shadowMapCameras.begin(), shadowMapCameras.end(), [&rot](CameraID cam)
			{
				cam->sceneObject->rotationQ(rot);
			}
		);
	}

	void Light::UpdateSpotShadowMapCameraTransformation()
	{
		auto& cam = shadowMapCameras.at(0);
		cam->sceneObject->rotationQ(sceneObject->rotationQ());
		cam->sceneObject->position(sceneObject->position());
	}

	void Light::UpdatePointShadowMapCameraTransformation()
	{
		XMFLOAT3 pos = sceneObject->position();
		std::for_each(shadowMapCameras.begin(), shadowMapCameras.end(), [&pos](CameraID cam)
			{
				cam->sceneObject->position(pos);
			}
		);
	}
#if defined(_EDITOR)
	/*
	void Light::CreateShadowMapMinMaxChain()
	{
		//auto& scene = GetSceneUnit(unit);
		//bool doSubmit = false;
		//if (!scene->LoadingCommandListIsOpen())
		//{
		//	scene->ResetLoadingCommandList();
		//	scene->SetLoading(true);
		//	scene->SetCanSubmitLoading(false);
		//	doSubmit = true;
		//}

		//pick the gpu handles for the final shadowmap and copies for the min/max chain initial calculation
		CD3DX12_GPU_DESCRIPTOR_HANDLE shadowMapChainGpuHandle = GetShadowMapGpuDescriptorHandle(unit, shadowMapIndex);
		CD3DX12_GPU_DESCRIPTOR_HANDLE shadowMapChainGpuHandle1 = shadowMapChainGpuHandle;
		CD3DX12_GPU_DESCRIPTOR_HANDLE shadowMapChainGpuHandle2 = shadowMapChainGpuHandle;

		float texWidth = static_cast<float>(shadowMapWidth());
		float texHeight;
		switch (lightType())
		{
		case LT_Directional:
		{
			texHeight = static_cast<float>(shadowMapWidth()) * 3.0f;
		}
		case LT_Spot:
		{
			texHeight = static_cast<float>(shadowMapHeight());
		}
		case LT_Point:
		{
			texHeight = static_cast<float>(shadowMapWidth()) * 6.0f;
		}
		break;
		}

		//calculate the width/height of the texture and the TexelInvSize of the shadow map texture for the current pass
		unsigned int width = static_cast<unsigned int>(texWidth) >> 1;
		unsigned int height = static_cast<unsigned int>(texHeight) >> 1;

		unsigned int renderPassIndex = 0;
		unsigned int chainIndex = 0;
		do
		{
			shadowMapMinMaxChainRenderPass.push_back(
				CreateRenderPassInstance(shadowMapCameras.at(0), GetRenderPassUUIDByName("ShadowMapMinMaxChainPass"), renderPassIndex, std::max(2U, width), std::max(2U, height))
			);
			auto& rpInstance = shadowMapMinMaxChainRenderPass.back();
			MinMaxChainPass* chainPass = static_cast<MinMaxChainPass*>(rpInstance->overridePass.get());
			chainPass->shadowMapChainGpuHandle1 = shadowMapChainGpuHandle1;
			chainPass->shadowMapChainGpuHandle2 = shadowMapChainGpuHandle2;

			auto& rtt0 = chainPass->renderPassInstance->renderToTexturePass->renderToTexture.at(0);
			auto& rtt1 = chainPass->renderPassInstance->renderToTexturePass->renderToTexture.at(1);

			rtt0->renderToTexture->SetName(nostd::StringToWString(std::string(name() + "->smC[" + std::to_string(chainIndex) + "][0]")).c_str());
			rtt1->renderToTexture->SetName(nostd::StringToWString(std::string(name() + "->smC[" + std::to_string(chainIndex) + "][1]")).c_str());

			shadowMapChainGpuHandle1 = rtt0->gpuTextureHandle;
			shadowMapChainGpuHandle2 = rtt1->gpuTextureHandle;

			//OutputDebugStringA(std::string(std::to_string(chainIndex) + "(" + std::to_string(width) + "," + std::to_string(height) + ")" + "\n").c_str());

			//calculate the next width and height
			width = std::max(1U, width >> 1);
			height = std::max(1U, height >> 1);
			chainIndex++;
		} while (width != 1U || height != 1U);

		unsigned int texUWidth = 512U;
		unsigned int texUHeight = 512U * ((lightType() == LT_Point) ? 6U : 1U);
		shadowMapMinMaxChainResultRenderPass = CreateRenderPassInstance(
			shadowMapCameras.at(0), GetRenderPassUUIDByName("ShadowMapMinMaxChainResultPass"), 0, texUWidth, texUHeight);

		MinMaxChainResultPass* resultPass = static_cast<MinMaxChainResultPass*>(shadowMapMinMaxChainResultRenderPass->overridePass.get());

		RenderPassInstanceID last = shadowMapMinMaxChainRenderPass.back();
		resultPass->depthGpuHandle = shadowMapChainGpuHandle;
		resultPass->shadowMapChainGpuHandle1 = last->renderToTexturePass->renderToTexture.at(0)->gpuTextureHandle;
		resultPass->shadowMapChainGpuHandle2 = last->renderToTexturePass->renderToTexture.at(1)->gpuTextureHandle;
		resultPass->CreateFSQuad((lightType() != LT_Spot) ? "DepthMinMaxToRGBA" : "DepthMinMaxToRGBASpot");

		//if (doSubmit)
		//{
		//	scene->SetCanSubmitLoading(true);
		//}
	}
	*/

	/*
	void Light::DestroyShadowMapMinMaxChain()
	{
		DestroyRenderPassInstance(shadowMapMinMaxChainResultRenderPass());
		shadowMapMinMaxChainResultRenderPass.clear();
		for (auto& rp : shadowMapMinMaxChainRenderPass)
		{
			DestroyRenderPassInstance(rp());
		}
		shadowMapMinMaxChainRenderPass.clear();
	}
	*/

	/*
	void Light::RenderShadowMapMinMaxChain()
	{
		for (auto& rpi : shadowMapMinMaxChainRenderPass)
		{
			rpi->Pass(unit);
		}
		shadowMapMinMaxChainResultRenderPass->Pass(unit);
	}
	*/

	/*std::function<bool(JObject*)> Light::GetAssetsConditioner()
	{
		return [this](JObject* j)
			{
				SceneObject* so = static_cast<SceneObject*>(j);
				switch (so->JType())
				{
				case SO_Lights:
				{
					std::set<std::tuple<LightType, LightType>> compatibility = {
						std::make_tuple(LightType::LT_Spot,LightType::LT_Point),
						std::make_tuple(LightType::LT_Point,LightType::LT_Spot)
					};
					Light* l = static_cast<Light*>(so);
					return compatibility.contains(std::make_tuple(l->lightType(), lightType()));
				}
				break;
				}
				return true;
			};
	}*/
#endif

	void Light::WriteUniformBufferShadowMapAttributes(ShadowMapAttributes& atts, unsigned int &index)
	{

		switch (lightType()) {
		case LT_Directional:
		{
			//for directional lights this depends on the number of cascades. but we are fixing the number on 3 so
			//atts0 [cam0:viewProjection]
			//atts1 [cam1:viewProjection]
			//atts2 [cam2:viewProjection]
			//atts3 [[cam0.farPlane, cam1.farPlane, cam2.farPlane, 0.0f],...]
			//atts7 [[zBias(), shadowMapTexelInvSize.x, shadowMapTexelInvSize.y, 0.0f],...]
			XMMATRIX* attsN = &atts.atts0[index];
			XMVECTOR* atlasRect = &atts.atts7[index].r[1];
			int i = 0;
			for (auto& cam : shadowMapCameras) {
				XMMATRIX view = cam->view();
				XMMATRIX projection = cam->projection();
				*attsN = XMMatrixMultiply(view, projection);
				auto& smaRect = shadowMapAtlasRects.at(i);

				atts.atts3[index].r[0].vector4_f32[i] = shadowMapNearFarPlanes.size() > i ? std::get<1>(shadowMapNearFarPlanes.at(i)) : 0.0f;
				*atlasRect = {
					static_cast<float>(smaRect.left)/static_cast<float>(shadowMapAtlasSize),
					static_cast<float>(smaRect.top)/static_cast<float>(shadowMapAtlasSize),
					static_cast<float>(smaRect.right)/static_cast<float>(shadowMapAtlasSize),
					static_cast<float>(smaRect.bottom)/static_cast<float>(shadowMapAtlasSize)
				};

				attsN++;
				i++;
				atlasRect++;
			}
			atts.atts7[index].r[0] = { zBias(), shadowMapTexelInvSize.x, shadowMapTexelInvSize.y, 0.0f }; //ZBias, TexelInvSize
			index++;
		}
		break;
		case LT_Spot:
		{
			auto& cam = shadowMapCameras[0];
			XMMATRIX view = cam->view();
			XMMATRIX projection = cam->perspectiveProjection.projectionMatrix;
			atts.atts0[index] = XMMatrixMultiply(view, projection);
			atts.atts7[index].r[0] = { zBias(), shadowMapTexelInvSize.x, shadowMapTexelInvSize.y, 0.0f }; //ZBias, TexelInvSize
			auto& smaRect = shadowMapAtlasRects.at(0);
			atts.atts7[index].r[1] = {
				static_cast<float>(smaRect.left)/static_cast<float>(shadowMapAtlasSize),
				static_cast<float>(smaRect.top)/static_cast<float>(shadowMapAtlasSize),
				static_cast<float>(smaRect.right)/static_cast<float>(shadowMapAtlasSize),
				static_cast<float>(smaRect.bottom)/static_cast<float>(shadowMapAtlasSize)
			};
			index++;
		}
		break;
		case LT_Point:
		{
			XMVECTOR* atlasRect = &atts.atts7[index].r[1];
			XMMATRIX* attsN = &atts.atts0[index];
			for (UINT i = 0U; i < 6U; i++) {
				auto& smaRect = shadowMapAtlasRects.at(i);
				auto& cam = shadowMapCameras[i];
				XMMATRIX view = cam->view();
				XMMATRIX projection = cam->perspectiveProjection.projectionMatrix;
				*attsN = XMMatrixMultiply(view, projection);

				*atlasRect = {
					static_cast<float>(smaRect.left)/static_cast<float>(shadowMapAtlasSize),
					static_cast<float>(smaRect.top)/static_cast<float>(shadowMapAtlasSize),
					static_cast<float>(smaRect.right)/static_cast<float>(shadowMapAtlasSize),
					static_cast<float>(smaRect.bottom)/static_cast<float>(shadowMapAtlasSize)
				};

				attsN++;
				atlasRect++;
			}
			atts.atts7[index].r[0] = { zBias(), 3.0f, 0.0f, 0.0f }; //ZBias, PartialDerivativeScale
			index++;
		}
		break;
		default:
		{
			assert(lightType() != LT_Directional || lightType() != LT_Spot || lightType() != LT_Point);
		}
		break;
		}

		/*
		memset(&atts, 0, sizeof(atts));

		switch (lightType()) {
		case LT_Directional:
		{
			XMMATRIX* attsN = &atts.atts0;
			int i = 0;
			for (auto& cam : shadowMapCameras) {
				XMMATRIX view = cam->view();
				XMMATRIX projection = cam->projection();
				*attsN = XMMatrixMultiply(view, projection);

				atts.atts3.r[0].vector4_f32[i] = shadowMapNearFarPlanes.size() > i ? std::get<1>(shadowMapNearFarPlanes.at(i)) : 0.0f;

				attsN++;
				i++;
			}
			atts.atts7 = { zBias(), shadowMapTexelInvSize.x, shadowMapTexelInvSize.y, 0.0f }; //ZBias, TexelInvSize
		}
		break;
		case LT_Spot:
		{
			auto& cam = shadowMapCameras[0];
			XMMATRIX view = cam->view();
			XMMATRIX projection = cam->perspectiveProjection.projectionMatrix;
			atts.atts0 = XMMatrixMultiply(view, projection);
			atts.atts7 = { zBias(), shadowMapTexelInvSize.x, shadowMapTexelInvSize.y, 0.0f }; //ZBias, TexelInvSize
		}
		break;
		case LT_Point:
		{
			XMMATRIX* attsN = &atts.atts0;
			for (UINT i = 0U; i < 6U; i++) {
				auto& cam = shadowMapCameras[i];
				XMMATRIX view = cam->view();
				XMMATRIX projection = cam->perspectiveProjection.projectionMatrix;
				*attsN = XMMatrixMultiply(view, projection);
				attsN++;
			}
			atts.atts7 = { zBias(), 3.0f, 0.0f, 0.0f }; //ZBias, PartialDerivativeScale
		}
		break;
		default:
		{
			assert(lightType() != LT_Directional || lightType() != LT_Spot || lightType() != LT_Point);
		}
		break;
		}
		*/
	}

	//Render
	void Light::RenderShadowMap(std::function<void(unsigned int)> renderScene, wgpu::RenderPassEncoder& passEncoder)
	{
		if (cameras().empty()) return;


		if (lightType() == LT_Directional)
		{
			CreateDirectionalCascadeShadowMapViewProjectionMatrices();
		}

		std::unordered_map<LightType, std::function<void()>> LightTypePass =
		{
			{ LT_Directional, [&]()
			{
				for (unsigned int i = 0; i < (ARRAYSIZE(cascadePartitionsZeroToOne) - 1ULL); i++)
				{
					JViewport& viewport = shadowMapViewport.at(i);
					passEncoder.SetViewport(
						static_cast<float>(viewport.topLeftX), static_cast<float>(viewport.topLeftY),
						static_cast<float>(viewport.width), static_cast<float>(viewport.height),
						viewport.minDepth, viewport.maxDepth
					);

					JRect& scissorRect = shadowMapAtlasRects.at(i);
					passEncoder.SetScissorRect(
						static_cast<uint32_t>(scissorRect.left), static_cast<uint32_t>(scissorRect.top),
						static_cast<uint32_t>(scissorRect.right), static_cast<uint32_t>(scissorRect.bottom)
					);

					renderScene(i);
				}
			}
			},
			{ LT_Spot, [&]()
			{
				JViewport& viewport = shadowMapViewport.at(0);
				passEncoder.SetViewport(
					static_cast<float>(viewport.topLeftX), static_cast<float>(viewport.topLeftY),
					static_cast<float>(viewport.width), static_cast<float>(viewport.height),
					viewport.minDepth, viewport.maxDepth
				);

				JRect& scissorRect = shadowMapAtlasRects.at(0);
				passEncoder.SetScissorRect(
					static_cast<uint32_t>(scissorRect.left), static_cast<uint32_t>(scissorRect.top),
					static_cast<uint32_t>(scissorRect.right), static_cast<uint32_t>(scissorRect.bottom)
				);
				renderScene(0);
			}
			},
			{ LT_Point, [&]()
			{
				for (unsigned int i = 0; i < 6; i++)
				{
					// commandList->RSSetViewports(1, &shadowMapViewport.at(i));
					// commandList->RSSetScissorRects(1, &shadowMapScissorRect.at(i));
					// renderScene(i);
				}
			}
			}
		};

		LightTypePass.at(lightType())();

		/*
		auto& scene = GetSceneUnit(unit);
		auto& commandList = scene->GetCommandList();
		auto& smPass = shadowMapRenderPass;


		smPass->Pass(unit, [&](SceneUnitId unit)
			{

			}
		);
		*/
	}

	/*
	void CreateShadowMapResources(SceneUnitId unit)
	{
		for (UINT i = 0; i < MaxLights; i++)
		{
			AllocCSUDescriptor(shadowMapSrvCpuDescriptorHandle[unit][i], shadowMapSrvGpuDescriptorHandle[unit][i]);
		}
	}
	*/

	/*
	void DestroyShadowMapResources(SceneUnitId unit)
	{
		for (UINT i = 0; i < MaxLights; i++)
		{
			FreeCSUDescriptor(shadowMapSrvCpuDescriptorHandle[unit][i], shadowMapSrvGpuDescriptorHandle[unit][i]);
		}
	}
	*/

	/*
	void AllocShadowMapSlot(SceneUnitId unit, unsigned int slot)
	{
		usedShadowMapSlots[unit].insert(slot);
	}
	*/

	/*
	void FreeShadowMapSlot(SceneUnitId unit, unsigned int slot)
	{
		usedShadowMapSlots[unit].erase(slot);
	}
	*/

	/*
	unsigned int GetNextAvailableShadowMapSlot(SceneUnitId unit)
	{
		for (unsigned int i = 0; i < MaxLights; i++)
		{
			if (usedShadowMapSlots[unit].contains(i)) continue;
			return i;
		}
		assert(MaxLights != MaxLights);
		return 0xFFFFFFFF;
	}
	*/

	/*
	CD3DX12_GPU_DESCRIPTOR_HANDLE GetShadowMapGpuDescriptorHandleStart(SceneUnitId unit)
	{
		return shadowMapSrvGpuDescriptorHandle[unit][0];
	}
	*/

	/*
	CD3DX12_GPU_DESCRIPTOR_HANDLE GetShadowMapGpuDescriptorHandle(SceneUnitId unit, unsigned int index)
	{
		return shadowMapSrvGpuDescriptorHandle[unit][index];
	}
	*/
}