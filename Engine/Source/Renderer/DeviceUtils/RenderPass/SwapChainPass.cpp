// #include "pch.h"
#include "SwapChainPass.h"
#include <Scene.h>
#include <Renderer.h>
// #include <DirectXHelper.h>
// #include <DeviceUtils/RenderTarget/RenderTarget.h>
// #include <DeviceUtils/DescriptorHeap/DescriptorHeap.h>
// #include <DeviceUtils/RenderToTexture/RenderToTexture.h>
// #include <NoStd.h>
// #if defined(_DEVELOPMENT)
// #include <pix3.h>
// #endif

extern std::unique_ptr<JRenderer> renderer;

namespace DeviceUtils
{
	static std::unordered_map<SwapChainPassID, std::unique_ptr<SwapChainPass>> swapChainPasses;

	std::unique_ptr<SwapChainPass>& GetSwapChainPass(JUUID uuid)
	{
		return swapChainPasses.at(uuid);
	}

	SwapChainPassID CreateSwapChainPass(const std::string name, wgpu::TextureFormat depthStencilFormat)
	{
		SwapChainPassID swapChainPassId = getUUID();

		std::unique_ptr<SwapChainPass> swapChainPass = std::make_unique<SwapChainPass>();
		swapChainPass->name = name;
		swapChainPass->screenViewport = renderer->screenViewport;
		swapChainPass->scissorRect = renderer->scissorRect;
		swapChainPass->width = static_cast<unsigned int>(abs(renderer->scissorRect.right - renderer->scissorRect.left));
		swapChainPass->height = static_cast<unsigned int>(abs(renderer->scissorRect.bottom - renderer->scissorRect.top));

		// if (JRenderer::depthFallback.contains(depthStencilFormat) && !renderer->d32FSupported)
		// 	depthStencilFormat = JRenderer::depthFallback.at(depthStencilFormat);

		swapChainPass->depthStencilFormat = depthStencilFormat;
		if (depthStencilFormat != wgpu::TextureFormat::Undefined)
		{
			std::cout << "Creating depth texture for swap chain pass " << name << " with format " << static_cast<int>(depthStencilFormat) << std::endl;
			wgpu::TextureDescriptor depthDesc = {};
			depthDesc.usage = wgpu::TextureUsage::RenderAttachment;
			depthDesc.dimension = wgpu::TextureDimension::e2D;
			depthDesc.size = {static_cast<uint32_t>(renderer->windowWidth), static_cast<uint32_t>(renderer->windowHeight), 1};
			depthDesc.format = depthStencilFormat;

			swapChainPass->depthTexture = renderer->GetDevice().CreateTexture(&depthDesc);
			swapChainPass->depthTextureView = swapChainPass->depthTexture.CreateView();
		}

		swapChainPasses.insert_or_assign(swapChainPassId, std::move(swapChainPass));
		return swapChainPassId;
	}

	void DeleteSwapChainPass(SwapChainPassID swapChainPassId)
	{
		// swapChainPassId->ReleaseResources();
		swapChainPasses.erase(swapChainPassId);
	}

	void SwapChainPass::Pass(SceneUnitId unit, wgpu::CommandEncoder& encoder, std::function<void(SceneUnitId, wgpu::RenderPassEncoder&)> renderCallback, bool clearRTV, XMVECTORF32 clearColor)
	{
		wgpu::SurfaceTexture surfaceTexture;
		renderer->surface.GetCurrentTexture(&surfaceTexture);
	
		// Validación de seguridad para evitar crashes si la ventana se minimiza o invalida
		if (!surfaceTexture.texture) {
			return;
		}

		wgpu::RenderPassEncoder pass = BeginRenderPass(unit, surfaceTexture, encoder, clearRTV, clearColor);
		renderCallback(unit, pass);
		EndRenderPass(unit, pass);
	}

