#include "GizmoInteraction.h"
#include <algorithm>
#include <Renderer.h>
#include <Camera/Camera.h>
#include <Shader/Shader.h>
#include <ShaderCompiler.h>
#include <Editor.h>

namespace
{
    constexpr size_t AlignUp4(size_t size)
    {
        return (size + 3u) & ~size_t(3u);
    }
}

extern std::unique_ptr<JRenderer> renderer;

ShaderInstanceID gizmoVertexShader("");
ShaderInstanceID gizmoPixelShader("");

GizmoInteraction::GizmoInteraction()
{
    vertexBufferCapacity = 0;
    indexBufferCapacity = 0;
    pipelineReady = false;
    applyOp = false;
    gizmoOperation = GizmoOperation::Translate;
    overGizmo = false;
}

void GizmoInteraction::CreateShadersInstances(SceneUnitId id)
{
    using namespace ShaderCompiler;
    using namespace Templates;

    if(!gizmoVertexShader)
    {
        ShaderJsonID gizmoVertexShaderTemplate = GetShaderUUIDByName("Gizmo_vs");
        Source compVS = { .shaderType = VERTEX_SHADER, .shaderTarget = shaderTarget.at(VERTEX_SHADER), .shaderTemplate = gizmoVertexShaderTemplate(), .defines = {} };
        gizmoVertexShader = gizmoVertexShaderTemplate() + std::to_string(std::hash<Source>()(compVS));
        CreateShaderInstance(gizmoVertexShader(), [compVS, id]
            {
                return std::make_unique<ShaderInstance>(id, gizmoVertexShader(), compVS.shaderTemplate(), compVS);
            }
        );
        ShaderIncludesDependencies dependenciesVS;
        Compile(id, gizmoVertexShader(), compVS, dependenciesVS);
    }
    
    if(!gizmoPixelShader)
    {
        ShaderJsonID gizmoPixelShaderTemplate = GetShaderUUIDByName("Gizmo_ps");
        Source compPS = { .shaderType = PIXEL_SHADER, .shaderTarget = shaderTarget.at(PIXEL_SHADER), .shaderTemplate = gizmoPixelShaderTemplate(), .defines = {} };
        gizmoPixelShader = gizmoPixelShaderTemplate() + std::to_string(std::hash<Source>()(compPS));
        CreateShaderInstance(gizmoPixelShader(), [compPS, id]
            {
                return std::make_unique<ShaderInstance>(id, gizmoPixelShader(), compPS.shaderTemplate(), compPS);
            }
        );
        ShaderIncludesDependencies dependenciesPS;
        Compile(id, gizmoPixelShader(), compPS, dependenciesPS);
    }
}

bool GizmoInteraction::ShadersReady() const
{
    return gizmoVertexShader->shaderModule && gizmoPixelShader->shaderModule;
}

void GizmoInteraction::CreateBindGroup(CameraID camera)
{
    auto device = renderer->GetDevice();

    wgpu::BindGroupLayoutEntry layoutEntry{};
    layoutEntry.binding = 0;
    layoutEntry.visibility = wgpu::ShaderStage::Vertex;
    layoutEntry.buffer.type = wgpu::BufferBindingType::Uniform;
    layoutEntry.buffer.minBindingSize = sizeof(CameraAttributes);

    wgpu::BindGroupLayoutDescriptor bglDesc{};
    bglDesc.entryCount = 1;
    bglDesc.entries = &layoutEntry;
    bindGroupLayout = device.CreateBindGroupLayout(&bglDesc); // guardado en miembro de la clase

    wgpu::BindGroupEntry bgEntry{};
    bgEntry.binding = 0;
    bgEntry.buffer = camera->cameraUb->uniformBuffer;
    bgEntry.offset = 0;
    bgEntry.size = sizeof(CameraAttributes);

    wgpu::BindGroupDescriptor bgDesc{};
    bgDesc.layout = bindGroupLayout;
    bgDesc.entryCount = 1;
    bgDesc.entries = &bgEntry;
    cameraBindGroup = device.CreateBindGroup(&bgDesc);
}

