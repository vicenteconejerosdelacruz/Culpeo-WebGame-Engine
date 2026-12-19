#pragma once

#include "SequenceChannelElement.h"
#include <string>
#include <nlohmann/json.hpp>
#include <Animated.h>

using namespace Scene;

struct SequenceChannelElementTrigger : SequenceChannelElement
{
	SequenceChannelElementTrigger() : SequenceChannelElement() {}
	SequenceChannelElementTrigger(const nlohmann::json& j);
	SequenceChannelElementTrigger(const SequenceChannelElementTrigger&) = default;
	SequenceChannelElementTrigger(SequenceChannelElementTrigger&&) = default;

	SequenceChannelElementTrigger& operator=(const SequenceChannelElementTrigger& other)
	{
		if (this != &other) {
			SequenceChannelElement::operator=(other);
			frameStart = other.frameStart;
			frameEnd = other.frameEnd;
			position = other.position;
			rotation = other.rotation;
			scale = other.scale;
			color = other.color;
			bone = other.bone;
			onEnter = other.onEnter;
			onLeave = other.onLeave;
			objectMask = other.objectMask;
			collisionMask = other.collisionMask;
			enabled = other.enabled;
#if defined(_DEVELOPMENT)
			triggerRenderable = other.triggerRenderable;
			triggerLines = other.triggerLines;
#endif
		}
		return *this;
	}

	SequenceChannelElementTrigger& operator=(SequenceChannelElementTrigger&&) = default;

	bool operator==(const SequenceChannelElementTrigger& other) const;
	nlohmann::json json();
#if defined(_DEVELOPMENT)
	void ApplyFrameTriggerAvatarValues(int frame, RenderableID renderable);
#endif
	void ApplyFrameTriggerValues(int frame, RenderableID renderable);
	std::tuple<XMFLOAT3, XMFLOAT3, XMVECTOR, XMFLOAT3> GetTransformation(XMMATRIX world, Animation::NodeTransformsMap& nodesTransformation);
	nlohmann::json CreateTriggerJson(RenderableID renderable, XMMATRIX world, Animation::NodeTransformsMap& nodesTransformation);

	//attributes
	XMFLOAT3 position;
	XMFLOAT3 rotation;
	XMFLOAT3 scale;
	XMFLOAT4 color;
	std::string bone;
	std::string onEnter;
	std::string onLeave;
	unsigned int objectMask;
	unsigned int collisionMask;

	//instancing
	bool enabled;
#if defined(_DEVELOPMENT)
	RenderableID triggerRenderable;
	RenderableID triggerLines;
#endif
	// TriggerID trigger;
};