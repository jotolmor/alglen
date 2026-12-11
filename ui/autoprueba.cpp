// Alglen UI - autoprueba de la interfaz (alglen.exe --autoprueba <archivo-resultado>)
// Abre la ventana, simula acciones del usuario y escribe OK/FALLO en el archivo indicado.
// Tambien guarda capturas de la ventana junto al archivo (<archivo>.<n>.png).

#include <cstdio>
#include <string>

#include "archivos.h"
#include "comun.h"
#include <shlobj.h>
#include "dibujo_diagrama.h"
#include "ventana.h"

namespace ui {

namespace {

std::string g_log;
int g_fallos = 0;

void marca(bool ok, const std::string& texto) {
    g_log += std::string(ok ? "OK     " : "FALLO  ") + texto + "\n";
    if (!ok) ++g_fallos;
}

bool capturar(HWND h, const std::wstring& ruta) {
    RECT r;
    GetWindowRect(h, &r);
    int w = r.right - r.left, hh = r.bottom - r.top;
    HDC pantalla = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(pantalla);
    HBITMAP bmp = CreateCompatibleBitmap(pantalla, w, hh);
    HGDIOBJ vieja = SelectObject(mem, bmp);
    PrintWindow(h, mem, PW_RENDERFULLCONTENT);
    SelectObject(mem, vieja);
    bool ok = false;
    {
        Gdiplus::Bitmap b(bmp, nullptr);
        UINT n = 0, tam = 0;
        Gdiplus::GetImageEncodersSize(&n, &tam);
        std::vector<char> buf(tam);
        auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
        Gdiplus::GetImageEncoders(n, tam, info);
        for (UINT i = 0; i < n; ++i)
            if (wcscmp(info[i].MimeType, L"image/png") == 0) {
                ok = b.Save(ruta.c_str(), &info[i].Clsid, nullptr) == Gdiplus::Ok;
                break;
            }
    }
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, pantalla);
    return ok;
}

bool esperar(Ventana& v, bool (*cond)(Ventana&), int ms) {
    ULONGLONG fin = GetTickCount64() + (ULONGLONG)ms;
    while (GetTickCount64() < fin) {
        v.procesarMensajes(20);
        if (cond(v)) return true;
    }
    return cond(v);
}

std::wstring textoEditor(Ventana& v) { return aAncha(v.editor_.texto()); }

void ponerCodigo(Ventana& v, const char* utf8) {
    v.editor_.ponerTexto(utf8);
    v.analizar();
}

}  // namespace

