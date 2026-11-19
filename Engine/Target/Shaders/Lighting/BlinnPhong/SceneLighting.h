// Funciones de cálculo de atenuación
fn DistanceAttenuation(distance: f32, attenuation: vec3<f32>) -> f32 {
    return dot(vec3<f32>(1.0, distance, distance * distance), attenuation);
}

#ifdef _HAS_SHADOWMAPS_TEXTURES
fn ComputeShadowDirectional(worldPos: vec3<f32>, shadowIndex:u32) -> f32 {
	
	var shadowMapViewProjection = array<mat4x4<f32>, 3>(
		shadowMaps.atts0[shadowIndex],//Near		
		shadowMaps.atts1[shadowIndex],//Middle	
		shadowMaps.atts2[shadowIndex] //Far
	);
	
	var cascadePlaneDistances = array<f32, 3>(
		shadowMaps.atts3[shadowIndex][0][0],//Near
		shadowMaps.atts3[shadowIndex][0][1],//Middle		  
		shadowMaps.atts3[shadowIndex][0][2] //Far
	);
	
	let maxCascades = 3;

	let viewPos = camera.view * vec4<f32>(worldPos, 1.0f);
	let depthValue = abs(viewPos.z);

	var layer: i32 = -1;
	for (var i = 0; i < maxCascades; i = i + 1)
	{
		if (depthValue < cascadePlaneDistances[i])
		{
			layer = i;
			break;
		}
	}
	
	//too far don't shadow
	if (layer == -1)
	{
		return 1.0;
	}
	
	
	let layerIdx = u32(layer);
	
	var shadowMapCoords = shadowMapViewProjection[layerIdx] * vec4<f32>(worldPos, 1.0f);
	shadowMapCoords.x = 0.5f + 0.5f * shadowMapCoords.x / shadowMapCoords.w;
	shadowMapCoords.y = 0.5f - 0.5f * shadowMapCoords.y / shadowMapCoords.w;
	shadowMapCoords.z /= shadowMapCoords.w;

	if (shadowMapCoords.x < 0.0f || shadowMapCoords.x>1.0f || shadowMapCoords.y < 0.0f || shadowMapCoords.y > 1.0f)
	{
		return 1.0;
	}

	//readjust using the atlas normalized rect	
	let atlasLayer = u32(layer + 1);
	let left = shadowMaps.atts7[shadowIndex][atlasLayer][0];
	let top = shadowMaps.atts7[shadowIndex][atlasLayer][1];
	let right = shadowMaps.atts7[shadowIndex][atlasLayer][2];
	let bottom = shadowMaps.atts7[shadowIndex][atlasLayer][3];
	
	shadowMapCoords.x*=right;
	shadowMapCoords.x+=left;
	shadowMapCoords.y*=bottom;
	shadowMapCoords.y+=top;
	
	if (shadowMapCoords.x < 0.0f || shadowMapCoords.x>1.0f || shadowMapCoords.y < 0.0f || shadowMapCoords.y > 1.0f)
	{
		return 1.0;
	}
	
	let zBias = shadowMaps.atts7[shadowIndex][0][0];
	let biasedReferenceDepth = shadowMapCoords.z - zBias;
	let shadowValue = textureSampleCompareLevel(
        shadowMapsTexture, 
        shadowSampler, 
        shadowMapCoords.xy, 
        biasedReferenceDepth
    );
	
    return shadowValue;
}

fn ComputeShadowSpot(worldPos: vec3<f32>, shadowIndex:u32) -> f32 {
    
	var shadowMapViewProjection = shadowMaps.atts0[shadowIndex];
	
	var shadowMapCoords = shadowMapViewProjection * vec4<f32>(worldPos, 1.0f);
	shadowMapCoords.x = 0.5f + 0.5f * shadowMapCoords.x / shadowMapCoords.w;
	shadowMapCoords.y = 0.5f - 0.5f * shadowMapCoords.y / shadowMapCoords.w;
	shadowMapCoords.z /= shadowMapCoords.w;

	if (shadowMapCoords.x < 0.0f || shadowMapCoords.x>1.0f || shadowMapCoords.y < 0.0f || shadowMapCoords.y > 1.0f)
	{
		return 1.0;
	}
	
	let left = shadowMaps.atts7[shadowIndex][1][0];
	let top = shadowMaps.atts7[shadowIndex][1][1];
	let right = shadowMaps.atts7[shadowIndex][1][2];
	let bottom = shadowMaps.atts7[shadowIndex][1][3];
	
	shadowMapCoords.x*=right;
	shadowMapCoords.x+=left;
	shadowMapCoords.y*=bottom;
	shadowMapCoords.y+=top;
	
	if (shadowMapCoords.x < 0.0f || shadowMapCoords.x>1.0f || shadowMapCoords.y < 0.0f || shadowMapCoords.y > 1.0f)
	{
		return 1.0;
	}
	
	let zBias = shadowMaps.atts7[shadowIndex][0][0];
	let biasedReferenceDepth = shadowMapCoords.z - zBias;
	let shadowValue = textureSampleCompareLevel(
        shadowMapsTexture, 
        shadowSampler, 
        shadowMapCoords.xy, 
        biasedReferenceDepth
    );
	
    return shadowValue;
}

