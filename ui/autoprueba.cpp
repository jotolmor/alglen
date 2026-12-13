// Alglen UI - autoprueba de la interfaz (alglen.exe --autoprueba <archivo-resultado>)
// Abre la ventana, simula acciones del usuario y escribe OK/FALLO en el archivo indicado.
// Tambien guarda capturas de la ventana junto al archivo (<archivo>.<n>.png).

#include <cstdio>
#include <functional>
#include <string>

#include "../motor/parser.h"
#include "archivos.h"
#include "comun.h"
#include <shlobj.h>
#include "buscar.h"
#include "dibujo_diagrama.h"
#include "sesion.h"
#include "ventana.h"
#include "dialogos.h"
#include "tema_win.h"
#include <cmath>
#include <commctrl.h>

namespace ui {

namespace {

std::string g_log;
int g_fallos = 0;

std::wstring g_parcial;   // copia incremental del resultado (para ver hasta donde llego si la prueba se cae)

void marca(bool ok, const std::string& texto) {
    if (!g_parcial.empty()) {
        if (FILE* fp = _wfopen(g_parcial.c_str(), L"ab")) {
            std::string l = std::string(ok ? "OK     " : "FALLO  ") + texto + "\n";
            fwrite(l.data(), 1, l.size(), fp);
            fclose(fp);
        }
    }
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

std::wstring textoEditor(Ventana& v) { return aAncha(v.editor().texto()); }

void ponerCodigo(Ventana& v, const char* utf8) {
    v.editor().ponerTexto(utf8);
    v.analizar();
}

// Crea el bloque DROPFILES (rutas separadas por NUL y doble NUL final) que recibe WM_DROPFILES.
HGLOBAL crearDrop(const std::vector<std::wstring>& rutas) {
    size_t chars = 1;
    for (const auto& r : rutas) chars += r.size() + 1;
    HGLOBAL g = GlobalAlloc(GHND, sizeof(DROPFILES) + chars * sizeof(wchar_t));
    DROPFILES* df = reinterpret_cast<DROPFILES*>(GlobalLock(g));
    df->pFiles = sizeof(DROPFILES);
    df->fWide = TRUE;
    wchar_t* p = reinterpret_cast<wchar_t*>(reinterpret_cast<char*>(df) + sizeof(DROPFILES));
    for (const auto& r : rutas) {
        memcpy(p, r.c_str(), r.size() * sizeof(wchar_t));
        p += r.size() + 1;
    }
    GlobalUnlock(g);
    return g;
}

#include "autoprueba_tema.h"

}  // namespace

int ejecutarAutoprueba(const std::wstring& salida) {
    g_temaSeguirWindows = false;   // la autoprueba parte siempre del tema claro
    g_parcial = salida + L".parcial";
    DeleteFileW(g_parcial.c_str());
    Ventana* pv = Ventana::crear(SW_SHOWNORMAL, {});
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
    v.editor().ponerTexto("Mostrar 1");
    v.procesarMensajes(300);
    SendMessageW(v.editor().edicion(), EM_SETSEL, 9, 9);
    SendMessageW(v.editor().edicion(), EM_REPLACESEL, TRUE, (LPARAM)L"2");
    v.procesarMensajes(500);   // deja pasar el repintado con colores
    marca(textoEditor(v) == L"Mostrar 12", "texto tras escribir = Mostrar 12");
    v.editor().deshacer();
    v.procesarMensajes(100);
    marca(textoEditor(v) == L"Mostrar 1", "deshacer revierte lo escrito (no solo el formato)");
    marca(v.editor().texto() == "Mostrar 1", "texto UTF-8 sin saltos sobrantes");

    // 3. tildes y enie sobreviven al viaje editor -> UTF-8
    v.editor().ponerTexto("Mostrar \"a\xC3\xB1o \xC3\xA1\xC3\xA9\xC3\xAD\xC3\xB3\xC3\xBA\".\n");
    marca(v.editor().texto() == "Mostrar \"a\xC3\xB1o \xC3\xA1\xC3\xA9\xC3\xAD\xC3\xB3\xC3\xBA\".\n", "UTF-8 con tildes y enie intacto");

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
    marca(!v.editor().mensajeDeLinea(2).empty(), "la linea 2 queda marcada en el editor");
    v.comandoEjecutar();
    v.procesarMensajes(300);
    marca(v.consola_.textoPlano().find(L"Línea 2") != std::wstring::npos, "la consola muestra el error con su linea");
    foto("error");

    // 8. autocompletado
    v.editor().ponerTexto("Mos");
    SetFocus(v.editor().edicion());
    SendMessageW(v.editor().edicion(), EM_SETSEL, 3, 3);
    v.editor().autocompletar();
    v.procesarMensajes(150);
    marca(v.editor().popupVisible(), "Ctrl+Espacio abre la lista de autocompletado");
    {
        std::wstring r = salida + L".autocompletar_lista.png";
        marca(v.editor().popup() && capturar(v.editor().popup(), r), "captura de la lista emergente");
    }
    SendMessageW(v.editor().edicion(), WM_KEYDOWN, VK_ESCAPE, 0);
    marca(!v.editor().popupVisible(), "Esc cierra la lista");

    // 8b. escribir en una linea corta no desplaza el texto en horizontal (habia lineas largas mas arriba)
    {
        HWND ed = v.editor().edicion();
        v.editor().ponerTexto("// " + std::string(200, 'x') + "\n");
        SetFocus(ed);
        v.editor().ponerCursor(2, 1);
        for (wchar_t c : std::wstring(L"Mos")) SendMessageW(ed, WM_CHAR, c, 0);
        v.procesarMensajes(500);   // deja pasar el recoloreado y el marcado de errores
        POINT despl = {0, 0};
        SendMessageW(ed, EM_GETSCROLLPOS, 0, (LPARAM)&despl);
        marca(despl.x == 0, "recolorear no desplaza el editor en horizontal");
    }

    // 8c. Ctrl+Espacio al final de una frase completa: aceptar anade debajo, no borra la linea
    {
        HWND ed = v.editor().edicion();
        v.editor().ponerTexto("Mostrar \"Hola\".");
        SetFocus(ed);
        v.procesarMensajes(500);
        v.editor().ponerCursor(1, 100);
        v.editor().autocompletar();
        SendMessageW(ed, WM_CHAR, L'\r', 0);
        std::string t = v.editor().texto();
        marca(t.compare(0, 16, "Mostrar \"Hola\".\n") == 0 && t.size() > 16,
              "aceptar al final de una frase completa la conserva y escribe debajo");

        v.editor().ponerTexto("xyzzy");
        v.procesarMensajes(500);
        v.editor().ponerCursor(1, 100);
        v.editor().autocompletar();
        SendMessageW(ed, WM_CHAR, L'\r', 0);
        t = v.editor().texto();
        marca(!t.empty() && t.find("xyzzy") == std::string::npos && t.find('\n') == std::string::npos,
              "aceptar sobre una frase que no se entiende la sustituye");

        v.editor().ponerTexto("Mos");
        v.editor().ponerCursor(1, 100);
        v.editor().autocompletar();
        SendMessageW(v.editor().popup(), WM_LBUTTONDBLCLK, 0, MAKELPARAM(40, 40));   // segunda fila
        v.procesarMensajes(100);
        t = v.editor().texto();
        marca(!v.editor().popupVisible() && t.compare(0, 8, "Mostrar ") == 0, "doble clic en una sugerencia la inserta");
    }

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
        v.editor().ponerTexto(codigo);
        marca(v.guardarEn(tmp), "guardar escribe el archivo");
        marca(v.cerrarPestana(v.indiceActivo(), false) && v.numPestanas() == 1 && v.rutaActiva().empty(),
              "cerrar la unica pestana deja una 'Sin titulo' vacia");
        marca(v.abrirArchivo(tmp), "abrir lee el archivo");
        marca(v.editor().texto() == codigo, "guardar y abrir conserva tildes y enie (UTF-8)");
        marca(v.numPestanas() == 1, "abrir reutiliza la 'Sin titulo' vacia (sigue habiendo 1 pestana)");
        DeleteFileW(tmp.c_str());
    }

    // 12b. arrastrar y soltar un .alg: sobre la ventana (WM_DROPFILES) y sobre el editor (EN_DROPFILES)
    {
        std::wstring tmp = salida + L".drop.alg";
        v.editor().ponerTexto("Mostrar \"soltado\".\n");
        marca(v.guardarEn(tmp), "soltar: preparar archivo");
        v.cerrarPestana(v.indiceActivo(), false);   // queda una 'Sin titulo' vacia
        SendMessageW(v.hwnd_, WM_DROPFILES, (WPARAM)crearDrop({tmp}), 0);
        marca(v.editor().texto().find("Mostrar") != std::string::npos && v.rutaActiva() == tmp,
              "soltar sobre la ventana abre el archivo");

        v.cerrarPestana(v.indiceActivo(), false);
        HGLOBAL g2 = crearDrop({tmp});
        ENDROPFILES nd = {};
        nd.nmhdr.hwndFrom = v.editor().edicion();
        nd.nmhdr.idFrom = 1;
        nd.nmhdr.code = EN_DROPFILES;
        nd.hDrop = (HANDLE)g2;
        LRESULT r = SendMessageW(v.editor().hwnd(), WM_NOTIFY, 1, (LPARAM)&nd);
        v.procesarMensajes(300);
        marca(r == 1, "soltar sobre el editor: se gestiona (el control no inserta la ruta)");
        marca(v.editor().texto().find("Mostrar") != std::string::npos, "soltar sobre el editor abre el archivo");
        GlobalFree(g2);
        v.cerrarPestana(v.indiceActivo(), false);
        DeleteFileW(tmp.c_str());
    }

    // 13. divisor arrastrable
    {
        RECT antes, despues;
        GetWindowRect(v.editor().hwnd(), &antes);
        RECT d = v.divisorVertical();
        LPARAM inicio = MAKELPARAM(d.left + 2, d.top + 60);
        SendMessageW(v.hwnd_, WM_LBUTTONDOWN, MK_LBUTTON, inicio);
        SendMessageW(v.hwnd_, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(d.left + 202, d.top + 60));
        SendMessageW(v.hwnd_, WM_LBUTTONUP, 0, MAKELPARAM(d.left + 202, d.top + 60));
        GetWindowRect(v.editor().hwnd(), &despues);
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
                v.abrirArchivo(dir + fd.cFileName);   // abre en una pestana (la vacia se reutiliza)
                bool err = false;
                for (const auto& d : v.diagnosticos()) err = err || d.esError;
                if (err) {
                    ++malos;
                    g_log += "       con errores: " + aUtf8(fd.cFileName) + "\n";
                }
                v.cerrarPestana(v.indiceActivo(), false);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        marca(malos == 0, "ejemplos analizados sin errores (" + std::to_string(n) + " archivos)");
    }

    // 17. buscar y reemplazar (dialogo no modal, F3, deshacer, mayusculas/tildes)
    {
        auto sel = [&]() { return v.editor().seleccion(); };
        auto lineaCursor = [&]() { int l = 0, c = 0; v.editor().posicion(l, c); return l; };
        auto contiene = [](const std::wstring& t, const wchar_t* s) { return t.find(s) != std::wstring::npos; };
        Buscador& B = v.buscador_;

        v.editor().ponerTexto("Hola mundo\nhola de nuevo\nHOLA otra vez\nAdi\xC3\xB3s\n");
        SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
        v.comandoMenu(ID_EDITAR_BUSCAR);
        v.procesarMensajes(150);
        HWND dlg = FindWindowW(L"AlglenBuscar", nullptr);
        marca(dlg && IsWindowVisible(dlg), "Ctrl+F abre el dialogo Buscar y reemplazar");
        B.establecer(L"hola", L"", false, false);
        marca(contiene(B.etiqueta(), L"3 coincidencias"), "etiqueta: 3 coincidencias (sin distinguir mayusculas)");
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(sel() == L"Hola" && lineaCursor() == 1, "buscar: Siguiente selecciona la primera coincidencia");
        marca(contiene(B.etiqueta(), L"1 de 3"), "etiqueta: 1 de 3");
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(sel() == L"hola" && lineaCursor() == 2, "buscar: Siguiente avanza a la segunda");
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(sel() == L"HOLA" && lineaCursor() == 3, "buscar: Siguiente avanza a la tercera");
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(sel() == L"Hola" && lineaCursor() == 1 && contiene(B.etiqueta(), L"vuelta"), "buscar: Siguiente da la vuelta al final");
        B.pulsar(ID_BUS_ANTERIOR);
        marca(lineaCursor() == 3, "buscar: Anterior da la vuelta al principio");
        B.pulsar(ID_BUS_ANTERIOR);
        marca(lineaCursor() == 2, "buscar: Anterior retrocede");
        foto("buscar_dialogo");
        if (dlg) marca(capturar(dlg, salida + L".buscar_dialogo.png"), "captura del dialogo de buscar");

        B.establecer(L"zzz", L"", false, false);
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(contiene(B.etiqueta(), L"Sin resultados"), "buscar: sin coincidencias -> 'Sin resultados'");

        // distinguir mayusculas
        B.establecer(L"hola", L"", true, false);
        marca(v.editor().contarCoincidencias(L"hola", OpcionesBusqueda{true, false}) == 1, "Coincidir mayusculas: solo 'hola' minuscula");
        SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(sel() == L"hola" && lineaCursor() == 2, "Coincidir mayusculas: salta a la unica coincidencia");

        // palabra completa
        v.editor().ponerTexto("casa casas casaca\ncasa");
        marca(v.editor().contarCoincidencias(L"casa", OpcionesBusqueda{false, false}) == 4, "sin palabra completa: 4 'casa'");
        marca(v.editor().contarCoincidencias(L"casa", OpcionesBusqueda{false, true}) == 2, "palabra completa: solo 2 'casa'");

        // tildes y enie
        v.editor().ponerTexto("\xC3\x91" "and\xC3\xBA \xC3\xB1" "and\xC3\xBA \xC3\x81RBOL \xC3\xA1rbol\n\xC3\xA1rbol\n");
        marca(v.editor().contarCoincidencias(L"\u00F1and\u00FA", OpcionesBusqueda{false, false}) == 2, "sin mayusculas: 'ñandú' encuentra 'Ñandú' y 'ñandú'");
        marca(v.editor().contarCoincidencias(L"\u00D1AND\u00DA", OpcionesBusqueda{false, false}) == 2, "sin mayusculas: 'ÑANDÚ' tambien");
        marca(v.editor().contarCoincidencias(L"\u00C1RBOL", OpcionesBusqueda{false, false}) == 3, "sin mayusculas: 'ÁRBOL' encuentra 'árbol' (3)");
        marca(v.editor().contarCoincidencias(L"\u00E1rbol", OpcionesBusqueda{true, false}) == 2, "con mayusculas: 'árbol' solo las minusculas (2)");
        marca(v.editor().contarCoincidencias(L"arbol", OpcionesBusqueda{false, false}) == 0, "las tildes si cuentan: 'arbol' no es 'árbol'");
        SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
        B.establecer(L"\u00F1and\u00FA", L"", false, false);
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(sel() == L"\u00D1and\u00FA", "el dialogo encuentra 'Ñandú' escribiendo 'ñandú'");

        // reemplazar una
        const char* base = "uno dos uno tres uno";
        v.editor().ponerTexto(base);
        v.procesarMensajes(400);
        SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
        B.establecer(L"uno", L"1", false, false);
        B.pulsar(ID_BUS_SIGUIENTE);
        B.pulsar(ID_BUS_REEMPLAZAR);
        marca(textoEditor(v) == L"1 dos uno tres uno", "Reemplazar cambia solo la coincidencia actual");
        marca(sel() == L"uno" && contiene(B.etiqueta(), L"Reemplazada"), "Reemplazar pasa a la siguiente coincidencia");
        v.procesarMensajes(500);
        v.editor().deshacer();
        marca(textoEditor(v) == L"uno dos uno tres uno", "Ctrl+Z revierte el reemplazo de una coincidencia");

        // reemplazar todo = una sola operacion de deshacer
        v.editor().ponerTexto(base);
        v.procesarMensajes(400);
        B.establecer(L"uno", L"X", false, false);
        B.pulsar(ID_BUS_REEMPLAZAR_TODO);
        marca(textoEditor(v) == L"X dos X tres X", "Reemplazar todo cambia las 3");
        marca(contiene(B.etiqueta(), L"3 coincidencias"), "Reemplazar todo: la etiqueta dice cuantas");
        v.procesarMensajes(500);   // deja pasar el repintado con colores
        v.editor().deshacer();
        marca(textoEditor(v) == L"uno dos uno tres uno", "UN solo Ctrl+Z revierte todo el Reemplazar todo");
        v.procesarMensajes(300);
        marca(textoEditor(v) == L"uno dos uno tres uno", "el texto sigue intacto tras repintar");

        // reemplazar todo con tildes/enie y UTF-8 de vuelta
        v.editor().ponerTexto("A\xC3\xB1o A\xC3\x91O ano");
        B.establecer(L"\u00F1", L"n", false, false);
        B.pulsar(ID_BUS_REEMPLAZAR_TODO);
        marca(v.editor().texto() == "Ano AnO ano", "Reemplazar todo: 'ñ' -> 'n' sin distinguir mayusculas");
        v.editor().ponerTexto("a b a");
        B.establecer(L"a", L"\u00E1\u00F1", false, false);
        B.pulsar(ID_BUS_REEMPLAZAR_TODO);
        marca(v.editor().texto() == "\xC3\xA1\xC3\xB1 b \xC3\xA1\xC3\xB1", "Reemplazar todo con tildes y enie en el reemplazo (UTF-8)");

        // F3 / Mayus+F3 sin tener el dialogo a la vista
        v.editor().ponerTexto("uno\ndos\nuno");
        SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
        B.establecer(L"uno", L"", false, false);
        if (dlg) SendMessageW(dlg, WM_CLOSE, 0, 0);
        marca(!B.visible(), "Esc / cerrar oculta el dialogo");
        v.comandoMenu(ID_EDITAR_SIGUIENTE);
        marca(sel() == L"uno" && lineaCursor() == 1, "F3 busca con el dialogo cerrado");
        v.comandoMenu(ID_EDITAR_SIGUIENTE);
        marca(lineaCursor() == 3, "F3 de nuevo avanza");
        v.comandoMenu(ID_EDITAR_ANTERIOR);
        marca(lineaCursor() == 1, "Mayus+F3 retrocede");

        // precarga de la seleccion
        v.editor().ponerTexto("alfa beta gamma");
        SendMessageW(v.editor().edicion(), EM_SETSEL, 5, 9);
        v.comandoMenu(ID_EDITAR_REEMPLAZAR);
        v.procesarMensajes(100);
        marca(B.termino() == L"beta", "Ctrl+H precarga la seleccion actual en 'Buscar'");
        if (HWND d2 = B.hwnd()) SendMessageW(d2, WM_CLOSE, 0, 0);
    }

