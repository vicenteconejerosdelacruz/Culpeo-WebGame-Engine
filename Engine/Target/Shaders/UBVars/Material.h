struct Material {
    baseColor: vec3<f32>,         // 12 bytes \__ 16 bytes
    alphaCut: f32,                // 4 bytes  /
    colorKey: vec3<f32>,          // 12 bytes \__ 16 bytes
    specularExponent: f32,        // 4 bytes  /
    metallicFactor: f32,          // 4 bytes  \
    roughnessFactor: f32,         // 4 bytes   | 16 bytes
    frameIndex: u32,              // 4 bytes   |
    luminanceCutOff: f32,         // 4 bytes  /
    objectId: u32,                // 4 bytes  \
    _pad0: u32,                   // 4 bytes   | 16 bytes
    _pad1: u32,                   // 4 bytes   |
    _pad2: u32,                   // 4 bytes  /
};