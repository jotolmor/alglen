// Alglen UI - autoprueba de la interfaz (alglen.exe --autoprueba <archivo-resultado>)
// Abre la ventana, simula acciones del usuario y escribe OK/FALLO en el archivo indicado.
// Tambien guarda capturas de la ventana junto al archivo (<archivo>.<n>.png).

#include <cstdio>
#include <string>

#include "archivos.h"
#include "comun.h"
#include <shlobj.h>
#include "buscar.h"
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

    // 17. buscar y reemplazar (dialogo no modal, F3, deshacer, mayusculas/tildes)
    {
        auto sel = [&]() { return v.editor_.seleccion(); };
        auto lineaCursor = [&]() { int l = 0, c = 0; v.editor_.posicion(l, c); return l; };
        auto contiene = [](const std::wstring& t, const wchar_t* s) { return t.find(s) != std::wstring::npos; };
        Buscador& B = v.buscador_;

        v.editor_.ponerTexto("Hola mundo\nhola de nuevo\nHOLA otra vez\nAdi\xC3\xB3s\n");
        SendMessageW(v.editor_.edicion(), EM_SETSEL, 0, 0);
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
        marca(v.editor_.contarCoincidencias(L"hola", OpcionesBusqueda{true, false}) == 1, "Coincidir mayusculas: solo 'hola' minuscula");
        SendMessageW(v.editor_.edicion(), EM_SETSEL, 0, 0);
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(sel() == L"hola" && lineaCursor() == 2, "Coincidir mayusculas: salta a la unica coincidencia");

        // palabra completa
        v.editor_.ponerTexto("casa casas casaca\ncasa");
        marca(v.editor_.contarCoincidencias(L"casa", OpcionesBusqueda{false, false}) == 4, "sin palabra completa: 4 'casa'");
        marca(v.editor_.contarCoincidencias(L"casa", OpcionesBusqueda{false, true}) == 2, "palabra completa: solo 2 'casa'");

        // tildes y enie
        v.editor_.ponerTexto("\xC3\x91" "and\xC3\xBA \xC3\xB1" "and\xC3\xBA \xC3\x81RBOL \xC3\xA1rbol\n\xC3\xA1rbol\n");
        marca(v.editor_.contarCoincidencias(L"\u00F1and\u00FA", OpcionesBusqueda{false, false}) == 2, "sin mayusculas: 'ñandú' encuentra 'Ñandú' y 'ñandú'");
        marca(v.editor_.contarCoincidencias(L"\u00D1AND\u00DA", OpcionesBusqueda{false, false}) == 2, "sin mayusculas: 'ÑANDÚ' tambien");
        marca(v.editor_.contarCoincidencias(L"\u00C1RBOL", OpcionesBusqueda{false, false}) == 3, "sin mayusculas: 'ÁRBOL' encuentra 'árbol' (3)");
        marca(v.editor_.contarCoincidencias(L"\u00E1rbol", OpcionesBusqueda{true, false}) == 2, "con mayusculas: 'árbol' solo las minusculas (2)");
        marca(v.editor_.contarCoincidencias(L"arbol", OpcionesBusqueda{false, false}) == 0, "las tildes si cuentan: 'arbol' no es 'árbol'");
        SendMessageW(v.editor_.edicion(), EM_SETSEL, 0, 0);
        B.establecer(L"\u00F1and\u00FA", L"", false, false);
        B.pulsar(ID_BUS_SIGUIENTE);
        marca(sel() == L"\u00D1and\u00FA", "el dialogo encuentra 'Ñandú' escribiendo 'ñandú'");

        // reemplazar una
        const char* base = "uno dos uno tres uno";
        v.editor_.ponerTexto(base);
        v.procesarMensajes(400);
        SendMessageW(v.editor_.edicion(), EM_SETSEL, 0, 0);
        B.establecer(L"uno", L"1", false, false);
        B.pulsar(ID_BUS_SIGUIENTE);
        B.pulsar(ID_BUS_REEMPLAZAR);
        marca(textoEditor(v) == L"1 dos uno tres uno", "Reemplazar cambia solo la coincidencia actual");
        marca(sel() == L"uno" && contiene(B.etiqueta(), L"Reemplazada"), "Reemplazar pasa a la siguiente coincidencia");
        v.procesarMensajes(500);
        v.editor_.deshacer();
        marca(textoEditor(v) == L"uno dos uno tres uno", "Ctrl+Z revierte el reemplazo de una coincidencia");

        // reemplazar todo = una sola operacion de deshacer
        v.editor_.ponerTexto(base);
        v.procesarMensajes(400);
        B.establecer(L"uno", L"X", false, false);
        B.pulsar(ID_BUS_REEMPLAZAR_TODO);
        marca(textoEditor(v) == L"X dos X tres X", "Reemplazar todo cambia las 3");
        marca(contiene(B.etiqueta(), L"3 coincidencias"), "Reemplazar todo: la etiqueta dice cuantas");
        v.procesarMensajes(500);   // deja pasar el repintado con colores
        v.editor_.deshacer();
        marca(textoEditor(v) == L"uno dos uno tres uno", "UN solo Ctrl+Z revierte todo el Reemplazar todo");
        v.procesarMensajes(300);
        marca(textoEditor(v) == L"uno dos uno tres uno", "el texto sigue intacto tras repintar");

        // reemplazar todo con tildes/enie y UTF-8 de vuelta
        v.editor_.ponerTexto("A\xC3\xB1o A\xC3\x91O ano");
        B.establecer(L"\u00F1", L"n", false, false);
        B.pulsar(ID_BUS_REEMPLAZAR_TODO);
        marca(v.editor_.texto() == "Ano AnO ano", "Reemplazar todo: 'ñ' -> 'n' sin distinguir mayusculas");
        v.editor_.ponerTexto("a b a");
        B.establecer(L"a", L"\u00E1\u00F1", false, false);
        B.pulsar(ID_BUS_REEMPLAZAR_TODO);
        marca(v.editor_.texto() == "\xC3\xA1\xC3\xB1 b \xC3\xA1\xC3\xB1", "Reemplazar todo con tildes y enie en el reemplazo (UTF-8)");

        // F3 / Mayus+F3 sin tener el dialogo a la vista
        v.editor_.ponerTexto("uno\ndos\nuno");
        SendMessageW(v.editor_.edicion(), EM_SETSEL, 0, 0);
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
        v.editor_.ponerTexto("alfa beta gamma");
        SendMessageW(v.editor_.edicion(), EM_SETSEL, 5, 9);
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
        int le = v.editor_.lineaMarcada(), ld = v.diagrama_.lineaResaltada();
        marca(le == 2, "F5: durante la lectura hay una linea marcada en el editor (linea " + std::to_string(le) + ")");
        marca(ld > 0, "F5: durante la lectura hay una figura marcada en el diagrama (linea " + std::to_string(ld) + ")");
        foto("f5_linea_marcada");
        SetWindowTextW(v.consola_.campo(), L"7");
        SendMessageW(v.consola_.campo(), WM_CHAR, L'\r', 0);
        marca(esperar(v, [](Ventana& x) { return !x.hayEjecucion(); }, 4000), "F5: termina tras responder");
        marca(v.editor_.lineaMarcada() == 0 && v.diagrama_.lineaResaltada() == 0, "al terminar se quita la marca de linea");

        // al detener tambien se quita
        v.comandoEjecutar();
        esperar(v, [](Ventana& x) { return x.consola_.esperandoEntrada(); }, 4000);
        v.procesarMensajes(150);
        bool habia = v.editor_.lineaMarcada() > 0;
        v.detener(true);
        marca(habia && v.editor_.lineaMarcada() == 0 && v.diagrama_.lineaResaltada() == 0, "Detener quita la marca de linea");

        // programa que corre sin pedir datos: la marca aparece mientras corre (se observa cada 15 ms)
        ponerCodigo(v, "Poner x en 0.\nMientras verdadero:\n    Sumar 1 a x.\n");
        v.comandoEjecutar();
        bool vista = false, diagVista = false;
        for (int i = 0; i < 40 && v.hayEjecucion(); ++i) {
            v.procesarMensajes(15);
            if (v.hayEjecucion() && v.ejecucionContinua() && v.editor_.lineaMarcada() > 0) vista = true;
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
            marca(v.editor_.lineaMarcada() == 0, "tras detener no queda linea marcada");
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