    // 18. F5: la linea que se ejecuta se marca en el editor y en el diagrama
    {
        ponerCodigo(v, "Poner x en 1.\nPedir al usuario \"Dato:\" y guardarlo en d.\nMostrar x, d.\n");
        v.procesarMensajes(300);
        v.comandoEjecutar();
        marca(esperar(v, [](Ventana& x) { return x.consola_.esperandoEntrada(); }, 4000), "F5 con Leer: queda esperando el dato");
        v.procesarMensajes(200);
        int le = v.editor().lineaMarcada(), ld = v.diagrama_.lineaResaltada();
        marca(le == 2, "F5: durante la lectura hay una linea marcada en el editor (linea " + std::to_string(le) + ")");
        marca(ld > 0, "F5: durante la lectura hay una figura marcada en el diagrama (linea " + std::to_string(ld) + ")");
        foto("f5_linea_marcada");
        SetWindowTextW(v.consola_.campo(), L"7");
        SendMessageW(v.consola_.campo(), WM_CHAR, L'\r', 0);
        marca(esperar(v, [](Ventana& x) { return !x.hayEjecucion(); }, 4000), "F5: termina tras responder");
        marca(v.editor().lineaMarcada() == 0 && v.diagrama_.lineaResaltada() == 0, "al terminar se quita la marca de linea");

        // al detener tambien se quita
        v.comandoEjecutar();
        esperar(v, [](Ventana& x) { return x.consola_.esperandoEntrada(); }, 4000);
        v.procesarMensajes(150);
        bool habia = v.editor().lineaMarcada() > 0;
        v.detener(true);
        marca(habia && v.editor().lineaMarcada() == 0 && v.diagrama_.lineaResaltada() == 0, "Detener quita la marca de linea");

        // programa que corre sin pedir datos: la marca aparece mientras corre (se observa cada 15 ms)
        ponerCodigo(v, "Poner x en 0.\nMientras verdadero:\n    Sumar 1 a x.\n");
        v.comandoEjecutar();
        bool vista = false, diagVista = false;
        for (int i = 0; i < 40 && v.hayEjecucion(); ++i) {
            v.procesarMensajes(15);
            if (v.hayEjecucion() && v.ejecucionContinua() && v.editor().lineaMarcada() > 0) vista = true;
            if (v.hayEjecucion() && v.ejecucionContinua() && v.diagrama_.lineaResaltada() > 0) diagVista = true;
        }
        if (vista || v.hayEjecucion()) {
            marca(vista, "F5 corriendo: la linea marcada aparece en el editor sin pausar");
            marca(diagVista, "F5 corriendo: la figura marcada aparece en el diagrama sin pausar");
        } else {
            marca(true, "F5 corriendo: el programa acabo antes de poder comprobarlo (no aplicable)");
        }
        if (v.hayEjecucion()) {
            v.detener(false);
            marca(v.editor().lineaMarcada() == 0, "tras detener no queda linea marcada");
        }
        esperar(v, [](Ventana& x) { return !x.hayEjecucion(); }, 15000);
    }

    // 19. exportar SVG: principal + una por funcion
    {
        ponerCodigo(v, "Definir funci\xC3\xB3n doble que recibe n:\n    Devolver n * 2.\n\nLlamar a doble con 4 y guardar el resultado en r.\nMostrar r.\n");
        v.procesarMensajes(300);
        bool hayError = false;
        for (const auto& d : v.diagnosticos()) hayError = hayError || d.esError;
        marca(!hayError, "SVG: el programa con funcion se analiza sin errores");
        std::wstring base = salida + L".svg_prueba.svg";
        std::vector<std::wstring> hechos;
        marca(v.exportarSVGEn(base, true, &hechos), "SVG: exportar principal y funciones");
        marca(hechos.size() == 2, "SVG: se generan 2 archivos (principal + 1 funcion)");
        std::string principal, funcion;
        bool lp = leerArchivoTexto(base, principal);
        std::wstring rf = salida + L".svg_prueba_doble.svg";
        bool lf = leerArchivoTexto(rf, funcion);
        marca(lp && principal.find("<svg") != std::string::npos, "SVG principal existe y contiene <svg");
        marca(lf && funcion.find("<svg") != std::string::npos, "SVG de la funcion existe (sufijo _doble) y contiene <svg");
        marca(lf && funcion.find("doble") != std::string::npos, "SVG de la funcion contiene su nombre");
        marca(lp && lf && principal != funcion, "los dos SVG son diagramas distintos");
        std::vector<std::wstring> solo;
        marca(v.exportarSVGEn(base, false, &solo) && solo.size() == 1, "SVG: sin funciones solo se guarda el principal");
        DeleteFileW(base.c_str());
        DeleteFileW(rf.c_str());
    }

