// Alglen UI - sesion (v0.5): recordar las pestanas, la disposicion y la ventana entre ejecuciones.
// Todo vive en archivos de texto UTF-8 en %APPDATA%\Alglen (NUNCA en el registro):
//   sesion.txt     estado (formato clave=valor, tolerante)
//   ajustes.txt    ajustes (hoy solo recordar_pestanas=1|0)
//   borradores\sinTitulo_N.alg   texto de las pestanas "Sin titulo" con texto sin guardar
// Las funciones nunca lanzan ni muestran errores: devuelven false.
#pragma once
#include <string>
#include <vector>

namespace ui {

constexpr int kVersionSesion = 1;        // version del formato que sabe leer/escribir esta compilacion
constexpr int kMaxPestanasSesion = 50;   // tope de pestanas que se guardan / restauran

// Una pestana de la sesion: un archivo con ruta o un borrador ("Sin titulo" con texto).
struct EntradaSesion {
    bool borrador = false;
    std::wstring ruta;      // archivo (si !borrador)
    std::wstring archivo;   // nombre del borrador dentro de borradores\ (si borrador)
    int numero = 0;         // "Sin titulo N" (si borrador)
    bool conBorrador = false;   // (v0.8) pestana con ruta Y borrador de cambios sin guardar: "archivo" = nombre del borrador
    int base = 0;               // (v0.8) huella del contenido del archivo cuando se abrio/guardo (0 = desconocida)
    int linea = 1, columna = 1;   // cursor (desde 1)
    int scroll = 0;               // primera linea visible (desde 0)
};

struct EstadoSesion {
    std::vector<EntradaSesion> pestanas;   // en el orden de la barra
    int activa = 0;                        // indice en "pestanas"
    bool tieneVentana = false;
    int x = 0, y = 0, ancho = 0, alto = 0; // rectangulo normal (no maximizado), coordenadas de espacio de trabajo
    bool maximizada = false;
    bool tienePaneles = false;
    int splitX = 460, splitYL = 720, splitYR = 700;   // por mil
    bool tieneTema = false;
    bool oscuro = false;
};

// --- formato (puro, sin Windows) ---
std::string serializarSesion(const EstadoSesion& s);
// Lee el texto de sesion.txt. false = vacio, ilegible, sin cabecera o de una version futura (entonces "s" queda vacio).
// Las lineas desconocidas o mal formadas se ignoran una a una.
bool analizarSesion(const std::string& texto, EstadoSesion& s);

// --- archivos ---
std::wstring carpetaSesionPorDefecto();                       // %APPDATA%\Alglen (sin barra final; no la crea)
std::wstring rutaArchivoSesion(const std::wstring& carpeta);  // <carpeta>\sesion.txt
std::wstring carpetaBorradores(const std::wstring& carpeta);  // <carpeta>\borradores
std::wstring nombreBorrador(int numero);                      // "sinTitulo_N.alg"
std::wstring nombreBorradorArchivo(const std::wstring& ruta); // (v0.8) "archivo_<16 hex>.alg": hash de la ruta absoluta sin mayusculas
int huellaTexto(const std::string& texto);                    // (v0.8) huella (1..2^31-1) del contenido; no criptografica

bool escribirAtomico(const std::wstring& ruta, const std::string& contenido);   // .tmp + renombrar; crea las carpetas
bool cargarSesion(const std::wstring& carpeta, EstadoSesion& s);
bool guardarSesionEnDisco(const std::wstring& carpeta, const EstadoSesion& s);
bool leerRecordar(const std::wstring& carpeta);               // por defecto true
bool escribirRecordar(const std::wstring& carpeta, bool recordar);
bool escribirBorrador(const std::wstring& carpeta, const std::wstring& nombre, const std::string& texto);
bool leerBorrador(const std::wstring& carpeta, const std::wstring& nombre, std::string& texto);
std::vector<std::wstring> listarBorradores(const std::wstring& carpeta);   // nombres sinTitulo_*.alg
std::vector<std::wstring> listarBorradoresArchivo(const std::wstring& carpeta);   // (v0.8) nombres archivo_*.alg
void borrarBorrador(const std::wstring& carpeta, const std::wstring& nombre);     // (v0.8) un borrador; no falla si no existe
// Borra todos los borradores (sinTitulo_* y archivo_*) salvo los de "conservar".
void borrarBorradoresExcepto(const std::wstring& carpeta, const std::vector<std::wstring>& conservar);
void borrarSesion(const std::wstring& carpeta);               // sesion.txt y todos los borradores (no ajustes.txt)

// Comprueba que existe un archivo sin esperar mucho: en unidades de red / UNC espera como maximo "ms" y, si una raiz
// ya fallo, no vuelve a esperar por ella en este proceso.
bool existeConTiempo(const std::wstring& ruta, unsigned ms = 2000);

}  // namespace ui
