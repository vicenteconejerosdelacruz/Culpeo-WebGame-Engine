#pragma once

#include <SimpleMath.h>
#include <map>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <cstddef>
#include <functional>
#include <Animated.h>
#include <set>

//using namespace Graphics;
using namespace DirectX;

//define the vertices types
enum VertexClass {
	NONE,
	POS,
	POS_SKINNING,
	POS_COLOR,
	POS_TEXCOORD0,
	POS_TEXCOORD0_SKINNING,
	POS_NORMAL,
	POS_NORMAL_COLOR4,
	POS_NORMAL_TEXCOORD0,
	POS_NORMAL_TANGENT_TEXCOORD0,
	POS_NORMAL_TANGENT_TEXCOORD0_SKINNING,
	POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0,
	POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING
};

static std::map<VertexClass, std::string> VertexClassToString =
{
	{ POS, "VertexPos"},
	{ POS_SKINNING, "VertexPosSkinning" },
	{ POS_COLOR, "VertexPosColor" },
	{ POS_TEXCOORD0, "VertexPosTexCoord" },
	{ POS_TEXCOORD0_SKINNING, "VertexPosTexCoordSkinning" },
	{ POS_NORMAL, "VertexPosNormal" },
	{ POS_NORMAL_COLOR4, "VertexPosNormalColor4" },
	{ POS_NORMAL_TEXCOORD0, "VertexPosNormalTexCoord" },
	{ POS_NORMAL_TANGENT_TEXCOORD0, "VertexPosNormalTangentTexCoord" },
	{ POS_NORMAL_TANGENT_TEXCOORD0_SKINNING, "VertexPosNormalTangentTexCoordSkinning" },
	{ POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0, "VertexPosNormalTangentBiTangentTexCoord" },
	{ POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING, "VertexPosNormalTangentBiTangentTexCoordSkinning" }
};

//define the data of each vertex type
template<VertexClass V> struct Vertex;
template<> struct Vertex<VertexClass::POS> {
	XMFLOAT3 Position;
};
template<> struct Vertex<VertexClass::POS_SKINNING> {
	XMFLOAT3 Position;
	XMUINT4 BoneIds;
	XMFLOAT4 BoneWeights;
};
template<> struct Vertex<VertexClass::POS_COLOR> {
	XMFLOAT3 Position;
	XMFLOAT3 Color;
};
template<> struct Vertex<VertexClass::POS_TEXCOORD0> {
	XMFLOAT3 Position;
	XMFLOAT2 TexCoord;
};
template<> struct Vertex<VertexClass::POS_TEXCOORD0_SKINNING> {
	XMFLOAT3 Position;
	XMFLOAT2 TexCoord;
	XMUINT4 BoneIds;
	XMFLOAT4 BoneWeights;
};
template<> struct Vertex<VertexClass::POS_NORMAL> {
	XMFLOAT3 Position;
	XMFLOAT3 Normal;
};
template<> struct Vertex<VertexClass::POS_NORMAL_COLOR4> {
	XMFLOAT3 Position;
	XMFLOAT3 Normal;
	XMFLOAT4 Color;
};
template<> struct Vertex<VertexClass::POS_NORMAL_TEXCOORD0> {
	XMFLOAT3 Position;
	XMFLOAT3 Normal;
	XMFLOAT2 TexCoord;
};
template<> struct Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0> {
	XMFLOAT3 Position;
	XMFLOAT3 Normal;
	XMFLOAT3 Tangent;
	XMFLOAT2 TexCoord;
};
template<> struct Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING> {
	XMFLOAT3 Position;
	XMFLOAT3 Normal;
	XMFLOAT3 Tangent;
	XMFLOAT2 TexCoord;
	XMUINT4 BoneIds;
	XMFLOAT4 BoneWeights;
};
template<> struct Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0> {
	XMFLOAT3 Position;
	XMFLOAT3 Normal;
	XMFLOAT3 Tangent;
	XMFLOAT3 BiTangent;
	XMFLOAT2 TexCoord;
};
template<> struct Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING> {
	XMFLOAT3 Position;
	XMFLOAT3 Normal;
	XMFLOAT3 Tangent;
	XMFLOAT3 BiTangent;
	XMFLOAT2 TexCoord;
	XMUINT4 BoneIds;
	XMFLOAT4 BoneWeights;
};