void GizmoInteraction::CreatePipeline()
{
    ShaderJsonID gizmoVS(gizmoVertexShader->shaderUUID);

    if (!gizmoVertexShader || !gizmoVertexShader->shaderModule ||
        !gizmoPixelShader || !gizmoPixelShader->shaderModule)
    {
        return; // Todavía no está listo el módulo; reintenta en el siguiente frame
    }

    using namespace ShaderCompiler;

    auto device = renderer->GetDevice();

    wgpu::PipelineLayoutDescriptor pipelineLayoutDesc{};
    pipelineLayoutDesc.bindGroupLayoutCount = 1;
    pipelineLayoutDesc.bindGroupLayouts = &bindGroupLayout;
    wgpu::PipelineLayout pipelineLayout = device.CreatePipelineLayout(&pipelineLayoutDesc);

    std::vector<wgpu::VertexAttribute> attributes(3);
    attributes[0].shaderLocation = 0;
    attributes[0].format = wgpu::VertexFormat::Float32x3;
    attributes[0].offset = offsetof(VertexPosNormalColor4, Position);

    attributes[1].shaderLocation = 1;
    attributes[1].format = wgpu::VertexFormat::Float32x3;
    attributes[1].offset = offsetof(VertexPosNormalColor4, Normal);

    attributes[2].shaderLocation = 2;
    attributes[2].format = wgpu::VertexFormat::Float32x4;
    attributes[2].offset = offsetof(VertexPosNormalColor4, Color);

    wgpu::VertexBufferLayout vertexBufferLayout{};
    vertexBufferLayout.arrayStride = sizeof(VertexPosNormalColor4);
    vertexBufferLayout.stepMode = wgpu::VertexStepMode::Vertex;
    vertexBufferLayout.attributeCount = static_cast<uint32_t>(attributes.size());
    vertexBufferLayout.attributes = attributes.data();

    wgpu::BlendState blendState{};
    blendState.color.srcFactor = wgpu::BlendFactor::SrcAlpha;
    blendState.color.dstFactor = wgpu::BlendFactor::OneMinusSrcAlpha;
    blendState.color.operation = wgpu::BlendOperation::Add;
    blendState.alpha.srcFactor = wgpu::BlendFactor::One;
    blendState.alpha.dstFactor = wgpu::BlendFactor::OneMinusSrcAlpha;
    blendState.alpha.operation = wgpu::BlendOperation::Add;

    wgpu::ColorTargetState colorTarget{};
    colorTarget.format = renderer->swapChainPass->renderPassTemplate->renderTargetFormats().at(0);
    colorTarget.blend = &blendState;
    colorTarget.writeMask = wgpu::ColorWriteMask::All;

    wgpu::PrimitiveState primitiveState{};
    primitiveState.topology = wgpu::PrimitiveTopology::TriangleList;
    primitiveState.frontFace = wgpu::FrontFace::CCW;
    primitiveState.cullMode = wgpu::CullMode::None;

    wgpu::DepthStencilState depthStencilState{};
    bool hasDepth = (renderer->swapChainPass->renderPassTemplate->depthStencilFormat() != wgpu::TextureFormat::Undefined);
    if (hasDepth)
    {
        depthStencilState.format = renderer->swapChainPass->renderPassTemplate->depthStencilFormat();
        depthStencilState.depthWriteEnabled = true;
        depthStencilState.depthCompare = wgpu::CompareFunction::Less;
        depthStencilState.stencilFront.compare = wgpu::CompareFunction::Always;
        depthStencilState.stencilBack.compare = wgpu::CompareFunction::Always;
        depthStencilState.stencilReadMask = 0xFFFFFFFF;
        depthStencilState.stencilWriteMask = 0xFFFFFFFF;
    }

    wgpu::RenderPipelineDescriptor pipelineDesc{};
    pipelineDesc.layout = pipelineLayout;
    pipelineDesc.vertex.module = gizmoVertexShader->shaderModule;
    pipelineDesc.vertex.entryPoint = shaderEntryPoint.at(VERTEX_SHADER).c_str();
    pipelineDesc.vertex.bufferCount = 1;
    pipelineDesc.vertex.buffers = &vertexBufferLayout;

    wgpu::FragmentState fragmentState{};
    fragmentState.module = gizmoPixelShader->shaderModule;
    fragmentState.entryPoint = shaderEntryPoint.at(PIXEL_SHADER).c_str();
    fragmentState.targetCount = 1;
    fragmentState.targets = &colorTarget;

    pipelineDesc.fragment = &fragmentState;
    pipelineDesc.primitive = primitiveState;

    if (hasDepth)
    {
        pipelineDesc.depthStencil = &depthStencilState;
    }

    pipeline = device.CreateRenderPipeline(&pipelineDesc);
}

