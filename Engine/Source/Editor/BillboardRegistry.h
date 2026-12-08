#pragma once
#include <Renderable/Renderable.h>

struct BillboardRegistry
{
	std::map<JUUID, RenderableID> billboardRegistry; //controller -> renderable billboard
	std::set<RenderableID> billboardsToDestroy;
};
