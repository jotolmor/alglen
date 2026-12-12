#include "sesion.h"

#include <windows.h>
#include <shlobj.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>

#include "archivos.h"
#include "utf8.h"

namespace ui {

// ---------------------------------------------------------------- formato

namespace {

// Entero con signo de un trozo de texto; false si no es un numero limpio.
bool aEntero(const std::string& t, long& v) {
    if (t.empty() || t.size() > 11) return false;
    char* fin = nullptr;
    v = strtol(t.c_str(), &fin, 10);
    return fin && *fin == '\0';
}

long acotar(long v, long a, long b) { return std::max(a, std::min(v, b)); }

// Parte "a,b,c,resto" en n campos numericos + el resto (el resto puede llevar comas: es una ruta).
bool partir(const std::string& v, int n, long* num, std::string& resto) {
    size_t ini = 0;
    for (int i = 0; i < n; ++i) {
        size_t c = v.find(',', ini);
        if (c == std::string::npos || !aEntero(v.substr(ini, c - ini), num[i])) return false;
        ini = c + 1;
    }
    resto = v.substr(ini);
    return true;
}

bool nombreBorradorValido(const std::string& n) {
    if (n.size() < 6 || n.size() > 60) return false;
    if (n.compare(0, 10, "sinTitulo_") != 0) return false;
    if (n.compare(n.size() - 4, 4, ".alg") != 0) return false;
    for (char c : n)
        if (c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') return false;
    return n.find("..") == std::string::npos;
}

// "archivo_" + 16 digitos hexadecimales + ".alg"
bool nombreBorradorArchivoValido(const std::string& n) {
    if (n.size() != 8 + 16 + 4 || n.compare(0, 8, "archivo_") != 0 || n.compare(n.size() - 4, 4, ".alg") != 0) return false;
    for (size_t i = 8; i < 24; ++i)
        if (!((n[i] >= '0' && n[i] <= '9') || (n[i] >= 'a' && n[i] <= 'f'))) return false;
    return true;
}

}  // namespace

std::string serializarSesion(const EstadoSesion& s) {
    std::string r = "Alglen-sesion=" + std::to_string(kVersionSesion) + "\n";
    r += "# Estado de Alglen: se escribe solo. Puedes borrar este archivo sin riesgo.\n";
    int n = (int)s.pestanas.size();
    r += "activa=" + std::to_string(std::max(0, std::min(s.activa, n - 1))) + "\n";
    if (s.tieneTema) r += std::string("tema_oscuro=") + (s.oscuro ? "1" : "0") + "\n";
    if (s.tieneVentana)
        r += "ventana=" + std::to_string(s.x) + "," + std::to_string(s.y) + "," + std::to_string(s.ancho) + "," +
             std::to_string(s.alto) + "," + (s.maximizada ? "1" : "0") + "\n";
    if (s.tienePaneles)
        r += "paneles=" + std::to_string(s.splitX) + "," + std::to_string(s.splitYL) + "," + std::to_string(s.splitYR) + "\n";
    int cuantas = 0;
    for (const auto& e : s.pestanas) {
        if (++cuantas > kMaxPestanasSesion) break;
        std::string pos = std::to_string(e.linea) + "," + std::to_string(e.columna) + "," + std::to_string(e.scroll) + ",";
        if (e.borrador) r += "borrador=" + pos + std::to_string(e.numero) + "," + aUtf8(e.archivo) + "\n";
        else if (e.conBorrador && !e.archivo.empty())
            r += "modificada=" + pos + std::to_string(e.base) + "," + aUtf8(e.archivo) + "," + aUtf8(e.ruta) + "\n";
        else r += "pestana=" + pos + aUtf8(e.ruta) + "\n";
    }
    return r;
}

bool analizarSesion(const std::string& texto, EstadoSesion& s) {
    s = EstadoSesion();
    size_t p = 0;
    bool cabecera = false;
    EstadoSesion t;
    while (p <= texto.size()) {
        size_t f = texto.find('\n', p);
        if (f == std::string::npos) f = texto.size();
        std::string l = texto.substr(p, f - p);
        p = f + 1;
        while (!l.empty() && (l.back() == '\r' || l.back() == ' ' || l.back() == '\t')) l.pop_back();
        if (!l.empty() && (unsigned char)l[0] == 0xEF && l.size() >= 3) l.erase(0, 3);   // BOM suelto
        if (l.empty() || l[0] == '#') continue;
        size_t ig = l.find('=');
        if (ig == std::string::npos) continue;
        std::string k = l.substr(0, ig), v = l.substr(ig + 1);
        long n[5];
        std::string resto;
        if (k == "Alglen-sesion") {
            long ver;
            if (!aEntero(v, ver) || ver < 1 || ver > kVersionSesion) return false;   // ilegible o de una version futura
            cabecera = true;
        } else if (!cabecera) {
            return false;   // sin cabecera valida: no es un archivo nuestro
        } else if (k == "activa") {
            long a;
            if (aEntero(v, a)) t.activa = (int)acotar(a, 0, 100000);
        } else if (k == "tema_oscuro") {
            long a;
            if (aEntero(v, a)) {
                t.tieneTema = true;
                t.oscuro = a != 0;
            }
        } else if (k == "ventana") {
            if (partir(v, 4, n, resto)) {
                long m;
                if (aEntero(resto, m)) {
                    t.tieneVentana = n[2] > 0 && n[3] > 0 && n[2] < 20000 && n[3] < 20000;
                    t.x = (int)acotar(n[0], -30000, 30000);
                    t.y = (int)acotar(n[1], -30000, 30000);
                    t.ancho = (int)n[2];
                    t.alto = (int)n[3];
                    t.maximizada = m != 0;
                }
            }
        } else if (k == "paneles") {
            if (partir(v, 2, n, resto)) {
                long m;
                if (aEntero(resto, m)) {
                    t.tienePaneles = true;
                    t.splitX = (int)acotar(n[0], 100, 900);
                    t.splitYL = (int)acotar(n[1], 100, 900);
                    t.splitYR = (int)acotar(m, 100, 900);
                }
            }
        } else if (k == "pestana" || k == "borrador" || k == "modificada") {
            if (kMaxPestanasSesion <= (int)t.pestanas.size()) continue;
            EntradaSesion e;
            bool borr = k == "borrador", modif = k == "modificada";
            if (!partir(v, borr || modif ? 4 : 3, n, resto) || resto.empty()) continue;
            e.linea = (int)acotar(n[0], 1, 100000000);
            e.columna = (int)acotar(n[1], 1, 100000000);
            e.scroll = (int)acotar(n[2], 0, 100000000);
            e.borrador = borr;
            if (borr) {
                if (!nombreBorradorValido(resto)) continue;
                e.numero = (int)acotar(n[3], 1, 100000);
                e.archivo = aAncha(resto);
            } else if (modif) {
                // "<borrador>,<ruta>": si el nombre del borrador no es valido, la pestana se recuerda como una normal (desde disco)
                size_t c = resto.find(',');
                if (c == std::string::npos || c + 1 >= resto.size()) continue;
                std::string nom = resto.substr(0, c);
                e.ruta = aAncha(resto.substr(c + 1));
                if (nombreBorradorArchivoValido(nom)) {
                    e.conBorrador = true;
                    e.archivo = aAncha(nom);
                    e.base = (int)acotar(n[3], 0, 2147483647L);
                }
            } else {
                e.ruta = aAncha(resto);
            }
            t.pestanas.push_back(e);
        }
        // claves desconocidas: se ignoran
    }
    if (!cabecera) return false;
    s = t;
    return true;
}

// ---------------------------------------------------------------- archivos

namespace {

std::wstring unir(const std::wstring& carpeta, const std::wstring& nombre) {
    if (!carpeta.empty() && carpeta.back() != L'\\' && carpeta.back() != L'/') return carpeta + L"\\" + nombre;
    return carpeta + nombre;
}

bool crearCarpetas(const std::wstring& dir) {
    if (dir.empty()) return false;
    DWORD a = GetFileAttributesW(dir.c_str());
    if (a != INVALID_FILE_ATTRIBUTES) return (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
    size_t p = dir.find_last_of(L"\\/");
    if (p != std::wstring::npos && p > 0 && dir[p - 1] != L':') crearCarpetas(dir.substr(0, p));
    return CreateDirectoryW(dir.c_str(), nullptr) != 0 || GetLastError() == ERROR_ALREADY_EXISTS;
}

}  // namespace

std::wstring carpetaSesionPorDefecto() {
    wchar_t buf[MAX_PATH * 2] = {};
    // primero la variable de entorno %APPDATA% (permite redirigirla); si no existe, la carpeta conocida de Windows
    DWORD n = GetEnvironmentVariableW(L"APPDATA", buf, (DWORD)(sizeof buf / sizeof buf[0]));
    if (n > 0 && n < sizeof buf / sizeof buf[0]) return std::wstring(buf, n) + L"\\Alglen";
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, buf)) && buf[0]) return std::wstring(buf) + L"\\Alglen";
    return carpetaDelEjecutable() + L"datos";
}