void GizmoInteraction::UpdateVertexBuffer()
{
    if (vertices.empty())
        return;

    auto device = renderer->GetDevice();
    auto queue = renderer->GetQueue();

    const size_t vbSize = vertices.size() * sizeof(VertexPosNormalColor4);
    if (!vertexBuffer || vbSize > vertexBufferCapacity)
    {
        vertexBufferCapacity = AlignUp4(std::max(vbSize, size_t(64 * 1024)));
        wgpu::BufferDescriptor desc{};
        desc.size = vertexBufferCapacity;
        desc.usage = wgpu::BufferUsage::Vertex | wgpu::BufferUsage::CopyDst;
        vertexBuffer = device.CreateBuffer(&desc);
    }

    const size_t writeSize = std::min(AlignUp4(vbSize), vertexBufferCapacity);
    queue.WriteBuffer(vertexBuffer, 0, vertices.data(), writeSize);
}

void GizmoInteraction::UpdateIndexBuffer()
{
    if (indices.empty())
        return;

    auto device = renderer->GetDevice();
    auto queue = renderer->GetQueue();

    const size_t ibSize = indices.size() * sizeof(uint32_t);
    if (!indexBuffer || ibSize > indexBufferCapacity)
    {
        indexBufferCapacity = AlignUp4(std::max(ibSize, size_t(32 * 1024)));
        wgpu::BufferDescriptor desc{};
        desc.size = indexBufferCapacity;
        desc.usage = wgpu::BufferUsage::Index | wgpu::BufferUsage::CopyDst;
        indexBuffer = device.CreateBuffer(&desc);
    }

    const size_t writeSize = std::min(AlignUp4(ibSize), indexBufferCapacity);
    queue.WriteBuffer(indexBuffer, 0, indices.data(), writeSize);
}

void GizmoInteraction::RebuildMeshFromContext()
{
    vertices.clear();
    indices.clear();

    const int vertexCount   = gizmoCtx.vertices(nullptr, 0, 0, 0, 0);
    const int triangleCount = gizmoCtx.triangles(nullptr, 0);

    if (vertexCount <= 0 || triangleCount <= 0)
    {
        UpdateVertexBuffer();
        UpdateIndexBuffer();
        return;
    }

    const size_t expectedIndexCount = static_cast<size_t>(triangleCount) * 3u;

    vertices.resize(static_cast<size_t>(vertexCount));
    indices.resize(expectedIndexCount);

    constexpr int byteStride       = static_cast<int>(sizeof(VertexPosNormalColor4));
    constexpr int normalByteOffset = static_cast<int>(offsetof(VertexPosNormalColor4, Normal));
    constexpr int colorByteOffset  = static_cast<int>(offsetof(VertexPosNormalColor4, Color));

    const int writtenVerts = gizmoCtx.vertices(
        reinterpret_cast<float*>(vertices.data()),
        byteStride,
        normalByteOffset,
        colorByteOffset,
        static_cast<int>(vertices.size())
    );

    const int writtenTriangles = gizmoCtx.triangles(
        indices.data(),
        static_cast<int>(indices.size() / 3u)
    );

    const size_t safeVertCount = static_cast<size_t>(
        std::clamp(writtenVerts, 0, static_cast<int>(vertices.size()))
    );
    const size_t safeIndexCount = static_cast<size_t>(
        std::clamp(writtenTriangles, 0, static_cast<int>(indices.size() / 3u))
    ) * 3u;

    vertices.resize(safeVertCount);
    indices.resize(safeIndexCount);

    UpdateVertexBuffer();
    UpdateIndexBuffer();
}