//make aliases for each vertex type
typedef Vertex<VertexClass::POS> VertexPos;
typedef Vertex<VertexClass::POS_SKINNING> VertexPosSkinning;
typedef Vertex<VertexClass::POS_COLOR> VertexPosColor;
typedef Vertex<VertexClass::POS_TEXCOORD0> VertexPosTexCoord;
typedef Vertex<VertexClass::POS_TEXCOORD0_SKINNING> VertexPosTexCoordSkinning;
typedef Vertex<VertexClass::POS_NORMAL> VertexPosNormal;
typedef Vertex<VertexClass::POS_NORMAL_COLOR4> VertexPosNormalColor4;
typedef Vertex<VertexClass::POS_NORMAL_TEXCOORD0> VertexPosNormalTexCoord;
typedef Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0> VertexPosNormalTangentTexCoord;
typedef Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING> VertexPosNormalTangentTexCoordSkinning;
typedef Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0> VertexPosNormalTangentBiTangentTexCoord;
typedef Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING> VertexPosNormalTangentBiTangentTexCoordSkinning;

inline static const std::map<VertexClass, size_t> VertexStrides {
	{ VertexClass::POS, sizeof(Vertex<VertexClass::POS>) },
	{ VertexClass::POS_SKINNING, sizeof(Vertex<VertexClass::POS_SKINNING>) },
	{ VertexClass::POS_COLOR, sizeof(Vertex<VertexClass::POS_COLOR>) },
	{ VertexClass::POS_TEXCOORD0, sizeof(Vertex<VertexClass::POS_TEXCOORD0>) },
	{ VertexClass::POS_TEXCOORD0_SKINNING, sizeof(Vertex<VertexClass::POS_TEXCOORD0_SKINNING>) },
	{ VertexClass::POS_NORMAL, sizeof(Vertex<VertexClass::POS_NORMAL>) },
	{ VertexClass::POS_NORMAL_COLOR4, sizeof(Vertex<VertexClass::POS_NORMAL_COLOR4>) },
	{ VertexClass::POS_NORMAL_TEXCOORD0, sizeof(Vertex<VertexClass::POS_NORMAL_TEXCOORD0>) },
	{ VertexClass::POS_NORMAL_TANGENT_TEXCOORD0, sizeof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0>) },
	{ VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING, sizeof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>) },
	{ VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0, sizeof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0>) },
	{ VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING, sizeof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING>) },
};

enum VertexComponent {
	_POS,
	_COLOR,
	_COLOR4,
	_TEXCOORD0,
	_TEXCOORD1,
	_TEXCOORD2,
	_TEXCOORD3,
	_NORMAL,
	_TANGENT,
	_BITANGENT,
	_SKINNING,
	_MAX
};

inline static const std::map<VertexComponent, std::string> VertexComponentDefines = {
	{ VertexComponent::_POS,"_HAS_POS" },
	{ VertexComponent::_COLOR,"_HAS_COLOR" },
	{ VertexComponent::_COLOR4,"_HAS_COLOR4" },
	{ VertexComponent::_TEXCOORD0,"_HAS_TEXCOORD0" },
	{ VertexComponent::_TEXCOORD1,"_HAS_TEXCOORD1" },
	{ VertexComponent::_TEXCOORD2,"_HAS_TEXCOORD2" },
	{ VertexComponent::_TEXCOORD3,"_HAS_TEXCOORD3" },
	{ VertexComponent::_NORMAL,"_HAS_NORMAL" },
	{ VertexComponent::_TANGENT,"_HAS_TANGENT" },
	{ VertexComponent::_BITANGENT,"_HAS_BITANGENT" },
	{ VertexComponent::_SKINNING,"_HAS_SKINNING" }
};

