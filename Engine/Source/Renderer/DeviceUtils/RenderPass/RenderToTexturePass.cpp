// #include "pch.h"
#include <map>
#include <Scene.h>
#include "RenderToTexturePass.h"
// #include <DirectXHelper.h>
// #include <DeviceUtils/RenderTarget/RenderTarget.h>
// #include <DeviceUtils/ConstantsBuffer/ConstantsBuffer.h>
// #include <d3dx12.h>
// #if defined(_DEVELOPMENT)
// #include <pix3.h>
// #endif

extern std::unique_ptr<JRenderer> renderer;

namespace DeviceUtils {
	
	static std::unordered_map<RenderToTexturePassID, std::unique_ptr<RenderToTexturePass>> renderToTexturePasses;

	std::unique_ptr<RenderToTexturePass>& GetRenderToTexturePass(JUUID uuid)
	{
		return renderToTexturePasses.at(uuid);
	}
	
	RenderToTexturePassID CreateRenderToTexturePass(SceneUnitId id, const std::string name, std::vector<wgpu::TextureFormat> renderTargetsFormats, wgpu::TextureFormat depthStencilFormat, unsigned int width, unsigned int height)
	{
		RenderToTexturePassID pass = getUUID();
		std::unique_ptr<RenderToTexturePass> renderPass = std::make_unique<RenderToTexturePass>();
		renderToTexturePasses.insert_or_assign(pass, std::move(renderPass));

		GetSceneUnit(id)->PushToPreRender([pass, name,renderTargetsFormats,depthStencilFormat,width,height]
			{
				pass->name = name;
				pass->screenViewport = { 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f };
				pass->scissorRect = { 0L, 0L, static_cast<long>(width), static_cast<long>(height) };

				for (auto format : renderTargetsFormats)
				{
					RenderToTextureID rtt = CreateRenderToTexture();
					rtt->name = name + "[" + std::to_string(pass->renderToTexture.size()) + "]";
					rtt->format = format;
					rtt->width = width;
					rtt->height = height;

					pass->renderToTexture.push_back(rtt);
					rtt->Create();
				}

				// if (JRenderer::depthFallback.contains(depthStencilFormat) && !renderer->d32FSupported)
				// 	depthStencilFormat = JRenderer::depthFallback.at(depthStencilFormat);

				pass->depthStencilFormat = depthStencilFormat;
				if (depthStencilFormat != wgpu::TextureFormat::Undefined)
				{
					wgpu::TextureDescriptor textureDesc{};
					textureDesc.dimension = wgpu::TextureDimension::e2D;
					textureDesc.size = { width, height, 1 };
					textureDesc.mipLevelCount = 1;
					textureDesc.sampleCount = 1;
					textureDesc.format = depthStencilFormat;
					textureDesc.usage = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::TextureBinding;

					pass->depthTexture = renderer->GetDevice().CreateTexture(&textureDesc);

					wgpu::TextureViewDescriptor viewDesc{};
					viewDesc.format = depthStencilFormat;
					viewDesc.dimension = wgpu::TextureViewDimension::e2D;
					viewDesc.baseMipLevel = 0;
					viewDesc.mipLevelCount = 1;
					viewDesc.baseArrayLayer = 0;
					viewDesc.arrayLayerCount = 1;

					pass->depthTextureView = pass->depthTexture.CreateView(&viewDesc);
				}
			}
		);

		return pass;
	}

	void DeleteRenderToTexturePass(RenderToTexturePassID renderToTexturePassId)
	{
		if (renderToTexturePasses.contains(renderToTexturePassId))
		{
			// renderToTexturePassId->ReleaseResources();
			renderToTexturePasses.erase(renderToTexturePassId);
		}
	}

	void RenderToTexturePass::Pass(SceneUnitId unit, wgpu::CommandEncoder& encoder, std::function<void(SceneUnitId, wgpu::RenderPassEncoder&)> renderCallback, XMVECTORF32 clearColor)
	{
		wgpu::RenderPassEncoder pass = BeginRenderPass(unit, encoder, clearColor);
		renderCallback(unit, pass);
		EndRenderPass(unit, pass);
	}