void GizmoInteraction::ResetGizmoTransformation()
{
    applyOp = false;
    soRotation.clear();
    soScale.clear();
    so2bb.clear();
	bb2gizmo.clear();
}

void GizmoInteraction::SetGizmoTransformation(const std::set<SceneObjectID>& sceneObjects)
{
    applyOp = true;
    XMFLOAT4X4 centroid = GetBoundindBoxesCentroid(sceneObjects);
    XMMATRIX XMcentroid = XMLoadFloat4x4(&centroid);
    XMMatrixDecompose(&gizmoScale, &gizmoRotationQ, &gizmoPosition, XMcentroid);

    for(auto& so:sceneObjects)
    {
        XMVECTOR p = so->positionV();
        XMVECTOR rq = so->rotationQ();
        BoundingBox bb = so->GetBoundingBox();
        XMVECTOR bbCenter = XMLoadFloat3(&bb.Center);

        soRotation.insert_or_assign(so,rq);
        soScale.insert_or_assign(so,so->scaleV());
        so2bb.insert_or_assign(so, XMVectorSubtract(p,bbCenter));
        bb2gizmo.insert_or_assign(so, XMVectorSubtract(bbCenter, gizmoPosition));
    }
}

void GizmoInteraction::SetGizmoState(CameraID camera, float mouseX, float mouseY, bool mouseLeftPressed, bool modifierActive)
{
    const auto [rayOriginVec, rayDirVec] = camera->UnprojectRay(mouseX, mouseY);
    XMFLOAT3 origin{};
    XMFLOAT3 dir{};
    XMStoreFloat3(&origin, rayOriginVec);
    XMStoreFloat3(&dir, rayDirVec);
    
    gizmoState.ray_origin    = { origin.x, origin.y, origin.z };
    gizmoState.ray_direction = { dir.x, dir.y, dir.z };
    gizmoState.viewport_size = { camera->projectionWidth(), camera->projectionHeight() };
    gizmoState.mouse_left = mouseLeftPressed;
    gizmoState.modifier_active = modifierActive;
    gizmoState.screenspace_scale = 100.f;          // opcional: > 0 para tamaño constante en pantalla
    gizmoState.snap_translation = 0.0f;            // > 0 para snap en unidades de mundo
    gizmoState.snap_rotation    = 0.0f;            // p. ej. XM_PIDIV4 / 4.0f en radianes
    gizmoState.snap_scale       = 0.0f;

    XMFLOAT3 camPos = camera->position();
    XMVECTOR camRotQ = camera->rotationQ();
    float fov = camera->projectionfovAngleY();
    gizmoState.cam.position = { camPos.x, camPos.y, camPos.z };
    gizmoState.cam.orientation = { camRotQ.vector4_f32[0], camRotQ.vector4_f32[1], camRotQ.vector4_f32[2], camRotQ.vector4_f32[3] };
    gizmoState.cam.yfov = XMConvertToRadians(fov);
    gizmoState.cam.near_clip = camera->projectionNearZ();
    gizmoState.cam.far_clip = camera->projectionFarZ();
}

