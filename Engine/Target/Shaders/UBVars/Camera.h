struct Camera {
    view: mat4x4<f32>,
    viewProjection: mat4x4<f32>,
    eyePosition: vec4<f32>,
    eyeForward: vec4<f32>,
    eyeUp: vec4<f32>,
    eyeRight: vec4<f32>,
    widthHeight: vec4<f32>,
    white: f32,
    IBLNumEnvLevels: f32,
    // --- Padding obligatorio para WebGPU ---
    _pad0: f32,
    _pad1: f32,
};

//PIX
//matrix view;
//matrix viewProjection;
//float4 eyePosition;
//float4 eyeForward;
//float4 eyeUp;
//float4 eyeRight;
//float4 widthHeight;
//float white;
//float IBLNumEnvLevels;