fn ComputeShadowPoint(worldPos: vec3<f32>, shadowIndex: u32) -> f32 {
	var shadowMapViewProjection = array<mat4x4<f32>, 6>(
		shadowMaps.atts0[shadowIndex],
		shadowMaps.atts1[shadowIndex],
		shadowMaps.atts2[shadowIndex],
		shadowMaps.atts3[shadowIndex],
		shadowMaps.atts4[shadowIndex],
		shadowMaps.atts5[shadowIndex],
	);

	var atlasRects = array<vec4<f32>, 6>(
		shadowMaps.atts7[shadowIndex][1],
		shadowMaps.atts7[shadowIndex][2],
		shadowMaps.atts7[shadowIndex][3],
		shadowMaps.atts8[shadowIndex][0],
		shadowMaps.atts8[shadowIndex][1],
		shadowMaps.atts8[shadowIndex][2],
	);

	for (var i = 0; i < 6; i = i + 1) {
		var shadowMapCoords = shadowMapViewProjection[i] * vec4<f32>(worldPos, 1.0f);

		if (shadowMapCoords.w <= 0.0f) {
			continue;
		}

		shadowMapCoords.x = 0.5f + 0.5f * shadowMapCoords.x / shadowMapCoords.w;
		shadowMapCoords.y = 0.5f - 0.5f * shadowMapCoords.y / shadowMapCoords.w;
		shadowMapCoords.z = shadowMapCoords.z / shadowMapCoords.w;

		if (shadowMapCoords.x < 0.0f || shadowMapCoords.x > 1.0f ||
			shadowMapCoords.y < 0.0f || shadowMapCoords.y > 1.0f ||
			shadowMapCoords.z < 0.0f || shadowMapCoords.z > 1.0f) {
			continue;
		}

		let left = atlasRects[i][0];
		let top = atlasRects[i][1];
		let width = atlasRects[i][2];
		let height = atlasRects[i][3];

		let atlasX = left + shadowMapCoords.x * width;
		let atlasY = top + shadowMapCoords.y * height;

		let eps = 0.0005f;
		let clampedUV = vec2<f32>(
			clamp(atlasX, left + eps, left + width - eps),
			clamp(atlasY, top + eps, top + height - eps)
		);

		let zBias = shadowMaps.atts7[shadowIndex][0][0];
		let biasedReferenceDepth = shadowMapCoords.z - zBias;

		return textureSampleCompareLevel(
			shadowMapsTexture,
			shadowSampler,
			clampedUV,
			biasedReferenceDepth
		);
	}

	return 1.0;
}
#endif

// --- 1. AMBIENT ---
fn ComputeAmbient(lightIndex: u32, outDiffuse: ptr<function, vec3<f32>>, outSpecular: ptr<function, vec3<f32>>) {
    *outDiffuse = lights.lightColor[lightIndex].xyz;
    *outSpecular = vec3<f32>(0.0);
}

// --- 2. DIRECTIONAL ---
fn ComputeDirectional(lightIndex: u32, normal: vec3<f32>, viewDir: vec3<f32>, specularExponent: f32, outDiffuse: ptr<function, vec3<f32>>, outSpecular: ptr<function, vec3<f32>>) {
    let color = lights.lightColor[lightIndex].xyz;
    let direction = lights.atts1[lightIndex].xyz;

    let L = normalize(-direction);
    let diffuseFactor = saturate(dot(normal, L));

    let HV = normalize(L + viewDir);
    let NoHV = max(dot(normal, HV), 0.0);
    let specularFactor = pow(NoHV, specularExponent);

    *outDiffuse = color * diffuseFactor;
    *outSpecular = color * specularFactor;
}