    // 20. pestanas (v0.3): varios documentos abiertos a la vez
    {
        auto contiene = [](const std::wstring& t, const wchar_t* s) { return t.find(s) != std::wstring::npos; };
        auto escribir = [&](Ventana& w, const char* utf8) {   // simula teclear al principio del texto
            HWND ed = w.editor().edicion();
            SendMessageW(ed, EM_SETSEL, 0, 0);
            SendMessageW(ed, EM_REPLACESEL, TRUE, (LPARAM)aAncha(utf8).c_str());
            w.procesarMensajes(250);
        };
        auto leerBytes = [](const std::wstring& ruta) {
            std::string r;
            if (FILE* f = _wfopen(ruta.c_str(), L"rb")) {
                char b[4096];
                size_t n;
                while ((n = fread(b, 1, sizeof b, f)) > 0) r.append(b, n);
                fclose(f);
            }
            return r;
        };
        auto centro = [](RECT r) { return MAKELPARAM((r.left + r.right) / 2, (r.top + r.bottom) / 2); };
        std::wstring tA = salida + L".pa.alg", tB = salida + L".pb.alg", tC = salida + L".pc.alg", tD = salida + L".pd.alg";
        const char* textoA = "Algoritmo: A\nMostrar \"uno\".\n";
        const char* textoB = "Algoritmo: B\nMostrar \"dos\".\nMostrar \"tres\".\n";
        int avisos = 0;
        v.ganchoAviso = [&](const std::wstring&, const std::wstring&) { ++avisos; };

        v.cerrarTodas(false);
        marca(v.numPestanas() == 1 && v.tituloPestana(0) == L"Sin título" && v.barra_.cantidad() == 1,
              "pestanas: tras cerrar todas queda una 'Sin titulo' en la barra");

        // atajos presentes en la tabla de aceleradores
        {
            int n = CopyAcceleratorTableW(v.aceleradores(), nullptr, 0);
            std::vector<ACCEL> t((size_t)n);
            CopyAcceleratorTableW(v.aceleradores(), t.data(), n);
            auto hay = [&](BYTE fl, WORD tecla, WORD cmd) {
                for (const ACCEL& a : t)
                    if (a.cmd == cmd && a.key == tecla && (a.fVirt & (FCONTROL | FSHIFT)) == fl) return true;
                return false;
            };
            bool todos = hay(FCONTROL, 'W', ID_ARCHIVO_CERRAR) && hay(FCONTROL, VK_TAB, ID_PESTANA_SIGUIENTE) &&
                         hay(FCONTROL | FSHIFT, VK_TAB, ID_PESTANA_ANTERIOR) && hay(FCONTROL, 'N', ID_ARCHIVO_NUEVO) &&
                         hay(FCONTROL, 'O', ID_ARCHIVO_ABRIR);
            for (int k = 0; k < 9; ++k) todos = todos && hay(FCONTROL, (WORD)('1' + k), (WORD)(ID_PESTANA_1 + k));
            marca(todos, "atajos: Ctrl+N/O/W, Ctrl+Tab, Ctrl+Mayus+Tab y Ctrl+1..9 estan en la tabla");
        }

        // dos pestanas con contenidos distintos conservan su texto al alternar
        v.editor().ponerTexto(textoA);
        int b = v.nuevaPestana();
        marca(b == 1 && v.numPestanas() == 2 && v.indiceActivo() == 1, "Ctrl+N: crea una pestana nueva y la activa");
        marca(v.tituloPestana(0) == L"Sin título" && v.tituloPestana(1) == L"Sin título 2", "titulos 'Sin titulo' y 'Sin titulo 2'");
        marca(v.barra_.cantidad() == 2 && v.barra_.seleccion() == 1, "la barra de pestanas refleja las 2 pestanas y la activa");
        v.editor().ponerTexto(textoB);
        v.activar(0);
        marca(v.editor().texto() == textoA, "pestana A conserva su texto al volver");
        v.activar(1);
        marca(v.editor().texto() == textoB, "pestana B conserva su texto");
        marca(IsWindowVisible(v.editorPestana(1).hwnd()) && !IsWindowVisible(v.editorPestana(0).hwnd()),
              "solo se ve el editor de la pestana activa");

        // deshacer independiente por pestana
        v.activar(0);
        escribir(v, "x");
        v.activar(1);
        escribir(v, "y");
        marca(v.modificadaPestana(0) && v.modificadaPestana(1), "escribir marca la pestana como modificada");
        marca(v.barra_.titulo(0).find(L'•') != std::wstring::npos && v.barra_.titulo(1).find(L'•') != std::wstring::npos,
              "la pestana modificada muestra el punto en su titulo");
        v.activar(0);
        marca(textoEditor(v).substr(0, 1) == L"x", "A: el texto escrito esta en A");
        v.editor().deshacer();
        v.procesarMensajes(150);
        marca(v.editor().texto() == textoA, "deshacer en A revierte lo de A");
        marca(v.editorPestana(1).texto() == std::string("y") + textoB, "...y no toca el texto de B");
        v.activar(1);
        v.editor().deshacer();
        v.procesarMensajes(150);
        marca(v.editor().texto() == textoB, "deshacer en B revierte lo de B (historial propio)");
        v.activar(0);
        v.editor().rehacer();
        v.procesarMensajes(100);
        marca(v.editor().texto() == std::string("x") + textoA, "rehacer en A conserva su propio historial tras cambiar de pestana");
        v.editor().deshacer();

        // guardar quita la marca; archivos para las pruebas siguientes
        v.activar(0);
        marca(v.guardarEn(tA) && !v.modificadaPestana(0) && v.barra_.titulo(0).find(L'•') == std::wstring::npos,
              "guardar quita la marca de modificado (pestana y titulo)");
        v.activar(1);
        marca(v.guardarEn(tB) && v.tituloPestana(1) == nombreDeArchivo(tB), "el titulo pasa a ser el nombre del archivo");
        marca(contiene(v.barra_.titulo(1), L"pb.alg"), "la barra muestra solo el nombre del archivo (sin ruta)");
        marca(!v.guardarEn(tA) && v.rutaPestana(1) == tB && avisos == 1, "guardar en una ruta ya abierta en otra pestana se rechaza con aviso (sin duplicar)");
        {
            std::wstring ventana(256, L'\0');
            int n = GetWindowTextW(v.hwnd_, &ventana[0], 256);
            ventana.resize((size_t)n);
            marca(contiene(ventana, L"pb.alg") && contiene(ventana, L"Alglen"), "el titulo de la ventana muestra el archivo activo");
        }

        // abrir el mismo archivo dos veces no duplica
        v.activar(1);
        marca(v.abrirArchivo(tA) && v.numPestanas() == 2 && v.indiceActivo() == 0, "abrir un archivo ya abierto solo cambia a su pestana");
        marca(v.abrirArchivo(tA) && v.numPestanas() == 2, "abrirlo otra vez tampoco duplica");

        // reutilizar la 'Sin titulo' vacia; y no reutilizar si la activa tiene contenido
        escribirArchivoTexto(tC, "Mostrar \"ce\".\n");
        escribirArchivoTexto(tD, "Mostrar \"de\".\n");
        v.nuevaPestana();
        marca(v.numPestanas() == 3, "pestana vacia nueva (3 pestanas)");
        marca(v.abrirArchivo(tC) && v.numPestanas() == 3 && v.indiceActivo() == 2 && v.rutaActiva() == tC,
              "abrir con la 'Sin titulo' vacia activa la reutiliza");
        marca(v.abrirArchivo(tD) && v.numPestanas() == 4 && v.indiceActivo() == 3, "con la activa ya ocupada se abre una pestana nueva");
        marca(v.tituloPestana(3) == nombreDeArchivo(tD), "la pestana nueva se titula con el nombre del archivo");
        v.nuevaPestana();
        escribir(v, "contenido");   // 'Sin titulo' con texto: NO se reutiliza
        marca(v.numPestanas() == 5, "pestana vacia con texto escrito (5 pestanas)");
        {
            std::wstring tE = salida + L".pe.alg";
            escribirArchivoTexto(tE, "Mostrar \"e\".\n");
            marca(v.abrirArchivo(tE) && v.numPestanas() == 6, "una 'Sin titulo' con texto no se reutiliza");
            DeleteFileW(tE.c_str());
            v.cerrarPestana(5, false);
        }
        v.cerrarPestana(4, false);
        marca(v.numPestanas() == 4, "cerrar pestanas (vuelven a 4)");

        // navegacion: Ctrl+Tab, Ctrl+Mayus+Tab (con vuelta), Ctrl+1..9
        v.activar(3);
        v.comandoMenu(ID_PESTANA_SIGUIENTE);
        marca(v.indiceActivo() == 0, "Ctrl+Tab en la ultima vuelve a la primera");
        v.comandoMenu(ID_PESTANA_ANTERIOR);
        marca(v.indiceActivo() == 3, "Ctrl+Mayus+Tab en la primera va a la ultima");
        v.comandoMenu(ID_PESTANA_1 + 1);
        marca(v.indiceActivo() == 1, "Ctrl+2 va a la pestana 2");
        v.comandoMenu(ID_PESTANA_1 + 8);
        marca(v.indiceActivo() == 1, "Ctrl+9 sin pestana 9 no hace nada");
        v.comandoMenu(ID_PESTANA_1);
        marca(v.indiceActivo() == 0, "Ctrl+1 va a la primera");

        // clics reales en la barra: seleccionar, boton x, boton central, arrastrar para reordenar
        {
            HWND bar = v.barra_.hwnd();
            SendMessageW(bar, WM_LBUTTONDOWN, MK_LBUTTON, centro(v.barra_.rectPestana(2)));
            SendMessageW(bar, WM_LBUTTONUP, 0, centro(v.barra_.rectPestana(2)));
            v.procesarMensajes(100);
            marca(v.indiceActivo() == 2, "clic en una pestana la activa");
            marca(GetFocus() == v.editor().edicion(), "tras el clic el foco vuelve al editor");

            // arrastrar la pestana 0 sobre la 2: se reordena (A,B,C,D -> B,C,A,D) y el documento se mueve con ella
            std::wstring antes0 = v.tituloPestana(0);
            SendMessageW(bar, WM_LBUTTONDOWN, MK_LBUTTON, centro(v.barra_.rectPestana(0)));
            SendMessageW(bar, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(LOWORD(centro(v.barra_.rectPestana(2))), HIWORD(centro(v.barra_.rectPestana(2)))));
            SendMessageW(bar, WM_LBUTTONUP, 0, centro(v.barra_.rectPestana(2)));
            v.procesarMensajes(100);
            marca(v.tituloPestana(2) == antes0 && v.tituloPestana(0) == nombreDeArchivo(tB) && v.indiceActivo() == 2,
                  "arrastrar una pestana la reordena (y la activa sigue siendo la arrastrada)");
            marca(v.barra_.titulo(2).find(antes0) == 0 && v.editor().texto() == textoA, "el editor y la barra siguen alineados tras reordenar");

            // x de la pestana 3 (tD)
            RECT cx = v.barra_.rectCerrar(3);
            SendMessageW(bar, WM_LBUTTONDOWN, MK_LBUTTON, centro(cx));
            SendMessageW(bar, WM_LBUTTONUP, 0, centro(cx));
            v.procesarMensajes(150);
            marca(v.numPestanas() == 3, "clic en la x cierra la pestana");
            // boton central sobre la pestana 1
            std::wstring nombre1 = v.tituloPestana(1);
            SendMessageW(bar, WM_MBUTTONUP, 0, centro(v.barra_.rectPestana(1)));
            v.procesarMensajes(150);
            marca(v.numPestanas() == 2 && v.tituloPestana(0) != nombre1 && v.tituloPestana(1) != nombre1, "boton central cierra la pestana");
            // el boton "+"
            SendMessageW(bar, WM_LBUTTONDOWN, MK_LBUTTON, centro(v.barra_.rectNueva()));
            SendMessageW(bar, WM_LBUTTONUP, 0, centro(v.barra_.rectNueva()));
            v.procesarMensajes(150);
            marca(v.numPestanas() == 3 && v.rutaActiva().empty(), "el boton + crea una pestana nueva");
            v.cerrarPestana(2, false);
        }

        // cerrar la activa pasa a la vecina de la derecha
        v.cerrarTodas(false);
        v.abrirArchivo(tA);
        v.abrirArchivo(tB);
        v.abrirArchivo(tC);
        v.activar(1);
        v.cerrarPestana(1, false);
        marca(v.numPestanas() == 2 && v.rutaActiva() == tC && v.indiceActivo() == 1, "cerrar la pestana activa pasa a la vecina de la derecha");
        v.cerrarPestana(1, false);
        marca(v.numPestanas() == 1 && v.rutaActiva() == tA, "cerrar la ultima de la fila pasa a la anterior");
        v.cerrarPestana(0, false);
        marca(v.numPestanas() == 1 && v.rutaActiva().empty() && v.editor().texto().empty() && v.tituloPestana(0) == L"Sin título",
              "cerrar la ultima pestana deja una 'Sin titulo' vacia");

        // soltar varios archivos: cada uno en su pestana (la vacia se reutiliza; los ya abiertos no se duplican)
        SendMessageW(v.hwnd_, WM_DROPFILES, (WPARAM)crearDrop({tA, tB, tC}), 0);
        v.procesarMensajes(200);
        marca(v.numPestanas() == 3 && v.indiceActivo() == 2 && v.rutaPestana(0) == tA && v.rutaPestana(1) == tB,
              "soltar 3 archivos abre 3 pestanas (la ultima queda activa)");
        SendMessageW(v.hwnd_, WM_DROPFILES, (WPARAM)crearDrop({tB, tD, tA}), 0);
        v.procesarMensajes(200);
        marca(v.numPestanas() == 4 && v.rutaPestana(3) == tD, "soltar archivos ya abiertos no los duplica (solo se anade el nuevo)");
        {
            // soltar dos archivos inexistentes junto a uno valido: un unico aviso y el valido se abre igual
            int n = v.numPestanas(), a0 = avisos;
            std::wstring tE = salida + L".pe.alg";
            escribirArchivoTexto(tE, "Mostrar \"e\".\n");
            SendMessageW(v.hwnd_, WM_DROPFILES, (WPARAM)crearDrop({salida + L".no1.alg", tE, salida + L".no2.alg"}), 0);
            v.procesarMensajes(200);
            marca(avisos == a0 + 1 && v.numPestanas() == n + 1 && v.rutaActiva() == tE, "soltar archivos ilegibles: un solo aviso, y se abre el resto");
            DeleteFileW(tE.c_str());
        }
        // editor / consola: cada archivo soltado llega como WM_APP_ABRIR y se abre en su pestana
        v.cerrarTodas(false);
        PostMessageW(v.hwnd_, WM_APP_ABRIR, 0, (LPARAM) new std::wstring(tA));
        PostMessageW(v.hwnd_, WM_APP_ABRIR, 0, (LPARAM) new std::wstring(tB));
        v.procesarMensajes(300);
        marca(v.numPestanas() == 2 && v.rutaActiva() == tB, "soltar sobre el editor/consola: cada archivo en su pestana");
        {
            // instancia unica: otro Alglen nos envia archivos con WM_COPYDATA (rutas UTF-16 separadas por '\0')
            std::wstring carga = tC + std::wstring(1, L'\0') + tD + std::wstring(1, L'\0');
            COPYDATASTRUCT cds = {};
            cds.dwData = ALGLEN_COPYDATA_ARCHIVOS;
            cds.cbData = (DWORD)(carga.size() * sizeof(wchar_t));
            cds.lpData = const_cast<wchar_t*>(carga.data());
            LRESULT r = SendMessageW(v.hwnd_, WM_COPYDATA, 0, (LPARAM)&cds);
            v.procesarMensajes(300);
            marca(r == TRUE && v.numPestanas() == 4 && v.rutaPestana(2) == tC && v.rutaActiva() == tD,
                  "WM_COPYDATA (otro Alglen): abre los archivos recibidos en pestanas");
            cds.dwData = 1;   // otro origen: se rechaza y no abre nada
            int n = v.numPestanas();
            LRESULT r2 = SendMessageW(v.hwnd_, WM_COPYDATA, 0, (LPARAM)&cds);
            v.procesarMensajes(100);
            marca(r2 == FALSE && v.numPestanas() == n, "WM_COPYDATA con otra firma se rechaza");
            v.cerrarTodas(false);
            PostMessageW(v.hwnd_, WM_APP_ABRIR, 0, (LPARAM) new std::wstring(tA));
            PostMessageW(v.hwnd_, WM_APP_ABRIR, 0, (LPARAM) new std::wstring(tB));
            v.procesarMensajes(300);
        }
        v.activar(0);
        escribir(v, "cambio");
        foto("pestanas_2");

        // ejecutar en una pestana y cambiar a otra detiene la ejecucion
        v.cerrarTodas(false);
        ponerCodigo(v, "Poner x en 0.\nMientras verdadero:\n    Pedir al usuario \"Dato:\" y guardarlo en d.\n    Sumar 1 a x.\n");
        v.nuevaPestana();
        ponerCodigo(v, "Mostrar 1.\n");
        v.activar(0);
        v.comandoEjecutar();
        marca(esperar(v, [](Ventana& x) { return x.consola_.esperandoEntrada(); }, 4000), "ejecucion en la pestana 1 esperando un dato");
        v.activar(1);
        marca(!v.hayEjecucion() && !v.consola_.esperandoEntrada(), "cambiar de pestana detiene la ejecucion en curso");
        marca(contiene(v.textoEstado(), L"detenida") && contiene(v.textoEstado(), L"pesta"), "la barra de estado avisa de la ejecucion detenida");
        marca(!contiene(v.consola_.textoPlano(), L"Dato") && ListView_GetItemCount(v.variables_.lista()) == 0,
              "al cambiar de pestana se limpian la consola y la tabla de variables");
        marca(v.editorPestana(0).lineaMarcada() == 0 && v.diagrama_.lineaResaltada() == 0, "no queda marca de linea en la pestana abandonada");

        // el diagrama cambia con la pestana
        v.activar(0);
        v.editor().ponerTexto("Algoritmo: Alfa\nMostrar 1.\n");
        v.analizar();
        v.activar(1);
        v.editor().ponerTexto("Algoritmo: Beta\nPoner x en 1.\nMostrar x.\nMostrar 2.\nMostrar 3.\n");
        v.analizar();
        std::wstring pngA = salida + L".dA.png", pngB = salida + L".dB.png", pngA2 = salida + L".dA2.png";
        v.activar(0);
        marca(contiene(aAncha(v.programa().titulo), L"Alfa"), "el analisis es el de la pestana activa (Alfa)");
        bool e1 = v.diagrama_.exportarPNG(pngA);
        v.activar(1);
        marca(contiene(aAncha(v.programa().titulo), L"Beta"), "el analisis es el de la pestana activa (Beta)");
        bool e2 = v.diagrama_.exportarPNG(pngB);
        v.activar(0);
        bool e3 = v.diagrama_.exportarPNG(pngA2);
        std::string ba = leerBytes(pngA), bb = leerBytes(pngB), ba2 = leerBytes(pngA2);
        marca(e1 && e2 && e3 && !ba.empty() && ba != bb && ba == ba2, "el diagrama cambia con la pestana (y vuelve igual)");
        DeleteFileW(pngA.c_str());
        DeleteFileW(pngB.c_str());
        DeleteFileW(pngA2.c_str());

        // buscar y reemplazar actua sobre la pestana activa aunque se cambie con el dialogo abierto
        {
            Buscador& B = v.buscador_;
            v.activar(0);
            v.editor().ponerTexto("hola");
            v.activar(1);
            v.editor().ponerTexto("adios hola hola hola");
            B.establecer(L"hola", L"", false, false);
            marca(contiene(B.etiqueta(), L"3"), "buscar: con la pestana 2 activa cuenta sus 3 coincidencias");
            SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
            B.pulsar(ID_BUS_SIGUIENTE);
            marca(v.editor().seleccion() == L"hola", "buscar selecciona en el editor de la pestana activa");
            v.activar(0);
            marca(!contiene(B.etiqueta(), L"3"), "al cambiar de pestana el dialogo recalcula (ahora 1 coincidencia)");
            SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
            B.establecer(L"hola", L"adios", false, false);
            B.pulsar(ID_BUS_SIGUIENTE);
            B.pulsar(ID_BUS_REEMPLAZAR);
            marca(v.editor().texto() == "adios" && v.editorPestana(1).texto() == "adios hola hola hola",
                  "reemplazar actua solo sobre la pestana activa");
            if (HWND d = B.hwnd()) SendMessageW(d, WM_CLOSE, 0, 0);
        }

        // cerrar con cambios sin guardar: pregunta (gancho en lugar del dialogo modal)
        {
            int preguntas = 0;
            std::wstring ultimo;
            std::vector<RespuestaGuardar> respuestas;
            RespuestaGuardar porDefecto = RespuestaGuardar::Cancelar;
            v.ganchoPregunta = [&](const std::wstring& n) {
                ++preguntas;
                ultimo = n;
                if (!respuestas.empty()) {
                    RespuestaGuardar r = respuestas.front();
                    respuestas.erase(respuestas.begin());
                    return r;
                }
                return porDefecto;
            };
            bool guardarComoLlamado = false;
            std::wstring rutaGuardarComo;
            v.ganchoGuardarComo = [&](const std::wstring&, std::wstring& r) {
                guardarComoLlamado = true;
                if (rutaGuardarComo.empty()) return false;
                r = rutaGuardarComo;
                return true;
            };

            v.cerrarTodas(false);
            escribir(v, "zz");
            marca(v.modificadaPestana(0), "cerrar: la pestana tiene cambios");
            porDefecto = RespuestaGuardar::Cancelar;
            marca(!v.cerrarPestana(0, true) && preguntas == 1 && v.numPestanas() == 1, "cerrar con cambios pregunta; Cancelar no cierra");
            marca(ultimo == L"Sin título" && v.editor().texto().find("zz") == 0, "la pregunta nombra la pestana y el texto sigue intacto");
            porDefecto = RespuestaGuardar::Guardar;
            marca(!v.cerrarPestana(0, true) && guardarComoLlamado && v.numPestanas() == 1 && v.modificadaPestana(0),
                  "Guardar sin ruta abre 'Guardar como'; si se cancela, la pestana NO se cierra");
            rutaGuardarComo = tD;
            guardarComoLlamado = false;
            marca(v.cerrarPestana(0, true) && guardarComoLlamado, "Guardar con 'Guardar como' aceptado cierra la pestana");
            {
                std::string guardado;
                marca(leerArchivoTexto(tD, guardado) && guardado.find("zz") == 0, "...y el texto se guardo en el archivo (nada se pierde)");
            }
            rutaGuardarComo.clear();
            marca(v.numPestanas() == 1 && v.rutaActiva().empty(), "tras cerrar la unica pestana queda una vacia");

            // No guardar descarta; con ruta, Guardar escribe sobre el archivo
            escribir(v, "qq");
            porDefecto = RespuestaGuardar::NoGuardar;
            int antes = preguntas;
            marca(v.cerrarPestana(0, true) && preguntas == antes + 1, "No guardar cierra sin guardar");
            v.abrirArchivo(tD);
            escribir(v, "WW");
            porDefecto = RespuestaGuardar::Guardar;
            marca(v.cerrarPestana(0, true), "Guardar con ruta cierra la pestana");
            {
                std::string guardado;
                marca(leerArchivoTexto(tD, guardado) && guardado.find("WW") == 0, "...y escribio los cambios en su archivo");
            }

            // cerrar todas: pregunta por cada modificada; Cancelar aborta y no cierra nada
            v.cerrarTodas(false);
            escribir(v, "m1");
            v.nuevaPestana();
            v.nuevaPestana();
            escribir(v, "m3");
            v.activar(0);
            marca(v.numPestanas() == 3 && v.modificadaPestana(0) && !v.modificadaPestana(1) && v.modificadaPestana(2), "3 pestanas: 2 modificadas");
            preguntas = 0;
            respuestas = {RespuestaGuardar::NoGuardar, RespuestaGuardar::Cancelar};
            marca(!v.cerrarTodas(true) && preguntas == 2 && v.numPestanas() == 3, "cerrar todas: pregunta por cada modificada y Cancelar aborta");
            marca(v.editorPestana(2).texto().find("m3") == 0, "...sin perder el texto de ninguna pestana");
            preguntas = 0;
            respuestas.clear();
            porDefecto = RespuestaGuardar::NoGuardar;
            marca(v.cerrarTodas(true) && preguntas == 2 && v.numPestanas() == 1, "cerrar todas: responde por las 2 modificadas y deja una vacia");

            // cerrar las demas
            v.cerrarTodas(false);
            v.abrirArchivo(tA);
            v.abrirArchivo(tB);
            v.abrirArchivo(tC);
            v.activar(1);
            marca(v.cerrarLasDemas(1, true) && v.numPestanas() == 1 && v.rutaActiva() == tB, "Cerrar las demas deja solo la elegida");

            // cerrar la ventana: pregunta por CADA modificada; Cancelar la mantiene abierta
            v.cerrarTodas(false);
            escribir(v, "c1");
            v.nuevaPestana();
            escribir(v, "c2");
            preguntas = 0;
            respuestas = {RespuestaGuardar::NoGuardar, RespuestaGuardar::Cancelar};
            SendMessageW(v.hwnd_, WM_CLOSE, 0, 0);
            marca(IsWindow(v.hwnd_) && preguntas == 2 && v.numPestanas() == 2, "cerrar la ventana: Cancelar en un documento la mantiene abierta");
            v.ganchoGuardarComo = nullptr;
        }

        // 30 pestanas: la barra desborda, la activa siempre es visible, sin fugas de ventanas ni degradacion
        {
            v.cerrarTodas(false);
            v.ganchoPregunta = nullptr;
            v.procesarMensajes(100);
            DWORD objAntes = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
            ULONGLONG t0 = GetTickCount64();
            for (int k = 0; k < 30; ++k) {
                if (k > 0) v.nuevaPestana();
                v.editor().ponerTexto("Algoritmo: pestana " + std::to_string(k) + "\nMostrar " + std::to_string(k) + ".\n");
            }
            marca(v.numPestanas() == 30 && v.barra_.cantidad() == 30, "30 pestanas abiertas");
            foto("pestanas_30");
            marca(v.barra_.hayDesbordamiento() && v.barra_.desplazamiento() > 0, "la fila de pestanas desborda y se desplaza");
            RECT cb;
            GetClientRect(v.barra_.hwnd(), &cb);
            RECT ra = v.barra_.rectPestana(29);
            marca(ra.right <= cb.right && ra.left >= 0, "la pestana activa (la 30) queda visible");
            for (int k = 0; k < 30; ++k) v.activar(k);
            v.activar(0);
            RECT r0 = v.barra_.rectPestana(0);
            marca(r0.left >= 0 && v.barra_.desplazamiento() == 0, "al ir a la primera la fila vuelve al principio");
            bool ok = true;
            for (int k : {0, 7, 15, 22, 29}) {
                v.activar(k);
                ok = ok && v.editor().texto() == "Algoritmo: pestana " + std::to_string(k) + "\nMostrar " + std::to_string(k) + ".\n";
            }
            marca(ok, "cada una de las 30 pestanas conserva su texto");
            ULONGLONG ms = GetTickCount64() - t0;
            marca(ms < 20000, "crear 30 pestanas y recorrerlas es rapido (" + std::to_string(ms) + " ms)");
            ULONGLONG t1 = GetTickCount64();
            for (int k = 0; k < 30; ++k) v.activar(k % 2 ? 29 : 0);
            ULONGLONG ms2 = GetTickCount64() - t1;
            marca(ms2 < 5000, "con 30 abiertas cambiar de pestana no se degrada (" + std::to_string(ms2) + " ms para 30 cambios)");
            v.cerrarTodas(false);
            v.procesarMensajes(200);
            DWORD objDespues = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
            marca(v.numPestanas() == 1 && objDespues <= objAntes + 3,
                  "cerrar las 30 no deja ventanas ni objetos USER colgando (" + std::to_string(objAntes) + " -> " + std::to_string(objDespues) + ")");
        }
        DeleteFileW(tA.c_str());
        DeleteFileW(tB.c_str());
        DeleteFileW(tC.c_str());
        DeleteFileW(tD.c_str());
    }

