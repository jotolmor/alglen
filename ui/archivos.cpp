#include "archivos.h"

#include <windows.h>

#include <vector>

#include "utf8.h"

namespace ui {

bool leerArchivoTexto(const std::wstring& ruta, std::string& contenido) {
    HANDLE h = CreateFileW(ruta.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER tam;
    if (!GetFileSizeEx(h, &tam) || tam.QuadPart > 64 * 1024 * 1024) {
        CloseHandle(h);
        return false;
    }
    std::string datos((size_t)tam.QuadPart, '\0');
    size_t leido = 0;
    while (leido < datos.size()) {
        DWORD n = 0;
        if (!ReadFile(h, &datos[leido], (DWORD)(datos.size() - leido), &n, nullptr) || n == 0) break;
        leido += n;
    }
    CloseHandle(h);
    datos.resize(leido);
    if (datos.size() >= 3 && (unsigned char)datos[0] == 0xEF && (unsigned char)datos[1] == 0xBB &&
        (unsigned char)datos[2] == 0xBF)
        datos.erase(0, 3);
    // UTF-8 valido? si no, asumir Windows-1252
    if (!datos.empty() && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, datos.data(), (int)datos.size(), nullptr, 0) == 0) {
        int n = MultiByteToWideChar(1252, 0, datos.data(), (int)datos.size(), nullptr, 0);
        std::wstring w((size_t)std::max(n, 0), L'\0');
        if (n > 0) MultiByteToWideChar(1252, 0, datos.data(), (int)datos.size(), &w[0], n);
        datos = aUtf8(w);
    }
    // "\r\n" y "\r" -> "\n"
    std::string r;
    r.reserve(datos.size());
    for (size_t i = 0; i < datos.size(); ++i) {
        if (datos[i] == '\r') {
            r.push_back('\n');
            if (i + 1 < datos.size() && datos[i + 1] == '\n') ++i;
        } else {
            r.push_back(datos[i]);
        }
    }
    contenido.swap(r);
    return true;
}

bool escribirArchivoTexto(const std::wstring& ruta, const std::string& contenido) {
    std::string salida;
    salida.reserve(contenido.size() + contenido.size() / 20);
    for (char c : contenido) {
        if (c == '\n') salida += "\r\n";
        else if (c != '\r') salida.push_back(c);
    }
    HANDLE h = CreateFileW(ruta.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    size_t escrito = 0;
    bool ok = true;
    while (escrito < salida.size()) {
        DWORD n = 0;
        if (!WriteFile(h, salida.data() + escrito, (DWORD)(salida.size() - escrito), &n, nullptr) || n == 0) {
            ok = false;
            break;
        }
        escrito += n;
    }
    CloseHandle(h);
    return ok;
}

std::wstring nombreDeArchivo(const std::wstring& ruta) {
    size_t p = ruta.find_last_of(L"\\/");
    return p == std::wstring::npos ? ruta : ruta.substr(p + 1);
}

std::wstring carpetaDelEjecutable() {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof buf / sizeof buf[0]));
    std::wstring r(buf, n);
    size_t p = r.find_last_of(L"\\/");
    return p == std::wstring::npos ? L".\\" : r.substr(0, p + 1);
}

bool existeArchivo(const std::wstring& ruta) {
    DWORD a = GetFileAttributesW(ruta.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

}  // namespace ui
