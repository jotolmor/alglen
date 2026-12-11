#include "ventana.h"

#include <shellapi.h>
#include <windowsx.h>

#include "../motor/diagrama.h"
#include "../motor/exportar.h"
#include "../motor/parser.h"
#include "archivos.h"
#include "dialogos.h"

namespace ui {

static const wchar_t* kClaseVentana = L"AlglenVentana";
static const UINT_PTR kTimerAnalisis = 10;
static const UINT_PTR kTimerSondeo = 11;

static const wchar_t* kTextoInicial =
    L"Algoritmo: Mi primer algoritmo\n"
    L"// Escribe una frase por línea. Pulsa F5 para ejecutar o F10 para ir paso a paso.\n"
    L"Pedir al usuario \"¿Cómo te llamas?\" y guardarlo en nombre.\n"
    L"Mostrar \"Hola,\", nombre.\n";

// ---------------------------------------------------------------- arranque

Ventana* Ventana::crear(int mostrar, const std::wstring& archivoInicial) {
    static Ventana v;   // vive hasta el final del proceso
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = &Ventana::proc;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kClaseVentana;
    wc.hIcon = crearIcono(32);
    wc.hIconSm = crearIcono(16);
    RegisterClassExW(&wc);
    Editor::registrarClases();
    PanelDiagrama::registrarClase();
    Consola::registrarClase();
    PanelVariables::registrarClase();
    registrarClasesDialogos();
    Buscador::registrarClase();

    int ancho = esc(1280), alto = esc(800);
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    ancho = std::min(ancho, (int)(area.right - area.left));
    alto = std::min(alto, (int)(area.bottom - area.top));
    int x = area.left + ((area.right - area.left) - ancho) / 2, y = area.top + ((area.bottom - area.top) - alto) / 2;
    HWND h = CreateWindowExW(0, kClaseVentana, L"Alglen", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, x, y, ancho, alto, nullptr,
                             nullptr, instancia(), &v);
    if (!h) return nullptr;
    DragAcceptFiles(h, TRUE);   // soltar un .alg sobre la ventana lo abre (WM_DROPFILES)
    if (!archivoInicial.empty()) v.abrirArchivo(archivoInicial);
    ShowWindow(h, mostrar);
    UpdateWindow(h);
    return &v;
}

void Ventana::procesarMensajes(int ms) {
    ULONGLONG fin = GetTickCount64() + (ULONGLONG)ms;
    MSG m;
    do {
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) return;
            if (buscador_.procesarTecla(&m)) continue;
            if (GetAncestor(m.hwnd, GA_ROOT) == hwnd_ && TranslateAcceleratorW(hwnd_, aceleradores_, &m)) continue;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (ms > 0) MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
    } while (GetTickCount64() < fin);
}

int Ventana::bucle() {
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (buscador_.procesarTecla(&m)) continue;
        if (GetAncestor(m.hwnd, GA_ROOT) == hwnd_ && TranslateAcceleratorW(hwnd_, aceleradores_, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return (int)m.wParam;
}

LRESULT CALLBACK Ventana::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Ventana* v;
    if (m == WM_NCCREATE) {
        v = static_cast<Ventana*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        v->hwnd_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)v);
    } else {
        v = reinterpret_cast<Ventana*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return v ? v->msg(m, w, l) : DefWindowProcW(h, m, w, l);
}

// ---------------------------------------------------------------- menus y barra

