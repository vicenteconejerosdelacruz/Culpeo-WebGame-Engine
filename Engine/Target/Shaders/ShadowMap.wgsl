#include "UBVars/Camera.h"
#include "UBVars/Model.h"
#include "UBVars/Material.h"
#include "Animation/Animated3D.h"

// ------------------------------------------
// GRUPO 0: Frecuencia por FRAME (Globales)
// ------------------------------------------
@group(0) @binding(0) var<uniform> camera: Camera;

// ------------------------------------------
// GRUPO 1: Per Model
// ------------------------------------------
@group(1) @binding(0) var<uniform> model: Model; // Nota: accede como model.world
#ifdef _HAS_SKINNING
@group(1) @binding(1) var<storage, read> animation: Animated3D;
#endif

// ------------------------------------------
// GRUPO 2: Per Material
// ------------------------------------------
@group(2) @binding(0) var<uniform> material: Material;
#ifdef _HAS_BASE_TEXTURE
@group(2) @binding(1) var samp0: sampler;
#endif
#ifdef _HAS_BASE_TEXTURE
@group(2) @binding(2) var baseTexture: texture_2d<f32>;
#endif

struct VertexShaderInput
{
    @location(0) pos: vec3<f32>,
#ifdef _HAS_NORMAL
    @location(1) normal: vec3<f32>,
#endif
#ifdef _HAS_TANGENT
    @location(2) tangent: vec3<f32>,
#endif
#ifdef _HAS_TEXCOORD0
    @location(3) uv: vec2<f32>,
#endif
#ifdef _HAS_SKINNING
    @location(4) boneIds: vec4<u32>,
    @location(5) boneWeights: vec4<f32>,
#endif
};

// Se renombró para coincidir con el tipo de retorno de main_vs
struct PixelShaderInput
{
    @builtin(position) pos: vec4<f32>,
#ifdef _HAS_TEXCOORD0
    @location(0) uv: vec2<f32>,
#endif
};

@vertex
fn main_vs(input: VertexShaderInput) -> PixelShaderInput {
    var output: PixelShaderInput;

    // Usamos model.world en lugar de world (según la definición del binding)
    let wvp = camera.viewProjection * model.world;

#ifdef _HAS_SKINNING
    let b0 = input.boneIds.x;
    let b1 = input.boneIds.y;
    let b2 = input.boneIds.z;
    let b3 = input.boneIds.w;

    let boneTransform = animation.boneMatrices[b0] * input.boneWeights.x +
                        animation.boneMatrices[b1] * input.boneWeights.y +
                        animation.boneMatrices[b2] * input.boneWeights.z +
                        animation.boneMatrices[b3] * input.boneWeights.w;

    let skinnedPos = (boneTransform * vec4<f32>(input.pos, 1.0f)).xyz;

    let pos = wvp * vec4<f32>(skinnedPos, 1.0f);
#else
    let pos = wvp * vec4<f32>(input.pos, 1.0f);
#endif

    output.pos = pos;
#ifdef _HAS_TEXCOORD0
    output.uv = input.uv;
#endif

    return output;
}

@fragment
fn main_ps(input: PixelShaderInput) {

    var uv = vec2<f32>(0.0);
#ifdef _HAS_TEXCOORD0
    uv = input.uv;
#endif

#ifdef _HAS_BASE_TEXTURE
    // Corregido a minúsculas para coincidir con el binding 'baseTexture'
    var texturesColor = textureSample(baseTexture, samp0, uv);
    if (texturesColor.a < material.alphaCut) { 
        discard; 
    }
#endif
}
