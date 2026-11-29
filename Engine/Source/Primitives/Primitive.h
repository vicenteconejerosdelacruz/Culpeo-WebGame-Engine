#pragma once
#include <JObject.h>
#include <JTypes.h>

namespace Primitives
{
	struct Primitive : JObject
	{
		Primitive(nlohmann::json& json) : JObject(json) {}
		virtual void PrepareMesh() {}
	};
}