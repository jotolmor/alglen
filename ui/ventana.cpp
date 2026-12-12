#include "ventana.h"

#include <shellapi.h>
#include <windowsx.h>

#include "../motor/diagrama.h"
#include "../motor/exportar.h"
#include "../motor/parser.h"
#include "archivos.h"
#include "dialogos.h"
#include "tema_win.h"

namespace ui {

static const wchar_t* kClaseVentana = ALGLEN_CLASE_VENTANA;
static const UINT_PTR kTimerAnalisis = 10;
static const UINT_PTR kTimerSondeo = 11;

static const wchar_t* kTextoInicial =
    L"Algoritmo: Mi primer algoritmo\n"
    L"// Escribe una frase por línea. Pulsa F5 para ejecutar o F10 para ir paso a paso.\n"
    L"Pedir al usuario \"¿Cómo te llamas?\" y guardarlo en nombre.\n"
    L"Mostrar \"Hola,\", nombre.\n";

// ---------------------------------------------------------------- arranque

Ventana* Ventana::crear(int mostrar, const std::vector<std::wstring>& archivosIniciales, const OpcionesSesion* sesion) {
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
    BarraPestanas::registrarClase();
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
    // v0.5: primero se restauran las pestanas de la sesion anterior (solo la ventana principal y con "recordar" activo);
    // despues se abren los archivos de la linea de comandos, que se anaden y quedan activos.
    if (sesion) {
        v.configurarSesion(*sesion);
        v.restaurarSesion();
    }
    for (const auto& a : archivosIniciales)
        if (!a.empty()) v.abrirEnPestana(a, false);
    v.avisarFaltantes();
    const EstadoSesion& ss = v.sesionLeida();
    RECT guardado = {ss.x, ss.y, ss.x + ss.ancho, ss.y + ss.alto};
    if (ss.tieneVentana && ss.ancho >= esc(640) && ss.alto >= esc(420) && MonitorFromRect(&guardado, MONITOR_DEFAULTTONULL)) {
        WINDOWPLACEMENT wp = {};
        wp.length = sizeof wp;
        wp.rcNormalPosition = guardado;
        wp.showCmd = (ss.maximizada && (mostrar == SW_SHOWNORMAL || mostrar == SW_SHOWDEFAULT || mostrar == SW_SHOW)) ? SW_SHOWMAXIMIZED : mostrar;
        SetWindowPlacement(h, &wp);
    } else {
        ShowWindow(h, mostrar);
    }
    UpdateWindow(h);
    v.marcarSesion();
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
    item(a, ID_ARCHIVO_NUEVO, L"&Nueva pestaña\tCtrl+N");
    item(a, ID_ARCHIVO_ABRIR, L"&Abrir en pestaña nueva...\tCtrl+O");
    item(a, ID_ARCHIVO_GUARDAR, L"&Guardar\tCtrl+S");
    item(a, ID_ARCHIVO_GUARDARCOMO, L"Guardar &como...\tCtrl+Mayús+S");
    sep(a);
    item(a, ID_ARCHIVO_CERRAR, L"&Cerrar pestaña\tCtrl+W");
    item(a, ID_ARCHIVO_CERRARTODAS, L"Cerrar &todas las pestañas");
    item(a, ID_ARCHIVO_REABRIR, L"&Reabrir pestaña cerrada\tCtrl+Mayús+T");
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
    item(d, ID_DIAG_EDITAR, L"&Editar frase de la figura seleccionada\tF2");
    sep(d);
    item(d, ID_DIAGRAMA_PNG, L"Exportar como &PNG...");
    item(d, ID_DIAGRAMA_SVG, L"Exportar como &SVG...");
    HMENU x = sub(L"E&xportar");
    item(x, ID_EXPORTAR_CPP, L"Exportar a &C++...");
    item(x, ID_EXPORTAR_PYTHON, L"Exportar a &Python...");
    HMENU v = sub(L"&Ver");
    item(v, ID_VER_TEMA_OSCURO, L"Tema &oscuro");
    item(v, ID_VER_RECORDAR, L"Recordar &pestañas al salir");
    sep(v);
    item(v, ID_PESTANA_SIGUIENTE, L"Pestaña &siguiente\tCtrl+Tab");
    item(v, ID_PESTANA_ANTERIOR, L"Pestaña &anterior\tCtrl+Mayús+Tab");
    HMENU y = sub(L"A&yuda");
    item(y, ID_AYUDA_MANUAL, L"&Manual\tF1");
    item(y, ID_AYUDA_FRASES, L"&Frases disponibles");
    sep(y);
    item(y, ID_AYUDA_ACERCA, L"&Acerca de Alglen");
    menuTemaPreparar(barra, true);   // tema oscuro: desplegables dibujados por el programa (en claro no hace nada)
    return barra;
}

HACCEL Ventana::crearAceleradores() {
    ACCEL t[] = {
        {FCONTROL | FVIRTKEY, 'N', ID_ARCHIVO_NUEVO},
        {FCONTROL | FVIRTKEY, 'O', ID_ARCHIVO_ABRIR},
        {FCONTROL | FVIRTKEY, 'S', ID_ARCHIVO_GUARDAR},
        {FCONTROL | FVIRTKEY, 'W', ID_ARCHIVO_CERRAR},
        {FCONTROL | FVIRTKEY, VK_TAB, ID_PESTANA_SIGUIENTE},
        {FCONTROL | FSHIFT | FVIRTKEY, VK_TAB, ID_PESTANA_ANTERIOR},
        {FCONTROL | FVIRTKEY, '1', ID_PESTANA_1},
        {FCONTROL | FVIRTKEY, '2', ID_PESTANA_1 + 1},
        {FCONTROL | FVIRTKEY, '3', ID_PESTANA_1 + 2},
        {FCONTROL | FVIRTKEY, '4', ID_PESTANA_1 + 3},
        {FCONTROL | FVIRTKEY, '5', ID_PESTANA_1 + 4},
        {FCONTROL | FVIRTKEY, '6', ID_PESTANA_1 + 5},
        {FCONTROL | FVIRTKEY, '7', ID_PESTANA_1 + 6},
        {FCONTROL | FVIRTKEY, '8', ID_PESTANA_1 + 7},
        {FCONTROL | FVIRTKEY, '9', ID_PESTANA_1 + 8},
        {FCONTROL | FSHIFT | FVIRTKEY, 'S', ID_ARCHIVO_GUARDARCOMO},
        {FCONTROL | FSHIFT | FVIRTKEY, 'T', ID_ARCHIVO_REABRIR},
        {FVIRTKEY, VK_F5, ID_EJECUTAR_EJECUTAR},
        {FVIRTKEY, VK_F10, ID_EJECUTAR_PASO},
        {FSHIFT | FVIRTKEY, VK_F5, ID_EJECUTAR_DETENER},
        {FCONTROL | FVIRTKEY, VK_F5, ID_EJECUTAR_REINICIAR},
        {FVIRTKEY, VK_F1, ID_AYUDA_MANUAL},
        {FVIRTKEY, VK_F2, ID_DIAG_EDITAR},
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
    barraHerr_ = CreateWindowExW(0, TOOLBARCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_LIST |
                             TBSTYLE_TOOLTIPS | CCS_NODIVIDER | CCS_TOP, 0, 0, 0, 0, hwnd_,
                             (HMENU)(INT_PTR)ID_CTL_BARRA, instancia(), nullptr);
    SendMessageW(barraHerr_, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessageW(barraHerr_, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS);
    SendMessageW(barraHerr_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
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
        SendMessageW(barraHerr_, TB_ADDBUTTONSW, 1, (LPARAM)&t);
    }
    SendMessageW(barraHerr_, TB_AUTOSIZE, 0, 0);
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
    temaBarraEstado(estado_);   // pintado propio solo con tema oscuro
    barra_.crear(hwnd_, ID_CTL_PESTANAS);
    diagrama_.crear(hwnd_, ID_CTL_DIAGRAMA);
    consola_.crear(hwnd_, ID_CTL_CONSOLA);
    variables_.crear(hwnd_, ID_CTL_VARIABLES);
    diagrama_.alClic = [this](const GolpeDiagrama& g) { alClicDiagrama(g); };
    diagrama_.alDobleClic = [this](const GolpeDiagrama& g) {
        asegurarAnalisis();
        seleccionarLinea(g.linea);
        editarFrase(g.linea);
    };
    diagrama_.alMenu = [this](const GolpeDiagrama& g, POINT p) { menuDiagrama(g, p); };
    diagrama_.alTecla = [this](UINT vk) { return alTeclaDiagrama(vk); };
    consola_.alEnviar = [this](const std::string& texto) {
        consola_.escribir(L"> " + aAncha(texto), Consola::Tipo::Entrada);
        consola_.ocultarEntrada();
        if (ejec_) ejec_->responder(texto);
    };
    int primero = crearDocumento();
    if (primero < 0) {
        mensaje(hwnd_, L"Alglen", L"No se pudo crear el editor (falta Msftedit.dll).", true);
        return false;
    }
    docs_[primero]->editor->ponerTexto(aUtf8(kTextoInicial));   // texto de bienvenida (sin modificar: se reutiliza al abrir un archivo)
    buscador_.iniciar(hwnd_, docs_[primero]->editor.get(), [this](const std::wstring& t) { ponerEstado(t); });
    activar(primero);
    actualizarMenus();
    ponerEstado(L"Listo. Escribe tu algoritmo y pulsa F5.");
    return true;
}

void Ventana::aplicarFuentes() {
    SendMessageW(barraHerr_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
    SendMessageW(estado_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
    barra_.aplicarFuente();
    for (auto& d : docs_) d->editor->aplicarFuente();
    consola_.aplicarFuente();
    variables_.aplicarFuente();
    SendMessageW(barraHerr_, TB_AUTOSIZE, 0, 0);
}

// ---------------------------------------------------------------- distribucion

void Ventana::distribuir() {
    if (!estado_) return;
    SendMessageW(barraHerr_, TB_AUTOSIZE, 0, 0);
    SendMessageW(estado_, WM_SIZE, 0, 0);
    RECT rc, rb, re;
    GetClientRect(hwnd_, &rc);
    GetWindowRect(barraHerr_, &rb);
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
    int yl = std::max(minH + barra_.altoIdeal(), std::min((int)(H * splitYL_), H - minH - sp));
    int yr = std::max(minH, std::min((int)(H * splitYR_), H - minH - sp));
    sepV_ = {xs, top, xs + sp, bottom};
    sepL_ = {0, top + yl, xs, top + yl + sp};
    sepR_ = {xs + sp, top + yr, W, top + yr + sp};
    int tabH = barra_.altoIdeal();
    MoveWindow(barra_.hwnd(), 0, top, xs, tabH, TRUE);
    rectEditor_ = {0, top + tabH, xs, top + std::max(tabH, yl)};
    if (activo_ >= 0)
        MoveWindow(docs_[activo_]->editor->hwnd(), rectEditor_.left, rectEditor_.top, rectEditor_.right - rectEditor_.left,
                   rectEditor_.bottom - rectEditor_.top, TRUE);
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

// Barra de botones con el tema oscuro: fondo, texto con contraste, hover y pulsado visibles, deshabilitados atenuados.
static LRESULT dibujarBarraHerramientas(NMTBCUSTOMDRAW* tb) {
    const Tema& t = tema();
    NMCUSTOMDRAW& cd = tb->nmcd;
    switch (cd.dwDrawStage) {
        case CDDS_PREPAINT: {
            HBRUSH b = CreateSolidBrush(t.superficie);
            FillRect(cd.hdc, &cd.rc, b);
            DeleteObject(b);
            RECT l = {cd.rc.left, cd.rc.bottom - 1, cd.rc.right, cd.rc.bottom};
            HBRUSH bl = CreateSolidBrush(t.borde);
            FillRect(cd.hdc, &l, bl);
            DeleteObject(bl);
            return CDRF_NOTIFYITEMDRAW;
        }
        case CDDS_ITEMPREPAINT: {
            RECT rc = cd.rc;
            int id = (int)cd.dwItemSpec;
            if (id == 0) {   // separador: linea vertical fina
                int x = (rc.left + rc.right) / 2;
                RECT l = {x, rc.top + esc(7), x + 1, rc.bottom - esc(7)};
                HBRUSH bl = CreateSolidBrush(t.borde);
                FillRect(cd.hdc, &l, bl);
                DeleteObject(bl);
                return CDRF_SKIPDEFAULT;
            }
            bool deshab = (cd.uItemState & (CDIS_DISABLED | CDIS_GRAYED)) != 0;
            bool pulsado = (cd.uItemState & CDIS_SELECTED) != 0 && !deshab;
            bool sobre = (cd.uItemState & (CDIS_HOT | CDIS_MARKED)) != 0 && !deshab;
            InflateRect(&rc, -esc(1), -esc(3));
            if (pulsado || sobre) {
                Gdiplus::Graphics g(cd.hdc);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                COLORREF c = pulsado ? t.pulsado : t.hover;
                Gdiplus::SolidBrush b(Gdiplus::Color(255, GetRValue(c), GetGValue(c), GetBValue(c)));
                float x = (float)rc.left, y = (float)rc.top, w = (float)(rc.right - rc.left), h = (float)(rc.bottom - rc.top), r = (float)esc(4), d = r * 2;
                Gdiplus::GraphicsPath p;
                p.AddArc(x, y, d, d, 180, 90);
                p.AddArc(x + w - d, y, d, d, 270, 90);
                p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
                p.AddArc(x, y + h - d, d, d, 90, 90);
                p.CloseFigure();
                g.FillPath(&b, &p);
            }
            wchar_t texto[128] = {};
            SendMessageW(cd.hdr.hwndFrom, TB_GETBUTTONTEXTW, (WPARAM)id, (LPARAM)texto);
            HGDIOBJ vf = SelectObject(cd.hdc, fuenteUI());
            SetBkMode(cd.hdc, TRANSPARENT);
            SetTextColor(cd.hdc, deshab ? t.deshab : pulsado ? t.sobreAcento : t.texto);
            DrawTextW(cd.hdc, texto, -1, &rc, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
            SelectObject(cd.hdc, vf);
            return CDRF_SKIPDEFAULT;
        }
    }
    return CDRF_DODEFAULT;
}

// ---------------------------------------------------------------- mensajes

LRESULT Ventana::msg(UINT m, WPARAM w, LPARAM l) {
    // v0.6: menus con el tema oscuro (medir/dibujar elementos, atajos Alt+letra, barra de menu pintada por UAH)
    if (m == WM_MEASUREITEM || m == WM_DRAWITEM || m == WM_MENUCHAR || m == 0x0091 || m == 0x0092) {
        LRESULT r = 0;
        if (menuTemaMensaje(hwnd_, m, w, l, r)) return r;
    }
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
            HBRUSH b = CreateSolidBrush(tema().ventana);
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
        case WM_NCPAINT:
        case WM_NCACTIVATE: {
            LRESULT r = DefWindowProcW(hwnd_, m, w, l);
            menuTemaLineaBarra(hwnd_);   // la linea fina bajo la barra de menu (solo tema oscuro)
            return r;
        }
        case WM_COMMAND:
            comando(LOWORD(w));
            return 0;
        case WM_INITMENUPOPUP: actualizarMenus(); return 0;
        case WM_SETFOCUS:
            if (activo_ >= 0) SetFocus(docs_[activo_]->editor->edicion());
            return 0;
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
            if (n->hwndFrom == barraHerr_ && n->code == NM_CUSTOMDRAW && tema().oscuro) return dibujarBarraHerramientas(reinterpret_cast<NMTBCUSTOMDRAW*>(l));
            if (n->hwndFrom == barraHerr_ && (n->code == TTN_GETDISPINFOW)) {
                NMTTDISPINFOW* t = reinterpret_cast<NMTTDISPINFOW*>(l);
                switch ((int)n->idFrom) {
                    case ID_ARCHIVO_NUEVO: t->lpszText = const_cast<wchar_t*>(L"Nueva pestaña (Ctrl+N)"); break;
                    case ID_ARCHIVO_ABRIR: t->lpszText = const_cast<wchar_t*>(L"Abrir un archivo .alg en una pestaña nueva (Ctrl+O)"); break;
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
        case WM_APP_CAMBIO: {
            int i = w ? indiceDeEditor((HWND)w) : activo_;
            if (i < 0) return 0;   // el documento ya se cerro
            refrescarPestana(i);   // marca de modificado en la pestana
            marcarSesionTexto();   // (v0.8) el texto sin guardar tambien va al borrador (1,5 s tras el primer cambio)
            if (i != activo_) return 0;
            if (ejec_) {   // el texto ya no coincide con lo que se ejecuta
                detener(false);
                ponerEstado(L"Ejecución detenida: el texto cambió");
            }
            SetTimer(hwnd_, kTimerAnalisis, 400, nullptr);
            buscador_.refrescar();
            actualizarTitulo();
            return 0;
        }
        case WM_DROPFILES: {
            HDROP d = (HDROP)w;
            UINT n = DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0);
            std::vector<std::wstring> rutas;
            for (UINT k = 0; k < n; ++k) {
                wchar_t ruta[MAX_PATH * 4];
                if (DragQueryFileW(d, k, ruta, (UINT)(sizeof ruta / sizeof ruta[0])) > 0) rutas.push_back(ruta);
            }
            DragFinish(d);
            if (!ocupado_) abrirVarios(rutas);
            return 0;
        }
        case WM_COPYDATA: {
            // otro Alglen (lanzado con doble clic en un .alg) nos pasa archivos para abrir en pestanas
            const COPYDATASTRUCT* cds = reinterpret_cast<const COPYDATASTRUCT*>(l);
            if (!cds || cds->dwData != ALGLEN_COPYDATA_ARCHIVOS || !cds->lpData || cds->cbData < sizeof(wchar_t)) return FALSE;
            if (ocupado_) return FALSE;   // hay un dialogo abierto: el que llama abrira su propia ventana
            const wchar_t* p = static_cast<const wchar_t*>(cds->lpData);
            size_t n = cds->cbData / sizeof(wchar_t), ini = 0;
            int cuantos = 0;
            for (size_t k = 0; k < n && cuantos < 256; ++k) {
                if (p[k] != 0) continue;
                if (k > ini) {
                    PostMessageW(hwnd_, WM_APP_ABRIR, 0, (LPARAM) new std::wstring(p + ini, k - ini));
                    ++cuantos;
                }
                ini = k + 1;
            }
            if (cuantos == 0) return FALSE;
            if (IsIconic(hwnd_)) ShowWindow(hwnd_, SW_RESTORE);
            SetForegroundWindow(hwnd_);
            return TRUE;
        }
        case WM_APP_ABRIR: {
            std::unique_ptr<std::wstring> ruta(reinterpret_cast<std::wstring*>(l));
            if (ruta && !ocupado_) abrirVarios({*ruta});
            return 0;
        }
        case WM_APP_PESTANA: {
            if (ocupado_) return 0;   // hay un dialogo de guardado abierto: se ignora
            switch (w) {
                case PEST_SELECCIONAR: activar((int)l); break;
                case PEST_MOVER: {
                    int desde = LOWORD(l), hasta = HIWORD(l), n = (int)docs_.size();
                    if (desde < 0 || desde >= n || hasta < 0 || hasta >= n || desde == hasta) break;
                    std::unique_ptr<Documento> d = std::move(docs_[desde]);
                    docs_.erase(docs_.begin() + desde);
                    docs_.insert(docs_.begin() + hasta, std::move(d));
                    barra_.mover(desde, hasta);
                    activo_ = barra_.seleccion();
                    marcarSesion();
                    break;
                }
                case PEST_CERRAR: {
                    int i = indiceDeId((int)l);
                    if (i >= 0) cerrarPestana(i, true);
                    break;
                }
                case PEST_NUEVA: nuevaPestana(); break;
                case PEST_MENU: menuDePestana((int)l); break;
            }
            return 0;
        }
        case WM_APP_POS:
            if (activo_ >= 0 && (!w || (HWND)w == docs_[activo_]->editor->hwnd())) actualizarPosicion();
            return 0;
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
            } else if (w == kTimerSesionId) {
                alTemporizadorSesion();
            }
            return 0;
        case WM_CLOSE:
            if (ocupado_) return 0;
            if (!prepararCierre()) return 0;   // pregunta por cada documento con ruta modificado (Cancelar aborta) y guarda la sesion
            DestroyWindow(hwnd_);
            return 0;
        case WM_DESTROY:
            KillTimer(hwnd_, kTimerAnalisis);
            KillTimer(hwnd_, kTimerSondeo);
            KillTimer(hwnd_, kTimerSesionId);
            ejec_.reset();
            // se destruyen los editores antes de soltar sus objetos (no queda ningun HWND ni subclase colgando)
            for (auto& d : docs_)
                if (d->editor && IsWindow(d->editor->hwnd())) DestroyWindow(d->editor->hwnd());
            docs_.clear();
            activo_ = -1;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd_, m, w, l);
}

// ---------------------------------------------------------------- estado

void Ventana::actualizarTitulo() {
    if (activo_ < 0) return;
    std::wstring t = nombreDoc(doc());
    if (doc().editor->modificado()) t += L" *";
    t += L" — Alglen";
    SetWindowTextW(hwnd_, t.c_str());
}

void Ventana::ponerEstado(const std::wstring& t) {
    estadoTexto_ = t;
    SendMessageW(estado_, SB_SETTEXTW, 0, (LPARAM)t.c_str());
}

void Ventana::actualizarPosicion() {
    if (activo_ < 0) return;
    int l, c;
    editor().posicion(l, c);
    diagrama_.ponerLineaSuave(l);   // sincronia inversa: la figura de la linea del cursor se marca con un contorno tenue
    wchar_t t[64];
    swprintf(t, 64, L"Línea %d, Col %d", l, c);
    SendMessageW(estado_, SB_SETTEXTW, 1, (LPARAM)t);
    if (!ejec_) {
        std::wstring e = editor().mensajeDeLinea(l);
        if (!e.empty()) SendMessageW(estado_, SB_SETTEXTW, 0, (LPARAM)(L"Error en la línea " + std::to_wstring(l) + L": " + e).c_str());
        else SendMessageW(estado_, SB_SETTEXTW, 0, (LPARAM)estadoTexto_.c_str());
    }
}

void Ventana::actualizarMenus() {
    bool activa = ejec_ != nullptr;
    EnableMenuItem(menu_, ID_EJECUTAR_DETENER, MF_BYCOMMAND | (activa ? MF_ENABLED : MF_GRAYED));
    SendMessageW(barraHerr_, TB_ENABLEBUTTON, ID_EJECUTAR_DETENER, activa);
    CheckMenuItem(menu_, ID_VER_TEMA_OSCURO, MF_BYCOMMAND | (oscuro_ ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(menu_, ID_VER_RECORDAR, MF_BYCOMMAND | (recordar_ ? MF_CHECKED : MF_UNCHECKED));
    EnableMenuItem(menu_, ID_ARCHIVO_REABRIR, MF_BYCOMMAND | (cerradas_.empty() ? MF_GRAYED : MF_ENABLED));
}

HWND Ventana::objetivoEdicion() {
    HWND f = GetFocus();
    if (f && (f == editor().edicion() || f == consola_.campo() || f == consola_.salida())) return f;
    return editor().edicion();
}

// ---------------------------------------------------------------- analisis

void Ventana::analizar() {
    if (activo_ < 0) return;
    std::string fuente = editor().texto();
    diag_.clear();
    programa_ = alglen::parsear(fuente, diag_);
    alglen::Diagrama d = alglen::construirDiagrama(programa_);
    std::vector<alglen::Diagrama> subs = alglen::subDiagramas(programa_);
    diagrama_.poner(d, subs);
    editor().marcarErrores(diag_);
}

// ---------------------------------------------------------------- documentos y pestanas

namespace {
// Cuenta los dialogos modales abiertos por el cierre/guardado: mientras >0 se ignoran las ordenes que cambiarian la lista de pestanas.
struct Ocupado {
    int& n;
    explicit Ocupado(int& x) : n(x) { ++n; }
    ~Ocupado() { --n; }
};

// Ruta comparable: absoluta, nombre largo y sin distinguir mayusculas.
std::wstring normalizarRuta(const std::wstring& r) {
    wchar_t buf[MAX_PATH * 4];
    const DWORD cap = (DWORD)(sizeof buf / sizeof buf[0]);
    DWORD n = GetFullPathNameW(r.c_str(), cap, buf, nullptr);
    std::wstring s = (n > 0 && n < cap) ? std::wstring(buf, n) : r;
    DWORD m = GetLongPathNameW(s.c_str(), buf, cap);
    if (m > 0 && m < cap) s.assign(buf, m);
    if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size());
    return s;
}

bool soloEspacios(const std::string& t) {
    for (char c : t)
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') return false;
    return true;
}
}  // namespace

void Ventana::avisar(const std::wstring& titulo, const std::wstring& texto) {
    if (ganchoAviso) ganchoAviso(titulo, texto);
    else mensaje(hwnd_, titulo, texto, true);
}

std::wstring Ventana::nombreDoc(const Documento& d) const {
    if (!d.ruta.empty()) return nombreDeArchivo(d.ruta);
    if (!d.rutaHuerfana.empty()) return nombreDeArchivo(d.rutaHuerfana);   // archivo que ya no existe: conserva su nombre
    return d.numero <= 1 ? L"Sin título" : L"Sin título " + std::to_wstring(d.numero);
}

std::wstring Ventana::tituloPestana(int i) const { return nombreDoc(*docs_[i]); }

int Ventana::siguienteNumero() const {
    for (int n = 1;; ++n) {
        bool usado = false;
        for (const auto& d : docs_) usado = usado || (d->ruta.empty() && d->numero == n);
        if (!usado) return n;
    }
}

int Ventana::indiceDeEditor(HWND contenedor) const {
    for (size_t i = 0; i < docs_.size(); ++i)
        if (docs_[i]->editor->hwnd() == contenedor) return (int)i;
    return -1;
}

int Ventana::indiceDeId(int id) const {
    for (size_t i = 0; i < docs_.size(); ++i)
        if (docs_[i]->id == id) return (int)i;
    return -1;
}

int Ventana::indiceDeRuta(const std::wstring& ruta) const {
    std::wstring n = normalizarRuta(ruta);
    for (size_t i = 0; i < docs_.size(); ++i)
        if (!docs_[i]->ruta.empty() && normalizarRuta(docs_[i]->ruta) == n) return (int)i;
    return -1;
}

void Ventana::refrescarPestana(int i) {
    if (i < 0 || i >= (int)docs_.size()) return;
    const Documento& d = *docs_[i];
    bool mod = d.editor->modificado();
    std::wstring nombre = nombreDoc(d);
    barra_.ponerTitulo(i, mod ? nombre + L" •" : nombre, !d.ruta.empty() ? d.ruta
                                       : !d.rutaHuerfana.empty() ? d.rutaHuerfana + L" (el archivo ya no existe: Guardar pedirá un nombre)"
                                                                 : nombre + L" (todavía sin guardar)",
                      mod);
}

// Anade un documento vacio (oculto) y su pestana al final; no lo activa. -1 si no se pudo crear el editor.
int Ventana::crearDocumento() {
    std::unique_ptr<Documento> d(new Documento());
    d->id = proximoId_++;
    d->editor.reset(new Editor());
    d->editor->crear(hwnd_, ID_CTL_EDITOR);
    if (!d->editor->edicion()) return -1;
    d->editor->ponerTexto("");   // vacio y SIN modificar (crear el control puede generar un EN_CHANGE de formato)
    d->numero = siguienteNumero();
    ShowWindow(d->editor->hwnd(), SW_HIDE);
    if (rectEditor_.right > rectEditor_.left)
        MoveWindow(d->editor->hwnd(), rectEditor_.left, rectEditor_.top, rectEditor_.right - rectEditor_.left,
                   rectEditor_.bottom - rectEditor_.top, FALSE);
    int id = d->id;
    docs_.push_back(std::move(d));
    int idx = (int)docs_.size() - 1;
    std::wstring nombre = nombreDoc(*docs_[idx]);
    barra_.agregar(id, nombre, nombre + L" (todavía sin guardar)", false);
    return idx;
}

void Ventana::activar(int i) {
    if (i < 0 || i >= (int)docs_.size()) return;
    if (i == activo_) {
        doc().editor->asegurarColor();
        SetFocus(editor().edicion());
        aplicarScrollPendiente(doc());   // despues del foco: al recibirlo el RichEdit lleva el cursor a la vista
        return;
    }
    bool habiaEjecucion = ejec_ != nullptr;
    if (habiaEjecucion) detener(false);   // quita la marca de linea del editor que se abandona
    if (activo_ >= 0) {
        Editor& viejo = *docs_[activo_]->editor;
        viejo.cerrarLista();
        ShowWindow(viejo.hwnd(), SW_HIDE);
    }
    activo_ = i;
    KillTimer(hwnd_, kTimerAnalisis);   // un analisis pendiente era del documento anterior
    Editor& nuevo = *docs_[i]->editor;
    if (rectEditor_.right > rectEditor_.left)
        MoveWindow(nuevo.hwnd(), rectEditor_.left, rectEditor_.top, rectEditor_.right - rectEditor_.left,
                   rectEditor_.bottom - rectEditor_.top, TRUE);
    ShowWindow(nuevo.hwnd(), SW_SHOW);
    nuevo.asegurarColor();
    marcarSesion();
    barra_.seleccionar(i);
    refrescarPestana(i);
    buscador_.ponerEditor(&nuevo);
    consola_.limpiar();
    variables_.limpiar();
    diagrama_.seleccionarLinea(0);
    diagrama_.resaltarLinea(0);
    analizar();   // solo el documento activo
    actualizarTitulo();
    actualizarMenus();
    ponerEstado(habiaEjecucion ? L"Ejecución detenida: cambiaste de pestaña" : L"Listo");
    actualizarPosicion();
    buscador_.refrescar();
    SetFocus(nuevo.edicion());
    aplicarScrollPendiente(*docs_[i]);   // despues del foco: al recibirlo el RichEdit lleva el cursor a la vista
}

int Ventana::nuevaPestana() {
    int i = crearDocumento();
    if (i < 0) {
        mensaje(hwnd_, L"Alglen", L"No se pudo crear el editor de la pestaña.", true);
        return -1;
    }
    activar(i);
    ponerEstado(L"Nueva pestaña");
    return i;
}

// Un "Sin título" sin cambios y vacio (o con el texto de bienvenida intacto) se reutiliza al abrir un archivo.
bool Ventana::esReutilizable(Documento& d) {
    if (!d.ruta.empty() || d.editor->modificado()) return false;
    std::string t = d.editor->texto();
    return soloEspacios(t) || t == aUtf8(kTextoInicial);
}

bool Ventana::abrirEnPestana(const std::wstring& ruta, bool silencioso) {
    int ya = indiceDeRuta(ruta);
    if (ya >= 0) {   // ya esta abierto: solo se cambia a su pestana
        activar(ya);
        ponerEstado(L"«" + nombreDeArchivo(ruta) + L"» ya estaba abierto");
        return true;
    }
    std::string contenido;
    if (!leerArchivoTexto(ruta, contenido)) {
        if (!silencioso) avisar(L"Abrir", L"No se pudo leer el archivo:\n" + ruta);
        return false;
    }
    if (activo_ >= 0 && esReutilizable(doc())) {
        detener(false);
        Documento& d = doc();
        d.editor->ponerTexto(contenido);
        d.ruta = ruta;
        d.numero = 0;
        d.rutaHuerfana.clear();
        d.hashBase = huellaTexto(contenido);
        refrescarPestana(activo_);
        consola_.limpiar();
        variables_.limpiar();
        KillTimer(hwnd_, kTimerAnalisis);
        analizar();
        actualizarTitulo();
        actualizarPosicion();
        buscador_.refrescar();
    } else {
        int i = crearDocumento();
        if (i < 0) {
            if (!silencioso) avisar(L"Abrir", L"No se pudo crear el editor de la pestaña.");
            return false;
        }
        Documento& d = *docs_[i];
        d.editor->ponerTexto(contenido);
        d.ruta = ruta;
        d.numero = 0;
        d.hashBase = huellaTexto(contenido);
        refrescarPestana(i);
        activar(i);
    }
    ponerEstado(L"Abierto: " + nombreDeArchivo(ruta));
    marcarSesion();
    return true;
}

bool Ventana::abrirArchivo(const std::wstring& ruta) { return abrirEnPestana(ruta, false); }

// Varios archivos (arrastrar y soltar): cada uno en su pestana; el ultimo queda activo.
void Ventana::abrirVarios(const std::vector<std::wstring>& rutas) {
    int abiertos = 0;
    std::wstring fallos;
    for (const auto& r : rutas) {
        if (abrirEnPestana(r, true)) ++abiertos;
        else fallos += L"\n" + r;
    }
    if (!fallos.empty()) avisar(L"Abrir", L"No se pudo leer:" + fallos);
    if (abiertos > 1) ponerEstado(L"Abiertos " + std::to_wstring(abiertos) + L" archivos");
}

// Archivo > Abrir: se pueden elegir VARIOS archivos a la vez (cada uno en su pestana, el ultimo queda activo).
void Ventana::abrir() {
    std::vector<std::wstring> rutas;
    bool ok = ganchoAbrir ? ganchoAbrir(rutas) : dialogoAbrirVarios(hwnd_, rutas);
    if (!ok || rutas.empty()) return;
    if (rutas.size() == 1) abrirEnPestana(rutas[0], false);   // un solo archivo: como siempre (con su aviso si no se puede leer)
    else abrirVarios(rutas);
}

bool Ventana::guardarDocEn(Documento& d, const std::wstring& ruta) {
    int otro = indiceDeRuta(ruta);
    if (otro >= 0 && docs_[otro].get() != &d) {
        avisar(L"Guardar", L"Ese archivo ya está abierto en otra pestaña (" + nombreDoc(*docs_[otro]) +
                               L").\nCierra esa pestaña o elige otro nombre.");
        return false;
    }
    if (!escribirArchivoTexto(ruta, d.editor->texto())) {
        avisar(L"Guardar", L"No se pudo guardar el archivo:\n" + ruta);
        return false;
    }
    // el texto ya esta en el archivo real: los borradores de esta pestana sobran (el del nombre anterior y el del nuevo)
    if (!d.ruta.empty()) borrarBorradorDoc(d);
    else if (!d.rutaHuerfana.empty()) borrarBorradorRuta(d.rutaHuerfana);
    else if (d.numero > 0 && sesionActiva_ && principal_) borrarBorrador(carpetaSesion_, nombreBorrador(d.numero));
    borrarBorradorRuta(ruta);
    d.ruta = ruta;
    d.rutaHuerfana.clear();
    d.numero = 0;
    {
        std::string escrito;
        d.hashBase = leerArchivoTexto(ruta, escrito) ? huellaTexto(escrito) : 0;
    }
    d.editor->marcarLimpio();
    for (size_t i = 0; i < docs_.size(); ++i)
        if (docs_[i].get() == &d) refrescarPestana((int)i);
    if (activo_ >= 0 && &doc() == &d) actualizarTitulo();
    ponerEstado(L"Guardado: " + nombreDeArchivo(ruta));
    marcarSesion();
    return true;
}

bool Ventana::guardarComoDoc(Documento& d) {
    Ocupado o(ocupado_);
    std::wstring sugerido = !d.ruta.empty() ? d.ruta : !d.rutaHuerfana.empty() ? d.rutaHuerfana : L"algoritmo.alg", r;
    bool ok = ganchoGuardarComo ? ganchoGuardarComo(sugerido, r)
                                : dialogoGuardar(hwnd_, L"Guardar algoritmo",
                                                 L"Algoritmos Alglen (*.alg)\0*.alg\0Todos los archivos (*.*)\0*.*\0", L"alg", sugerido, r);
    if (!ok) return false;   // cancelado: el que llama no debe seguir (p. ej. no se cierra la pestana)
    return guardarDocEn(d, r);
}

bool Ventana::guardarDoc(Documento& d) { return d.ruta.empty() ? guardarComoDoc(d) : guardarDocEn(d, d.ruta); }

bool Ventana::guardarEn(const std::wstring& ruta) { return guardarDocEn(doc(), ruta); }
bool Ventana::guardarComo() { return guardarComoDoc(doc()); }
bool Ventana::guardar() { return guardarDoc(doc()); }

// Pregunta Guardar / No guardar / Cancelar si el documento tiene cambios. false = cancelar (o el guardado fallo / se cancelo).
bool Ventana::confirmarDoc(Documento& d) {
    if (!d.editor->modificado()) return true;
    Ocupado o(ocupado_);
    std::wstring nombre = nombreDoc(d);
    RespuestaGuardar r = ganchoPregunta ? ganchoPregunta(nombre) : preguntarGuardar(hwnd_, nombre);
    if (r == RespuestaGuardar::Cancelar) return false;
    if (r == RespuestaGuardar::Guardar) return guardarDoc(d);
    descartados_.push_back(d.id);   // "No guardar": si se cierra la ventana, su texto NO va a un borrador
    return true;
}

// Recorre TODOS los documentos modificados (salvo el indice "excepto") y pregunta por cada uno; cualquier Cancelar aborta.
bool Ventana::confirmarVarios(int excepto, bool omitirBorradores) {
    Ocupado o(ocupado_);
    descartados_.clear();
    for (int i = 0; i < (int)docs_.size(); ++i) {
        if (i == excepto) continue;
        // un "Sin título" con texto (o un archivo desaparecido con texto recuperado) va a un borrador (sesion): no se pregunta, no se pierde
        if (omitirBorradores && esBorradorSesion(*docs_[i])) continue;
        if (!confirmarDoc(*docs_[i])) {
            descartados_.clear();   // se cancelo: nadie queda descartado
            return false;
        }
    }
    return true;
}

// Destruye una pestana que NO es la activa (su HWND se destruye antes que el objeto: sin fugas).
void Ventana::quitarDocumento(int i) {
    if (i < 0 || i >= (int)docs_.size() || i == activo_) return;
    borrarBorradorDoc(*docs_[i]);   // cerrada a proposito: su texto sin guardar no se recupera
    HWND h = docs_[i]->editor->hwnd();
    if (IsWindow(h)) DestroyWindow(h);
    docs_.erase(docs_.begin() + i);
    barra_.quitar(i);
    if (i < activo_) --activo_;
    marcarSesion();
}

// Cierra todo y deja una "Sin título" vacia: la ventana nunca se queda sin documento.
void Ventana::reiniciarDocumentos() {
    detener(false);
    KillTimer(hwnd_, kTimerAnalisis);
    activo_ = -1;
    for (auto& d : docs_) borrarBorradorDoc(*d);   // cerradas a proposito
    for (auto& d : docs_)
        if (IsWindow(d->editor->hwnd())) DestroyWindow(d->editor->hwnd());
    docs_.clear();
    barra_.limpiar();
    int i = crearDocumento();
    if (i >= 0) activar(i);
    marcarSesion();
}

bool Ventana::cerrarPestana(int i, bool preguntar) {
    if (i < 0 || i >= (int)docs_.size()) return false;
    if (preguntar) {
        Ocupado o(ocupado_);
        if (!confirmarDoc(*docs_[i])) return false;
    }
    recordarCerrada(*docs_[i]);
    if (docs_.size() == 1) {
        reiniciarDocumentos();
        return true;
    }
    if (i == activo_) activar(i + 1 < (int)docs_.size() ? i + 1 : i - 1);   // pasa a la vecina de la derecha (o la izquierda)
    quitarDocumento(i);
    SetFocus(editor().edicion());
    return true;
}

bool Ventana::cerrarTodas(bool preguntar) {
    if (preguntar && !confirmarVarios(-1)) return false;
    for (auto& d : docs_) recordarCerrada(*d);
    reiniciarDocumentos();
    return true;
}

bool Ventana::cerrarLasDemas(int i, bool preguntar) {
    if (i < 0 || i >= (int)docs_.size()) return false;
    if (preguntar && !confirmarVarios(i)) return false;
    activar(i);
    Documento* conservar = docs_[i].get();
    for (auto& d : docs_)
        if (d.get() != conservar) recordarCerrada(*d);
    for (int j = (int)docs_.size() - 1; j >= 0; --j)
        if (docs_[j].get() != conservar) quitarDocumento(j);
    SetFocus(editor().edicion());
    return true;
}

void Ventana::menuDePestana(int id) {
    if (indiceDeId(id) < 0) return;
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, L"Cerrar");
    AppendMenuW(m, MF_STRING | (docs_.size() > 1 ? 0 : MF_GRAYED), 2, L"Cerrar las demás");
    AppendMenuW(m, MF_STRING, 3, L"Cerrar todas");
    if (!docs_[indiceDeId(id)]->ruta.empty()) {
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, 4, L"Copiar ruta");
    }
    menuTemaPreparar(m);
    POINT p;
    GetCursorPos(&p);
    int cmd;
    {
        Ocupado o(ocupado_);   // mientras el menu esta abierto no cambia la lista de pestanas
        cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, hwnd_, nullptr);
    }
    menuTemaDestruir(m);
    int i = indiceDeId(id);
    if (i < 0) return;
    switch (cmd) {
        case 1: cerrarPestana(i, true); break;
        case 2: cerrarLasDemas(i, true); break;
        case 3: cerrarTodas(true); break;
        case 4: copiarAlPortapapeles(hwnd_, docs_[i]->ruta); break;
    }
}

// ---------------------------------------------------------------- comandos


void Ventana::exportarCodigo(bool cpp) {
    analizar();
    for (const auto& d : diag_)
        if (d.esError) {
            mensaje(hwnd_, L"Exportar", L"Corrige primero los errores del algoritmo (marcados en rojo en el editor).", true);
            return;
        }
    std::string codigo = cpp ? alglen::exportarCpp(programa_) : alglen::exportarPython(programa_);
    std::wstring base = rutaActiva().empty() ? L"algoritmo" : nombreDeArchivo(rutaActiva());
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
        conFunciones = preguntarSiNo(hwnd_, L"Exportar SVG", texto);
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

// Re-aplica el tema actual a TODO: titulo, menus, barra de botones, estado, pestanas, editores, consola, variables, diagrama
// y las ventanas propias abiertas (Buscar...). No reinicia nada ni toca el contenido.
void Ventana::aplicarTemaCompleto() {
    temaVentanaSuperior(hwnd_);
    HMENU nuevo = crearMenu();   // en oscuro sus desplegables se dibujan por el programa; en claro son los del sistema
    SetMenu(hwnd_, nuevo);
    menuTemaDestruir(menu_);
    menu_ = nuevo;
    DrawMenuBar(hwnd_);
    temaBarraEstado(estado_);
    temaTooltip((HWND)SendMessageW(barraHerr_, TB_GETTOOLTIPS, 0, 0));
    for (auto& d : docs_) d->editor->aplicarTema();
    barra_.aplicarTema();
    consola_.aplicarTema();
    variables_.aplicarTema();
    diagrama_.aplicarTema();
    temaReaplicarTodas();
    actualizarMenus();
    RedrawWindow(hwnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

void Ventana::cambiarTema() {
    oscuro_ = !oscuro_;
    ponerTemaOscuro(oscuro_);
    aplicarTemaCompleto();
}

void Ventana::comando(int id) {
    switch (id) {
        case ID_ARCHIVO_NUEVO: nuevaPestana(); break;
        case ID_ARCHIVO_ABRIR: abrir(); break;
        case ID_ARCHIVO_GUARDAR: guardar(); break;
        case ID_ARCHIVO_GUARDARCOMO: guardarComo(); break;
        case ID_ARCHIVO_CERRAR: cerrarPestana(activo_, true); break;
        case ID_ARCHIVO_CERRARTODAS: cerrarTodas(true); break;
        case ID_ARCHIVO_REABRIR: reabrirCerrada(); break;
        case ID_VER_RECORDAR: ponerRecordar(!recordar_); break;
        case ID_PESTANA_SIGUIENTE: activar((activo_ + 1) % (int)docs_.size()); break;
        case ID_PESTANA_ANTERIOR: activar((activo_ + (int)docs_.size() - 1) % (int)docs_.size()); break;
        case ID_ARCHIVO_SALIR: SendMessageW(hwnd_, WM_CLOSE, 0, 0); break;

        case ID_EDITAR_DESHACER: SendMessageW(objetivoEdicion(), EM_UNDO, 0, 0); break;
        case ID_EDITAR_REHACER: SendMessageW(objetivoEdicion(), EM_REDO, 0, 0); break;
        case ID_EDITAR_CORTAR: SendMessageW(objetivoEdicion(), WM_CUT, 0, 0); break;
        case ID_EDITAR_COPIAR: SendMessageW(objetivoEdicion(), WM_COPY, 0, 0); break;
        case ID_EDITAR_PEGAR:
            if (objetivoEdicion() == editor().edicion()) editor().pegar();
            else SendMessageW(objetivoEdicion(), WM_PASTE, 0, 0);
            break;
        case ID_EDITAR_TODO: SendMessageW(objetivoEdicion(), EM_SETSEL, 0, -1); break;
        case ID_EDITAR_BUSCAR: buscador_.mostrar(false); break;
        case ID_EDITAR_REEMPLAZAR: buscador_.mostrar(true); break;
        case ID_EDITAR_SIGUIENTE: buscador_.siguiente(false); break;
        case ID_EDITAR_ANTERIOR: buscador_.siguiente(true); break;
        case ID_EDITAR_AUTOCOMPLETAR:
            SetFocus(editor().edicion());
            editor().autocompletar();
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

        case ID_DIAG_EDITAR: editarSeleccion(); break;
        case ID_DIAG_ELIMINAR: eliminarSeleccion(); break;
        case ID_DIAG_SUBIR: moverSeleccion(true); break;
        case ID_DIAG_BAJAR: moverSeleccion(false); break;
        case ID_DIAG_COPIAR: copiarFraseSeleccion(); break;
        case ID_DIAG_DESELECCIONAR: diagrama_.seleccionarLinea(0); break;

        case ID_EXPORTAR_CPP: exportarCodigo(true); break;
        case ID_EXPORTAR_PYTHON: exportarCodigo(false); break;

        case ID_VER_TEMA_OSCURO: cambiarTema(); break;

        case ID_PESTANA_1: case ID_PESTANA_1 + 1: case ID_PESTANA_1 + 2: case ID_PESTANA_1 + 3: case ID_PESTANA_1 + 4:
        case ID_PESTANA_1 + 5: case ID_PESTANA_1 + 6: case ID_PESTANA_1 + 7: case ID_PESTANA_1 + 8:
            if (id - ID_PESTANA_1 < (int)docs_.size()) activar(id - ID_PESTANA_1);   // Ctrl+N.o: va a la pestana N
            break;

        case ID_AYUDA_MANUAL: abrirManual(); break;
        case ID_AYUDA_FRASES:
            mostrarFrases(hwnd_, [this](const std::string& ejemplo) {
                editor().insertarTexto(aAncha(ejemplo));
            });
            break;
        case ID_AYUDA_ACERCA: mostrarAcercaDe(hwnd_); break;
        default:
            if (id >= ID_DIAG_INS_BASE && id < ID_DIAG_INS_BASE + 3000) ejecutarIdInsertar(id);
            break;
    }
}

}  // namespace ui
