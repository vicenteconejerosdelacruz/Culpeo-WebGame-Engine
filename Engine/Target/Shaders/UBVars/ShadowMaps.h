struct ShadowMaps {
    atts0: array<mat4x4<f32>, 100>,
    atts1: array<mat4x4<f32>, 100>,
    atts2: array<mat4x4<f32>, 100>,
    atts3: array<mat4x4<f32>, 100>,
    atts4: array<mat4x4<f32>, 100>,
    atts5: array<mat4x4<f32>, 100>,
    atts6: array<mat4x4<f32>, 100>,
    atts7: array<mat4x4<f32>, 100>,
	atts8: array<mat4x4<f32>, 100>,
}

//let's explain something

//for directional lights this depends on the number of cascades. but we are fixing the number on 3 so
//atts0 [cam0:viewProjection]
//atts1 [cam1:viewProjection]
//atts2 [cam2:viewProjection]
//atts3 [[cam0.farPlane, cam1.farPlane, cam2.farPlane, 0.0f],...]
//atts7 [[zBias(), shadowMapTexelInvSize.x, shadowMapTexelInvSize.y, 0.0f],
//		[atlas0.left/shadowMapAtlasSize, atlas0.top/shadowMapAtlasSize, atlas0.right/shadowMapAtlasSize, atlas0.bottom/shadowMapAtlasSize ],
//		[atlas1.left/shadowMapAtlasSize, atlas1.top/shadowMapAtlasSize, atlas1.right/shadowMapAtlasSize, atlas1.bottom/shadowMapAtlasSize ],
//		[atlas2.left/shadowMapAtlasSize, atlas2.top/shadowMapAtlasSize, atlas2.right/shadowMapAtlasSize, atlas2.bottom/shadowMapAtlasSize ]
//		]
//PIX
//matrix shadowMapViewProjectionNear[100]; //atts0
//matrix shadowMapViewProjectionMiddle[100]; //atts1
//matrix shadowMapViewProjectionFar[100]; //atts2
//matrix farPlanes[100]; //atts3
//matrix atts4; //atts4
//matrix atts5; //atts5
//matrix atts6; //atts6
//matrix zBiasTexelInvAtlasRect; //atts6


//for spot lights this is quite simple
//atts0 [cam0:viewProjection]
//atts7 [[zBias(), shadowMapTexelInvSize.x, shadowMapTexelInvSize.y, 0.0f],...]

//for point lights this has all the properties of all 6 cameras
//atts0 [cam0:viewProjection]
//atts1 [cam1:viewProjection]
//atts2 [cam2:viewProjection]
//atts3 [cam3:viewProjection]
//atts4 [cam4:viewProjection]
//atts5 [cam5:viewProjection]
//atts7 [[zBias(), 3.0f, 0.0f...],...] <- 3 is used for partial derivative scale. it would be a good idea to change this for something more meaningful