// --- 3. SPOT ---
fn ComputeSpot(lightIndex: u32, normal: vec3<f32>, viewDir: vec3<f32>, worldPos: vec3<f32>, specularExponent: f32, outDiffuse: ptr<function, vec3<f32>>, outSpecular: ptr<function, vec3<f32>>) {
    let color = lights.lightColor[lightIndex].xyz;
    let position = lights.atts1[lightIndex].xyz;
    let direction = lights.atts2[lightIndex].xyz;
    let cosAngle = lights.atts2[lightIndex].w;
    let attenuation = lights.atts3[lightIndex].xyz;

    let WtoL = worldPos - position;
    let dist = length(WtoL);
    let nWtoL = normalize(WtoL);
    let L = normalize(direction);
    
    let diffuseFactorVal = dot(nWtoL, L);

    var diffuseFactor = 0.0;
    var specularFactor = 0.0;

    if (diffuseFactorVal > cosAngle) {
        let angleAttenuation = (1.0 - (1.0 - diffuseFactorVal) / (1.0 - cosAngle)) * saturate(dot(normal, -nWtoL));
        diffuseFactor = angleAttenuation / DistanceAttenuation(dist, attenuation);

        let HV = normalize(-nWtoL + viewDir);
        let NoHV = max(dot(normal, HV), 0.0);
        specularFactor = (pow(NoHV, specularExponent)) / DistanceAttenuation(dist, attenuation);
    }

    *outDiffuse = color * diffuseFactor;
    *outSpecular = color * specularFactor;
}

// --- 4. POINT ---
fn ComputePoint(lightIndex: u32, normal: vec3<f32>, viewDir: vec3<f32>, worldPos: vec3<f32>, specularExponent: f32, outDiffuse: ptr<function, vec3<f32>>, outSpecular: ptr<function, vec3<f32>>) {
    let color = lights.lightColor[lightIndex].xyz;
    let position = lights.atts1[lightIndex].xyz;
    let attenuation = lights.atts2[lightIndex].xyz;

    let WtoL = worldPos - position;
    let dist = length(WtoL);
    let nWtoL = normalize(WtoL);

    let distAtten = DistanceAttenuation(dist, attenuation);
    let diffuseFactor = saturate(dot(normal, -nWtoL)) / distAtten;

    let HV = normalize(-nWtoL + viewDir);
    let NoHV = max(dot(normal, HV), 0.0);
    let specularFactor = pow(NoHV, specularExponent);

    *outDiffuse = color * diffuseFactor;
    *outSpecular = color * specularFactor / distAtten;
}

// --- FUNCIÓN PRINCIPAL DE ILUMINACIÓN DE ESCENA ---
fn SceneLighting(
    worldPos: vec3<f32>, 
    normal: vec3<f32>, 
    specularExponent: f32,
    viewDir: vec3<f32>,
	diffuseFinalLightContribution: ptr<function, vec3<f32>>,
	specularFinalLightContribution: ptr<function, vec3<f32>>
) {
    var accumDiffuse = vec3<f32>(0.0);
    var accumSpecular = vec3<f32>(0.0);
	
	let lightCount = min(lights.numLights, 100u);
	var shadowIndex = u32(0);
    for (var i = 0u; i < lightCount; i = i + 1u) {
        var diffuseLightContribution = vec3<f32>(0.0);
        var specularLightContribution = vec3<f32>(0.0);
        var shadowMapFactor = 1.0;

        switch (lights.lightType[i]) {
            case 0u: { // AMBIENT
                ComputeAmbient(i, &diffuseLightContribution, &specularLightContribution);
				break;
			}
            case 1u: { // DIRECTIONAL
                ComputeDirectional(i, normal, viewDir, specularExponent, &diffuseLightContribution, &specularLightContribution);
				#ifdef _HAS_SHADOWMAPS_TEXTURES
                if (lights.hasShadowMap[i] == 1u) {
					shadowMapFactor = ComputeShadowDirectional(worldPos, shadowIndex);
					shadowIndex++;
                }
				#endif
				break;
			}
			case 2u: { // SPOT
                ComputeSpot(i, normal, viewDir, worldPos, specularExponent, &diffuseLightContribution, &specularLightContribution);
				#ifdef _HAS_SHADOWMAPS_TEXTURES
                if (lights.hasShadowMap[i] == 1u) {
					shadowMapFactor = ComputeShadowSpot(worldPos, shadowIndex);
					shadowIndex++;
                }
				#endif
				break;
			}
            case 3u: { // POINT
                ComputePoint(i, normal, viewDir, worldPos, specularExponent, &diffuseLightContribution, &specularLightContribution);
				#ifdef _HAS_SHADOWMAPS_TEXTURES
                if (lights.hasShadowMap[i] == 1u) {
					shadowMapFactor = ComputeShadowPoint(worldPos, shadowIndex);
					shadowIndex++;
                }
				#endif
				break;
			}
            default: {
                break;
            }
        }
		
		accumDiffuse += diffuseLightContribution * shadowMapFactor;
        accumSpecular += specularLightContribution * shadowMapFactor;
    }
	
	// Asignamos el resultado final a los punteros de salida
    *diffuseFinalLightContribution = accumDiffuse;
    *specularFinalLightContribution = accumSpecular;
}