#include "Renderer.h"
#include <DeviceUtils/WebGpuDevice/Builder.h>
#include <RenderPass/RenderPass.h>
#include <Camera/Camera.h>
#include <emscripten.h>

extern std::unique_ptr<JRenderer> renderer;
extern RECT hWndRect;

//Create the WebGPU instance, adapter, device, and queue
void JRenderer::Initialize() {

	instance = DeviceUtils::CreateInstance();
	adapter = DeviceUtils::GetAdapter(instance);
	device = DeviceUtils::CreateDevice(instance, adapter);
    queue = device.GetQueue();
}

void JRenderer::CreateWindow()
{
    if (!glfwInit())
        return;

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    // 1. Obtenemos las dimensiones físicas reales del canvas desde JavaScript (con soporte de Pixel Ratio)
    int canvasWidth = EM_ASM_INT({
        var canvas = document.getElementById('canvas') || document.querySelector('canvas');
        if (!canvas) return 512;
        var dpr = window.devicePixelRatio || 1;
        // Opcional: aseguramos que el tamaño interno del canvas coincida con su renderizado CSS * DPR
        var displayWidth = Math.round(canvas.clientWidth * dpr);
        var displayHeight = Math.round(canvas.clientHeight * dpr);
        if (canvas.width !== displayWidth || canvas.height !== displayHeight) {
            canvas.width = displayWidth;
            canvas.height = displayHeight;
        }
        return canvas.width;
    });

    int canvasHeight = EM_ASM_INT({
        var canvas = document.getElementById('canvas') || document.querySelector('canvas');
        if (!canvas) return 512;
        var dpr = window.devicePixelRatio || 1;
        return Math.round(canvas.clientHeight * dpr);
    });

    // 2. Creamos la ventana de GLFW usando las dimensiones exactas del canvas físico
    window = glfwCreateWindow(canvasWidth, canvasHeight, "WebGPU window", nullptr, nullptr);

    // 3. Registrar el callback para cuando el navegador cambie de tamaño el canvas
    glfwSetFramebufferSizeCallback(window, [](GLFWwindow* win, int width, int height) {
        hWndRect.right = width;
        hWndRect.bottom = height;
        renderer->ResizeSwapChain(width, height);
    });
    
    glfwGetFramebufferSize(window, &windowWidth, &windowHeight);
    hWndRect.right = windowWidth;
    hWndRect.bottom = windowHeight;
}

void JRenderer::ResizeSwapChain(int width, int height)
{
    if (width == 0 || height == 0) return; // Evitar tamaños inválidos si se minimiza

    windowWidth = width;
    windowHeight = height;
    hWndRect.right = width;
    hWndRect.bottom = height;
    // PrintRect("hWndRect", hWndRect);
    ConfigureSurface(windowWidth, windowHeight);
    if(swapChainPass)
        swapChainPass->Resize(width,height);

    RenderPass::Resize(width, height);
}

void JRenderer::CreateSurface()
{
    surface = DeviceUtils::CreateSurface(instance, window);
    ConfigureSurface(windowWidth, windowHeight);
}

void JRenderer::ConfigureSurface(uint32_t width, uint32_t height) {
    if (width == 0 || height == 0 || !surface) return; // Evitar tamaños inválidos si se minimiza

    wgpu::SurfaceCapabilities capabilities;
    surface.GetCapabilities(adapter, &capabilities);
    format = capabilities.formats[0];

    screenViewport = { 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f };
	scissorRect = {0, 0, static_cast<long>(width), static_cast<long>(height) };

    wgpu::SurfaceConfiguration config{.device = device,
                                      .format = format,
                                      .width = width,
                                      .height = height,
                                      .alphaMode = wgpu::CompositeAlphaMode::Auto,
                                      .presentMode = wgpu::PresentMode::Fifo
                                  };
    surface.Configure(&config);
}

void JRenderer::CreateSwapChainPass()
{
	using namespace Templates;
	swapChainPass = CreateRenderPassInstance(0ULL, CameraID(), GetRenderPassUUIDByName("simplePass"), 0);
}

unsigned int JRenderer::GetBackBufferIndex()
{
	return backBufferIndex;
}