inline const std::map<VertexClass, std::vector<wgpu::VertexAttribute>> WebGPUVertexInputLayout = 
{
 	{ VertexClass::POS,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS>, Position),
					.shaderLocation = 0
				}
			}
		)
 	},
	{ VertexClass::POS_SKINNING,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_SKINNING>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Uint32x4,
					.offset = offsetof(Vertex<VertexClass::POS_SKINNING>, BoneIds),
					.shaderLocation = 1
				},
				{
					.format = wgpu::VertexFormat::Float32x4,
					.offset = offsetof(Vertex<VertexClass::POS_SKINNING>, BoneWeights),
					.shaderLocation = 2
				}
			}
		)
 	},
	{ VertexClass::POS_COLOR,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_COLOR>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_COLOR>, Color),
					.shaderLocation = 1
				}
			}
		)
 	},
	{ VertexClass::POS_TEXCOORD0,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_TEXCOORD0>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x2,
					.offset = offsetof(Vertex<VertexClass::POS_TEXCOORD0>, TexCoord),
					.shaderLocation = 1
				}
			}
		)
 	},
	{ VertexClass::POS_TEXCOORD0_SKINNING,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_TEXCOORD0_SKINNING>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x2,
					.offset = offsetof(Vertex<VertexClass::POS_TEXCOORD0_SKINNING>, TexCoord),
					.shaderLocation = 1
				},
				{
					.format = wgpu::VertexFormat::Uint32x4,
					.offset = offsetof(Vertex<VertexClass::POS_TEXCOORD0_SKINNING>, BoneIds),
					.shaderLocation = 2
				},
				{
					.format = wgpu::VertexFormat::Float32x4,
					.offset = offsetof(Vertex<VertexClass::POS_TEXCOORD0_SKINNING>, BoneWeights),
					.shaderLocation = 3
				}
			}
		)
 	},
	{ VertexClass::POS_NORMAL,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL>, Normal),
					.shaderLocation = 1
				}
			}
		)
 	},
	{ VertexClass::POS_NORMAL_COLOR4,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_COLOR4>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_COLOR4>, Normal),
					.shaderLocation = 1
				},
				{
					.format = wgpu::VertexFormat::Float32x4,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_COLOR4>, Color),
					.shaderLocation = 2
				}
			}
		)
 	},
	{ VertexClass::POS_NORMAL_TEXCOORD0,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TEXCOORD0>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TEXCOORD0>, Normal),
					.shaderLocation = 1
				},
				{
					.format = wgpu::VertexFormat::Float32x2,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TEXCOORD0>, TexCoord),
					.shaderLocation = 2
				}
			}
		)
 	},
	{ VertexClass::POS_NORMAL_TANGENT_TEXCOORD0,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0>, Normal),
					.shaderLocation = 1
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0>, Tangent),
					.shaderLocation = 2
				},
				{
					.format = wgpu::VertexFormat::Float32x2,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0>, TexCoord),
					.shaderLocation = 3
				}
			}
		)
 	},
	{ VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>, Normal),
					.shaderLocation = 1
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>, Tangent),
					.shaderLocation = 2
				},
				{
					.format = wgpu::VertexFormat::Float32x2,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>, TexCoord),
					.shaderLocation = 3
				},
				{
					.format = wgpu::VertexFormat::Uint32x4,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>, BoneIds),
					.shaderLocation = 4
				},
				{
					.format = wgpu::VertexFormat::Float32x4,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>, BoneWeights),
					.shaderLocation = 5
				}
			}
		)
 	},
	{ VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0>, Normal),
					.shaderLocation = 1
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0>, Tangent),
					.shaderLocation = 2
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0>, BiTangent),
					.shaderLocation = 3
				},
				{
					.format = wgpu::VertexFormat::Float32x2,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0>, TexCoord),
					.shaderLocation = 4
				}
			}
		)
 	},
	{ VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING,
		std::vector<wgpu::VertexAttribute>(
			{
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING>, Position),
					.shaderLocation = 0
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING>, Normal),
					.shaderLocation = 1
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING>, Tangent),
					.shaderLocation = 2
				},
				{
					.format = wgpu::VertexFormat::Float32x3,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING>, BiTangent),
					.shaderLocation = 3
				},
				{
					.format = wgpu::VertexFormat::Float32x2,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING>, TexCoord),
					.shaderLocation = 4
				},
				{
					.format = wgpu::VertexFormat::Uint32x4,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING>, BoneIds),
					.shaderLocation = 5
				},
				{
					.format = wgpu::VertexFormat::Float32x4,
					.offset = offsetof(Vertex<VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING>, BoneWeights),
					.shaderLocation = 6
				}
			}
		)
 	},
};

inline wgpu::VertexBufferLayout GetVertexBufferLayout(VertexClass T) {
    return wgpu::VertexBufferLayout{
        .stepMode = wgpu::VertexStepMode::Vertex,
        .arrayStride = VertexStrides.at(T), // El tamaño total de tu estructura en C++ (ej. 32 bytes)
        .attributeCount = static_cast<size_t>(WebGPUVertexInputLayout.at(T).size()),
        .attributes = WebGPUVertexInputLayout.at(T).data()
    };
}

static const std::set<std::string> VertexTextureComponentsString =
{
	VertexComponentDefines.at(VertexComponent::_TEXCOORD0),
	VertexComponentDefines.at(VertexComponent::_TEXCOORD1),
	VertexComponentDefines.at(VertexComponent::_TEXCOORD2),
	VertexComponentDefines.at(VertexComponent::_TEXCOORD3),
};

