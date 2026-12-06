#include "UBVars/Camera.h"

// ------------------------------------------
// GRUPO 0: Frecuencia por FRAME (Globales)
// ------------------------------------------
@group(0) @binding(0) var<uniform> camera: Camera;


struct VSInput {
    @location(0) position : vec3<f32>,
    @location(1) normal : vec3<f32>,
    @location(2) color : vec4<f32>,
};

struct VSOutput {
    @builtin(position) clipPos : vec4<f32>,
    @location(0) worldNormal : vec3<f32>,
    @location(1) color : vec4<f32>,
};

@vertex
fn main_vs(input : VSInput) -> VSOutput {
    var out : VSOutput;
	//let pos = vec3<f32>(input.position.x, -input.position.y, input.position.z);
    //out.clipPos = camera.viewProjection * vec4<f32>(pos, 1.0);
	out.clipPos = camera.viewProjection * vec4<f32>(input.position, 1.0);
	out.worldNormal = normalize(input.normal);
	
	//let vpT = transpose(camera.viewProjection);
    //out.clipPos = vpT * vec4<f32>(input.position, 1.0);
    //out.worldNormal = normalize((vpT * vec4<f32>(input.normal, 0.0)).xyz);
    
    out.color = input.color;
    return out;
}

@fragment
fn main_ps(input : VSOutput) -> @location(0) vec4<f32> {
    let lightDir = normalize(vec3<f32>(0.4, 0.8, 0.5));
    let ndotl = abs(dot(normalize(input.worldNormal), lightDir));
    let shade = 0.55 + 0.45 * ndotl;
    return vec4<f32>(input.color.rgb * shade, input.color.a);
}