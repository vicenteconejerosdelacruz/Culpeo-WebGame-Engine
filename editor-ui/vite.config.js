import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";

const emrunTarget = "http://localhost:6931";

export default defineConfig({
  plugins: [react()],
  base: "./",
  server: {
    port: 5173,
    headers: {
      "Cross-Origin-Opener-Policy": "same-origin",
      "Cross-Origin-Embedder-Policy": "require-corp",
    },
    proxy: {
      "/CulpeoEngine.js": { target: emrunTarget, changeOrigin: true },
      "/CulpeoEngine.wasm": { target: emrunTarget, changeOrigin: true },
      "/CulpeoEngine.data": { target: emrunTarget, changeOrigin: true },
      "/CulpeoEngine.worker.js": { target: emrunTarget, changeOrigin: true },
      // Ajusta estas rutas según cómo organices tus carpetas de assets:
      "/Assets": { target: emrunTarget, changeOrigin: true },
      "/Levels": { target: emrunTarget, changeOrigin: true },
      "/Shaders": { target: emrunTarget, changeOrigin: true },
      "/Templates": { target: emrunTarget, changeOrigin: true },
    },
  },
  // ...
});