int ejecutarAutoprueba(const std::wstring& salida) {
    Ventana* pv = Ventana::crear(SW_SHOWNORMAL, L"");
    if (!pv) return 2;
    Ventana& v = *pv;
    v.procesarMensajes(500);
    int cap = 0;
    auto foto = [&](const char* nombre) {
        std::wstring r = salida + L"." + std::to_wstring(++cap) + L"_" + aAncha(nombre) + L".png";
        v.procesarMensajes(150);
        marca(capturar(v.hwnd_, r), std::string("captura ") + nombre);
    };

    // 1. programa de ejemplo: analisis y diagrama
    ponerCodigo(v,
                "Algoritmo: promedio\n"
                "Pedir al usuario \"\xC2\xBF" "Cu\xC3\xA1ntas notas?\" y guardarlo en cantidad.\n"
                "Poner suma en 0.\n"
                "Para i desde 1 hasta cantidad:\n"
                "    Pedir al usuario \"Nota:\" y guardarlo en nota.\n"
                "    Sumar nota a suma.\n"
                "Calcular promedio como suma entre cantidad.\n"
                "Si promedio es mayor o igual que 5, mostrar \"Aprobado\".\n"
                "Si no, mostrar \"Reprobado\".\n"
                "Mostrar \"El promedio es\", promedio.\n");
    v.procesarMensajes(400);
    {
        bool hayError = false;
        for (const auto& d : v.diagnosticos()) hayError = hayError || d.esError;
        marca(!hayError, "el ejemplo del promedio se analiza sin errores");
        marca(v.diagrama_.hayDiagrama(), "el panel tiene diagrama");
    }
    foto("promedio_editado");

    // 2. el resaltado no ensucia el historial de deshacer
    v.editor_.ponerTexto("Mostrar 1");
    v.procesarMensajes(300);
    SendMessageW(v.editor_.edicion(), EM_SETSEL, 9, 9);
    SendMessageW(v.editor_.edicion(), EM_REPLACESEL, TRUE, (LPARAM)L"2");
    v.procesarMensajes(500);   // deja pasar el repintado con colores
    marca(textoEditor(v) == L"Mostrar 12", "texto tras escribir = Mostrar 12");
    v.editor_.deshacer();
    v.procesarMensajes(100);
    marca(textoEditor(v) == L"Mostrar 1", "deshacer revierte lo escrito (no solo el formato)");
    marca(v.editor_.texto() == "Mostrar 1", "texto UTF-8 sin saltos sobrantes");

    // 3. tildes y enie sobreviven al viaje editor -> UTF-8
    v.editor_.ponerTexto("Mostrar \"a\xC3\xB1o \xC3\xA1\xC3\xA9\xC3\xAD\xC3\xB3\xC3\xBA\".\n");
    marca(v.editor_.texto() == "Mostrar \"a\xC3\xB1o \xC3\xA1\xC3\xA9\xC3\xAD\xC3\xB3\xC3\xBA\".\n", "UTF-8 con tildes y enie intacto");

    // 4. ejecutar con entrada (F5)
    ponerCodigo(v, "Pedir al usuario \"Nombre:\" y guardarlo en n.\nMostrar \"Hola\", n.\n");
    v.comandoEjecutar();
    marca(esperar(v, [](Ventana& x) { return x.consola_.esperandoEntrada(); }, 4000), "F5: aparece el campo de entrada de la consola");
    foto("esperando_entrada");
    SetWindowTextW(v.consola_.campo(), L"Ángel");
    SendMessageW(v.consola_.campo(), WM_CHAR, L'\r', 0);
    marca(esperar(v, [](Ventana& x) { return !x.hayEjecucion(); }, 4000), "F5: la ejecucion termina tras el Enter");
    std::wstring con = v.consola_.textoPlano();
    marca(con.find(L"Hola Ángel") != std::wstring::npos, "la consola muestra 'Hola Ángel'");
    foto("tras_ejecutar");

    // 5. paso a paso
    ponerCodigo(v, "Poner x en 1.\nPoner y en 2.\nMostrar x + y.\n");
    v.comandoPaso();   // inicia, en pausa en la primera instruccion
    v.procesarMensajes(300);
    marca(v.hayEjecucion(), "F10: sesion paso a paso iniciada");
    v.comandoPaso();
    v.procesarMensajes(200);
    v.comandoPaso();
    v.procesarMensajes(300);
    marca(ListView_GetItemCount(v.variables_.lista()) == 2, "F10: la tabla muestra las 2 variables tras 2 pasos");
    foto("paso_a_paso");
    v.comandoPaso();
    esperar(v, [](Ventana& x) { return !x.hayEjecucion(); }, 3000);
    marca(v.consola_.textoPlano().find(L"3") != std::wstring::npos, "F10: la salida llega a la consola");
    v.detener(false);

    // 6. detener un bucle infinito
    // (un bucle que solo suma termina por el limite de pasos del interprete; este espera datos para siempre)
    ponerCodigo(v, "Poner x en 0.\nMientras verdadero:\n    Pedir al usuario \"Dato:\" y guardarlo en d.\n    Sumar 1 a x.\n");
    v.comandoEjecutar();
    v.procesarMensajes(400);
    marca(v.hayEjecucion() && v.consola_.esperandoEntrada(), "bucle con lectura: queda esperando sin congelar la UI");
    v.detener(true);
    marca(!v.hayEjecucion(), "Detener cancela la ejecucion");

    // 7. error: marcado en el editor y mensaje en consola
    ponerCodigo(v, "Mostrar \"hola\".\nHacer algo muy raro aqui.\n");
    v.procesarMensajes(300);
    bool hayError = false;
    for (const auto& d : v.diagnosticos()) hayError = hayError || d.esError;
    marca(hayError, "frase desconocida produce un diagnostico");
    marca(!v.editor_.mensajeDeLinea(2).empty(), "la linea 2 queda marcada en el editor");
    v.comandoEjecutar();
    v.procesarMensajes(300);
    marca(v.consola_.textoPlano().find(L"Línea 2") != std::wstring::npos, "la consola muestra el error con su linea");
    foto("error");

    // 8. autocompletado
    v.editor_.ponerTexto("Mos");
    SetFocus(v.editor_.edicion());
    SendMessageW(v.editor_.edicion(), EM_SETSEL, 3, 3);
    v.editor_.autocompletar();
    v.procesarMensajes(150);
    marca(v.editor_.popupVisible(), "Ctrl+Espacio abre la lista de autocompletado");
    {
        std::wstring r = salida + L".autocompletar_lista.png";
        marca(v.editor_.popup() && capturar(v.editor_.popup(), r), "captura de la lista emergente");
    }
    SendMessageW(v.editor_.edicion(), WM_KEYDOWN, VK_ESCAPE, 0);
    marca(!v.editor_.popupVisible(), "Esc cierra la lista");

    // 9. exportar PNG
    ponerCodigo(v, "Poner x en 1.\nSi x es mayor que 0, mostrar \"positivo\".\n");
    v.procesarMensajes(300);
    std::wstring png = salida + L".diagrama.png";
    marca(v.diagrama_.exportarPNG(png) && existeArchivo(png), "exporta el diagrama a PNG");

    // 10. tema oscuro
    SendMessageW(v.hwnd_, WM_COMMAND, ID_VER_TEMA_OSCURO, 0);
    v.procesarMensajes(300);
    foto("tema_oscuro");
    SendMessageW(v.hwnd_, WM_COMMAND, ID_VER_TEMA_OSCURO, 0);

    // 11. limite de pasos: un bucle infinito sin lecturas acaba con un error legible
    ponerCodigo(v, "Poner x en 0.\nMientras verdadero:\n    Sumar 1 a x.\n");
    v.comandoEjecutar();
    esperar(v, [](Ventana& x) { return !x.hayEjecucion(); }, 15000);
    marca(!v.hayEjecucion(), "bucle infinito: termina por el limite del interprete");
    marca(v.consola_.textoPlano().find(L"Error") != std::wstring::npos, "bucle infinito: la consola muestra el error");
    foto("bucle_infinito");

    // 12. guardar y reabrir conserva tildes y enie
    {
        std::wstring tmp = salida + L".tmp.alg";
        const char* codigo = "Algoritmo: a\xC3\xB1o \xC3\xA1\xC3\xA9\xC3\xAD\xC3\xB3\xC3\xBA\nMostrar \"ni\xC3\xB1o\".\n";
        v.editor_.ponerTexto(codigo);
        marca(v.guardarEn(tmp), "guardar escribe el archivo");
        v.editor_.ponerTexto("");
        marca(v.abrirArchivo(tmp), "abrir lee el archivo");
        marca(v.editor_.texto() == codigo, "guardar y abrir conserva tildes y enie (UTF-8)");
        DeleteFileW(tmp.c_str());
    }

    // 12b. arrastrar y soltar un .alg: sobre la ventana (WM_DROPFILES) y sobre el editor (EN_DROPFILES)
    {
        std::wstring tmp = salida + L".drop.alg";
        marca(v.guardarEn(tmp), "soltar: preparar archivo");   // deja el editor limpio
        auto crearDrop = [&](const std::wstring& ruta) {
            size_t bytes = sizeof(DROPFILES) + (ruta.size() + 2) * sizeof(wchar_t);
            HGLOBAL g = GlobalAlloc(GHND, bytes);
            DROPFILES* df = reinterpret_cast<DROPFILES*>(GlobalLock(g));
            df->pFiles = sizeof(DROPFILES);
            df->fWide = TRUE;
            memcpy(reinterpret_cast<char*>(df) + sizeof(DROPFILES), ruta.c_str(), ruta.size() * sizeof(wchar_t));
            GlobalUnlock(g);
            return g;
        };
        v.editor_.ponerTexto("");
        v.editor_.marcarLimpio();
        SendMessageW(v.hwnd_, WM_DROPFILES, (WPARAM)crearDrop(tmp), 0);
        marca(v.editor_.texto().find("Mostrar") != std::string::npos, "soltar sobre la ventana abre el archivo");

        v.editor_.ponerTexto("");
        v.editor_.marcarLimpio();
        HGLOBAL g2 = crearDrop(tmp);
        ENDROPFILES nd = {};
        nd.nmhdr.hwndFrom = v.editor_.edicion();
        nd.nmhdr.idFrom = 1;
        nd.nmhdr.code = EN_DROPFILES;
        nd.hDrop = (HANDLE)g2;
        LRESULT r = SendMessageW(v.editor_.hwnd(), WM_NOTIFY, 1, (LPARAM)&nd);
        v.procesarMensajes(300);
        marca(r == 1, "soltar sobre el editor: se gestiona (el control no inserta la ruta)");
        marca(v.editor_.texto().find("Mostrar") != std::string::npos, "soltar sobre el editor abre el archivo");
        GlobalFree(g2);
        DeleteFileW(tmp.c_str());
    }

    // 13. divisor arrastrable
    {
        RECT antes, despues;
        GetWindowRect(v.editor_.hwnd(), &antes);
        RECT d = v.divisorVertical();
        LPARAM inicio = MAKELPARAM(d.left + 2, d.top + 60);
        SendMessageW(v.hwnd_, WM_LBUTTONDOWN, MK_LBUTTON, inicio);
        SendMessageW(v.hwnd_, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(d.left + 202, d.top + 60));
        SendMessageW(v.hwnd_, WM_LBUTTONUP, 0, MAKELPARAM(d.left + 202, d.top + 60));
        GetWindowRect(v.editor_.hwnd(), &despues);
        marca(despues.right - despues.left > antes.right - antes.left + 100, "arrastrar el divisor ensancha el editor");
    }

    // 14. ventanas auxiliares: codigo exportado y frases disponibles
    ponerCodigo(v, "Poner x en 5.\nMostrar \"x vale\", x.\n");
    v.comandoMenu(ID_EXPORTAR_CPP);
    v.procesarMensajes(300);
    if (HWND w = FindWindowW(L"AlglenCodigo", nullptr)) {
        marca(true, "Exportar a C++ abre la ventana de codigo");
        std::wstring r = salida + L".9_codigo_cpp.png";
        marca(capturar(w, r), "captura ventana de codigo");
        DestroyWindow(w);
    } else {
        marca(false, "Exportar a C++ abre la ventana de codigo");
    }
    v.comandoMenu(ID_AYUDA_FRASES);
    v.procesarMensajes(300);
    if (HWND w = FindWindowW(L"AlglenFrases", nullptr)) {
        marca(true, "Frases disponibles abre la lista del catalogo");
        std::wstring r = salida + L".10_frases.png";
        marca(capturar(w, r), "captura ventana de frases");
        DestroyWindow(w);
    } else {
        marca(false, "Frases disponibles abre la lista del catalogo");
    }

    // 15. todos los ejemplos del proyecto (si existen) se analizan sin errores
    {
        std::wstring dir = carpetaDelEjecutable() + L"..\\ejemplos\\";
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((dir + L"*.alg").c_str(), &fd);
        int n = 0, malos = 0;
        if (h != INVALID_HANDLE_VALUE) {
            do {
                ++n;
                v.abrirArchivo(dir + fd.cFileName);
                bool err = false;
                for (const auto& d : v.diagnosticos()) err = err || d.esError;
                if (err) {
                    ++malos;
                    g_log += "       con errores: " + aUtf8(fd.cFileName) + "\n";
                }
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        marca(malos == 0, "ejemplos analizados sin errores (" + std::to_string(n) + " archivos)");
    }

    // 16. cerrar
    v.editor_.marcarLimpio();
    SendMessageW(v.hwnd_, WM_CLOSE, 0, 0);
    v.procesarMensajes(200);
    marca(!IsWindow(v.hwnd_), "la ventana se cierra");

    g_log += g_fallos == 0 ? "\nTODO OK\n" : "\nHAY FALLOS: " + std::to_string(g_fallos) + "\n";
    FILE* f = _wfopen(salida.c_str(), L"wb");
    if (f) {
        fwrite(g_log.data(), 1, g_log.size(), f);
        fclose(f);
    }
    return g_fallos == 0 ? 0 : 1;
}

}  // namespace ui
