#include "AssetStream.h"
#include <emscripten.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

namespace {
    std::mutex g_vfsCacheMutex;

    // Convierte virtualPath a una ruta limpia dentro del VFS de Emscripten
    fs::path toVfsPath(const std::string& virtualPath) {
        std::string clean = virtualPath;
        if (!clean.empty() && clean.front() == '/') {
            clean.erase(clean.begin());
        }
        fs::path p(clean);
        return fs::path("/vfs_cache") / p.lexically_normal();
    }

    // Resuelve una URL válida para el servidor web a partir de virtualPath
    std::string toDownloadUrl(const std::string& virtualPath) {
        if (virtualPath.rfind("http://", 0) == 0 || virtualPath.rfind("https://", 0) == 0) {
            return virtualPath;
        }
        if (!virtualPath.empty() && virtualPath.front() == '/') {
            return virtualPath;
        }
        return "/" + virtualPath;
    }

    bool readVfsFile(const fs::path& vfsPath, std::string& outContent) {
        std::error_code ec;
        if (!fs::exists(vfsPath, ec) || !fs::is_regular_file(vfsPath, ec)) {
            return false;
        }

        std::ifstream file(vfsPath, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            return false;
        }

        const auto size = file.tellg();
        if (size < 0) {
            return false;
        }

        outContent.resize(static_cast<size_t>(size));
        if (size > 0) {
            file.seekg(0, std::ios::beg);
            if (!file.read(outContent.data(), size)) {
                return false;
            }
        }
        return true;
    }

    bool writeVfsFile(const fs::path& vfsPath, const std::string& content) {
        std::error_code ec;
        const fs::path parent = vfsPath.parent_path();
        if (!parent.empty()) {
            fs::create_directories(parent, ec);
        }

        std::ofstream file(vfsPath, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) {
            return false;
        }

        if (!content.empty()) {
            file.write(content.data(), static_cast<std::streamsize>(content.size()));
        }
        file.flush();
        return file.good();
    }
} // namespace

// Implementación de EM_JS (SOLO EN EL .CPP)
EM_JS(int, js_download_asset_to_buffer, (const char* url, uint8_t** outData, int* outSize), {
    const urlStr = UTF8ToString(url);

    try {
        var xhr = new XMLHttpRequest();
        xhr.open('GET', urlStr, false); // Síncrono en Worker
        xhr.responseType = 'arraybuffer';
        xhr.send();

        if (xhr.status === 200) {
            const arrayBuffer = xhr.response;
            const length = arrayBuffer.byteLength;

            if (length === 0) {
                setValue(outData, 0, '*');
                setValue(outSize, 0, 'i32');
                return 1;
            }

            const ptr = _malloc(length);
            if (!ptr) return 0;

            HEAPU8.set(new Uint8Array(arrayBuffer), ptr);

            setValue(outData, ptr, '*');
            setValue(outSize, length, 'i32');

            return 1;
        } else {
            console.error("[AssetStream] Error HTTP:", xhr.status, xhr.statusText, "para la URL:", urlStr);
        }
    } catch (e) {
        console.error("[AssetStream] Excepción en XHR:", e);
    }
    return 0;
});

AssetStream::AssetStream(const std::string& virtualPath) {
    const fs::path vfsPath = toVfsPath(virtualPath);
    std::string content;

    {
        std::lock_guard<std::mutex> lock(g_vfsCacheMutex);

        // 1. Verificar si ya existe en el VFS
        if (readVfsFile(vfsPath, content)) {
            // std::cout << vfsPath << " in filesystem" << std::endl;
            m_stream = std::istringstream(content, std::ios::binary);
            return;
        }

        // 2. Si no existe, descargar desde el servidor web
        const std::string downloadUrl = toDownloadUrl(virtualPath);
        uint8_t* bufferPtr = nullptr;
        int bufferSize = 0;

        const int success = js_download_asset_to_buffer(downloadUrl.c_str(), &bufferPtr, &bufferSize);
        if (!success) {
            std::cerr << "[AssetStream] No se pudo descargar el archivo: " << downloadUrl << std::endl;
            m_stream.setstate(std::ios::failbit);
            return;
        }

        if (bufferPtr && bufferSize > 0) {
            content.assign(reinterpret_cast<char*>(bufferPtr), bufferSize);
            free(bufferPtr);
        }

        // 3. Grabar en el VFS para futuras lecturas
        if (!writeVfsFile(vfsPath, content)) {
            std::cerr << "[AssetStream] Advertencia: no se pudo guardar en VFS: " << vfsPath << std::endl;
        }
    }

    m_stream = std::istringstream(content, std::ios::binary);
}