    // 21. editar el texto desde el diagrama (v0.4)
    {
        auto contiene = [](const std::wstring& t, const wchar_t* s) { return t.find(s) != std::wstring::npos; };
        v.ganchoPregunta = [](const std::wstring&) { return RespuestaGuardar::NoGuardar; };
        v.cerrarTodas(false);
        v.procesarMensajes(100);
        HWND P = v.diagrama_.hwnd();
        int avisos = 0;
        v.ganchoAviso = [&](const std::wstring&, const std::wstring&) { ++avisos; };
        const char* base =
            "Algoritmo: edicion\n"                // 1
            "Leer n.\n"                           // 2
            "Si n > 3 entonces:\n"                // 3
            "    Mostrar \"grande\".\n"           // 4
            "Si no:\n"                            // 5
            "    Mostrar \"peque\xC3\xB1o\".\n"   // 6
            "Mientras n > 0:\n"                   // 7
            "    Restar 1 de n.\n"                // 8
            "Mostrar \"fin\".\n";                 // 9
        const std::string P1 = base;
        auto poner = [&](const std::string& t) {
            v.editor().ponerTexto(t);
            v.analizar();
            v.procesarMensajes(50);
        };
        auto texto = [&]() { return v.editor().texto(); };
        auto clic = [&](int linea, bool doble = false) {
            int x = 0, y = 0;
            if (!v.diagrama_.puntoDeFigura(linea, x, y)) return false;
            SendMessageW(P, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
            SendMessageW(P, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
            if (doble) {
                SendMessageW(P, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(x, y));
                SendMessageW(P, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
            }
            return true;
        };
        auto menuEn = [&](int x, int y) {   // clic derecho (WM_CONTEXTMENU con coordenadas de pantalla)
            POINT p = {x, y};
            ClientToScreen(P, &p);
            SendMessageW(P, WM_CONTEXTMENU, (WPARAM)P, MAKELPARAM(p.x, p.y));
        };
        auto tecla = [&](UINT vk) { SendMessageW(P, WM_KEYDOWN, vk, 0); };
        auto linea = [&](int n) {   // texto de la linea n (sin salto)
            std::string t = texto();
            size_t ini = 0;
            for (int k = 1; k < n; ++k) {
                size_t p = t.find('\n', ini);
                if (p == std::string::npos) return std::string("<no existe>");
                ini = p + 1;
            }
            size_t fin = t.find('\n', ini);
            return t.substr(ini, fin == std::string::npos ? std::string::npos : fin - ini);
        };
        auto cursorLinea = [&]() { int l, c; v.editor().posicion(l, c); return l; };
        auto contarColor = [&](COLORREF c) {
            v.procesarMensajes(60);
            RedrawWindow(v.hwnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
            RECT r;
            GetWindowRect(v.hwnd_, &r);
            int w = r.right - r.left, h = r.bottom - r.top;
            HDC pantalla = GetDC(nullptr);
            HDC mem = CreateCompatibleDC(pantalla);
            BITMAPINFO bi = {};
            bi.bmiHeader.biSize = sizeof bi.bmiHeader;
            bi.bmiHeader.biWidth = w;
            bi.bmiHeader.biHeight = -h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            void* bits = nullptr;
            HBITMAP bmp = CreateDIBSection(pantalla, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
            HGDIOBJ vieja = SelectObject(mem, bmp);
            PrintWindow(v.hwnd_, mem, PW_RENDERFULLCONTENT);
            int n = 0;
            const unsigned char* px = static_cast<const unsigned char*>(bits);
            for (int i = 0; i < w * h; ++i)
                if (px[i * 4 + 2] == GetRValue(c) && px[i * 4 + 1] == GetGValue(c) && px[i * 4] == GetBValue(c)) ++n;
            SelectObject(mem, vieja);
            DeleteObject(bmp);
            DeleteDC(mem);
            ReleaseDC(nullptr, pantalla);
            return n;
        };
        // busca un elemento de menu por texto: dentro del submenu cuyo titulo empieza por `sub` (o en todo el menu si vacio)
        std::function<int(HMENU, const std::wstring&, const std::wstring&, bool)> buscarId =
            [&](HMENU m, const std::wstring& sub, const std::wstring& texto, bool dentro) -> int {
            for (int i = 0; i < GetMenuItemCount(m); ++i) {
                wchar_t buf[300] = {};
                GetMenuStringW(m, (UINT)i, buf, 299, MF_BYPOSITION);
                std::wstring s = buf;
                HMENU hijo = GetSubMenu(m, i);
                if (hijo) {
                    bool entra = dentro || sub.empty() || s.compare(0, sub.size(), sub) == 0;
                    int r = buscarId(hijo, sub, texto, entra);
                    if (r) return r;
                } else if ((dentro || sub.empty()) && s.find(texto) != std::wstring::npos) {
                    return (int)GetMenuItemID(m, i);
                }
            }
            return 0;
        };
        auto estadoItem = [&](HMENU m, int id) { return (int)GetMenuState(m, (UINT)id, MF_BYCOMMAND); };

        // ---- seleccion
        poner(P1);
        marca(v.diagrama_.lineaSeleccionada() == 0, "diagrama: al principio no hay figura seleccionada");
        int sinSel = contarColor(RGB(20, 110, 230));
        marca(clic(2) && v.lineaSeleccionada() == 2, "clic en una figura la selecciona (linea 2)");
        marca(cursorLinea() == 2 && v.editor().seleccion() == L"Leer n.", "...y el editor selecciona esa linea");
        v.procesarMensajes(100);
        marca(contarColor(RGB(20, 110, 230)) > sinSel + 20, "...y el diagrama pinta el contorno azul grueso");
        foto("diagrama_seleccion");
        marca(clic(7) && v.lineaSeleccionada() == 7 && cursorLinea() == 7, "clic en otra figura mueve la seleccion (Mientras, linea 7)");
        {   // el Para genera varias figuras por linea: todas con el mismo contorno
            poner("Para i desde 1 hasta 3:\n    Mostrar i.\n");
            int antes = contarColor(RGB(20, 110, 230));
            clic(1);
            v.procesarMensajes(100);
            int n = 0;
            for (const auto& d : v.diagrama_.compuesto().items)
                for (const auto& f : d.figuras) n += (f.linea == 1);
            marca(n >= 3 && v.lineaSeleccionada() == 1, "el Para genera varias figuras en la misma linea (" + std::to_string(n) + ") y un clic selecciona la linea");
            marca(contarColor(RGB(20, 110, 230)) > antes + 60, "...con contorno en todas ellas");
            poner(P1);
        }
        {   // un arrastre NO selecciona y si desplaza
            v.diagrama_.seleccionarLinea(0);
            int x = 0, y = 0;
            v.diagrama_.puntoDeFigura(2, x, y);
            double ox0 = v.diagrama_.desplazamientoX(), oy0 = v.diagrama_.desplazamientoY();
            v.diagrama_.acercar();
            v.diagrama_.alejar();
            v.diagrama_.puntoDeFigura(2, x, y);
            SendMessageW(P, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
            SendMessageW(P, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x + 25, y + 18));
            SendMessageW(P, WM_LBUTTONUP, 0, MAKELPARAM(x + 25, y + 18));
            marca(v.lineaSeleccionada() == 0, "arrastrar el diagrama no selecciona");
            (void)ox0; (void)oy0;
            v.diagrama_.ajustar();
        }
        clic(2);
        SendMessageW(P, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(2, 2));
        SendMessageW(P, WM_LBUTTONUP, 0, MAKELPARAM(2, 2));
        marca(v.lineaSeleccionada() == 0, "clic en el vacio deselecciona");
        clic(4);
        tecla(VK_ESCAPE);
        marca(v.lineaSeleccionada() == 0, "Esc deselecciona");
        {   // Inicio / Fin no se seleccionan
            int x = 0, y = 0;
            const auto& d0 = v.diagrama_.compuesto();
            x = (int)(v.diagrama_.desplazamientoX() + (d0.ox[0] + d0.items[0].figuras[0].x) * v.diagrama_.zoom());
            y = (int)(v.diagrama_.desplazamientoY() + (d0.oy[0] + d0.items[0].figuras[0].y) * v.diagrama_.zoom());
            clic(2);
            SendMessageW(P, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
            SendMessageW(P, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
            marca(v.lineaSeleccionada() == 0, "Inicio / Fin / Conector no son seleccionables");
        }
        // sincronia inversa: el cursor del editor marca suavemente la figura
        SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
        v.editor().irALinea(9);
        v.procesarMensajes(100);
        marca(v.diagrama_.lineaSuave() == 9, "sincronia inversa: el cursor en la linea 9 marca su figura con un contorno tenue");

        // ---- editar frase (doble clic, F2, Intro)
        {
            std::string recibida;
            int llamadas = 0;
            bool forzar = false;
            std::string respuesta;
            bool acepta = true;
            v.ganchoFrase = [&](const std::string& orig, std::string& nueva, bool& f) {
                ++llamadas;
                recibida = orig;
                nueva = respuesta;
                f = forzar;
                return acepta;
            };
            poner(P1);
            respuesta = "Leer edad";
            clic(2, true);
            v.procesarMensajes(50);
            marca(llamadas == 1 && recibida == "Leer n", "doble clic: la frase original (sin punto final) llega al dialogo");
            marca(linea(2) == "Leer edad." && linea(3) == "Si n > 3 entonces:", "...y solo se reemplaza esa linea (conserva el punto final)");
            v.editor().deshacer();
            v.procesarMensajes(100);
            marca(texto() == P1, "Ctrl+Z revierte la edicion de una vez");
            v.editor().rehacer();
            v.procesarMensajes(100);
            marca(linea(2) == "Leer edad.", "Ctrl+Y la reaplica");
            v.editor().deshacer();
            // cabecera: se conservan los ':'
            poner(P1);
            clic(3);
            respuesta = "Si n >= 10 entonces";
            tecla(VK_F2);
            marca(linea(3) == "Si n >= 10 entonces:" && recibida == "Si n > 3 entonces", "F2 sobre una cabecera conserva los ':' al reescribir");
            v.editor().deshacer();
            poner(P1);
            clic(7);
            respuesta = "Mientras n > 1:";
            tecla(VK_RETURN);
            marca(linea(7) == "Mientras n > 1:", "Intro tambien edita (y no duplica los ':' si los teclea el usuario)");
            // texto con tildes
            poner(P1);
            clic(9);
            respuesta = "Mostrar \"ni\xC3\xB1o \xC3\xA1\xC3\xA9\".";
            tecla(VK_F2);
            marca(linea(9) == "Mostrar \"ni\xC3\xB1o \xC3\xA1\xC3\xA9\".", "la frase editada admite tildes y enie (UTF-8)");
            // invalida: no se aplica sin forzar; con forzar si
            poner(P1);
            clic(2);
            respuesta = "Hacer algo raro con n";
            int av0 = avisos;
            tecla(VK_F2);
            marca(texto() == P1 && avisos == av0 + 1, "una frase invalida NO se aplica (se muestra el error)");
            forzar = true;
            tecla(VK_F2);
            marca(linea(2) == "Hacer algo raro con n.", "con 'Aplicar de todos modos' si se aplica");
            forzar = false;
            v.editor().deshacer();
            acepta = false;
            respuesta = "Leer zzz";
            poner(P1);
            clic(2);
            tecla(VK_F2);
            marca(texto() == P1, "Cancelar no cambia nada");
            acepta = true;
            // Repetir:/Hasta que: la figura es la condicion -> se edita la linea del Hasta que
            poner("Poner x en 0.\nRepetir:\n    Sumar 1 a x.\nHasta que x >= 10\n");
            clic(2);
            respuesta = "Hasta que x >= 20";
            tecla(VK_F2);
            marca(recibida == "Hasta que x >= 10" && linea(4) == "Hasta que x >= 20" && linea(2) == "Repetir:",
                  "Repetir:/Hasta que: F2 edita la condicion (linea del 'Hasta que')");
            // el menu contextual "Editar frase"
            poner(P1);
            clic(2);
            respuesta = "Leer valor";
            v.comandoMenu(ID_DIAG_EDITAR);
            marca(linea(2) == "Leer valor.", "comando 'Editar frase...' del menu");
            v.ganchoFrase = nullptr;
        }

        // ---- menu contextual: contenido y estados
        {
            poner(P1);
            clic(2);
            int x = 0, y = 0;
            v.diagrama_.puntoDeFigura(2, x, y);
            int mostrado = 0;
            std::wstring estados;
            v.ganchoMenu = [&](HMENU m) {
                ++mostrado;
                estados += (estadoItem(m, ID_DIAG_SUBIR) & MF_GRAYED) ? L"S0" : L"S1";
                estados += (estadoItem(m, ID_DIAG_BAJAR) & MF_GRAYED) ? L"B0" : L"B1";
                marca(buscarId(m, L"Insertar antes", L"Hola mundo", false) != 0 && buscarId(m, L"Insertar despu", L"Hola mundo", false) != 0,
                      "el menu ofrece 'Insertar antes' y 'Insertar despues' con las plantillas del catalogo (descripcion + ejemplo)");
                marca(buscarId(m, L"Insertar dentro", L"Hola mundo", false) == 0, "una sentencia simple no ofrece 'Insertar dentro'");
                marca(estadoItem(m, ID_DIAG_COPIAR) != -1 && estadoItem(m, ID_DIAG_ELIMINAR) != -1,
                      "el menu tiene Copiar frase y Eliminar");
                return 0;
            };
            menuEn(x, y);
            marca(mostrado == 1 && estados == L"S0B1", "clic derecho en 'Leer n': Mover arriba deshabilitado (esta tras el titulo), Mover abajo habilitado");
            clic(9);
            v.diagrama_.puntoDeFigura(9, x, y);
            estados.clear();
            menuEn(x, y);
            marca(estados == L"S1B0", "el ultimo hermano tiene Mover abajo deshabilitado");
            clic(7);
            v.diagrama_.puntoDeFigura(7, x, y);
            int dentro = 0;
            v.ganchoMenu = [&](HMENU m) {
                dentro = buscarId(m, L"Insertar dentro", L"Hola mundo", false);
                return 0;
            };
            menuEn(x, y);
            marca(dentro != 0, "una cabecera de bloque (Mientras) ofrece 'Insertar dentro'");
            clic(6);
            v.ganchoMenu = nullptr;
        }

        // ---- insertar desde el menu en las 3 posiciones + deshacer / rehacer
        {
            v.ganchoFrase = [&](const std::string&, std::string&, bool&) { return false; };   // se cancela el dialogo: la insercion se mantiene
            auto insertar = [&](int lineaSel, const wchar_t* submenu, const wchar_t* ejemplo) {
                clic(lineaSel);
                int x = 0, y = 0;
                v.diagrama_.puntoDeFigura(lineaSel, x, y);
                v.ganchoMenu = [&](HMENU m) { return buscarId(m, submenu, ejemplo, false); };
                menuEn(x, y);
                v.ganchoMenu = nullptr;
            };
            auto ciclo = [&](const std::string& antes, const char* nombre) {
                std::string despues = texto();
                marca(despues != antes, std::string(nombre) + ": el texto cambia");
                v.editor().deshacer();
                v.procesarMensajes(100);
                marca(texto() == antes, std::string(nombre) + ": un solo Ctrl+Z lo revierte");
                v.editor().rehacer();
                v.procesarMensajes(100);
                marca(texto() == despues, std::string(nombre) + ": Ctrl+Y lo rehace");
                v.editor().deshacer();
                v.procesarMensajes(100);
            };
            poner(P1);
            insertar(2, L"Insertar antes", L"Hola mundo");
            marca(linea(2) == "Mostrar \"Hola mundo\"" && linea(3) == "Leer n." && v.lineaSeleccionada() == 2, "insertar ANTES de Leer: linea nueva en la 2 y seleccionada");
            marca(cursorLinea() == 2, "...y el editor la selecciona");
            ciclo(P1, "insertar antes");
            poner(P1);
            insertar(3, L"Insertar despu", L"Hola mundo");
            marca(linea(7) == "Mostrar \"Hola mundo\"" && linea(6) == "    Mostrar \"peque\xC3\xB1o\"." && linea(8) == "Mientras n > 0:",
                  "insertar DESPUES de un Si: tras toda la cadena Si / Si no (misma sangria)");
            ciclo(P1, "insertar despues");
            poner(P1);
            insertar(7, L"Insertar dentro", L"Hola mundo");
            marca(linea(8) == "    Mostrar \"Hola mundo\"" && linea(9) == "    Restar 1 de n.", "insertar DENTRO de un Mientras: primera linea hija con la sangria del bloque");
            ciclo(P1, "insertar dentro");
            poner(P1);
            // plantilla de bloque: cabecera + una linea hija
            insertar(2, L"Insertar despu", L"Mientras x < 10");
            marca(linea(3) == "Mientras x < 10:" && linea(4) == "    Mostrar \"texto\".", "una plantilla de bloque inserta la cabecera y UNA linea hija");
            {
                std::vector<alglen::Diagnostico> dg;
                alglen::parsear(texto(), dg);
                bool err = false;
                for (auto& d : dg) err = err || d.esError;
                marca(!err, "...y el resultado se analiza sin errores");
            }
            ciclo(P1, "insertar bloque");
            poner(P1);
            insertar(2, L"Insertar despu", L"Repetir:");
            marca(linea(3) == "Repetir:" && linea(5).compare(0, 9, "Hasta que") == 0, "Repetir: inserta tambien su 'Hasta que' de cierre");
            // cancelar el dialogo mantiene la insercion; aceptar con un texto nuevo lo cambia
            v.ganchoFrase = [&](const std::string& o, std::string& n, bool&) { n = "Mostrar \"adios\""; return o != n; };
            poner(P1);
            insertar(2, L"Insertar despu", L"Hola mundo");
            marca(linea(3) == "Mostrar \"adios\"", "tras insertar se abre 'Editar frase' sobre la linea nueva y su resultado se aplica");
            v.ganchoFrase = nullptr;
            v.ganchoMenu = nullptr;
        }

        // ---- insertar en una flecha
        {
            v.ganchoFrase = [&](const std::string&, std::string&, bool&) { return false; };
            poner(P1);
            auto puntoMedio = [&](int k, int& x, int& y) {
                const auto& comp = v.diagrama_.compuesto();   // se pide cada vez: poner() reemplaza el compuesto
                const alglen::Diagrama& d = comp.items[0];
                const auto& pts = d.flechas[(size_t)k].puntos;
                double px = (pts[0].first + pts[1].first) / 2, py = (pts[0].second + pts[1].second) / 2;
                x = (int)(v.diagrama_.desplazamientoX() + (comp.ox[0] + px) * v.diagrama_.zoom());
                y = (int)(v.diagrama_.desplazamientoY() + (comp.oy[0] + py) * v.diagrama_.zoom());
            };
            int flechaLeer = -1, flechaNoSi = -1;
            const alglen::Diagrama& d = v.diagrama_.compuesto().items[0];
            for (size_t k = 0; k < d.flechas.size(); ++k) {
                const auto& f = d.flechas[k];
                if (d.figuras[(size_t)f.desde].linea == 2 && f.etiqueta.empty() && flechaLeer < 0) flechaLeer = (int)k;
                if (d.figuras[(size_t)f.desde].linea == 3 && f.etiqueta == "No") flechaNoSi = (int)k;
            }
            marca(flechaLeer >= 0 && flechaNoSi >= 0, "el diagrama tiene la flecha de 'Leer' y la rama 'No' del Si");
            int x = 0, y = 0;
            puntoMedio(flechaLeer, x, y);
            marca(v.diagrama_.golpe(x, y).tipo == GolpeDiagrama::Tipo::Flecha, "hit-test: el punto medio de la flecha acierta (tolerancia)");
            marca(v.diagrama_.golpe(x + 4, y).tipo == GolpeDiagrama::Tipo::Flecha || v.diagrama_.golpe(x, y + 4).tipo == GolpeDiagrama::Tipo::Flecha,
                  "...tambien a 4 px de la linea");
            int ofrecido = 0;
            v.ganchoMenu = [&](HMENU m) {
                ++ofrecido;
                return buscarId(m, L"Insertar aqu", L"Hola mundo", false);
            };
            menuEn(x, y);
            marca(ofrecido == 1 && linea(3) == "Mostrar \"Hola mundo\"" && linea(2) == "Leer n.", "clic derecho en la flecha tras 'Leer': 'Insertar aqui' inserta despues de Leer");
            v.editor().deshacer();
            v.procesarMensajes(100);
            marca(texto() == P1, "...y Ctrl+Z lo revierte");
            ofrecido = 0;
            poner(P1);
            puntoMedio(flechaNoSi, x, y);
            menuEn(x, y);
            marca(ofrecido == 0, "la rama 'No' de un Si NO ofrece 'Insertar aqui'");
            v.ganchoMenu = nullptr;
            v.ganchoFrase = nullptr;
        }

        // ---- eliminar
        {
            int preguntas = 0;
            bool responde = false;
            std::wstring ultima;
            v.ganchoConfirmar = [&](const std::wstring& q) {
                ++preguntas;
                ultima = q;
                return responde;
            };
            poner(P1);
            clic(7);
            tecla(VK_DELETE);
            marca(preguntas == 1 && texto() == P1 && contiene(ultima, L"2 l"), "Supr sobre un bloque pide confirmacion (2 lineas); 'No' no borra");
            responde = true;
            tecla(VK_DELETE);
            marca(preguntas == 2 && linea(7) == "Mostrar \"fin\"." && v.lineaSeleccionada() == 0, "...con 'Si' borra el bloque entero y deselecciona");
            v.editor().deshacer();
            v.procesarMensajes(100);
            marca(texto() == P1, "Ctrl+Z restaura el bloque entero de una vez");
            v.editor().rehacer();
            v.procesarMensajes(100);
            marca(linea(7) == "Mostrar \"fin\".", "Ctrl+Y lo vuelve a borrar");
            v.editor().deshacer();
            poner(P1);
            clic(3);
            v.comandoMenu(ID_DIAG_ELIMINAR);
            marca(linea(3) == "Mientras n > 0:" && linea(2) == "Leer n.", "eliminar un Si borra tambien su 'Si no' (4 lineas)");
            poner(P1);
            preguntas = 0;
            clic(9);
            tecla(VK_DELETE);
            marca(preguntas == 0 && linea(9).empty() && linea(8) == "    Restar 1 de n.", "una sola linea se borra sin preguntar");
            poner(P1);
            clic(8);
            tecla(VK_DELETE);
            marca(linea(7) == "Mientras n > 0:" && linea(8) == "Mostrar \"fin\".", "eliminar la linea hija deja el bloque vacio (solo un aviso)");
            v.ganchoConfirmar = nullptr;
        }

        // ---- mover
        {
            poner(P1);
            clic(9);
            v.comandoMenu(ID_DIAG_SUBIR);
            marca(linea(7) == "Mostrar \"fin\"." && linea(8) == "Mientras n > 0:" && v.lineaSeleccionada() == 7, "mover arriba: pasa por encima del Mientras entero y la seleccion lo sigue");
            v.editor().deshacer();
            v.procesarMensajes(100);
            marca(texto() == P1, "Ctrl+Z revierte el movimiento de una vez");
            v.editor().rehacer();
            v.procesarMensajes(100);
            marca(linea(7) == "Mostrar \"fin\".", "Ctrl+Y lo rehace");
            v.editor().deshacer();
            poner(P1);
            clic(3);
            v.comandoMenu(ID_DIAG_BAJAR);
            marca(linea(3) == "Mientras n > 0:" && linea(5) == "Si n > 3 entonces:" && linea(7) == "Si no:" && v.lineaSeleccionada() == 5,
                  "mover abajo un Si lleva consigo su 'Si no' (una sola unidad)");
            v.comandoMenu(ID_DIAG_SUBIR);
            marca(texto() == P1 && v.lineaSeleccionada() == 3, "bajar y subir deja el texto como estaba");
            std::string antes = texto();
            clic(2);
            v.comandoMenu(ID_DIAG_SUBIR);
            marca(texto() == antes, "sin hermana anterior (tras el titulo) no hace nada");
        }

        // ---- seleccion tras re-analisis
        {
            poner(P1);
            clic(7);
            v.analizar();
            marca(v.lineaSeleccionada() == 7, "la seleccion se mantiene tras re-analizar (misma linea)");
            SendMessageW(v.editor().edicion(), EM_SETSEL, 0, 0);
            SendMessageW(v.editor().edicion(), EM_REPLACESEL, TRUE, (LPARAM)L"// nota\r");
            v.procesarMensajes(700);
            marca(v.lineaSeleccionada() == 7, "...tambien tras teclear en el editor (se re-analiza solo)");
            poner("Leer a.\n");
            marca(v.lineaSeleccionada() == 0, "si la linea ya no existe la seleccion se limpia");
            poner(P1);
            clic(8);
            v.editor().ponerTexto("Mostrar 1.\n");
            v.analizar();
            marca(v.lineaSeleccionada() == 0, "una linea sin figura (ya no hay linea 8) limpia la seleccion");
        }

        // ---- zoom y desplazamiento: el hit-test es en coordenadas del diagrama
        {
            poner(P1);
            v.diagrama_.acercar();
            v.diagrama_.acercar();
            v.diagrama_.acercar();
            marca(v.diagrama_.zoom() > 1.0, "zoom aplicado (" + std::to_string((int)(v.diagrama_.zoom() * 100)) + "%)");
            int aciertos = 0;
            for (int l : {2, 3, 7, 9}) {
                v.diagrama_.resaltarLinea(l);   // lleva la figura a la vista
                v.diagrama_.seleccionarLinea(0);
                if (clic(l) && v.lineaSeleccionada() == l) ++aciertos;
            }
            marca(aciertos == 4, "con zoom 1,7x el clic acierta cada figura (" + std::to_string(aciertos) + "/4)");
            v.diagrama_.desplazarA(v.diagrama_.desplazamientoX() - 30, v.diagrama_.desplazamientoY() - 25);
            v.diagrama_.resaltarLinea(3);
            v.diagrama_.seleccionarLinea(0);
            marca(clic(3) && v.lineaSeleccionada() == 3, "con desplazamiento tambien acierta");
            v.diagrama_.resaltarLinea(0);
            v.diagrama_.alejar();
            v.diagrama_.alejar();
            v.diagrama_.alejar();
            v.diagrama_.alejar();
            v.diagrama_.seleccionarLinea(0);
            marca(clic(7) && v.lineaSeleccionada() == 7, "con zoom menor que 1 tambien");
            v.diagrama_.ajustar();
        }

        // ---- segunda pestana, tema oscuro
        {
            poner(P1);
            v.nuevaPestana();
            const std::string P2 = "Leer m.\nMostrar m.\nMostrar \"x\".\n";
            poner(P2);
            marca(v.lineaSeleccionada() == 0, "al cambiar de pestana no se arrastra la seleccion");
            clic(2);
            v.ganchoFrase = [&](const std::string&, std::string& n, bool&) { n = "Mostrar m + 1"; return true; };
            tecla(VK_F2);
            marca(linea(2) == "Mostrar m + 1." && v.editorPestana(0).texto() == P1, "en la 2a pestana edita solo su texto");
            v.comandoMenu(ID_DIAG_SUBIR);
            marca(linea(1) == "Mostrar m + 1." && linea(2) == "Leer m." && v.editorPestana(0).texto() == P1, "mover en la 2a pestana");
            v.editor().deshacer();
            v.procesarMensajes(100);
            v.editor().deshacer();
            v.procesarMensajes(100);
            marca(texto() == P2 && v.editorPestana(0).texto() == P1, "Ctrl+Z por pestana: cada una con su historial");
            v.ganchoFrase = nullptr;
            v.comandoMenu(ID_VER_TEMA_OSCURO);
            v.procesarMensajes(150);
            clic(2);
            v.procesarMensajes(100);
            marca(v.lineaSeleccionada() == 2, "tema oscuro: la seleccion funciona");
            marca(contarColor(RGB(90, 170, 255)) > 20, "tema oscuro: contorno de seleccion con su color");
            foto("seleccion_oscuro");
            v.comandoMenu(ID_VER_TEMA_OSCURO);
            v.procesarMensajes(150);
            v.activar(0);
            v.cerrarPestana(1, false);
        }

        // ---- v0.6: tema oscuro completo (barras, menus, listas, dialogos, capturas)
        probarTemaOscuro(v, salida, foto);

        // ---- copiar frase
        {
            poner(P1);
            clic(3);
            marca(v.copiarFraseSeleccion(), "copiar frase");
            std::wstring cp;
            if (OpenClipboard(nullptr)) {
                HANDLE h = GetClipboardData(CF_UNICODETEXT);
                if (h) cp = static_cast<const wchar_t*>(GlobalLock(h));
                if (h) GlobalUnlock(h);
                CloseClipboard();
            }
            marca(cp == L"Si n > 3 entonces", "el portapapeles tiene la frase original (sin ':')");
        }
        v.ganchoAviso = nullptr;
        v.ganchoFrase = nullptr;
        v.ganchoMenu = nullptr;
        v.ganchoConfirmar = nullptr;
        poner("");
    }

    // 22. recordar las pestanas entre sesiones (v0.5): SIEMPRE con una carpeta temporal, nunca con %APPDATA% real
    {
        auto huella = [](const std::wstring& ruta) {   // existe + tamano + fecha de modificacion
            WIN32_FILE_ATTRIBUTE_DATA d;
            if (!GetFileAttributesExW(ruta.c_str(), GetFileExInfoStandard, &d)) return std::string("no");
            return std::to_string(d.nFileSizeLow) + "/" + std::to_string(d.ftLastWriteTime.dwLowDateTime) + "/" +
                   std::to_string(d.ftLastWriteTime.dwHighDateTime);
        };
        const std::wstring real = carpetaSesionPorDefecto();
        const std::string hSesionReal = huella(rutaArchivoSesion(real)), hAjustesReal = huella(real + L"\\ajustes.txt"),
                          hCarpetaReal = huella(real);
        // carpeta de trabajo junto al archivo de resultados (siempre escribible; %TEMP% puede estar restringido); con barras invertidas
        std::wstring base0 = salida + L".sesion_" + std::to_wstring(GetTickCount64());
        for (auto& ch : base0) if (ch == L'/') ch = L'\\';
        const std::wstring base = base0;
        const std::wstring carpeta = base + L"\\datos";
        CreateDirectoryW(base.c_str(), nullptr);
        const std::wstring fA = base + L"\\Cálculo ñandú 1.alg", fB = base + L"\\b.alg", fC = base + L"\\c.alg";
        auto lineas = [](int n, const char* pre) {
            std::string r;
            for (int i = 1; i <= n; ++i) r += std::string("Mostrar \"") + pre + std::to_string(i) + "\".\n";
            return r;
        };
        auto borrarArbol = [](const std::wstring& dir) {
            std::vector<std::wstring> pend = {dir};
            std::vector<std::wstring> dirs;
            while (!pend.empty()) {
                std::wstring d = pend.back();
                pend.pop_back();
                dirs.push_back(d);
                WIN32_FIND_DATAW fd;
                HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &fd);
                if (h == INVALID_HANDLE_VALUE) continue;
                do {
                    std::wstring n = fd.cFileName;
                    if (n == L"." || n == L"..") continue;
                    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) pend.push_back(d + L"\\" + n);
                    else DeleteFileW((d + L"\\" + n).c_str());
                } while (FindNextFileW(h, &fd));
                FindClose(h);
            }
            for (size_t i = dirs.size(); i-- > 0;) RemoveDirectoryW(dirs[i].c_str());
        };
        auto cfg = [&](bool activa, bool principal = true, int retardo = 0, int periodo = 0, const std::wstring& c = L"") {
            OpcionesSesion o;
            o.activa = activa;
            o.principal = principal;
            o.carpeta = c.empty() ? carpeta : c;
            o.msRetardo = retardo;
            o.msPeriodo = periodo;
            v.configurarSesion(o);
        };
        auto cursorDe = [&](int i, int& l, int& c) {
            v.activar(i);
            v.editor().posicion(l, c);
        };
        auto texto = [&](const std::wstring& r) {
            std::string t;
            leerArchivoTexto(r, t);
            return t;
        };
        std::string a200 = lineas(200, "a");
        int sc1 = 0;   // primera linea visible de la pestana activa justo antes de guardar (cambiar la disposicion puede moverla)

        // --- formato puro: ida y vuelta, tolerancia
        {
            EstadoSesion s;
            EntradaSesion e1, e2, e3;
            e1.ruta = L"C:\\Cursos, de ñandú\\Cálculo 1.alg";
            e1.linea = 5;
            e1.columna = 3;
            e1.scroll = 20;
            e2.borrador = true;
            e2.numero = 3;
            e2.archivo = L"sinTitulo_3.alg";
            e3.ruta = L"\\\\servidor\\recurso\\x.alg";
            s.pestanas = {e1, e2, e3};
            s.activa = 1;
            s.tieneVentana = true;
            s.x = -20;
            s.y = 40;
            s.ancho = 900;
            s.alto = 700;
            s.maximizada = true;
            s.tienePaneles = true;
            s.splitX = 333;
            s.splitYL = 610;
            s.splitYR = 500;
            s.tieneTema = true;
            s.oscuro = true;
            EstadoSesion r;
            bool ok = analizarSesion(serializarSesion(s), r);
            marca(ok && r.pestanas.size() == 3 && r.pestanas[0].ruta == e1.ruta && r.pestanas[0].linea == 5 && r.pestanas[0].columna == 3 &&
                      r.pestanas[0].scroll == 20 && r.pestanas[1].borrador && r.pestanas[1].numero == 3 && r.pestanas[1].archivo == e2.archivo &&
                      r.pestanas[2].ruta == e3.ruta && r.activa == 1,
                  "sesion: formato ida y vuelta (tildes, enie, comas y UNC en la ruta)");
            marca(r.tieneVentana && r.x == -20 && r.y == 40 && r.ancho == 900 && r.alto == 700 && r.maximizada && r.tienePaneles &&
                      r.splitX == 333 && r.splitYL == 610 && r.splitYR == 500 && r.tieneTema && r.oscuro,
                  "sesion: ventana, paneles y tema ida y vuelta");
            EstadoSesion x;
            marca(!analizarSesion("", x) && x.pestanas.empty(), "sesion: archivo vacio se ignora");
            marca(!analizarSesion("esto no es una sesion\n\x01\x02\x03 basura = =\n", x) && x.pestanas.empty(), "sesion: basura se ignora");
            marca(!analizarSesion("Alglen-sesion=99\npestana=1,1,0,C:\\a.alg\n", x) && x.pestanas.empty(), "sesion: version futura se ignora");
            marca(!analizarSesion("pestana=1,1,0,C:\\a.alg\n", x), "sesion: sin cabecera se ignora");
            marca(analizarSesion("Alglen-sesion=1\npestana=abc\npestana=1,1,0,\nborrador=1,1,0,1,..\\..\\x.alg\nvaya=1\nactiva=zz\n"
                                 "pestana=2,4,6,C:\\ok.alg\n", x) &&
                      x.pestanas.size() == 1 && x.pestanas[0].ruta == L"C:\\ok.alg" && x.pestanas[0].linea == 2,
                  "sesion: lineas mal formadas, desconocidas o con rutas de borrador peligrosas se ignoran una a una");
            std::string muchas = "Alglen-sesion=1\n";
            for (int i = 0; i < 80; ++i) muchas += "pestana=1,1,0,C:\\f" + std::to_string(i) + ".alg\n";
            marca(analizarSesion(muchas, x) && (int)x.pestanas.size() == kMaxPestanasSesion, "sesion: tope de 50 pestanas al leer");
            marca(analizarSesion("\xEF\xBB\xBF" "Alglen-sesion=1\r\npestana=1,1,0,C:\\a.alg\r\n", x) && x.pestanas.size() == 1, "sesion: acepta BOM y CRLF");
        }

        // --- con la sesion desactivada (valor por defecto de la autoprueba) no se escribe nada
        marca(!v.sesionActiva() && !v.guardarSesion(), "sesion: la autoprueba arranca con la sesion desactivada y no guarda");

        v.ganchoAviso = [](const std::wstring&, const std::wstring&) {};
        v.cerrarTodas(false);
        v.olvidarCerradas();
        {
            escribirArchivoTexto(fA, a200);
            escribirArchivoTexto(fB, lineas(200, "b"));
            escribirArchivoTexto(fC, lineas(200, "c"));
            cfg(true);
            marca(v.sesionActiva() && v.carpetaSesion() == carpeta && v.recordarPestanas(), "sesion: activada con carpeta redirigida");
            bool oa = v.abrirArchivo(fA); int na = v.numPestanas();
            bool ob = v.abrirArchivo(fB); int nb = v.numPestanas();
            bool oc = v.abrirArchivo(fC); int nc = v.numPestanas(); (void)oa; (void)ob; (void)oc; (void)na; (void)nb; (void)nc;
            v.activar(0);
            v.editor().ponerCursor(5, 3);
            v.editor().ponerPrimeraLinea(20);
            v.activar(2);
            v.editor().ponerCursor(3, 2);
            v.activar(1);
            v.editor().ponerCursor(10, 1);
            v.editor().ponerPrimeraLinea(40);
            v.nuevaPestana();
            v.editor().insertarTexto(L"Mostrar \"borrador ñ\".\n");
            v.procesarMensajes(80);
            esperar(v, [](Ventana& x) { return x.numPestanas() == 4 && x.modificadaPestana(3); }, 3000);   // el aviso de cambio llega de forma asincrona
            marca(v.numPestanas() == 4 && v.modificadaPestana(3), "sesion: preparada con 3 archivos y un 'Sin titulo' con texto");
            v.activar(1);
            v.ponerDisposicion(0.33, 0.6, 0.5);
            v.aplicarTemaOscuro(true);
            sc1 = v.editor().primeraLineaVisible();
            marca(v.guardarSesion(), "sesion: guardar");
            std::string t = texto(rutaArchivoSesion(carpeta));
            marca(t.find("Alglen-sesion=1") != std::string::npos && t.find("Cálculo ñandú 1.alg") != std::string::npos &&
                      t.find("borrador=") != std::string::npos && t.find("tema_oscuro=1") != std::string::npos,
                  "sesion: el archivo tiene cabecera, rutas con tildes/enie, borrador y tema");
            marca(GetFileAttributesW((rutaArchivoSesion(carpeta) + L".tmp").c_str()) == INVALID_FILE_ATTRIBUTES,
                  "sesion: escritura atomica (no queda .tmp)");
            std::string borr;
            marca(leerBorrador(carpeta, nombreBorrador(v.numeroPestana(3)), borr) && borr.find("borrador ñ") != std::string::npos,
                  "sesion: el 'Sin titulo' con texto se guarda en borradores\\sinTitulo_N.alg");
            std::string h1 = huella(rutaArchivoSesion(carpeta));
            marca(v.guardarSesion() && huella(rutaArchivoSesion(carpeta)) == h1, "sesion: sin cambios no se reescribe");
        }

        // --- reiniciar y restaurar: orden, activa, cursor, scroll, disposicion, tema, borrador
        v.aplicarTemaOscuro(false);
        v.ponerDisposicion(0.46, 0.72, 0.70);
        v.cerrarTodas(false);
        v.olvidarCerradas();
        {
            int n = v.restaurarSesion();
            marca(n == 4 && v.numPestanas() == 4, "restaurar: 4 pestanas (3 archivos + borrador)");
            marca(v.rutaPestana(0) == fA && v.rutaPestana(1) == fB && v.rutaPestana(2) == fC && v.rutaPestana(3).empty(),
                  "restaurar: conserva el orden");
            marca(v.indiceActivo() == 1, "restaurar: la pestana activa es la que estaba activa");
            int l = 0, c = 0;
            cursorDe(0, l, c);
            marca(l == 5 && c == 3, "restaurar: cursor de la 1a pestana (" + std::to_string(l) + "," + std::to_string(c) + ")");
            marca(v.editor().primeraLineaVisible() == 20, "restaurar: scroll de la 1a pestana (" + std::to_string(v.editor().primeraLineaVisible()) + ")");
            cursorDe(2, l, c);
            marca(l == 3 && c == 2, "restaurar: cursor de la 3a pestana");
            cursorDe(1, l, c);
            marca(l == 10 && c == 1 && v.editor().primeraLineaVisible() == sc1, "restaurar: cursor y scroll de la pestana activa (" + std::to_string(l) + "," + std::to_string(c) + " scroll " + std::to_string(v.editor().primeraLineaVisible()) + ")");
            marca(v.editorPestana(0).texto() == a200 && !v.modificadaPestana(0), "restaurar: las pestanas con archivo reabren desde disco, sin modificar");
            marca(v.modificadaPestana(3) && v.tituloPestana(3).find(L"Sin título") == 0 &&
                      v.editorPestana(3).texto().find("borrador ñ") != std::string::npos,
                  "restaurar: el 'Sin titulo' con texto vuelve marcado como modificado");
            marca(std::abs(v.divisorX() - 0.33) < 0.003 && std::abs(v.divisorYL() - 0.6) < 0.003 && std::abs(v.divisorYR() - 0.5) < 0.003 &&
                      v.temaOscuro(),
                  "restaurar: disposicion de paneles y tema oscuro");
            v.aplicarTemaOscuro(false);
            v.ponerDisposicion(0.46, 0.72, 0.70);
            foto("sesion_restaurada");
        }

        // --- un archivo desaparecio: se omite con aviso en la barra de estado
        v.cerrarTodas(false);
        DeleteFileW(fB.c_str());
        {
            int n = v.restaurarSesion();
            marca(n == 3 && v.numPestanas() == 3 && v.archivosNoEncontrados() == 1, "archivo desaparecido: se omite y se cuenta");
            marca(v.textoEstado() == L"No se encontró 1 archivo de la sesión anterior", "archivo desaparecido: aviso en la barra de estado");
            marca(v.rutaPestana(0) == fA && v.rutaPestana(1) == fC, "archivo desaparecido: el resto conserva el orden");
        }
        v.cerrarTodas(false);
        DeleteFileW(fC.c_str());
        {
            int n = v.restaurarSesion();
            marca(n == 2 && v.archivosNoEncontrados() == 2 && v.textoEstado() == L"No se encontraron 2 archivos de la sesión anterior",
                  "dos archivos desaparecidos: aviso en plural");
        }
        escribirArchivoTexto(fB, lineas(200, "b"));
        escribirArchivoTexto(fC, lineas(200, "c"));

        // --- sesion corrupta / vacia / de version futura: no falla y no se pierde el borrador
        {
            const char* malos[] = {"", "\x01\x02 basura", "Alglen-sesion=99\npestana=1,1,0,x\n", "Alglen-sesion=1\nactiva=\npestana=1\n"};
            int k = 0;
            for (const char* m : malos) {
                v.cerrarTodas(false);
                escribirArchivoTexto(rutaArchivoSesion(carpeta), m);
                int n = v.restaurarSesion();
                marca(n == 1 && v.numPestanas() == 1 && v.modificadaPestana(0) && v.editor().texto().find("borrador ñ") != std::string::npos,
                      "sesion corrupta #" + std::to_string(++k) + ": no falla y el borrador se rescata");
            }
            v.cerrarTodas(false);
            borrarSesion(carpeta);
            marca(v.restaurarSesion() == 0 && v.numPestanas() == 1 && v.tituloPestana(0) == L"Sin título" && !v.modificadaPestana(0),
                  "sin sesion ni borradores: queda la pestana inicial");
        }

        // --- mismo archivo dos veces, ruta relativa, mayusculas
        {
            std::wstring cwd(MAX_PATH, L'\0');
            cwd.resize(GetCurrentDirectoryW(MAX_PATH, &cwd[0]));
            SetCurrentDirectoryW(base.c_str());
            std::string s = "Alglen-sesion=1\nactiva=1\npestana=1,1,0," + aUtf8(fA) + "\npestana=1,1,0," + aUtf8(fA) +
                            "\npestana=2,1,0,Cálculo ñandú 1.alg\npestana=1,1,0," + aUtf8(fC) + "\n";
            escribirArchivoTexto(rutaArchivoSesion(carpeta), s);
            v.cerrarTodas(false);
            int n = v.restaurarSesion();
            SetCurrentDirectoryW(cwd.c_str());
            marca(n == 2 && v.numPestanas() == 2 && v.rutaPestana(0) == fA && v.rutaPestana(1) == fC,
                  "mismo archivo dos veces (y una ruta relativa): una sola pestana");
        }

        // --- tope de 50 pestanas
        {
            std::string s = "Alglen-sesion=1\n";
            std::vector<std::wstring> muchos;
            for (int i = 0; i < 60; ++i) {
                std::wstring f = base + L"\\m" + std::to_wstring(i) + L".alg";
                escribirArchivoTexto(f, "Mostrar \"m\".\n");
                muchos.push_back(f);
                s += "pestana=1,1,0," + aUtf8(f) + "\n";
            }
            v.cerrarTodas(false);
            escribirArchivoTexto(rutaArchivoSesion(carpeta), s);
            int n = v.restaurarSesion();
            marca(n <= kMaxPestanasSesion && v.numPestanas() == kMaxPestanasSesion, "mas de 50 pestanas: se limita a 50 (" + std::to_string(v.numPestanas()) + ")");
            v.cerrarTodas(false);
            for (const auto& f : muchos) DeleteFileW(f.c_str());
        }

        // --- archivo grande (> 1 MB) y archivo que cambio en disco
        {
            std::wstring fG = base + L"\\grande.alg";
            std::string g;
            while (g.size() < 1100 * 1024) g += "Mostrar \"una linea larga de relleno para pesar\".\n";
            escribirArchivoTexto(fG, g);
            escribirArchivoTexto(rutaArchivoSesion(carpeta), "Alglen-sesion=1\npestana=1,1,0," + aUtf8(fG) + "\npestana=1,1,0," + aUtf8(fA) + "\n");
            escribirArchivoTexto(fA, "Mostrar \"cambiado fuera\".\n");
            v.cerrarTodas(false);
            ULONGLONG t0 = GetTickCount64();
            int n = v.restaurarSesion();
            ULONGLONG ms = GetTickCount64() - t0;
            marca(n == 2 && v.editorPestana(0).texto().size() >= g.size() - 16 && v.editorPestana(1).texto() == "Mostrar \"cambiado fuera\".\n",
                  "archivo >1 MB y archivo cambiado en disco (usa el contenido actual) (" + std::to_string(ms) + " ms)");
            marca(ms < 20000, "archivo >1 MB restaura en tiempo razonable");
            v.cerrarTodas(false);
            DeleteFileW(fG.c_str());
            escribirArchivoTexto(fA, a200);
        }

        // --- unidades de red no disponibles: no bloquean
        {
            ULONGLONG t0 = GetTickCount64();
            bool r1 = existeConTiempo(L"\\\\192.0.2.1\\compartido\\a.alg", 1500);
            bool r2 = existeConTiempo(L"\\\\192.0.2.1\\compartido\\b.alg", 1500);   // misma raiz: no espera otra vez
            ULONGLONG ms = GetTickCount64() - t0;
            marca(!r1 && !r2 && ms < 6000, "red no disponible: no existe y no bloquea (" + std::to_string(ms) + " ms)");
            marca(existeConTiempo(fA) && !existeConTiempo(base + L"\\noexiste.alg") && !existeConTiempo(base), "existeConTiempo: archivo local si/no/carpeta no");
        }

        // --- cierre: con sesion no pregunta por 'Sin titulo' con texto, si por archivos modificados
        {
            cfg(true);
            v.cerrarTodas(false);
            v.abrirArchivo(fA);
            v.editor().insertarTexto(L"// cambio\n");
            v.nuevaPestana();
            v.editor().insertarTexto(L"Mostrar \"sin guardar ñ\".\n");
            v.procesarMensajes(80);
            std::vector<std::wstring> preguntadas;
            v.ganchoPregunta = [&](const std::wstring& n) {
                preguntadas.push_back(n);
                return RespuestaGuardar::NoGuardar;
            };
            bool ok = v.prepararCierre();
            marca(ok && preguntadas.size() == 1 && preguntadas[0] == nombreDeArchivo(fA),
                  "cierre con sesion: pregunta por el archivo modificado y NO por el 'Sin titulo' (que va a un borrador)");
            std::string t = texto(rutaArchivoSesion(carpeta));
            marca(t.find("Cálculo ñandú 1.alg") != std::string::npos && !listarBorradores(carpeta).empty(),
                  "cierre con sesion: queda recordado el archivo y el borrador");
            cfg(true);
            v.ponerRecordar(false);
            preguntadas.clear();
            ok = v.prepararCierre();
            marca(ok && preguntadas.size() == 2, "sin recordar: se pregunta por todo como antes (" + std::to_string(preguntadas.size()) + ")");
            v.ponerRecordar(true);
            v.cerrarTodas(false);
            v.ganchoPregunta = nullptr;
        }

        // --- desactivar recordar borra el archivo y no se restaura
        {
            cfg(true);
            v.cerrarTodas(false);
            v.abrirArchivo(fA);
            v.nuevaPestana();
            v.editor().insertarTexto(L"Mostrar \"otro\".\n");
            v.procesarMensajes(80);
            marca(v.guardarSesion() && GetFileAttributesW(rutaArchivoSesion(carpeta).c_str()) != INVALID_FILE_ATTRIBUTES, "recordar: hay archivo de sesion");
            v.ponerRecordar(false);
            marca(!v.recordarPestanas() && GetFileAttributesW(rutaArchivoSesion(carpeta).c_str()) == INVALID_FILE_ATTRIBUTES &&
                      listarBorradores(carpeta).empty(),
                  "desactivar recordar: se borran la sesion y los borradores");
            marca(!leerRecordar(carpeta), "desactivar recordar: el ajuste queda guardado");
            marca(!v.guardarSesion(), "desactivar recordar: ya no se guarda");
            v.cerrarTodas(false);
            marca(v.restaurarSesion() == 0, "desactivar recordar: no se restaura");
            cfg(true);   // al reconfigurar se vuelve a leer el ajuste desde el archivo
            marca(!v.recordarPestanas(), "desactivar recordar: el ajuste sobrevive a reiniciar la ventana");
            v.ponerRecordar(true);
            marca(leerRecordar(carpeta) && v.recordarPestanas() && GetFileAttributesW(rutaArchivoSesion(carpeta).c_str()) != INVALID_FILE_ATTRIBUTES,
                  "reactivar recordar: se guarda de nuevo");
        }

        // --- ventana secundaria: ni restaura ni guarda
        {
            cfg(true);
            v.cerrarTodas(false);
            v.abrirArchivo(fA);
            v.guardarSesion();
            std::string h = huella(rutaArchivoSesion(carpeta));
            v.cerrarTodas(false);
            cfg(true, false);
            marca(v.restaurarSesion() == 0 && v.numPestanas() == 1, "ventana secundaria: no restaura");
            v.abrirArchivo(fB);
            marca(!v.guardarSesion() && huella(rutaArchivoSesion(carpeta)) == h, "ventana secundaria: no guarda");
            v.cerrarTodas(false);
        }

        // --- guardado automatico tras abrir pestanas (sobrevive a un cierre brusco)
        {
            cfg(true, true, 120, 0);
            v.cerrarTodas(false);
            borrarSesion(carpeta);
            v.abrirArchivo(fB);
            v.procesarMensajes(700);
            std::string t = texto(rutaArchivoSesion(carpeta));
            marca(t.find("b.alg") != std::string::npos, "guardado automatico: tras abrir una pestana la sesion se escribe sola");
            v.cerrarPestana(0, false);
            v.procesarMensajes(700);
            t = texto(rutaArchivoSesion(carpeta));
            marca(t.find("b.alg") == std::string::npos, "guardado automatico: tras cerrarla se actualiza");
            cfg(true);
        }

        // --- fallo de escritura (carpeta imposible): sin errores y se pregunta para no perder texto
        {
            std::wstring bloqueo = base + L"\\bloqueo.txt";
            escribirArchivoTexto(bloqueo, "x");
            cfg(true, true, 0, 0, bloqueo + L"\\datos");
            v.cerrarTodas(false);
            v.nuevaPestana();
            v.editor().insertarTexto(L"Mostrar \"no perder\".\n");
            v.procesarMensajes(80);
            marca(!v.guardarSesion(), "fallo de escritura: guardarSesion devuelve false sin lanzar nada");
            int preg = 0;
            v.ganchoPregunta = [&](const std::wstring&) {
                ++preg;
                return RespuestaGuardar::Cancelar;
            };
            marca(!v.prepararCierre() && preg == 1, "fallo de escritura: al cerrar vuelve a preguntar por el texto sin guardar (no se pierde)");
            v.ganchoPregunta = nullptr;
            v.cerrarTodas(false);
            cfg(true);
        }

        // --- reabrir pestana cerrada (Ctrl+Mayus+T)
        {
            cfg(false);
            v.cerrarTodas(false);
            v.olvidarCerradas();
            marca(!v.reabrirCerrada() && v.textoEstado() == L"No hay pestañas cerradas que reabrir", "reabrir: sin pestanas cerradas no hace nada");
            v.abrirArchivo(fA);
            v.abrirArchivo(fB);
            v.abrirArchivo(fC);
            v.activar(1);
            v.editor().ponerCursor(7, 1);
            v.cerrarPestana(1, false);
            marca(v.numCerradas() == 1 && v.numPestanas() == 2, "reabrir: cerrar una pestana con archivo la apila");
            marca(v.reabrirCerrada() && v.rutaActiva() == fB && v.numPestanas() == 3 && v.numCerradas() == 0, "reabrir: vuelve a abrir la ultima cerrada y la activa");
            int l = 0, c = 0;
            v.editor().posicion(l, c);
            marca(l == 7 && c == 1, "reabrir: recupera el cursor");
            // Sin titulo no se apila; la pila tiene tope 10; se salta lo que ya esta abierto o no existe
            v.cerrarTodas(false);
            v.olvidarCerradas();
            v.nuevaPestana();
            v.cerrarPestana(v.indiceActivo(), false);
            marca(v.numCerradas() == 0, "reabrir: las pestanas sin archivo no se apilan");
            std::vector<std::wstring> doce;
            for (int i = 0; i < 12; ++i) {
                std::wstring f = base + L"\\r" + std::to_wstring(i) + L".alg";
                escribirArchivoTexto(f, "Mostrar \"r\".\n");
                doce.push_back(f);
                v.abrirArchivo(f);
            }
            v.cerrarTodas(false);
            marca(v.numCerradas() == 10, "reabrir: la pila guarda como maximo 10");
            DeleteFileW(doce[11].c_str());   // la ultima cerrada ya no existe: se salta a la anterior
            marca(v.reabrirCerrada() && v.rutaActiva() == doce[10], "reabrir: salta las que ya no existen");
            marca(v.reabrirCerrada() && v.rutaActiva() == doce[9] && v.numPestanas() == 2, "reabrir: otra vez reabre la anterior");
            v.abrirArchivo(doce[8]);   // abierta por otro camino: no se duplica
            int antes = v.numPestanas();
            v.reabrirCerrada();
            marca(v.numPestanas() == antes + 1 && v.rutaActiva() == doce[7], "reabrir: salta lo que ya esta abierto");
            // acelerador Ctrl+Mayus+T
            {
                int n = CopyAcceleratorTableW(v.aceleradores(), nullptr, 0);
                std::vector<ACCEL> t((size_t)n);
                CopyAcceleratorTableW(v.aceleradores(), t.data(), n);
                bool hay = false;
                for (const auto& a : t) hay = hay || (a.key == 'T' && a.cmd == ID_ARCHIVO_REABRIR && (a.fVirt & FCONTROL) && (a.fVirt & FSHIFT));
                marca(hay, "reabrir: acelerador Ctrl+Mayus+T");
            }
            v.cerrarTodas(false);
            v.olvidarCerradas();
            for (const auto& f : doce) DeleteFileW(f.c_str());
        }

        // =========================== v0.8 "No perder ediciones" ===========================
        {
            auto existeBorradorArchivo = [&](const std::wstring& ruta) {
                return GetFileAttributesW((carpetaBorradores(carpeta) + L"\\" + nombreBorradorArchivo(ruta)).c_str()) != INVALID_FILE_ATTRIBUTES;
            };
            auto editar = [&](const wchar_t* t) {
                v.editor().insertarTexto(t);
                ULONGLONG fin = GetTickCount64() + 3000;
                do v.procesarMensajes(40);
                while (!v.editor().modificado() && GetTickCount64() < fin);
            };
            // "reinicio brusco": copia sesion.txt y los borradores, cierra las pestanas (lo que borra borradores) y los vuelve a poner
            struct Copia {
                std::string sesion;
                std::vector<std::pair<std::wstring, std::string>> borr;
            };
            auto copiar = [&]() {
                Copia c;
                c.sesion = texto(rutaArchivoSesion(carpeta));
                for (const auto& n : listarBorradoresArchivo(carpeta)) {
                    std::string t;
                    leerBorrador(carpeta, n, t);
                    c.borr.push_back({n, t});
                }
                for (const auto& n : listarBorradores(carpeta)) {
                    std::string t;
                    leerBorrador(carpeta, n, t);
                    c.borr.push_back({n, t});
                }
                return c;
            };
            auto volcar = [&](const Copia& c) {
                borrarSesion(carpeta);
                escribirArchivoTexto(rutaArchivoSesion(carpeta), c.sesion);
                for (const auto& b : c.borr) escribirBorrador(carpeta, b.first, b.second);
            };
            const std::string editado = a200 + "// editado sin guardar ñ\n";
            cfg(true);
            v.ganchoAviso = [](const std::wstring&, const std::wstring&) {};

            // --- formato puro
            {
                EstadoSesion s, r;
                EntradaSesion e1, e2;
                e1.ruta = L"C:\\Cursos, de ñandú\\Cálculo 1.alg";
                e1.conBorrador = true;
                e1.archivo = nombreBorradorArchivo(e1.ruta);
                e1.base = 123456;
                e1.linea = 4;
                e1.columna = 2;
                e1.scroll = 7;
                e2.ruta = L"C:\\x.alg";
                s.pestanas = {e1, e2};
                bool ok = analizarSesion(serializarSesion(s), r);
                marca(ok && r.pestanas.size() == 2 && r.pestanas[0].conBorrador && r.pestanas[0].ruta == e1.ruta &&
                          r.pestanas[0].archivo == e1.archivo && r.pestanas[0].base == 123456 && r.pestanas[0].linea == 4 &&
                          r.pestanas[0].columna == 2 && r.pestanas[0].scroll == 7 && !r.pestanas[1].conBorrador && !r.pestanas[1].borrador,
                      "v0.8 formato: 'modificada=' (ruta con comas, tildes y enie + borrador + huella) ida y vuelta");
                EstadoSesion x;
                marca(analizarSesion("Alglen-sesion=1\nmodificada=1,1,0,5,../../x.alg,C:\\a.alg\nmodificada=1,1,0,5,archivo_zz.alg\nmodificada=basura\n", x) &&
                          x.pestanas.size() == 1 && !x.pestanas[0].conBorrador && x.pestanas[0].ruta == L"C:\\a.alg",
                      "v0.8 formato: nombre de borrador peligroso => pestana normal; lineas rotas se ignoran");
                std::wstring n1 = nombreBorradorArchivo(L"C:\\Carpeta\\Mi Archivo.ALG"), n2 = nombreBorradorArchivo(L"c:\\carpeta\\mi archivo.alg"),
                             n3 = nombreBorradorArchivo(L"C:\\Carpeta\\otro.alg");
                marca(n1 == n2 && n1 != n3 && n1.size() == 28 && n1.compare(0, 8, L"archivo_") == 0 && n1.substr(24) == L".alg",
                      "v0.8 nombre del borrador: hash estable de la ruta sin mayusculas, distinto por archivo");
                marca(huellaTexto("abc") == huellaTexto("abc") && huellaTexto("abc") != huellaTexto("abd") && huellaTexto("") > 0 &&
                          huellaTexto("abc") > 0,
                      "v0.8 huella del contenido");
                // seleccion multiple del cuadro Abrir (logica de parseo)
                const wchar_t uno[] = L"C:\\d\\a b.alg\0\0";
                const wchar_t varios[] = L"C:\\Mis algoritmos\0uno.alg\0dos ñ.alg\0tres.alg\0\0";
                const wchar_t raiz[] = L"C:\\\0a.alg\0b.alg\0\0";
                const wchar_t vacio[] = L"\0\0";
                const wchar_t sinFin[] = {L'C', L':', L'\\', L'a'};
                auto pv1 = partirSeleccionMultiple(uno, sizeof uno / sizeof uno[0]);
                auto pv2 = partirSeleccionMultiple(varios, sizeof varios / sizeof varios[0]);
                auto pv3 = partirSeleccionMultiple(raiz, sizeof raiz / sizeof raiz[0]);
                marca(pv1.size() == 1 && pv1[0] == L"C:\\d\\a b.alg" && pv2.size() == 3 && pv2[0] == L"C:\\Mis algoritmos\\uno.alg" &&
                          pv2[1] == L"C:\\Mis algoritmos\\dos ñ.alg" && pv2[2] == L"C:\\Mis algoritmos\\tres.alg" && pv3.size() == 2 &&
                          pv3[0] == L"C:\\a.alg" && pv3[1] == L"C:\\b.alg" &&
                          partirSeleccionMultiple(vacio, 2).empty() && partirSeleccionMultiple(sinFin, 4).empty() &&
                          partirSeleccionMultiple(nullptr, 0).empty(),
                      "v0.8 Abrir varios: parseo (uno, varios, raiz con barra, vacio, sin terminador)");
            }

            // --- una pestana con archivo editada genera borrador; el archivo real no se toca
            v.cerrarTodas(false);
            v.olvidarCerradas();
            borrarSesion(carpeta);
            escribirArchivoTexto(fA, a200);
            v.abrirArchivo(fA);
            editar(L"// editado sin guardar ñ\n");
            v.editor().ponerCursor(7, 2);
            std::string textoEditado = v.editor().texto();
            marca(v.modificadaPestana(0) && v.guardarSesion(), "v0.8 borrador: pestana con archivo modificada y sesion guardada");
            std::string b1;
            marca(existeBorradorArchivo(fA) && leerBorrador(carpeta, nombreBorradorArchivo(fA), b1) && b1 == textoEditado &&
                      listarBorradoresArchivo(carpeta).size() == 1,
                  "v0.8 borrador: se escribe borradores\\archivo_<hash>.alg con el texto editado");
            marca(texto(fA) == a200, "v0.8 borrador: el archivo real del usuario NO se sobrescribe");
            std::string ses = texto(rutaArchivoSesion(carpeta));
            marca(ses.find("modificada=") != std::string::npos && ses.find(aUtf8(nombreBorradorArchivo(fA))) != std::string::npos &&
                      ses.find("Cálculo ñandú 1.alg") != std::string::npos,
                  "v0.8 borrador: sesion.txt registra ruta original + borrador");
            {
                std::string h1 = huella(rutaArchivoSesion(carpeta));
                marca(v.guardarSesion() && huella(rutaArchivoSesion(carpeta)) == h1, "v0.8 borrador: sin cambios no se reescribe");
            }
            Copia crash = copiar();   // lo que habria en disco si Alglen muriera ahora

            // --- restaurar tras un cierre brusco: texto editado, modificada, ruta original
            v.cerrarTodas(false);
            marca(!existeBorradorArchivo(fA), "v0.8 cerrar pestana a proposito: el borrador se borra");
            volcar(crash);
            {
                int n = v.restaurarSesion();
                marca(n == 1 && v.numPestanas() == 1 && v.editorPestana(0).texto() == textoEditado, "v0.8 restaurar: vuelve el TEXTO EDITADO (no el de disco)");
                marca(v.modificadaPestana(0) && v.rutaPestana(0) == fA && v.tituloPestana(0) == L"Cálculo ñandú 1.alg",
                      "v0.8 restaurar: marcada como modificada y con su ruta original");
                marca(v.archivosCambiadosSesion() == 0 && v.archivosPerdidosSesion() == 0, "v0.8 restaurar: archivo intacto => sin avisos");
                int l = 0, c = 0;
                v.editor().posicion(l, c);
                marca(l == 7 && c == 2, "v0.8 restaurar: conserva el cursor (" + std::to_string(l) + "," + std::to_string(c) + ")");
                marca(existeBorradorArchivo(fA), "v0.8 restaurar: el borrador sigue hasta que se guarde (por si hay otro cierre brusco)");
                marca(texto(fA) == a200, "v0.8 restaurar: el archivo real sigue intacto");
                v.comandoMenu(ID_ARCHIVO_GUARDAR);   // Ctrl+S
                marca(texto(fA) == textoEditado && !v.modificadaPestana(0), "v0.8 Ctrl+S tras restaurar: guarda en el archivo real y quita el '*'");
                marca(!existeBorradorArchivo(fA) && listarBorradoresArchivo(carpeta).empty(), "v0.8 guardar: el borrador desaparece al instante");
                v.guardarSesion();
                marca(texto(rutaArchivoSesion(carpeta)).find("modificada=") == std::string::npos && !existeBorradorArchivo(fA),
                      "v0.8 guardar: la sesion ya no registra cambios pendientes");
                escribirArchivoTexto(fA, a200);
            }

            // --- cerrar pestana a proposito (Cerrar / No guardar / Guardar / Cancelar) y borrador
            {
                v.cerrarTodas(false);
                v.abrirArchivo(fA);
                editar(L"// uno\n");
                v.guardarSesion();
                bool habia = existeBorradorArchivo(fA);
                v.ganchoPregunta = [](const std::wstring&) { return RespuestaGuardar::Cancelar; };
                bool c = v.cerrarPestana(0, true);
                marca(habia && !c && v.numPestanas() == 1 && v.modificadaPestana(0), "v0.8 cerrar pestana: Cancelar no cierra ni toca nada");
                v.guardarSesion();
                marca(existeBorradorArchivo(fA), "v0.8 cerrar pestana: tras Cancelar el borrador sigue");
                v.ganchoPregunta = [](const std::wstring&) { return RespuestaGuardar::NoGuardar; };
                c = v.cerrarPestana(0, true);
                marca(c && !existeBorradorArchivo(fA) && texto(fA) == a200, "v0.8 cerrar pestana + 'No guardar': se borra el borrador y el archivo queda intacto");
                v.ganchoPregunta = nullptr;
                v.abrirArchivo(fA);
                editar(L"// dos\n");
                v.guardarSesion();
                v.nuevaPestana();   // la de fA ya no es la activa: se cierra la NO activa
                v.cerrarPestana(0, false);
                marca(!existeBorradorArchivo(fA), "v0.8 cerrar una pestana no activa: se borra su borrador");
                v.cerrarTodas(false);
                v.abrirArchivo(fA);
                editar(L"// tres\n");
                v.guardarSesion();
                v.cerrarTodas(false);
                marca(!existeBorradorArchivo(fA), "v0.8 Cerrar todas: se borran los borradores");
                v.abrirArchivo(fA);
                v.abrirArchivo(fB);
                v.activar(0);
                editar(L"// cuatro\n");
                v.guardarSesion();
                v.cerrarLasDemas(1, false);
                marca(!existeBorradorArchivo(fA) && v.numPestanas() == 1, "v0.8 Cerrar las demas: se borra el borrador de las cerradas");
                v.cerrarTodas(false);
            }

            // --- cierre de la ventana con varias pestanas modificadas: nada se pierde
            {
                escribirArchivoTexto(fA, a200);
                escribirArchivoTexto(fB, lineas(200, "b"));
                escribirArchivoTexto(fC, lineas(200, "c"));
                v.cerrarTodas(false);
                v.abrirArchivo(fA);
                editar(L"// A editada\n");
                v.abrirArchivo(fB);
                editar(L"// B editada\n");
                v.abrirArchivo(fC);
                editar(L"// C editada\n");
                v.nuevaPestana();
                editar(L"Mostrar \"sin titulo con texto\".\n");
                v.guardarSesion();
                marca(listarBorradoresArchivo(carpeta).size() == 3 && listarBorradores(carpeta).size() == 1, "v0.8 varias pestanas: 3 borradores de archivo + 1 de 'Sin titulo'");
                std::vector<std::wstring> preg;
                v.ganchoPregunta = [&](const std::wstring& n) {
                    preg.push_back(n);
                    if (n == L"b.alg") return RespuestaGuardar::NoGuardar;
                    if (n == L"c.alg") return RespuestaGuardar::Cancelar;
                    return RespuestaGuardar::Guardar;
                };
                bool ok = v.prepararCierre();   // a=Guardar, b=No guardar, c=Cancelar
                marca(!ok && preg.size() == 3, "v0.8 cerrar ventana con 3 modificadas: pregunta por las 3 (Cancelar en la ultima aborta)");
                marca(!v.modificadaPestana(0) && texto(fA).find("A editada") != std::string::npos, "v0.8 cerrar ventana: lo guardado antes del Cancelar queda guardado");
                marca(v.modificadaPestana(1) && v.modificadaPestana(2) && v.numPestanas() == 4, "v0.8 cerrar ventana: tras Cancelar siguen abiertas y modificadas");
                v.guardarSesion();
                marca(existeBorradorArchivo(fB) && existeBorradorArchivo(fC) && !existeBorradorArchivo(fA),
                      "v0.8 cerrar ventana: el 'No guardar' de un cierre CANCELADO no descarta los cambios (siguen en borrador)");
                preg.clear();
                v.ganchoPregunta = [&](const std::wstring& n) {
                    preg.push_back(n);
                    return n == L"b.alg" ? RespuestaGuardar::NoGuardar : RespuestaGuardar::Guardar;
                };
                ok = v.prepararCierre();
                marca(ok && preg.size() == 2 && texto(fC).find("C editada") != std::string::npos && texto(fB) == lineas(200, "b"),
                      "v0.8 cerrar ventana: Guardar escribe el archivo, No guardar lo deja como estaba");
                std::string t = texto(rutaArchivoSesion(carpeta));
                marca(t.find("modificada=") == std::string::npos && listarBorradoresArchivo(carpeta).empty() && !listarBorradores(carpeta).empty() &&
                          t.find("b.alg") != std::string::npos,
                      "v0.8 cerrar ventana: lo guardado o descartado no deja borrador; el 'Sin titulo' si; las pestanas se recuerdan");
                // al volver a abrir: B y C desde disco, sin modificar; el 'Sin titulo' recuperado
                v.ganchoPregunta = nullptr;
                v.cerrarTodas(false);
                int n = v.restaurarSesion();
                marca(n == 4 && !v.modificadaPestana(1) && v.editorPestana(1).texto() == lineas(200, "b") && v.modificadaPestana(3) &&
                          v.editorPestana(3).texto().find("sin titulo con texto") != std::string::npos,
                      "v0.8 tras cerrar la ventana: archivos desde disco, 'Sin titulo' recuperado");
                v.ganchoPregunta = nullptr;
                v.cerrarTodas(false);
                borrarSesion(carpeta);
            }

            // --- con "recordar" desactivado se conserva la pregunta y no hay borradores
            {
                v.abrirArchivo(fA);
                v.ponerRecordar(false);
                editar(L"// sin recordar\n");
                v.guardarSesion();
                std::vector<std::wstring> preg;
                v.ganchoPregunta = [&](const std::wstring& n) {
                    preg.push_back(n);
                    return RespuestaGuardar::Cancelar;
                };
                marca(!existeBorradorArchivo(fA) && !v.prepararCierre() && preg.size() == 1, "v0.8 sin recordar: no hay borrador y se conserva la pregunta de guardar");
                v.ganchoPregunta = nullptr;
                v.ponerRecordar(true);
                v.guardarSesion();
                marca(existeBorradorArchivo(fA), "v0.8 al reactivar recordar: la pestana modificada pasa a borrador");
                v.cerrarTodas(false);
                borrarSesion(carpeta);
                escribirArchivoTexto(fA, a200);
            }

            // --- el archivo cambio en disco mientras tanto: se restaura el borrador y se avisa
            {
                v.cerrarTodas(false);
                v.abrirArchivo(fA);
                editar(L"// mi edicion\n");
                std::string miTexto = v.editor().texto();
                v.guardarSesion();
                Copia c = copiar();
                v.cerrarTodas(false);
                volcar(c);
                escribirArchivoTexto(fA, "Mostrar \"cambiado por otro programa\".\n");
                int n = v.restaurarSesion();
                marca(n == 1 && v.editorPestana(0).texto() == miTexto && v.modificadaPestana(0) && v.rutaPestana(0) == fA &&
                          v.archivosCambiadosSesion() == 1,
                      "v0.8 archivo cambiado en disco: se restaura MI texto, modificada, con su ruta");
                marca(v.textoEstado().find(L"cambió en disco") != std::wstring::npos && v.textoEstado().find(L"Cálculo") != std::wstring::npos,
                      "v0.8 archivo cambiado en disco: aviso discreto en la barra de estado");
                marca(texto(fA) == "Mostrar \"cambiado por otro programa\".\n", "v0.8 archivo cambiado en disco: el archivo de disco no se toca");
                v.cerrarTodas(false);
                escribirArchivoTexto(fA, a200);
            }

            // --- el archivo desaparecio: pestana con su nombre, sin ruta valida => Guardar como
            {
                v.cerrarTodas(false);
                v.abrirArchivo(fA);
                v.editor().ponerCursor(3, 1);
                editar(L"// edicion de un archivo que desaparecera\n");
                std::string miTexto = v.editor().texto();
                v.guardarSesion();
                Copia c = copiar();
                v.cerrarTodas(false);
                volcar(c);
                DeleteFileW(fA.c_str());
                int n = v.restaurarSesion();
                marca(n == 1 && v.numPestanas() == 1 && v.editorPestana(0).texto() == miTexto && v.modificadaPestana(0),
                      "v0.8 archivo desaparecido: se restaura el borrador, modificado");
                marca(v.rutaPestana(0).empty() && v.rutaPerdidaPestana(0) == fA && v.tituloPestana(0) == L"Cálculo ñandú 1.alg" &&
                          v.archivosPerdidosSesion() == 1 && v.archivosNoEncontrados() == 0,
                      "v0.8 archivo desaparecido: conserva el nombre pero sin ruta valida");
                marca(v.textoEstado().find(L"ya no existe") != std::wstring::npos, "v0.8 archivo desaparecido: aviso discreto en la barra de estado");
                // la sesion lo sigue recordando (segundo cierre brusco)
                v.guardarSesion();
                marca(existeBorradorArchivo(fA) && texto(rutaArchivoSesion(carpeta)).find("modificada=") != std::string::npos,
                      "v0.8 archivo desaparecido: sigue recordado en la sesion hasta guardarlo");
                // Guardar => pide 'Guardar como' (con el nombre original sugerido); si se cancela, no pasa nada
                std::wstring sugerido;
                int llamadas = 0;
                v.ganchoGuardarComo = [&](const std::wstring& s, std::wstring&) {
                    sugerido = s;
                    ++llamadas;
                    return false;
                };
                v.comandoMenu(ID_ARCHIVO_GUARDAR);
                marca(llamadas == 1 && sugerido == fA && v.modificadaPestana(0) && v.rutaPestana(0).empty() && GetFileAttributesW(fA.c_str()) == INVALID_FILE_ATTRIBUTES,
                      "v0.8 archivo desaparecido: Guardar pide 'Guardar como' (sugiere el nombre original); cancelar no pierde nada");
                const std::wstring fNuevo = base + L"\\recuperado ñ.alg";
                v.ganchoGuardarComo = [&](const std::wstring&, std::wstring& r) {
                    r = fNuevo;
                    return true;
                };
                v.comandoMenu(ID_ARCHIVO_GUARDAR);
                v.ganchoGuardarComo = nullptr;
                marca(texto(fNuevo) == miTexto && !v.modificadaPestana(0) && v.rutaPestana(0) == fNuevo && v.rutaPerdidaPestana(0).empty() &&
                          v.tituloPestana(0) == L"recuperado ñ.alg",
                      "v0.8 archivo desaparecido: 'Guardar como' escribe el texto recuperado y la pestana pasa a ser normal");
                marca(!existeBorradorArchivo(fA) && !existeBorradorArchivo(fNuevo), "v0.8 archivo desaparecido: al guardar no queda borrador");
                v.cerrarTodas(false);
                DeleteFileW(fNuevo.c_str());
                escribirArchivoTexto(fA, a200);
            }

            // --- borradores huerfanos: con sesion valida se limpian al arrancar; sin sesion se rescatan
            {
                v.cerrarTodas(false);
                borrarSesion(carpeta);
                escribirBorrador(carpeta, L"archivo_0123456789abcdef.alg", "Mostrar \"huerfano\".\n");
                v.abrirArchivo(fB);
                v.guardarSesion();
                v.cerrarTodas(false);
                escribirBorrador(carpeta, L"archivo_0123456789abcdef.alg", "Mostrar \"huerfano\".\n");   // cerrarTodas no lo toca; aseguramos que exista
                marca(!listarBorradoresArchivo(carpeta).empty(), "v0.8 huerfanos: preparado un borrador sin pestana");
                v.restaurarSesion();
                marca(listarBorradoresArchivo(carpeta).empty() && v.numPestanas() == 1 && v.rutaPestana(0) == fB,
                      "v0.8 huerfanos: con la sesion valida el borrador sobrante se borra al arrancar");
                v.cerrarTodas(false);
                borrarSesion(carpeta);
                escribirBorrador(carpeta, L"archivo_0123456789abcdef.alg", "Mostrar \"rescatado\".\n");
                int n = v.restaurarSesion();
                marca(n == 1 && v.modificadaPestana(0) && v.editorPestana(0).texto().find("rescatado") != std::string::npos,
                      "v0.8 huerfanos: sin sesion (borrada o corrupta) el borrador se rescata como 'Sin titulo'");
                v.cerrarTodas(false);
                borrarSesion(carpeta);
            }

            // --- guardado automatico por cambios de texto (1,5 s -> aqui 120 ms)
            {
                cfg(true, true, 120, 0);
                v.cerrarTodas(false);
                borrarSesion(carpeta);
                escribirArchivoTexto(fA, a200);
                v.abrirArchivo(fA);
                v.procesarMensajes(400);
                editar(L"// autoguardado\n");
                v.procesarMensajes(700);
                std::string b;
                marca(existeBorradorArchivo(fA) && leerBorrador(carpeta, nombreBorradorArchivo(fA), b) && b.find("autoguardado") != std::string::npos,
                      "v0.8 autoguardado: un cambio de texto escribe el borrador solo, sin cambiar de pestana");
                editar(L"// segundo\n");
                v.procesarMensajes(700);
                marca(leerBorrador(carpeta, nombreBorradorArchivo(fA), b) && b.find("segundo") != std::string::npos, "v0.8 autoguardado: el siguiente cambio tambien");
                v.comandoMenu(ID_ARCHIVO_GUARDAR);
                v.procesarMensajes(700);
                marca(!existeBorradorArchivo(fA) && texto(rutaArchivoSesion(carpeta)).find("modificada=") == std::string::npos,
                      "v0.8 autoguardado: al guardar el archivo el borrador desaparece");
                v.cerrarTodas(false);
                cfg(true);
                escribirArchivoTexto(fA, a200);
                borrarSesion(carpeta);
            }

            // --- Abrir varios archivos a la vez
            {
                cfg(false);
                v.cerrarTodas(false);
                v.olvidarCerradas();
                int llamadas = 0;
                v.ganchoAbrir = [&](std::vector<std::wstring>& r) {
                    ++llamadas;
                    r = {fA, fB, fC};
                    return true;
                };
                v.comandoMenu(ID_ARCHIVO_ABRIR);
                marca(llamadas == 1 && v.numPestanas() == 3 && v.rutaPestana(0) == fA && v.rutaPestana(1) == fB && v.rutaPestana(2) == fC &&
                          v.indiceActivo() == 2,
                      "v0.8 Abrir varios: 3 archivos en 3 pestanas, en orden, el ultimo activo");
                marca(v.textoEstado() == L"Abiertos 3 archivos", "v0.8 Abrir varios: aviso en la barra de estado");
                v.ganchoAbrir = [&](std::vector<std::wstring>& r) {
                    r = {fA, base + L"\\noexiste.alg", fB};
                    return true;
                };
                std::wstring avisoTxt;
                v.ganchoAviso = [&](const std::wstring&, const std::wstring& t) { avisoTxt = t; };
                v.comandoMenu(ID_ARCHIVO_ABRIR);
                marca(v.numPestanas() == 3 && v.indiceActivo() == 1 && avisoTxt.find(L"noexiste.alg") != std::wstring::npos,
                      "v0.8 Abrir varios: los ya abiertos solo se activan; uno ilegible da un unico aviso con su nombre");
                v.ganchoAviso = [](const std::wstring&, const std::wstring&) {};
                v.ganchoAbrir = [&](std::vector<std::wstring>& r) {
                    r = {base + L"\\nuevo.alg"};
                    escribirArchivoTexto(r[0], "Mostrar \"nuevo\".\n");
                    return true;
                };
                v.comandoMenu(ID_ARCHIVO_ABRIR);
                marca(v.numPestanas() == 4 && v.rutaActiva() == base + L"\\nuevo.alg", "v0.8 Abrir: un solo archivo se comporta como siempre");
                DeleteFileW((base + L"\\nuevo.alg").c_str());
                int antes = v.numPestanas();
                v.ganchoAbrir = [&](std::vector<std::wstring>&) { return false; };
                v.comandoMenu(ID_ARCHIVO_ABRIR);
                marca(v.numPestanas() == antes, "v0.8 Abrir: cancelar el cuadro no hace nada");
                v.ganchoAbrir = nullptr;
                v.cerrarTodas(false);
                v.olvidarCerradas();
            }
            v.ganchoAviso = nullptr;
            v.ganchoPregunta = nullptr;
            v.ganchoGuardarComo = nullptr;
            escribirArchivoTexto(fA, a200);
            escribirArchivoTexto(fB, lineas(200, "b"));
            escribirArchivoTexto(fC, lineas(200, "c"));
            borrarSesion(carpeta);
        }

        // --- limpieza y comprobacion final: nada toco el %APPDATA% real
        cfg(false);
        v.ganchoAviso = nullptr;
        v.cerrarTodas(false);
        v.olvidarCerradas();
        DeleteFileW(fA.c_str());
        DeleteFileW(fB.c_str());
        DeleteFileW(fC.c_str());
        borrarArbol(base);
        marca(carpeta != real && huella(rutaArchivoSesion(real)) == hSesionReal && huella(real + L"\\ajustes.txt") == hAjustesReal &&
                  huella(real) == hCarpetaReal,
              "--autoprueba no toca la sesion real (" + std::string(hSesionReal == "no" ? "no existia" : "intacta") + ")");
        marca(!v.sesionActiva() && v.recordarPestanas(), "sesion: la autoprueba termina con la sesion desactivada");
    }

    // 16. cerrar (sin cambios pendientes: no pregunta)
    v.ganchoPregunta = [](const std::wstring&) { return RespuestaGuardar::Cancelar; };
    v.cerrarTodas(false);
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
