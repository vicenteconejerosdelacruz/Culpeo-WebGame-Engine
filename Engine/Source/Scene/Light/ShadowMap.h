#pragma once
// #include <DeviceUtils/RenderPass/RenderToTexturePass.h>

using namespace DeviceUtils;
namespace Scene {

	inline static const unsigned int shadowMapAtlasSize = 4096U;

	struct ShadowNode
	{
		int x, y, width, height;
		bool filled = false;
		// Punteros a los sub-nodos hijos si este nodo se divide
		ShadowNode* child[2] = { nullptr, nullptr };

		~ShadowNode()
		{
			delete child[0];
			delete child[1];
		}

		void Reset(int newX, int newY, int w, int h) {
			delete child[0];
			delete child[1];
			child[0] = nullptr;
			child[1] = nullptr;
			x = newX;
			y = newY;
			width = w;
			height = h;
			filled = false;
		}

		ShadowNode* Insert(int w, int h)
		{
			// Si ya tiene hijos, intentamos insertar recursivamente en ellos
			if (child[0] && child[1]) {
				ShadowNode* newNode = child[0]->Insert(w, h);
				if (newNode) return newNode;
				return child[1]->Insert(w, h);
			}

			// Si este nodo ya está ocupado, salir
			if (filled) return nullptr;

			// Si el rectángulo no entra en este nodo, salir
			if (w > width || h > height) return nullptr;

			// Si encaja perfectamente, marcamos como ocupado
			if (w == width && h == height) {
				filled = true;
				return this;
			}

			// Si sobra espacio, dividimos el nodo en dos (Guillotine cut)
			int dw = width - w;
			int dh = height - h;

			child[0] = new ShadowNode();
			child[1] = new ShadowNode();

			if (dw > dh) {
				// Dividir verticalmente
				child[0]->x = x;
				child[0]->y = y;
				child[0]->width = w;
				child[0]->height = height;

				child[1]->x = x + w;
				child[1]->y = y;
				child[1]->width = width - w;
				child[1]->height = height;
			} else {
				// Dividir horizontalmente
				child[0]->x = x;
				child[0]->y = y;
				child[0]->width = width;
				child[0]->height = h;

				child[1]->x = x;
				child[1]->y = y + h;
				child[1]->width = width;
				child[1]->height = height - h;
			}

			// Insertar recursivamente en el primer hijo recién creado
			return child[0]->Insert(w, h);
		}
	};

	struct ShadowAtlasPacker {
		int atlasSize;
		ShadowNode root;

		ShadowAtlasPacker(int size) : atlasSize(size) {
			root = { 0, 0, size, size, false, {nullptr, nullptr} };
		}

		bool Pack(std::vector<LightID>& requests);
	};

	void CreateLightsShadowMaps(SceneUnitId id);
	RenderPassInstanceID GetShadowMapAtlasRenderPass(SceneUnitId id);
	TextureInstanceID GetShadowMapAtlasTexture(SceneUnitId id);
	// UniformBufferID GetShadowMapAtlasUniformBuffer(SceneUnitId id);
	void WriteAtlasUniformBuffer(SceneUnitId id, unsigned int frame);
};

