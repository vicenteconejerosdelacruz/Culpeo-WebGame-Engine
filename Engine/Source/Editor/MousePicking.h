#pragma once
#include <RenderPass/RenderPass.h>

struct MousePicking
{
	std::unordered_map<SceneUnitId, RenderPassInstanceID> pickingPass;
	wgpu::Buffer stagingBuffer;
	unsigned int x = 0U;
	unsigned int y = 0U;
	unsigned int pickX = 0U;
	unsigned int pickY = 0U;
	bool doPicking = false;
	void Reset();
	// void StartPicking(unsigned int x, unsigned int y);
	void SetCoords(unsigned int x, unsigned int y);
	void StartPicking();
	// bool CanPick(bool leftMouseButton, unsigned int x, unsigned int y) const;
	// void Pick();
	bool Picking() const;
	bool MouseMoved() const;
	// bool MouseMoved(bool leftMouseButton, unsigned int x, unsigned int y) const;
};