	wgpu::RenderPassEncoder RenderToTexturePass::BeginRenderPass(SceneUnitId unit, wgpu::CommandEncoder& encoder, XMVECTORF32 clearColor)
	{
		std::vector<wgpu::RenderPassColorAttachment> colorAttachments;

		for (auto rtt : renderToTexture)
		{
			wgpu::RenderPassColorAttachment attachment{ .view = rtt->view, .loadOp = wgpu::LoadOp::Clear, .storeOp = wgpu::StoreOp::Store};
			attachment.clearValue = ToWGPUColor(clearColor);
			colorAttachments.push_back(attachment);
		}

		wgpu::RenderPassDescriptor renderpass{.colorAttachmentCount = colorAttachments.size(), .colorAttachments = colorAttachments.data() };

		if(depthStencilFormat != wgpu::TextureFormat::Undefined)
		{
			wgpu::RenderPassDepthStencilAttachment depthAttachment{
				.view = depthTextureView,
				.depthLoadOp = wgpu::LoadOp::Clear,
				.depthStoreOp = wgpu::StoreOp::Store,
				.depthClearValue = 1.0f,
				.depthReadOnly = false,
				.stencilLoadOp = wgpu::LoadOp::Undefined,
				.stencilStoreOp = wgpu::StoreOp::Undefined,
				.stencilClearValue = 0,
				.stencilReadOnly = false
			};
			renderpass.depthStencilAttachment = &depthAttachment;
		}

		wgpu::RenderPassEncoder passEncoder = encoder.BeginRenderPass(&renderpass);
		passEncoder.PushDebugGroup(name.c_str());
		passEncoder.SetViewport(
			static_cast<float>(screenViewport.topLeftX), static_cast<float>(screenViewport.topLeftY),
			static_cast<float>(screenViewport.width), static_cast<float>(screenViewport.height),
			screenViewport.minDepth, screenViewport.maxDepth
		);

		// 2. Scissor Rect (recibe enteros uint32_t)
		passEncoder.SetScissorRect(
			static_cast<uint32_t>(scissorRect.left), static_cast<uint32_t>(scissorRect.top),
			static_cast<uint32_t>(scissorRect.right), static_cast<uint32_t>(scissorRect.bottom)
		);
		return passEncoder;
	}

	void RenderToTexturePass::EndRenderPass(SceneUnitId unit, wgpu::RenderPassEncoder &pass)
	{
		pass.PopDebugGroup();
		pass.End();
	}

	void RenderToTexturePass::Destroy()
	{
		// renderToTexture.clear();
		// if (depthStencilTexture != nullptr)
		// {
		// 	FreeCSUDescriptor(cpuDepthStencilTextureHandle, gpuDepthStencilTextureHandle);
		// }
	}

	/*
	void RenderToTexturePass::ReleaseResources()
	{
		for (auto rtt : renderToTexture)
		{
			rtt->ReleaseResources();
		}

		if (depthStencilFormat != DXGI_FORMAT_UNKNOWN)
		{
			depthStencilTexture = nullptr;
			FreeCSUDescriptor(cpuDepthStencilTextureHandle, gpuDepthStencilTextureHandle);
		}
	}
	*/

	void RenderToTexturePass::Resize(unsigned int width, unsigned int height)
	{
		/*
		auto& d3dDevice = renderer->d3dDevice;

		screenViewport = {
			.TopLeftX = 0.0f, .TopLeftY = 0.0f,
			.Width = static_cast<float>(width), .Height = static_cast<float>(height),
			.MinDepth = 0.0f, .MaxDepth = 1.0f
		};
		scissorRect = {
			.left = 0L, .top = 0L,
			.right = static_cast<long>(width),
			.bottom = static_cast<long>(height)
		};

		for (auto rtt : renderToTexture)
		{
			rtt->Resize(width, height);
			D3D12_SHADER_RESOURCE_VIEW_DESC rttSRVDesc = {
				.Format = rtt->format,
				.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D,
				.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
				.Texture2D = {.MostDetailedMip = 0, .MipLevels = 1U, .ResourceMinLODClamp = 0.0f },
			};
			d3dDevice->CreateShaderResourceView(rtt->renderToTexture, &rttSRVDesc, rtt->cpuTextureHandle);
		}

		if (depthStencilFormat != DXGI_FORMAT_UNKNOWN)
		{
			UpdateDepthStencilView(d3dDevice, depthStencilViewDescriptorHeap, depthStencilTexture, depthStencilFormat, width, height);
			CCNAME_D3D12_OBJECT_N(depthStencilTexture, name);

			AllocCSUDescriptor(cpuDepthStencilTextureHandle, gpuDepthStencilTextureHandle);

			D3D12_SHADER_RESOURCE_VIEW_DESC depthStencilSRVDesc = {
				.Format = JRenderer::depthFormatSRVConversion.contains(depthStencilFormat) ? JRenderer::depthFormatSRVConversion.at(depthStencilFormat) : depthStencilFormat,
				.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D,
				.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
				.Texture2D = {.MostDetailedMip = 0, .MipLevels = 1U, .ResourceMinLODClamp = 0.0f },
			};

			d3dDevice->CreateShaderResourceView(depthStencilTexture, &depthStencilSRVDesc, cpuDepthStencilTextureHandle);
		}
		*/
	}
}