HMENU Ventana::crearMenu() {
    HMENU barra = CreateMenu();
    auto item = [](HMENU m, int id, const wchar_t* t) { AppendMenuW(m, MF_STRING, (UINT_PTR)id, t); };
    auto sep = [](HMENU m) { AppendMenuW(m, MF_SEPARATOR, 0, nullptr); };
    auto sub = [&](const wchar_t* titulo) {
        HMENU m = CreatePopupMenu();
        AppendMenuW(barra, MF_POPUP, (UINT_PTR)m, titulo);
        return m;
    };
    HMENU a = sub(L"&Archivo");
    item(a, ID_ARCHIVO_NUEVO, L"&Nuevo\tCtrl+N");
    item(a, ID_ARCHIVO_ABRIR, L"&Abrir...\tCtrl+O");
    item(a, ID_ARCHIVO_GUARDAR, L"&Guardar\tCtrl+S");
    item(a, ID_ARCHIVO_GUARDARCOMO, L"Guardar &como...\tCtrl+Mayús+S");
    sep(a);
    item(a, ID_ARCHIVO_SALIR, L"&Salir\tAlt+F4");
    HMENU e = sub(L"&Editar");
    item(e, ID_EDITAR_DESHACER, L"&Deshacer\tCtrl+Z");
    item(e, ID_EDITAR_REHACER, L"&Rehacer\tCtrl+Y");
    sep(e);
    item(e, ID_EDITAR_CORTAR, L"Cor&tar\tCtrl+X");
    item(e, ID_EDITAR_COPIAR, L"&Copiar\tCtrl+C");
    item(e, ID_EDITAR_PEGAR, L"&Pegar\tCtrl+V");
    item(e, ID_EDITAR_TODO, L"Seleccionar &todo\tCtrl+A");
    sep(e);
    item(e, ID_EDITAR_BUSCAR, L"&Buscar...\tCtrl+F");
    item(e, ID_EDITAR_SIGUIENTE, L"Buscar &siguiente\tF3");
    item(e, ID_EDITAR_ANTERIOR, L"Buscar &anterior\tMayús+F3");
    item(e, ID_EDITAR_REEMPLAZAR, L"R&eemplazar...\tCtrl+H");
    sep(e);
    item(e, ID_EDITAR_AUTOCOMPLETAR, L"Auto&completar\tCtrl+Espacio");
    HMENU j = sub(L"E&jecutar");
    item(j, ID_EJECUTAR_EJECUTAR, L"&Ejecutar\tF5");
    item(j, ID_EJECUTAR_PASO, L"&Paso a paso\tF10");
    item(j, ID_EJECUTAR_DETENER, L"&Detener\tMayús+F5");
    item(j, ID_EJECUTAR_REINICIAR, L"&Reiniciar\tCtrl+F5");
    HMENU d = sub(L"&Diagrama");
    item(d, ID_DIAGRAMA_ACERCAR, L"&Acercar\tCtrl++");
    item(d, ID_DIAGRAMA_ALEJAR, L"A&lejar\tCtrl+-");
    item(d, ID_DIAGRAMA_AJUSTAR, L"A&justar a la ventana\tCtrl+0");
    sep(d);
    item(d, ID_DIAGRAMA_PNG, L"Exportar como &PNG...");
    item(d, ID_DIAGRAMA_SVG, L"Exportar como &SVG...");
    HMENU x = sub(L"E&xportar");
    item(x, ID_EXPORTAR_CPP, L"Exportar a &C++...");
    item(x, ID_EXPORTAR_PYTHON, L"Exportar a &Python...");
    HMENU v = sub(L"&Ver");
    item(v, ID_VER_TEMA_OSCURO, L"Tema &oscuro");
    HMENU y = sub(L"A&yuda");
    item(y, ID_AYUDA_MANUAL, L"&Manual\tF1");
    item(y, ID_AYUDA_FRASES, L"&Frases disponibles");
    sep(y);
    item(y, ID_AYUDA_ACERCA, L"&Acerca de Alglen");
    return barra;
}

HACCEL Ventana::crearAceleradores() {
    ACCEL t[] = {
        {FCONTROL | FVIRTKEY, 'N', ID_ARCHIVO_NUEVO},
        {FCONTROL | FVIRTKEY, 'O', ID_ARCHIVO_ABRIR},
        {FCONTROL | FVIRTKEY, 'S', ID_ARCHIVO_GUARDAR},
        {FCONTROL | FSHIFT | FVIRTKEY, 'S', ID_ARCHIVO_GUARDARCOMO},
        {FVIRTKEY, VK_F5, ID_EJECUTAR_EJECUTAR},
        {FVIRTKEY, VK_F10, ID_EJECUTAR_PASO},
        {FSHIFT | FVIRTKEY, VK_F5, ID_EJECUTAR_DETENER},
        {FCONTROL | FVIRTKEY, VK_F5, ID_EJECUTAR_REINICIAR},
        {FVIRTKEY, VK_F1, ID_AYUDA_MANUAL},
        {FCONTROL | FVIRTKEY, VK_SPACE, ID_EDITAR_AUTOCOMPLETAR},
        {FCONTROL | FVIRTKEY, 'F', ID_EDITAR_BUSCAR},
        {FCONTROL | FVIRTKEY, 'H', ID_EDITAR_REEMPLAZAR},
        {FVIRTKEY, VK_F3, ID_EDITAR_SIGUIENTE},
        {FSHIFT | FVIRTKEY, VK_F3, ID_EDITAR_ANTERIOR},
        {FCONTROL | FVIRTKEY, VK_OEM_PLUS, ID_DIAGRAMA_ACERCAR},
        {FCONTROL | FVIRTKEY, VK_ADD, ID_DIAGRAMA_ACERCAR},
        {FCONTROL | FVIRTKEY, VK_OEM_MINUS, ID_DIAGRAMA_ALEJAR},
        {FCONTROL | FVIRTKEY, VK_SUBTRACT, ID_DIAGRAMA_ALEJAR},
        {FCONTROL | FVIRTKEY, '0', ID_DIAGRAMA_AJUSTAR},
        {FCONTROL | FVIRTKEY, VK_NUMPAD0, ID_DIAGRAMA_AJUSTAR},
    };
    return CreateAcceleratorTableW(t, (int)(sizeof t / sizeof t[0]));
}