std::wstring rutaArchivoSesion(const std::wstring& carpeta) { return unir(carpeta, L"sesion.txt"); }
std::wstring carpetaBorradores(const std::wstring& carpeta) { return unir(carpeta, L"borradores"); }
std::wstring nombreBorrador(int numero) { return L"sinTitulo_" + std::to_wstring(numero) + L".alg"; }

std::wstring nombreBorradorArchivo(const std::wstring& ruta) {
    wchar_t buf[MAX_PATH * 4];
    DWORD n = GetFullPathNameW(ruta.c_str(), (DWORD)(sizeof buf / sizeof buf[0]), buf, nullptr);
    std::wstring abs = (n > 0 && n < sizeof buf / sizeof buf[0]) ? std::wstring(buf, n) : ruta;
    if (!abs.empty()) CharLowerBuffW(&abs[0], (DWORD)abs.size());
    unsigned long long h = 1469598103934665603ULL;   // FNV-1a de 64 bits sobre los caracteres UTF-16
    for (wchar_t c : abs) {
        h ^= (unsigned long long)(unsigned short)c;
        h *= 1099511628211ULL;
    }
    wchar_t hex[32];
    swprintf(hex, 32, L"%016llx", h);
    return std::wstring(L"archivo_") + hex + L".alg";
}

