#include "RenderToTexture.h"
// #include <DeviceUtils/D3D12Device/Builder.h>
#include <Renderer.h>
// #include <DirectXHelper.h>

extern std::unique_ptr<JRenderer> renderer;

namespace DeviceUtils {

	static std::unordered_map<RenderToTextureID, std::unique_ptr<RenderToTexture>> renderToTextures;

	RenderToTextureID CreateRenderToTexture()
	{
		RenderToTextureID rtt = getUUID();
		renderToTextures.insert_or_assign(rtt, std::make_unique<RenderToTexture>());
		return rtt;
	}

	std::unique_ptr<RenderToTexture>& GetRenderToTexture(JUUID rttUUID)
	{
		return renderToTextures.at(rttUUID);
	}

	void DeleteRenderToTexture(RenderToTextureID rttUUID)
	{
		renderToTextures.erase(rttUUID);
	}

	void RenderToTexture::Create()
	{
		textureDesc.dimension = wgpu::TextureDimension::e2D;
		textureDesc.size = { width, height, 1 };
		textureDesc.mipLevelCount = 1;
		textureDesc.sampleCount = 1;
		textureDesc.format = format;
		textureDesc.usage = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopySrc;

		texture = renderer->GetDevice().CreateTexture(&textureDesc);

		viewDesc.format = format;
		viewDesc.dimension = wgpu::TextureViewDimension::e2D;
		viewDesc.baseMipLevel = 0;
		viewDesc.mipLevelCount = 1;
		viewDesc.baseArrayLayer = 0;
		viewDesc.arrayLayerCount = 1;

		view = texture.CreateView(&viewDesc);
	}

	void RenderToTexture::ReleaseResources()
	{
		// renderToTexture = nullptr;
		Destroy();
	}

	void RenderToTexture::Resize(unsigned int width, unsigned int height)
	{
		this->width = width;
		this->height = height;
		Create();
	}

	void RenderToTexture::Destroy()
	{
	}
}