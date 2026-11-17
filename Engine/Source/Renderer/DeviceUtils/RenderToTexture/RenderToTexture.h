#pragma once

namespace DeviceUtils
{
	static constexpr unsigned int maxRenderToTexturesRenderTargets = 100U;

	struct RenderToTexture {
		std::string name;
		wgpu::TextureFormat format;
		unsigned int width;
		unsigned int height;
		bool useClearColor = true;
		wgpu::TextureDescriptor textureDesc;
		wgpu::Texture texture;
		wgpu::TextureViewDescriptor viewDesc;
		wgpu::TextureView view;
		TextureInstanceID textureInstance;

		~RenderToTexture() {
			//Destroy();
		}
		void Create();
		void ReleaseResources();
		void Resize(unsigned int width, unsigned int height);
		void Destroy();
	};

	std::unique_ptr<RenderToTexture>& GetRenderToTexture(JUUID rttUUID);

	RenderToTextureID CreateRenderToTexture();
	void DeleteRenderToTexture(RenderToTextureID rttUUID);
};