void GizmoInteraction::ApplyGizmoTranslation(const std::set<SceneObjectID>& sceneObjects, rigid_transform gizmoTransform)
{
    const XMVECTOR newPosVec = XMVectorSet(gizmoTransform.position.x, gizmoTransform.position.y, gizmoTransform.position.z, 0.0f);
    const XMVECTOR deltaVec = XMVectorSubtract(newPosVec, gizmoPosition);
    const float deltaSq = XMVectorGetX(XMVector3LengthSq(deltaVec));
    if (deltaSq > XMVectorGetX(g_XMEpsilon))
    {
        gizmoPosition = newPosVec;

        for (const auto& o : sceneObjects)
        {
            XMVECTOR p = o->positionV();
            p = XMVectorAdd(deltaVec, p);
            XMFLOAT3 pos{};
            XMStoreFloat3(&pos, p);
            o->position(pos);
            o->flag(SceneObject::SceneObject_UpdateFlags::Update_position);

            nlohmann::json patch = 
            {
                { "position", o->at("position") }
            };

            Editor::Call("PatchSceneObject", o->uuid(), patch.dump());
        }
    }
}

void GizmoInteraction::ApplyGizmoRotation(const std::set<SceneObjectID>& sceneObjects, rigid_transform gizmoTransform)
{
    const XMVECTOR qCurr = XMVectorSet(gizmoTransform.orientation.x, gizmoTransform.orientation.y, gizmoTransform.orientation.z, gizmoTransform.orientation.w);;

    gizmoRotationQ = qCurr;

    for (auto& o : sceneObjects)
    {
        XMVECTOR s2b = so2bb.at(o);
        XMVECTOR b2g = bb2gizmo.at(o);

        XMVECTOR ds2b = XMVecRotate(s2b, qCurr);
        XMVECTOR db2g = XMVecRotate(b2g, qCurr);

        XMVECTOR p = gizmoPosition + ds2b + db2g;
        XMVECTOR r = XMQuaternionNormalize(XMQuaternionMultiply(XMQuaternionNormalize(soRotation.at(o)),XMQuaternionNormalize(qCurr)));
            
        o->position(p);
        o->rotationQ(r);
        o->at("rotation") = FromXMFLOAT3(Quaternion2Euler(r));
        o->flag(std::vector<size_t>({ SceneObject::SceneObject_UpdateFlags::Update_position, SceneObject::SceneObject_UpdateFlags::Update_rotation }));

        nlohmann::json patch = 
        {
            { "position", o->at("position") },
            { "rotation", o->at("rotation")}
        };

        Editor::Call("PatchSceneObject", o->uuid(), patch.dump());
    }
}

void GizmoInteraction::ApplyGizmoScale(const std::set<SceneObjectID>& sceneObjects, rigid_transform gizmoTransform)
{
    const XMVECTOR sCurr = XMVectorSet(gizmoTransform.scale.x, gizmoTransform.scale.y, gizmoTransform.scale.z, 0.0f);

    gizmoScale = sCurr;

    auto scaleXM3 = [](XMVECTOR v, XMVECTOR s)
    {
        XMMATRIX S = XMMatrixScalingFromVector(s);
        XMMATRIX T = XMMatrixTranslationFromVector(v);
        XMMATRIX TS = XMMatrixMultiply(T, S);
        XMVECTOR sc, r, t;
        XMMatrixDecompose(&sc, &r, &t, TS);
        return t;
    };


    for (auto& o : sceneObjects)
    {
        XMVECTOR s2b = so2bb.at(o);
        XMVECTOR b2g = bb2gizmo.at(o);

        XMVECTOR ds2b = scaleXM3(s2b, gizmoScale);
        XMVECTOR db2g = scaleXM3(b2g, gizmoScale);

        XMVECTOR p = gizmoPosition + ds2b + db2g;
        XMVECTOR s = XMVectorMultiply(soScale.at(o), gizmoScale);

        o->position(p);
        o->scale(s);
        o->flag(std::vector<size_t>({ SceneObject::SceneObject_UpdateFlags::Update_position, SceneObject::SceneObject_UpdateFlags::Update_scale }));

        nlohmann::json patch = 
        {
            { "position", o->at("position") },
            { "scale", o->at("scale") }
        };

        Editor::Call("PatchSceneObject", o->uuid(), patch.dump());
    }
}