int huellaTexto(const std::string& texto) {
    unsigned h = 2166136261u;   // FNV-1a de 32 bits, recortada a 31 para que quepa en un entero con signo
    for (unsigned char c : texto) {
        h ^= c;
        h *= 16777619u;
    }
    h &= 0x7FFFFFFFu;
    return h == 0 ? 1 : (int)h;
}

bool escribirAtomico(const std::wstring& ruta, const std::string& contenido) {
    size_t p = ruta.find_last_of(L"\\/");
    if (p != std::wstring::npos && !crearCarpetas(ruta.substr(0, p))) return false;
    std::wstring tmp = ruta + L".tmp";
    if (!escribirArchivoTexto(tmp, contenido)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    if (!MoveFileExW(tmp.c_str(), ruta.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

bool cargarSesion(const std::wstring& carpeta, EstadoSesion& s) {
    s = EstadoSesion();
    std::string t;
    if (!leerArchivoTexto(rutaArchivoSesion(carpeta), t)) return false;
    return analizarSesion(t, s);
}

bool guardarSesionEnDisco(const std::wstring& carpeta, const EstadoSesion& s) {
    return escribirAtomico(rutaArchivoSesion(carpeta), serializarSesion(s));
}

bool leerRecordar(const std::wstring& carpeta) {
    std::string t;
    if (!leerArchivoTexto(unir(carpeta, L"ajustes.txt"), t)) return true;
    bool valor = true;
    size_t p = 0;
    while (p < t.size()) {
        size_t f = t.find('\n', p);
        if (f == std::string::npos) f = t.size();
        std::string l = t.substr(p, f - p);
        p = f + 1;
        while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
        if (l.compare(0, 18, "recordar_pestanas=") == 0) valor = l.substr(18) != "0";
    }
    return valor;
}

bool escribirRecordar(const std::wstring& carpeta, bool recordar) {
    return escribirAtomico(unir(carpeta, L"ajustes.txt"), std::string("recordar_pestanas=") + (recordar ? "1" : "0") + "\n");
}

bool escribirBorrador(const std::wstring& carpeta, const std::wstring& nombre, const std::string& texto) {
    return escribirAtomico(unir(carpetaBorradores(carpeta), nombre), texto);
}

bool leerBorrador(const std::wstring& carpeta, const std::wstring& nombre, std::string& texto) {
    return leerArchivoTexto(unir(carpetaBorradores(carpeta), nombre), texto);
}

std::vector<std::wstring> listarBorradores(const std::wstring& carpeta) {
    std::vector<std::wstring> r;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(unir(carpetaBorradores(carpeta), L"sinTitulo_*.alg").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return r;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) r.push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(r.begin(), r.end());
    return r;
}

std::vector<std::wstring> listarBorradoresArchivo(const std::wstring& carpeta) {
    std::vector<std::wstring> r;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(unir(carpetaBorradores(carpeta), L"archivo_*.alg").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return r;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) r.push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(r.begin(), r.end());
    return r;
}

void borrarBorrador(const std::wstring& carpeta, const std::wstring& nombre) {
    if (nombre.empty() || nombre.find_first_of(L"\\/:") != std::wstring::npos) return;
    DeleteFileW(unir(carpetaBorradores(carpeta), nombre).c_str());
}

void borrarBorradoresExcepto(const std::wstring& carpeta, const std::vector<std::wstring>& conservar) {
    std::set<std::wstring> k(conservar.begin(), conservar.end());
    for (const auto& n : listarBorradores(carpeta))
        if (!k.count(n)) DeleteFileW(unir(carpetaBorradores(carpeta), n).c_str());
    for (const auto& n : listarBorradoresArchivo(carpeta))
        if (!k.count(n)) DeleteFileW(unir(carpetaBorradores(carpeta), n).c_str());
}

void borrarSesion(const std::wstring& carpeta) {
    DeleteFileW(rutaArchivoSesion(carpeta).c_str());
    DeleteFileW((rutaArchivoSesion(carpeta) + L".tmp").c_str());
    borrarBorradoresExcepto(carpeta, {});
}

// ---------------------------------------------------------------- existencia con tiempo maximo

namespace {

struct ConsultaExistencia {
    std::wstring ruta;
    volatile LONG refs = 2;    // el hilo y quien espera; el ultimo en soltar libera
    volatile LONG hecho = 0;
    DWORD atributos = INVALID_FILE_ATTRIBUTES;
};

DWORD WINAPI hiloExistencia(LPVOID p) {
    ConsultaExistencia* c = static_cast<ConsultaExistencia*>(p);
    c->atributos = GetFileAttributesW(c->ruta.c_str());
    InterlockedExchange(&c->hecho, 1);
    if (InterlockedDecrement(&c->refs) == 0) delete c;
    return 0;
}

std::set<std::wstring>& raicesCaidas() {
    static std::set<std::wstring> r;
    return r;
}

bool esArchivo(DWORD a) { return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

}  // namespace

bool existeConTiempo(const std::wstring& ruta, unsigned ms) {
    if (ruta.empty()) return false;
    wchar_t buf[MAX_PATH * 4];
    DWORD n = GetFullPathNameW(ruta.c_str(), (DWORD)(sizeof buf / sizeof buf[0]), buf, nullptr);
    std::wstring abs = (n > 0 && n < sizeof buf / sizeof buf[0]) ? std::wstring(buf, n) : ruta;
    // raiz: "\\servidor\recurso" o "X:"
    std::wstring raiz;
    bool remota = false;
    if (abs.compare(0, 2, L"\\\\") == 0 && abs.compare(0, 4, L"\\\\?\\") != 0) {
        size_t a = abs.find(L'\\', 2);
        size_t b = a == std::wstring::npos ? a : abs.find(L'\\', a + 1);
        raiz = abs.substr(0, b);
        remota = true;
    } else if (abs.size() >= 2 && abs[1] == L':') {
        raiz = abs.substr(0, 2) + L"\\";
        remota = GetDriveTypeW(raiz.c_str()) == DRIVE_REMOTE;
    }
    if (!remota) return esArchivo(GetFileAttributesW(abs.c_str()));
    std::wstring clave = raiz;
    CharLowerBuffW(&clave[0], (DWORD)clave.size());
    if (raicesCaidas().count(clave)) return false;
    ConsultaExistencia* c = new ConsultaExistencia();
    c->ruta = abs;
    HANDLE h = CreateThread(nullptr, 0, hiloExistencia, c, 0, nullptr);
    if (!h) {
        delete c;
        return false;
    }
    CloseHandle(h);
    ULONGLONG fin = GetTickCount64() + ms;
    while (!c->hecho && GetTickCount64() < fin) Sleep(10);
    bool ok = c->hecho && esArchivo(c->atributos);
    if (!c->hecho) raicesCaidas().insert(clave);
    if (InterlockedDecrement(&c->refs) == 0) delete c;
    return ok;
}

}  // namespace ui