void Ventana::crearBarra() {
    barra_ = CreateWindowExW(0, TOOLBARCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_LIST |
                             TBSTYLE_TOOLTIPS | CCS_NODIVIDER | CCS_TOP, 0, 0, 0, 0, hwnd_,
                             (HMENU)(INT_PTR)ID_CTL_BARRA, instancia(), nullptr);
    SendMessageW(barra_, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessageW(barra_, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS);
    SendMessageW(barra_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
    struct B { int id; const wchar_t* texto; };
    const B botones[] = {
        {ID_ARCHIVO_NUEVO, L"Nuevo"}, {ID_ARCHIVO_ABRIR, L"Abrir"}, {ID_ARCHIVO_GUARDAR, L"Guardar"}, {0, nullptr},
        {ID_EJECUTAR_EJECUTAR, L"▶ Ejecutar"}, {ID_EJECUTAR_PASO, L"Paso a paso"}, {ID_EJECUTAR_DETENER, L"■ Detener"},
        {ID_EJECUTAR_REINICIAR, L"Reiniciar"}, {0, nullptr},
        {ID_DIAGRAMA_ACERCAR, L"Acercar"}, {ID_DIAGRAMA_ALEJAR, L"Alejar"}, {ID_DIAGRAMA_AJUSTAR, L"Ajustar"}, {0, nullptr},
        {ID_DIAGRAMA_PNG, L"PNG"}, {ID_DIAGRAMA_SVG, L"SVG"}, {ID_EXPORTAR_CPP, L"C++"}, {ID_EXPORTAR_PYTHON, L"Python"},
        {0, nullptr}, {ID_AYUDA_MANUAL, L"Manual"}};
    for (const B& b : botones) {
        TBBUTTON t = {};
        if (b.id == 0) {
            t.fsStyle = BTNS_SEP;
            t.iBitmap = esc(8);
        } else {
            t.iBitmap = I_IMAGENONE;
            t.idCommand = b.id;
            t.fsState = TBSTATE_ENABLED;
            t.fsStyle = BTNS_BUTTON | BTNS_AUTOSIZE | BTNS_SHOWTEXT;
            t.iString = (INT_PTR)b.texto;
        }
        SendMessageW(barra_, TB_ADDBUTTONSW, 1, (LPARAM)&t);
    }
    SendMessageW(barra_, TB_AUTOSIZE, 0, 0);
}

bool Ventana::alCrear() {
    ponerDpi((int)GetDpiForWindow(hwnd_));
    recrearFuentes();
    menu_ = crearMenu();
    SetMenu(hwnd_, menu_);
    aceleradores_ = crearAceleradores();
    crearBarra();
    estado_ = CreateWindowExW(0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, hwnd_,
                              (HMENU)(INT_PTR)ID_CTL_ESTADO, instancia(), nullptr);
    SendMessageW(estado_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
    editor_.crear(hwnd_, ID_CTL_EDITOR);
    diagrama_.crear(hwnd_, ID_CTL_DIAGRAMA);
    consola_.crear(hwnd_, ID_CTL_CONSOLA);
    variables_.crear(hwnd_, ID_CTL_VARIABLES);
    if (!editor_.edicion()) {
        mensaje(hwnd_, L"Alglen", L"No se pudo crear el editor (falta Msftedit.dll).", true);
        return false;
    }
    consola_.alEnviar = [this](const std::string& texto) {
        consola_.escribir(L"> " + aAncha(texto), Consola::Tipo::Entrada);
        consola_.ocultarEntrada();
        if (ejec_) ejec_->responder(texto);
    };
    buscador_.iniciar(hwnd_, &editor_, [this](const std::wstring& t) { ponerEstado(t); });
    editor_.ponerTexto(aUtf8(kTextoInicial));
    actualizarTitulo();
    actualizarMenus();
    analizar();
    actualizarPosicion();
    ponerEstado(L"Listo. Escribe tu algoritmo y pulsa F5.");
    SetFocus(editor_.edicion());
    return true;
}

void Ventana::aplicarFuentes() {
    SendMessageW(barra_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
    SendMessageW(estado_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
    editor_.aplicarFuente();
    consola_.aplicarFuente();
    variables_.aplicarFuente();
    SendMessageW(barra_, TB_AUTOSIZE, 0, 0);
}

// ---------------------------------------------------------------- distribucion

void Ventana::distribuir() {
    if (!estado_) return;
    SendMessageW(barra_, TB_AUTOSIZE, 0, 0);
    SendMessageW(estado_, WM_SIZE, 0, 0);
    RECT rc, rb, re;
    GetClientRect(hwnd_, &rc);
    GetWindowRect(barra_, &rb);
    GetWindowRect(estado_, &re);
    int top = rb.bottom - rb.top, sh = re.bottom - re.top;
    int bottom = rc.bottom - sh;
    int W = rc.right, H = std::max(0, bottom - top);
    areaTop_ = top;
    areaBottom_ = bottom;
    areaW_ = W;
    int sp = esc(5), minW = esc(180), minH = esc(80);
    int xs = (int)(W * splitX_);
    xs = std::max(minW, std::min(xs, W - minW - sp));
    int yl = std::max(minH, std::min((int)(H * splitYL_), H - minH - sp));
    int yr = std::max(minH, std::min((int)(H * splitYR_), H - minH - sp));
    sepV_ = {xs, top, xs + sp, bottom};
    sepL_ = {0, top + yl, xs, top + yl + sp};
    sepR_ = {xs + sp, top + yr, W, top + yr + sp};
    MoveWindow(editor_.hwnd(), 0, top, xs, yl, TRUE);
    MoveWindow(consola_.hwnd(), 0, top + yl + sp, xs, std::max(0, H - yl - sp), TRUE);
    MoveWindow(diagrama_.hwnd(), xs + sp, top, W - xs - sp, yr, TRUE);
    MoveWindow(variables_.hwnd(), xs + sp, top + yr + sp, W - xs - sp, std::max(0, H - yr - sp), TRUE);
    InvalidateRect(hwnd_, nullptr, TRUE);

    // partes de la barra de estado
    int p1 = esc(150), p2 = esc(110), p3 = esc(70);
    int partes[4] = {std::max(esc(100), W - p1 - p2 - p3), W - p2 - p3, W - p3, -1};
    SendMessageW(estado_, SB_SETPARTS, 4, (LPARAM)partes);
    SendMessageW(estado_, SB_SETTEXTW, 3, (LPARAM)L"UTF-8");
}

int Ventana::golpeDivisor(int x, int y) const {
    POINT p = {x, y};
    int tol = esc(2);
    auto dentro = [&](RECT r) {
        InflateRect(&r, tol, tol);
        return PtInRect(&r, p) != 0;
    };
    if (dentro(sepV_)) return 1;
    if (dentro(sepL_)) return 2;
    if (dentro(sepR_)) return 3;
    return 0;
}

void Ventana::arrastrarDivisor(int x, int y) {
    int H = std::max(1, areaBottom_ - areaTop_);
    if (arrastre_ == 1) splitX_ = std::max(0.1, std::min(0.9, (double)x / std::max(1, areaW_)));
    else if (arrastre_ == 2) splitYL_ = std::max(0.1, std::min(0.9, (double)(y - areaTop_) / H));
    else if (arrastre_ == 3) splitYR_ = std::max(0.1, std::min(0.9, (double)(y - areaTop_) / H));
    distribuir();
}

// ---------------------------------------------------------------- mensajes

LRESULT Ventana::msg(UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE:
            if (!alCrear()) return -1;
            return 0;
        case WM_SIZE:
            distribuir();
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mi = reinterpret_cast<MINMAXINFO*>(l);
            mi->ptMinTrackSize.x = esc(640);
            mi->ptMinTrackSize.y = esc(420);
            return 0;
        }
        case WM_ERASEBKGND: {
            HDC dc = (HDC)w;
            RECT r;
            GetClientRect(hwnd_, &r);
            HBRUSH b = CreateSolidBrush(tema().cabecera);
            FillRect(dc, &r, b);
            DeleteObject(b);
            return 1;
        }
        case WM_DPICHANGED: {
            ponerDpi(HIWORD(w));
            recrearFuentes();
            RECT* r = reinterpret_cast<RECT*>(l);
            SetWindowPos(hwnd_, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            aplicarFuentes();
            distribuir();
            return 0;
        }
        case WM_COMMAND:
            comando(LOWORD(w));
            return 0;
        case WM_INITMENUPOPUP: actualizarMenus(); return 0;
        case WM_SETFOCUS: SetFocus(editor_.edicion()); return 0;
        case WM_LBUTTONDOWN:
            arrastre_ = golpeDivisor(GET_X_LPARAM(l), GET_Y_LPARAM(l));
            if (arrastre_) SetCapture(hwnd_);
            return 0;
        case WM_MOUSEMOVE:
            if (arrastre_) arrastrarDivisor(GET_X_LPARAM(l), GET_Y_LPARAM(l));
            return 0;
        case WM_LBUTTONUP:
            if (arrastre_) {
                arrastre_ = 0;
                ReleaseCapture();
            }
            return 0;
        case WM_SETCURSOR:
            if (LOWORD(l) == HTCLIENT) {
                POINT p;
                GetCursorPos(&p);
                ScreenToClient(hwnd_, &p);
                int g = arrastre_ ? arrastre_ : golpeDivisor(p.x, p.y);
                if (g) {
                    SetCursor(LoadCursor(nullptr, g == 1 ? IDC_SIZEWE : IDC_SIZENS));
                    return TRUE;
                }
            }
            break;
        case WM_NOTIFY: {
            NMHDR* n = reinterpret_cast<NMHDR*>(l);
            if (n->hwndFrom == barra_ && (n->code == TTN_GETDISPINFOW)) {
                NMTTDISPINFOW* t = reinterpret_cast<NMTTDISPINFOW*>(l);
                switch ((int)n->idFrom) {
                    case ID_ARCHIVO_NUEVO: t->lpszText = const_cast<wchar_t*>(L"Nuevo algoritmo (Ctrl+N)"); break;
                    case ID_ARCHIVO_ABRIR: t->lpszText = const_cast<wchar_t*>(L"Abrir un archivo .alg (Ctrl+O)"); break;
                    case ID_ARCHIVO_GUARDAR: t->lpszText = const_cast<wchar_t*>(L"Guardar (Ctrl+S)"); break;
                    case ID_EJECUTAR_EJECUTAR: t->lpszText = const_cast<wchar_t*>(L"Ejecutar todo el algoritmo (F5)"); break;
                    case ID_EJECUTAR_PASO: t->lpszText = const_cast<wchar_t*>(L"Ejecutar una instrucción (F10)"); break;
                    case ID_EJECUTAR_DETENER: t->lpszText = const_cast<wchar_t*>(L"Detener la ejecución (Mayús+F5)"); break;
                    case ID_EJECUTAR_REINICIAR: t->lpszText = const_cast<wchar_t*>(L"Volver al principio (Ctrl+F5)"); break;
                    case ID_DIAGRAMA_ACERCAR: t->lpszText = const_cast<wchar_t*>(L"Acercar el diagrama (Ctrl++)"); break;
                    case ID_DIAGRAMA_ALEJAR: t->lpszText = const_cast<wchar_t*>(L"Alejar el diagrama (Ctrl+-)"); break;
                    case ID_DIAGRAMA_AJUSTAR: t->lpszText = const_cast<wchar_t*>(L"Ajustar el diagrama a la ventana (Ctrl+0)"); break;
                    case ID_DIAGRAMA_PNG: t->lpszText = const_cast<wchar_t*>(L"Guardar el diagrama como imagen PNG"); break;
                    case ID_DIAGRAMA_SVG: t->lpszText = const_cast<wchar_t*>(L"Guardar el diagrama como SVG (y los de las funciones, si hay)"); break;
                    case ID_EXPORTAR_CPP: t->lpszText = const_cast<wchar_t*>(L"Ver el algoritmo como código C++"); break;
                    case ID_EXPORTAR_PYTHON: t->lpszText = const_cast<wchar_t*>(L"Ver el algoritmo como código Python"); break;
                    case ID_AYUDA_MANUAL: t->lpszText = const_cast<wchar_t*>(L"Abrir el manual (F1)"); break;
                }
                return 0;
            }
            break;
        }
        case WM_APP_CAMBIO:
            if (ejec_) {   // el texto ya no coincide con lo que se ejecuta
                detener(false);
                ponerEstado(L"Ejecuci\u00f3n detenida: el texto cambi\u00f3");
            }
            SetTimer(hwnd_, kTimerAnalisis, 400, nullptr);
            buscador_.refrescar();
            actualizarTitulo();
            return 0;
        case WM_DROPFILES: {
            HDROP d = (HDROP)w;
            wchar_t ruta[MAX_PATH * 4];
            UINT n = DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0);
            bool hay = n > 0 && DragQueryFileW(d, 0, ruta, (UINT)(sizeof ruta / sizeof ruta[0])) > 0;
            DragFinish(d);
            if (hay) abrirSoltado(ruta, n);
            return 0;
        }
        case WM_APP_ABRIR: {
            std::unique_ptr<std::wstring> ruta(reinterpret_cast<std::wstring*>(l));
            if (ruta) abrirSoltado(*ruta, 1);
            return 0;
        }
        case WM_APP_POS: actualizarPosicion(); return 0;
        case WM_APP_ZOOM: {
            wchar_t t[48];
            swprintf(t, 48, L"Zoom %d%%", (int)(diagrama_.zoom() * 100 + 0.5));
            SendMessageW(estado_, SB_SETTEXTW, 2, (LPARAM)t);
            return 0;
        }
        case WM_APP_EJEC: sondearEjecucion(); return 0;
        case WM_TIMER:
            if (w == kTimerAnalisis) {
                KillTimer(hwnd_, kTimerAnalisis);
                analizar();
                actualizarPosicion();
            } else if (w == kTimerSondeo) {
                sondearEjecucion();
            }
            return 0;
        case WM_CLOSE:
            if (!confirmarCambios()) return 0;
            detener(false);
            DestroyWindow(hwnd_);
            return 0;
        case WM_DESTROY:
            KillTimer(hwnd_, kTimerAnalisis);
            KillTimer(hwnd_, kTimerSondeo);
            ejec_.reset();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd_, m, w, l);
}

// ---------------------------------------------------------------- estado

void Ventana::actualizarTitulo() {
    std::wstring t = ruta_.empty() ? L"Sin título" : nombreDeArchivo(ruta_);
    if (editor_.modificado()) t += L" *";
    t += L" — Alglen";
    SetWindowTextW(hwnd_, t.c_str());
}

void Ventana::ponerEstado(const std::wstring& t) {
    estadoTexto_ = t;
    SendMessageW(estado_, SB_SETTEXTW, 0, (LPARAM)t.c_str());
}

void Ventana::actualizarPosicion() {
    int l, c;
    editor_.posicion(l, c);
    wchar_t t[64];
    swprintf(t, 64, L"Línea %d, Col %d", l, c);
    SendMessageW(estado_, SB_SETTEXTW, 1, (LPARAM)t);
    if (!ejec_) {
        std::wstring e = editor_.mensajeDeLinea(l);
        if (!e.empty()) SendMessageW(estado_, SB_SETTEXTW, 0, (LPARAM)(L"Error en la línea " + std::to_wstring(l) + L": " + e).c_str());
        else SendMessageW(estado_, SB_SETTEXTW, 0, (LPARAM)estadoTexto_.c_str());
    }
}

void Ventana::actualizarMenus() {
    bool activa = ejec_ != nullptr;
    EnableMenuItem(menu_, ID_EJECUTAR_DETENER, MF_BYCOMMAND | (activa ? MF_ENABLED : MF_GRAYED));
    SendMessageW(barra_, TB_ENABLEBUTTON, ID_EJECUTAR_DETENER, activa);
    CheckMenuItem(menu_, ID_VER_TEMA_OSCURO, MF_BYCOMMAND | (oscuro_ ? MF_CHECKED : MF_UNCHECKED));
}

HWND Ventana::objetivoEdicion() const {
    HWND f = GetFocus();
    if (f && (f == editor_.edicion() || f == consola_.campo() || f == consola_.salida())) return f;
    return editor_.edicion();
}

// ---------------------------------------------------------------- analisis

void Ventana::analizar() {
    std::string fuente = editor_.texto();
    diag_.clear();
    programa_ = alglen::parsear(fuente, diag_);
    alglen::Diagrama d = alglen::construirDiagrama(programa_);
    std::vector<alglen::Diagrama> subs = alglen::subDiagramas(programa_);
    diagrama_.poner(d, subs);
    editor_.marcarErrores(diag_);
}

// ---------------------------------------------------------------- comandos

bool Ventana::confirmarCambios() {
    if (!editor_.modificado()) return true;
    RespuestaGuardar r = preguntarGuardar(hwnd_, ruta_.empty() ? L"Sin título" : nombreDeArchivo(ruta_));
    if (r == RespuestaGuardar::Cancelar) return false;
    if (r == RespuestaGuardar::Guardar) return guardar();
    return true;
}

void Ventana::nuevo() {
    if (!confirmarCambios()) return;
    detener(false);
    editor_.ponerTexto("");
    ruta_.clear();
    consola_.limpiar();
    variables_.limpiar();
    actualizarTitulo();
    analizar();
    ponerEstado(L"Listo");
    actualizarPosicion();
    SetFocus(editor_.edicion());
}

bool Ventana::abrirArchivo(const std::wstring& ruta) {
    std::string contenido;
    if (!leerArchivoTexto(ruta, contenido)) {
        mensaje(hwnd_, L"Abrir", L"No se pudo leer el archivo:\n" + ruta, true);
        return false;
    }
    detener(false);
    editor_.ponerTexto(contenido);
    ruta_ = ruta;
    consola_.limpiar();
    variables_.limpiar();
    actualizarTitulo();
    analizar();
    ponerEstado(L"Abierto: " + nombreDeArchivo(ruta));
    actualizarPosicion();
    return true;
}

// Archivo soltado con el raton: abre el primero (pregunta si hay cambios sin guardar).
void Ventana::abrirSoltado(const std::wstring& ruta, unsigned cuantos) {
    if (!confirmarCambios()) return;
    if (abrirArchivo(ruta) && cuantos > 1)
        ponerEstado(L"Abierto: " + nombreDeArchivo(ruta) + L" (solo se abre un archivo a la vez)");
}

void Ventana::abrir() {
    if (!confirmarCambios()) return;
    std::wstring r;
    if (dialogoAbrir(hwnd_, r)) abrirArchivo(r);
}

bool Ventana::guardarEn(const std::wstring& ruta) {
    if (!escribirArchivoTexto(ruta, editor_.texto())) {
        mensaje(hwnd_, L"Guardar", L"No se pudo guardar el archivo:\n" + ruta, true);
        return false;
    }
    ruta_ = ruta;
    editor_.marcarLimpio();
    actualizarTitulo();
    ponerEstado(L"Guardado: " + nombreDeArchivo(ruta));
    return true;
}

bool Ventana::guardarComo() {
    std::wstring r;
    if (!dialogoGuardar(hwnd_, L"Guardar algoritmo", L"Algoritmos Alglen (*.alg)\0*.alg\0Todos los archivos (*.*)\0*.*\0", L"alg",
                        ruta_.empty() ? L"algoritmo.alg" : ruta_, r))
        return false;
    return guardarEn(r);
}

bool Ventana::guardar() { return ruta_.empty() ? guardarComo() : guardarEn(ruta_); }

void Ventana::exportarCodigo(bool cpp) {
    analizar();
    for (const auto& d : diag_)
        if (d.esError) {
            mensaje(hwnd_, L"Exportar", L"Corrige primero los errores del algoritmo (marcados en rojo en el editor).", true);
            return;
        }
    std::string codigo = cpp ? alglen::exportarCpp(programa_) : alglen::exportarPython(programa_);
    std::wstring base = ruta_.empty() ? L"algoritmo" : nombreDeArchivo(ruta_);
    size_t p = base.find_last_of(L'.');
    if (p != std::wstring::npos && p > 0) base = base.substr(0, p);
    mostrarCodigo(hwnd_, cpp ? L"Código C++" : L"Código Python", codigo, cpp ? L"cpp" : L"py", base + (cpp ? L".cpp" : L".py"));
}

void Ventana::exportarPNG() {
    if (!diagrama_.hayDiagrama()) {
        mensaje(hwnd_, L"Exportar PNG", L"Todavía no hay ningún diagrama que exportar.");
        return;
    }
    std::wstring r;
    if (!dialogoGuardar(hwnd_, L"Exportar diagrama como PNG", L"Imagen PNG (*.png)\0*.png\0", L"png", L"diagrama.png", r)) return;
    if (!diagrama_.exportarPNG(r)) mensaje(hwnd_, L"Exportar PNG", L"No se pudo crear la imagen.", true);
    else ponerEstado(L"Diagrama guardado: " + nombreDeArchivo(r));
}

// Escribe el SVG tal cual (UTF-8, sin BOM).
static bool escribirBytes(const std::wstring& ruta, const std::string& datos) {
    HANDLE h = CreateFileW(ruta.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0;
    bool ok = WriteFile(h, datos.data(), (DWORD)datos.size(), &n, nullptr) && n == datos.size();
    CloseHandle(h);
    return ok;
}

// Nombre de las funciones del programa, en el mismo orden que subDiagramas().
static std::vector<std::wstring> nombresDeFunciones(const alglen::Programa& p) {
    std::vector<std::wstring> r;
    for (const auto& kv : p.funciones) {
        std::wstring n = aAncha(kv.second.nombre.empty() ? kv.first : kv.second.nombre);
        for (wchar_t& c : n)
            if (!(c == L'_' || c == L'-' || IsCharAlphaNumericW(c))) c = L'_';   // valido en un nombre de archivo
        r.push_back(n.empty() ? L"funcion" : n);
    }
    return r;
}

// "dir\x.svg" + "area" -> "dir\x_area.svg"
static std::wstring rutaDeFuncion(const std::wstring& ruta, const std::wstring& nombre) {
    std::wstring base = ruta;
    if (base.size() > 4 && _wcsicmp(base.c_str() + base.size() - 4, L".svg") == 0) base.resize(base.size() - 4);
    return base + L"_" + nombre + L".svg";
}

bool Ventana::exportarSVGEn(const std::wstring& ruta, bool conFunciones, std::vector<std::wstring>* generados) {
    if (generados) generados->clear();
    if (!escribirBytes(ruta, alglen::diagramaASVG(alglen::construirDiagrama(programa_)))) return false;
    if (generados) generados->push_back(ruta);
    if (!conFunciones) return true;
    std::vector<alglen::Diagrama> subs = alglen::subDiagramas(programa_);
    std::vector<std::wstring> nombres = nombresDeFunciones(programa_);
    bool ok = true;
    for (size_t i = 0; i < subs.size() && i < nombres.size(); ++i) {
        std::wstring r = rutaDeFuncion(ruta, nombres[i]);
        if (escribirBytes(r, alglen::diagramaASVG(subs[i]))) {
            if (generados) generados->push_back(r);
        } else {
            ok = false;
        }
    }
    return ok;
}

void Ventana::exportarSVG() {
    analizar();
    if (!diagrama_.hayDiagrama()) {
        mensaje(hwnd_, L"Exportar SVG", L"Todavía no hay ningún diagrama que exportar.");
        return;
    }
    std::wstring r;
    if (!dialogoGuardar(hwnd_, L"Exportar diagrama como SVG", L"Imagen SVG (*.svg)\0*.svg\0", L"svg", L"diagrama.svg", r)) return;
    // Si hay funciones se ofrece guardar tambien su diagrama: un archivo SVG por funcion, junto al principal
    bool conFunciones = false;
    std::vector<std::wstring> nombres = nombresDeFunciones(programa_);
    if (!nombres.empty()) {
        std::wstring lista;
        for (const auto& n : nombres) lista += L"\n    " + nombreDeArchivo(rutaDeFuncion(r, n));
        std::wstring texto = L"Este algoritmo tiene " + std::to_wstring(nombres.size()) +
                             (nombres.size() == 1 ? L" función." : L" funciones.") +
                             L"\n\n¿Quieres guardar también el diagrama de cada función, en la misma carpeta?\n"
                             L"Se crearán estos archivos (si ya existen, se sobrescriben):" + lista;
        conFunciones = MessageBoxW(hwnd_, texto.c_str(), L"Exportar SVG", MB_YESNO | MB_ICONQUESTION) == IDYES;
    }
    std::vector<std::wstring> hechos;
    bool ok = exportarSVGEn(r, conFunciones, &hechos);
    if (!ok) mensaje(hwnd_, L"Exportar SVG", L"No se pudo guardar alguno de los archivos.", true);
    if (!hechos.empty())
        ponerEstado(hechos.size() == 1 ? L"Diagrama guardado: " + nombreDeArchivo(hechos[0])
                                       : L"Guardados " + std::to_wstring(hechos.size()) + L" diagramas SVG (principal y funciones)");
}

void Ventana::abrirManual() {
    std::wstring dir = carpetaDelEjecutable();
    const std::wstring candidatos[] = {dir + L"manual\\manual.html", dir + L"..\\manual\\manual.html", dir + L"manual.html"};
    for (const auto& c : candidatos) {
        if (existeArchivo(c)) {
            ShellExecuteW(hwnd_, L"open", c.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            return;
        }
    }
    mensaje(hwnd_, L"Manual", L"No se encontró el manual (manual.html).\n\nSe buscó en:\n" + candidatos[0] + L"\n" + candidatos[1], true);
}

void Ventana::cambiarTema() {
    oscuro_ = !oscuro_;
    ponerTemaOscuro(oscuro_);
    editor_.aplicarTema();
    consola_.aplicarTema();
    variables_.aplicarTema();
    diagrama_.aplicarTema();
    actualizarMenus();
    InvalidateRect(hwnd_, nullptr, TRUE);
}

void Ventana::comando(int id) {
    switch (id) {
        case ID_ARCHIVO_NUEVO: nuevo(); break;
        case ID_ARCHIVO_ABRIR: abrir(); break;
        case ID_ARCHIVO_GUARDAR: guardar(); break;
        case ID_ARCHIVO_GUARDARCOMO: guardarComo(); break;
        case ID_ARCHIVO_SALIR: SendMessageW(hwnd_, WM_CLOSE, 0, 0); break;

        case ID_EDITAR_DESHACER: SendMessageW(objetivoEdicion(), EM_UNDO, 0, 0); break;
        case ID_EDITAR_REHACER: SendMessageW(objetivoEdicion(), EM_REDO, 0, 0); break;
        case ID_EDITAR_CORTAR: SendMessageW(objetivoEdicion(), WM_CUT, 0, 0); break;
        case ID_EDITAR_COPIAR: SendMessageW(objetivoEdicion(), WM_COPY, 0, 0); break;
        case ID_EDITAR_PEGAR:
            if (objetivoEdicion() == editor_.edicion()) editor_.pegar();
            else SendMessageW(objetivoEdicion(), WM_PASTE, 0, 0);
            break;
        case ID_EDITAR_TODO: SendMessageW(objetivoEdicion(), EM_SETSEL, 0, -1); break;
        case ID_EDITAR_BUSCAR: buscador_.mostrar(false); break;
        case ID_EDITAR_REEMPLAZAR: buscador_.mostrar(true); break;
        case ID_EDITAR_SIGUIENTE: buscador_.siguiente(false); break;
        case ID_EDITAR_ANTERIOR: buscador_.siguiente(true); break;
        case ID_EDITAR_AUTOCOMPLETAR:
            SetFocus(editor_.edicion());
            editor_.autocompletar();
            break;

        case ID_EJECUTAR_EJECUTAR: comandoEjecutar(); break;
        case ID_EJECUTAR_PASO: comandoPaso(); break;
        case ID_EJECUTAR_DETENER: detener(true); break;
        case ID_EJECUTAR_REINICIAR: iniciarEjecucion(true); break;

        case ID_DIAGRAMA_ACERCAR: diagrama_.acercar(); break;
        case ID_DIAGRAMA_ALEJAR: diagrama_.alejar(); break;
        case ID_DIAGRAMA_AJUSTAR: diagrama_.ajustar(); break;
        case ID_DIAGRAMA_PNG: exportarPNG(); break;
        case ID_DIAGRAMA_SVG: exportarSVG(); break;

        case ID_EXPORTAR_CPP: exportarCodigo(true); break;
        case ID_EXPORTAR_PYTHON: exportarCodigo(false); break;

        case ID_VER_TEMA_OSCURO: cambiarTema(); break;

        case ID_AYUDA_MANUAL: abrirManual(); break;
        case ID_AYUDA_FRASES:
            mostrarFrases(hwnd_, [this](const std::string& ejemplo) {
                editor_.insertarTexto(aAncha(ejemplo));
            });
            break;
        case ID_AYUDA_ACERCA: mostrarAcercaDe(hwnd_); break;
    }
}

}  // namespace ui