	wgpu::RenderPassEncoder SwapChainPass::BeginRenderPass(SceneUnitId unit, wgpu::SurfaceTexture surfaceTexture, wgpu::CommandEncoder& encoder, bool clearRTV, XMVECTORF32 clearColor)
	{
		wgpu::TextureView view = surfaceTexture.texture.CreateView();
		wgpu::RenderPassColorAttachment attachment{ .view = view, .loadOp = (clearRTV ? wgpu::LoadOp::Clear : wgpu::LoadOp::Load), .storeOp = wgpu::StoreOp::Store};
		
		if(clearRTV)
		{
			attachment.clearValue = ToWGPUColor(clearColor);
		}

		wgpu::RenderPassDescriptor renderpass{.colorAttachmentCount = 1, .colorAttachments = &attachment};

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
	
	/*
	void SwapChainPass::CopyFromRenderToTexture(SceneUnitId unit, JUUID RenderToTextureID)
	{
		using namespace Scene;
		auto& sceneUnit = GetSceneUnit(unit);

		unsigned int frame = sceneUnit->Frame();
		auto& commandList = sceneUnit->GetCommandList();
		auto& backBuffer = renderTargets[frame];

		auto& renderToTexture = GetRenderToTexture(RenderToTextureID);
		auto& rtt = renderToTexture->renderToTexture;

		std::vector<CD3DX12_RESOURCE_BARRIER> hold = {
			CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_DEST),
			CD3DX12_RESOURCE_BARRIER::Transition(rtt, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE),
		};
		commandList->ResourceBarrier((unsigned int)hold.size(), hold.data());

		D3D12_TEXTURE_COPY_LOCATION src = { .pResource = backBuffer, .Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, .SubresourceIndex = 0U };
		D3D12_TEXTURE_COPY_LOCATION dst = { .pResource = renderToTexture->renderToTexture, .Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, .SubresourceIndex = 0U };
		commandList->CopyTextureRegion(&src, 0, 0, 0, &dst, nullptr);

		std::vector<CD3DX12_RESOURCE_BARRIER> release = {
			CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_RENDER_TARGET),
			CD3DX12_RESOURCE_BARRIER::Transition(rtt, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE),
		};
		commandList->ResourceBarrier((unsigned int)release.size(), release.data());
	}
	*/
	
	void SwapChainPass::EndRenderPass(SceneUnitId unit, wgpu::RenderPassEncoder &pass)
	{
		pass.PopDebugGroup();
		pass.End();
	}
	
	/*
	void SwapChainPass::ReleaseResources()
	{
		renderTargets.clear();
	}
	*/
	
	void SwapChainPass::Resize(unsigned int width, unsigned int height)
	{
		screenViewport = renderer->screenViewport;
		scissorRect = renderer->scissorRect;
		width = static_cast<unsigned int>(abs(renderer->scissorRect.right - renderer->scissorRect.left));
		height = static_cast<unsigned int>(abs(renderer->scissorRect.bottom - renderer->scissorRect.top));

		if (depthStencilFormat != wgpu::TextureFormat::Undefined)
		{
			std::cout << "Resizing depth texture for swap chain pass " << name << " with format " << static_cast<int>(depthStencilFormat) << std::endl;

			depthTextureView = nullptr;
			depthTexture = nullptr;

			wgpu::TextureDescriptor depthDesc = {};
			depthDesc.usage = wgpu::TextureUsage::RenderAttachment;
			depthDesc.dimension = wgpu::TextureDimension::e2D;
			depthDesc.size = {static_cast<uint32_t>(renderer->windowWidth), static_cast<uint32_t>(renderer->windowHeight), 1};
			depthDesc.format = depthStencilFormat;

			depthTexture = renderer->GetDevice().CreateTexture(&depthDesc);
			depthTextureView = depthTexture.CreateView();
		}

		/*
		using namespace std;
		this->width = width;
		this->height = height;
		unsigned int bufferCount = renderer->numFrames;
		nostd::VecN_push_back(bufferCount, renderTargets);
		UpdateRenderTargetViews(renderer->d3dDevice, renderer->swapChain, rtvDescriptorHeap->descriptorHeap, renderTargets.data(), bufferCount);
		for (unsigned int i = 0U; i < bufferCount; i++)
		{
			std::string passName = name + "[" + std::to_string(i) + "]";
			CCNAME_D3D12_OBJECT_N(renderTargets[i], passName);
		}
		screenViewport = renderer->screenViewport;
		screenViewport.Width = min(static_cast<float>(width), screenViewport.Width);
		screenViewport.Height = min(static_cast<float>(height), screenViewport.Height);
		scissorRect = renderer->scissorRect;
		scissorRect.right = min(static_cast<LONG>(width), scissorRect.right);
		scissorRect.bottom = min(static_cast<LONG>(height), scissorRect.bottom);
		*/
	}
}