static const std::map<VertexClass, std::vector<std::string>> VertexClassDefines = {
	{ VertexClass::POS, {
			VertexComponentDefines.at(VertexComponent::_POS),
		}
	},
	{ VertexClass::POS_SKINNING, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_SKINNING)
		}
	},
	{ VertexClass::POS_COLOR, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_COLOR),
		}
	},
	{ VertexClass::POS_TEXCOORD0, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_TEXCOORD0),
		}
	},
	{ VertexClass::POS_TEXCOORD0_SKINNING, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_TEXCOORD0),
			VertexComponentDefines.at(VertexComponent::_SKINNING),
		}
	},
	{ VertexClass::POS_NORMAL, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_NORMAL),
		}
	},
	{ VertexClass::POS_NORMAL_COLOR4, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_NORMAL),
			VertexComponentDefines.at(VertexComponent::_COLOR4),
		}
	},
	{ VertexClass::POS_NORMAL_TEXCOORD0, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_NORMAL),
			VertexComponentDefines.at(VertexComponent::_TEXCOORD0),
		}
	},
	{ VertexClass::POS_NORMAL_TANGENT_TEXCOORD0, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_NORMAL),
			VertexComponentDefines.at(VertexComponent::_TANGENT),
			VertexComponentDefines.at(VertexComponent::_TEXCOORD0),
		}
	},
	{ VertexClass::POS_NORMAL_TANGENT_TEXCOORD0_SKINNING, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_NORMAL),
			VertexComponentDefines.at(VertexComponent::_TANGENT),
			VertexComponentDefines.at(VertexComponent::_TEXCOORD0),
			VertexComponentDefines.at(VertexComponent::_SKINNING),
		}
	},
	{ VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_NORMAL),
			VertexComponentDefines.at(VertexComponent::_TANGENT),
			VertexComponentDefines.at(VertexComponent::_BITANGENT),
			VertexComponentDefines.at(VertexComponent::_TEXCOORD0),
		}
	},
	{ VertexClass::POS_NORMAL_TANGENT_BITANGENT_TEXCOORD0_SKINNING, {
			VertexComponentDefines.at(VertexComponent::_POS),
			VertexComponentDefines.at(VertexComponent::_NORMAL),
			VertexComponentDefines.at(VertexComponent::_TANGENT),
			VertexComponentDefines.at(VertexComponent::_BITANGENT),
			VertexComponentDefines.at(VertexComponent::_TEXCOORD0),
			VertexComponentDefines.at(VertexComponent::_SKINNING),
		}
	},
};

template<typename T>
void CopyVertexPos(T& vertexData, aiVector3D& pos) {
	vertexData.Position.x = pos[0]; vertexData.Position.y = pos[1]; vertexData.Position.z = pos[2];
}

template<typename T>
void CopyVertexNormal(T& vertexData, aiVector3D& normal) {
	vertexData.Normal.x = normal[0]; vertexData.Normal.y = normal[1]; vertexData.Normal.z = normal[2];
}

template<typename T>
void CopyVertexTangent(T& vertexData, aiVector3D& tangent) {
	vertexData.Tangent.x = tangent[0]; vertexData.Tangent.y = tangent[1]; vertexData.Tangent.z = tangent[2];
}

template<typename T>
void CopyVertexBiTangent(T& vertexData, aiVector3D& bitangent) {
	vertexData.BiTangent.x = bitangent[0]; vertexData.BiTangent.y = bitangent[1]; vertexData.BiTangent.z = bitangent[2];
}

template<typename T>
void CopyVertexTexCoord0(T& vertexData, aiVector3D& texcoord) {
	vertexData.TexCoord.x = texcoord[0]; vertexData.TexCoord.y = texcoord[1];
}

template<VertexClass T>
void CreateBoneData(Vertex<T>& vertex) {}

template<>
void CreateBoneData<POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>(Vertex<POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>& vertex);

template<VertexClass T>
void LoadVertices(aiMesh* mesh, std::vector<std::byte>& vertexData)
{
	Vertex<T>* vertices = reinterpret_cast<Vertex<T>*>(vertexData.data());

	//copy every vertex in the mesh
	for (unsigned int vertexIndex = 0; vertexIndex < mesh->mNumVertices; vertexIndex++)
	{
		CopyVertexPos(vertices[vertexIndex], mesh->mVertices[vertexIndex]);
		CopyVertexNormal(vertices[vertexIndex], mesh->mNormals[vertexIndex]);
		CopyVertexTangent(vertices[vertexIndex], mesh->mTangents[vertexIndex]);
		//CopyVertexBiTangent(vertices[vertexIndex], mesh->mBitangents[vertexIndex]);
		CopyVertexTexCoord0(vertices[vertexIndex], mesh->mTextureCoords[0][vertexIndex]);
		CreateBoneData(vertices[vertexIndex]);
	}
}

static std::map<VertexClass, std::function<void(aiMesh*, std::vector<std::byte>&)>> VerticesLoader = {
	{POS_NORMAL_TANGENT_TEXCOORD0, LoadVertices<POS_NORMAL_TANGENT_TEXCOORD0> },
	{POS_NORMAL_TANGENT_TEXCOORD0_SKINNING, LoadVertices<POS_NORMAL_TANGENT_TEXCOORD0_SKINNING> },
};

void LoadIndices(aiMesh* mesh, std::vector<unsigned int>& indicesData);
void LoadBonesInVertices(aiMesh* mesh, Animation::BonesTransformations& bones, Vertex<POS_NORMAL_TANGENT_TEXCOORD0_SKINNING>* vertices);
