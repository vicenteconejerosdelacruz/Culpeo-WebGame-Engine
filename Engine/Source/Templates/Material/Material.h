#pragma once

#include <VertexFormats.h>
#include "Variables.h"
#include "SamplerDesc.h"
// #include "RasterizerDesc.h"
// #include "BlendDesc.h"
// #include "DepthStencilDesc.h"
// #include <wrl/client.h>
// #include <atlbase.h>
#include <TemplateDecl.h>
// #include <Json.h>
// #include <DXTypes.h>
// #include <NoStd.h>
#include <Textures/Texture.h>
// #include <ShaderMaterials.h>
#include <Templates.h>
#include <JTemplate.h>
#include <Shader/Shader.h>

namespace Templates
{
	struct ShaderInstance;
};

using namespace Templates;
using namespace DeviceUtils;

inline MaterialInitialValuePair ToMaterialInitialValuePair(nlohmann::json j)
{
	return MaterialInitialValuePair(j.at("variable"), JsonToMaterialInitialValue(j));
}

inline nlohmann::json FromMaterialInitialValuePair(MaterialInitialValuePair p)
{
	nlohmann::json j = nlohmann::json({});

	j["variable"] = p.first;
	j["variableType"] = MaterialVariablesTypesToString.at(p.second.variableType);
	valueMappingToJson(p.second.variableType, j, p.second);
	return j;
}

inline TextureShaderUsagePair ToTextureShaderUsagePair(nlohmann::json::iterator it)
{
	return { StringToTextureShaderUsage.at(it.key()), it.value() };
}

inline nlohmann::json FromTextureShaderUsagePair(TextureShaderUsagePair m)
{
	nlohmann::json j = nlohmann::json::object({});
	j[TextureShaderUsageToString.at(m.first)] = m.second;
	return j;
}

struct MaterialAttributes
{
    XMFLOAT3 baseColor;
    float alphaCut;
    XMFLOAT3 colorKey;
    float specularExponent;
    float metallicFactor;
    float roughnessFactor;
    unsigned int frameIndex;
    float luminanceCutOff;
    unsigned int objectId;
    unsigned int _pad0 = 0;
    unsigned int _pad1 = 0;
    unsigned int _pad2 = 0;
};

namespace Templates
{
#if defined(_EDITOR)

#include <Attributes/JOrder.h>
#include "MaterialAtt.h"
#include <JEnd.h>

// #include <Editor/JDrawersDecl.h>
// #include "MaterialAtt.h"
// #include <JEnd.h>

// #include <Editor/JPreviewDecl.h>
// #include "MaterialAtt.h"
// #include <JEnd.h>

// #include <Creator/JRequired.h>
// #include "MaterialAtt.h"
// #include <JEnd.h>

// #include <Creator/JJsonDecl.h>
// #include "MaterialAtt.h"
// #include <JEnd.h>

// #include <Creator/JDrawersDecl.h>
// #include "MaterialAtt.h"
// #include <JEnd.h>

// #include <Creator/JValidatorDecl.h>
// #include "MaterialAtt.h"
// #include <JEnd.h>

#endif

	void MaterialJsonStep();

	namespace Material
	{
		inline static const std::string templateName = "materials.yaml";
		inline static const TemplateType templateType = T_Materials;
#if defined(_EDITOR)
		inline static const std::string fallbackShader_vs = "BaseLighting_vs";
		inline static const std::string fallbackShader_ps = "BaseLighting_ps";
#endif
		inline static const std::string Sampler0Name = "samp0";
		inline static const std::string ShadowMapSampler = "shadowSampler";
	};

	struct MaterialJson : public JTemplate
	{
		TEMPLATE_DECL(Material);

#include <Attributes/JFlags.h>
#include "MaterialAtt.h"
#include <JEnd.h>

#include <Attributes/JStr2Flag.h>
#include "MaterialAtt.h"
#include <JEnd.h>

#include <Attributes/JDecl.h>
#include "MaterialAtt.h"
#include <JEnd.h>

		DEF_STRING2FLAGS_FUNC(MaterialJson, JTemplate);

#if defined(_EDITOR)
		void WriteJson(nlohmann::json& j) override;
		void WriteEditorJson(nlohmann::json& j) override;
// 		void GatherFiles(std::set<std::filesystem::path>& filesToCopy, std::set<JUUID>& templates, ThreadSafeStream& logStream) override;
#endif
		void SetPipelineStateCallback(size_t hash, std::function<void()> callback);

		std::unordered_map<size_t, std::function<void()>> pipelineChangeCallbacks;
	};

	struct MaterialInstance;

	TEMPDECL_FULL(Material);
	TEMPDECL_REFTRACKER(Material);

// #if defined(_EDITOR)
// 	void UpdateMaterialTextures(std::unordered_map<TextureJsonID, std::set<std::tuple<TextureShaderUsage, MaterialInstanceID>>> changes);
// #endif
	struct MaterialInstance
	{
		MaterialInstance(JUUID uuid) { assert(!!!"do not use"); }
		explicit MaterialInstance(
			SceneUnitId id,
			JUUID Instance_uuid,
			JUUID Template_uuid,
			VertexClass vClass,
			bool isShadowed,
			bool hasIBL,
			TextureShaderUsageMap overrideTextures = {},
			JUUID ObjectUUID = ""
		);
		~MaterialInstance() { Destroy(); }

		MaterialJsonID materialUUID;
		MaterialInstanceID instanceUUID;

		ShaderJsonID vertexShaderUUID;
		ShaderJsonID pixelShaderUUID;

		VertexClass vertexClass;
		bool shadowed;
		bool ibl;
		MaterialAttributes materialAttributes;
		MaterialVariablesMapping variablesMapping;
		std::vector<size_t> variablesBufferSize;
		std::vector<std::vector<std::byte>> variablesBuffer;

		std::vector<std::string> defines;
		ShaderInstanceID vertexShaderInstanceID;
		ShaderInstanceID pixelShaderInstanceID;
		std::map<unsigned int, wgpu::Sampler> samplers;
		TextureUsageInstanceMap textures;

		void CreateMaterialShaderDefines();
		void CreateShaderInstances(SceneUnitId id);
		void CreateSamplers(SceneUnitId id);
		void Destroy();
		// bool ShaderInstanceHasRegister(std::function<int(ShaderInstanceID)> getRegister);
		void LoadVariablesMapping();
		// void SetUAVRootDescriptorTable(CComPtr<ID3D12GraphicsCommandList2>& commandList, unsigned int& slot);
		// void SetSRVRootDescriptorTable(CComPtr<ID3D12GraphicsCommandList2>& commandList, unsigned int& slot);
		void UpdateTexture(TextureShaderUsage usage, TextureJsonID texture);
		const MaterialVariablesMapping& GetVariablesMapping() const { return variablesMapping; }
		UniformBufferID CreateUniformBuffers(SceneUnitId id, std::string ubName);
		std::vector<std::vector<ShaderResourceBinding>> GetShaderBindings();
	};

	void DestroyMaterialInstance(JUUID materialInstance);
};
