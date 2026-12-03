#include "UBVars/Camera.h"
#include "UBVars/Model.h"
#include "UBVars/Material.h"

// ------------------------------------------
// GRUPO 0: Frecuencia por FRAME (Globales)
// ------------------------------------------
@group(0) @binding(0) var<uniform> camera: Camera;

// ------------------------------------------
// GRUPO 1: Per Model
// ------------------------------------------
@group(1) @binding(0) var<uniform> model: Model;

// ------------------------------------------
// GRUPO 2: Per Material
// ------------------------------------------
@group(2) @binding(0) var<uniform> material: Material;

// ==========================================
// ESTRUCTURAS DE ENTRADA / SALIDA DE VÉRTICES
// ==========================================
struct VertexShaderInput {
    @location(0) pos: vec3<f32>,
};

struct PixelShaderInput {
    @builtin(position) pos: vec4<f32>,
};

// ==========================================
// VERTEX SHADER
// ==========================================
@vertex
fn main_vs(input: VertexShaderInput) -> PixelShaderInput {
    var output: PixelShaderInput;

    // Usamos model.world en lugar de world (según la definición del binding)
    let wvp = camera.viewProjection * model.world;

    let pos = wvp * vec4<f32>(input.pos, 1.0);

    output.pos = pos;

    return output;
}

// ==========================================
// FRAGMENT SHADER
// ==========================================
@fragment
fn main_ps(input: PixelShaderInput) -> @location(0) vec4<f32> {
    return vec4<f32>(material.baseColor, 1.0);
}