void GizmoInteraction::Update(const std::set<SceneObjectID>& sceneObjects, CameraID camera, float mouseX, float mouseY, bool mouseLeftPressed, bool modifierActive)
{
    vertices.clear();
    indices.clear();

    if(sceneObjects.empty() || !camera)
    {
        UpdateVertexBuffer();
        UpdateIndexBuffer();
        return;
    }

    SetGizmoState(camera, mouseX, mouseY, mouseLeftPressed, modifierActive);

    // Mapear GizmoOperation a transform_mode de tinygizmo
    switch (gizmoOperation)
    {
    case GizmoOperation::Translate:
        gizmoCtx.set_mode(transform_mode::translate);
        break;
    case GizmoOperation::Rotate:
        gizmoCtx.set_mode(transform_mode::rotate);
        break;
    case GizmoOperation::Scale:
        gizmoCtx.set_mode(transform_mode::scale);
        break;
    }

    if(!applyOp)
    {
        SetGizmoTransformation(sceneObjects);
    }

    rigid_transform gizmoTransform{};
    gizmoTransform.position = { gizmoPosition.vector4_f32[0], gizmoPosition.vector4_f32[1], gizmoPosition.vector4_f32[2] };
    gizmoTransform.orientation = { gizmoRotationQ.vector4_f32[0], gizmoRotationQ.vector4_f32[1], gizmoRotationQ.vector4_f32[2], gizmoRotationQ.vector4_f32[3] };
    gizmoTransform.scale = { gizmoScale.vector4_f32[0], gizmoScale.vector4_f32[1], gizmoScale.vector4_f32[2] };

    // 1. Abrir frame del gizmo
    gizmoCtx.begin(gizmoState);

    // 2. Actualizar / manipular el gizmo (retorna true si está hovered o activo)
    overGizmo = gizmoCtx.transform_gizmo("scene_selection_gizmo", gizmoTransform);

    std::map<GizmoOperation, std::function<void()>> gizmoOps =
    {
        { GizmoOperation::Translate, [&]{ ApplyGizmoTranslation(sceneObjects, gizmoTransform); } },
        { GizmoOperation::Rotate, [&]{ ApplyGizmoRotation(sceneObjects, gizmoTransform); } },
        { GizmoOperation::Scale, [&]{ ApplyGizmoScale(sceneObjects, gizmoTransform); } },
    };

    if(mouseLeftPressed && gizmoOps.contains(gizmoOperation))
    {
        gizmoOps.at(gizmoOperation)();
    }

    // 4. Cerrar frame del gizmo
    RebuildMeshFromContext();
    gizmoCtx.end(gizmoState);
}

void GizmoInteraction::Render(SceneUnitId id, wgpu::CommandEncoder& encoder)
{
    if (!vertexBuffer || !indexBuffer || vertices.empty() || indices.empty())
        return;

    renderer->swapChainPass->Pass(id, encoder, [&](SceneUnitId id, wgpu::RenderPassEncoder& pass)
        {
            pass.PushDebugGroup("Gizmo");

            size_t vbSize = vertices.size() * sizeof(VertexPosNormalColor4);
            size_t ibSize = indices.size() * sizeof(uint32_t);
            
            pass.SetPipeline(pipeline);
            pass.SetBindGroup(0, cameraBindGroup, 0, nullptr);
            pass.SetVertexBuffer(0, vertexBuffer, 0, vbSize);
            pass.SetIndexBuffer(indexBuffer, wgpu::IndexFormat::Uint32, 0, ibSize);
            pass.DrawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

            pass.PopDebugGroup();
        }, false
    );
}

