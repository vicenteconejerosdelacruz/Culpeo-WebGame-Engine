#pragma once
#include <webgpu/webgpu_cpp.h>
#include <DirectXColors.h>
#include <DeviceUtils/RenderToTexture/RenderToTexture.h>

namespace DeviceUtils
{
	struct RenderToTexturePass
	{
		std::string name;
		JViewport screenViewport;
		JRect scissorRect;
		std::vector<RenderToTextureID> renderToTexture;
		wgpu::TextureFormat depthStencilFormat;
		wgpu::Texture depthTexture;
		wgpu::TextureView depthTextureView;

		~RenderToTexturePass() { Destroy(); }
		void Pass(SceneUnitId unit, wgpu::CommandEncoder& encoder, std::function<void(SceneUnitId, wgpu::RenderPassEncoder&)> renderCallback, XMVECTORF32 clearColor = DirectX::Colors::Black);

		wgpu::RenderPassEncoder BeginRenderPass(SceneUnitId unit, wgpu::CommandEncoder& encoder, XMVECTORF32 clearColor = DirectX::Colors::Black);
		void EndRenderPass(SceneUnitId unit, wgpu::RenderPassEncoder &pass);
		void Destroy();
		// void ReleaseResources();
		// void Resize(unsigned int width, unsigned int height);
	};

	std::unique_ptr<RenderToTexturePass>& GetRenderToTexturePass(JUUID uuid);

	RenderToTexturePassID CreateRenderToTexturePass(SceneUnitId id, const std::string name, std::vector<wgpu::TextureFormat> renderTargetsFormats, wgpu::TextureFormat depthStencilFormat, unsigned int width, unsigned int height);
	void DeleteRenderToTexturePass(RenderToTexturePassID renderToTexturePassId);
};
