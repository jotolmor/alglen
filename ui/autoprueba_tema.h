// Alglen UI - parte de autoprueba.cpp (v0.6): pruebas del tema oscuro completo, con capturas y comprobaciones de pixeles.
// Se incluye DENTRO del espacio de nombres anonimo de autoprueba.cpp (usa marca(), ponerCodigo(), esperar()...). No es un
// encabezado independiente.

// ---------------------------------------------------------------- pixeles y contraste

struct Pixeles {
    int w = 0, h = 0;
    std::vector<unsigned char> d;   // BGRA, arriba-abajo
    bool vacio() const { return d.empty(); }
    COLORREF en(int x, int y) const {
        if (x < 0 || y < 0 || x >= w || y >= h) return RGB(255, 0, 255);
        const unsigned char* p = &d[((size_t)y * (size_t)w + (size_t)x) * 4];
        return RGB(p[2], p[1], p[0]);
    }
};

double luminancia(COLORREF c) {
    auto f = [](int v) {
        double s = v / 255.0;
        return s <= 0.03928 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * f(GetRValue(c)) + 0.7152 * f(GetGValue(c)) + 0.0722 * f(GetBValue(c));
}

double contraste(COLORREF a, COLORREF b) {
    double la = luminancia(a), lb = luminancia(b);
    if (la < lb) std::swap(la, lb);
    return (la + 0.05) / (lb + 0.05);
}

bool casi(COLORREF a, COLORREF b, int tol = 3) {
    return std::abs((int)GetRValue(a) - (int)GetRValue(b)) <= tol && std::abs((int)GetGValue(a) - (int)GetGValue(b)) <= tol &&
           std::abs((int)GetBValue(a) - (int)GetBValue(b)) <= tol;
}

std::string hex(COLORREF c) {
    char b[16];
    snprintf(b, sizeof b, "#%02X%02X%02X", GetRValue(c), GetGValue(c), GetBValue(c));
    return b;
}

Pixeles pixelesDeVentana(HWND h) {
    Pixeles p;
    RECT r;
    GetWindowRect(h, &r);
    p.w = r.right - r.left;
    p.h = r.bottom - r.top;
    if (p.w <= 0 || p.h <= 0) return p;
    HDC pantalla = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(pantalla);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = p.w;
    bi.bmiHeader.biHeight = -p.h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(pantalla, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ vieja = SelectObject(mem, bmp);
    PrintWindow(h, mem, PW_RENDERFULLCONTENT);
    p.d.assign(static_cast<unsigned char*>(bits), static_cast<unsigned char*>(bits) + (size_t)p.w * (size_t)p.h * 4);
    SelectObject(mem, vieja);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, pantalla);
    return p;
}

// Copia de un rectangulo de la pantalla (para los menus desplegables, que son ventanas aparte).
Pixeles pixelesDePantalla(const RECT& r) {
    Pixeles p;
    p.w = r.right - r.left;
    p.h = r.bottom - r.top;
    if (p.w <= 0 || p.h <= 0) return p;
    HDC pantalla = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(pantalla);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = p.w;
    bi.bmiHeader.biHeight = -p.h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(pantalla, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ vieja = SelectObject(mem, bmp);
    BitBlt(mem, 0, 0, p.w, p.h, pantalla, r.left, r.top, SRCCOPY | CAPTUREBLT);
    p.d.assign(static_cast<unsigned char*>(bits), static_cast<unsigned char*>(bits) + (size_t)p.w * (size_t)p.h * 4);
    SelectObject(mem, vieja);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, pantalla);
    return p;
}

bool guardarPixeles(const Pixeles& p, const std::wstring& ruta) {
    if (p.vacio()) return false;
    Gdiplus::Bitmap b(p.w, p.h, p.w * 4, PixelFormat32bppRGB, const_cast<BYTE*>(p.d.data()));
    UINT n = 0, tam = 0;
    Gdiplus::GetImageEncodersSize(&n, &tam);
    std::vector<char> buf(tam);
    auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(n, tam, info);
    for (UINT i = 0; i < n; ++i)
        if (wcscmp(info[i].MimeType, L"image/png") == 0) return b.Save(ruta.c_str(), &info[i].Clsid, nullptr) == Gdiplus::Ok;
    return false;
}

// Rectangulo de "hijo" en coordenadas de la imagen de "ventana" (PrintWindow incluye el marco y la barra de titulo).
RECT relativoA(HWND ventana, HWND hijo) {
    RECT w, c;
    GetWindowRect(ventana, &w);
    GetWindowRect(hijo, &c);
    OffsetRect(&c, -w.left, -w.top);
    return c;
}

// Origen del area cliente de "ventana" en coordenadas de su imagen.
POINT origenCliente(HWND ventana) {
    RECT w;
    GetWindowRect(ventana, &w);
    POINT p = {0, 0};
    ClientToScreen(ventana, &p);
    return {p.x - w.left, p.y - w.top};
}

// Color mas claro (mayor luminancia) dentro de un rectangulo: aproxima el color del texto.
COLORREF masClaro(const Pixeles& p, RECT r) {
    COLORREF mejor = RGB(0, 0, 0);
    double lm = -1;
    for (int y = r.top; y < r.bottom; ++y)
        for (int x = r.left; x < r.right; ++x) {
            COLORREF c = p.en(x, y);
            double l = luminancia(c);
            if (l > lm) {
                lm = l;
                mejor = c;
            }
        }
    return mejor;
}

HWND hijoDeClase(HWND padre, const wchar_t* clase) { return FindWindowExW(padre, nullptr, clase, nullptr); }

// ---------------------------------------------------------------- menus: captura de desplegables (ventanas "#32768")

struct CapturaMenu {
    std::wstring ruta;
    std::vector<WORD> teclas;   // se envian (PostMessage, sin teclado real) antes de capturar: abren submenus
    HWND ventana = nullptr;
    bool visto = false;
    Pixeles px;
};
CapturaMenu g_menu;
UINT_PTR g_menuTimer = 0;

BOOL CALLBACK enumMenus(HWND h, LPARAM l) {
    wchar_t c[32] = {};
    GetClassNameW(h, c, 32);
    if (wcscmp(c, L"#32768") == 0 && IsWindowVisible(h)) {
        RECT r, &u = *reinterpret_cast<RECT*>(l);
        GetWindowRect(h, &r);
        if (u.right <= u.left) u = r;
        else UnionRect(&u, &u, &r);
    }
    return TRUE;
}

VOID CALLBACK alTemporizadorMenu(HWND, UINT, UINT_PTR id, DWORD) {
    KillTimer(nullptr, id);
    if (!g_menu.teclas.empty()) {   // primer disparo: abrir submenus con teclas y esperar otro tiempo
        for (WORD vk : g_menu.teclas) PostMessageW(g_menu.ventana, WM_KEYDOWN, vk, 0);
        g_menu.teclas.clear();
        SetTimer(nullptr, 0, 350, alTemporizadorMenu);
        return;
    }
    RECT u = {0, 0, 0, 0};
    EnumThreadWindows(GetCurrentThreadId(), enumMenus, reinterpret_cast<LPARAM>(&u));
    if (u.right > u.left) {
        g_menu.px = pixelesDePantalla(u);
        g_menu.visto = true;
        if (!g_menu.ruta.empty()) guardarPixeles(g_menu.px, g_menu.ruta);
    }
    EndMenu();
}

// Programa la captura (dentro del bucle modal del menu que se abra a continuacion).
void programarCapturaMenu(Ventana& v, const std::wstring& ruta, std::vector<WORD> teclas = {}) {
    g_menu = CapturaMenu();
    g_menu.ruta = ruta;
    g_menu.teclas = std::move(teclas);
    g_menu.ventana = v.hwnd_;
    g_menuTimer = SetTimer(nullptr, 0, 450, alTemporizadorMenu);
}

// ---------------------------------------------------------------- comprobaciones de colores de la ventana principal

struct Sonda {
    HWND h;
    int dx, dy;   // desplazamiento desde la esquina inferior derecha del hijo (>0 hacia dentro)
};

// Verifica los colores clave del tema ACTUAL (oscuro o claro) en la ventana principal.
void comprobarColoresVentana(Ventana& v, const char* etiqueta) {
    const Tema& t = tema();
    const std::string e = std::string(etiqueta) + ": ";
    v.procesarMensajes(200);
    RedrawWindow(v.hwnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN | RDW_FRAME);
    Pixeles p = pixelesDeVentana(v.hwnd_);
    marca(!p.vacio(), e + "captura de la ventana para comprobar pixeles");
    if (p.vacio()) return;
    HWND estado = hijoDeClase(v.hwnd_, STATUSCLASSNAMEW), barra = hijoDeClase(v.hwnd_, TOOLBARCLASSNAMEW);
    RECT re = relativoA(v.hwnd_, estado), rb = relativoA(v.hwnd_, barra);
    RECT rl = relativoA(v.hwnd_, v.variables_.lista()), red = relativoA(v.hwnd_, v.editor().edicion());
    RECT rc = relativoA(v.hwnd_, v.consola_.salida()), rd = relativoA(v.hwnd_, v.diagrama_.hwnd());
    HWND cab = ListView_GetHeader(v.variables_.lista());
    RECT rh = relativoA(v.hwnd_, cab);
    MENUBARINFO mbi = {};
    mbi.cbSize = sizeof mbi;
    GetMenuBarInfo(v.hwnd_, OBJID_MENU, 0, &mbi);
    RECT wr;
    GetWindowRect(v.hwnd_, &wr);
    RECT rm = mbi.rcBar;
    OffsetRect(&rm, -wr.left, -wr.top);

    COLORREF cEstado = p.en(re.left + (re.right - re.left) / 2, re.top + 5);
    COLORREF cMenu = p.en(rm.right - 40, (rm.top + rm.bottom) / 2);
    COLORREF cBarra = p.en(rb.right - 40, (rb.top + rb.bottom) / 2);
    COLORREF cLista = p.en(rl.right - 30, rl.bottom - 20);
    COLORREF cCab = p.en(rh.right - 40, (rh.top + rh.bottom) / 2 - 1);
    COLORREF cEditor = p.en(red.right - 60, red.bottom - 30);
    COLORREF cConsola = p.en(rc.right - 60, rc.bottom - 30);
    COLORREF cDiagrama = p.en(rd.left + 20, rd.top + 20);
    COLORREF cTitulo = p.en(origenCliente(v.hwnd_).x + 300, 10);
    if (t.oscuro) {
        marca(casi(cEstado, t.superficie), e + "barra de estado en color de superficie (" + hex(cEstado) + ")");
        marca(casi(cMenu, t.superficie), e + "barra de menu en color de superficie (" + hex(cMenu) + ")");
        marca(casi(cBarra, t.superficie), e + "barra de botones en color de superficie (" + hex(cBarra) + ")");
        marca(casi(cLista, t.fondo), e + "lista de variables con el fondo del tema (" + hex(cLista) + ")");
        marca(casi(cCab, t.superficie), e + "cabecera de la lista oscura (" + hex(cCab) + ")");
        marca(casi(cEditor, t.fondo), e + "editor con el fondo del tema (" + hex(cEditor) + ")");
        marca(casi(cConsola, t.fondo), e + "consola con el fondo del tema (" + hex(cConsola) + ")");
        marca(casi(cDiagrama, t.panelFondo), e + "diagrama con el fondo del tema (" + hex(cDiagrama) + ")");
        marca(luminancia(cTitulo) < 0.05, e + "barra de titulo de Windows oscura (" + hex(cTitulo) + ")");
        // texto de la barra de botones: contraste WCAG AA (>= 4,5) contra su fondo
        RECT rt = rb;
        rt.top += 4;
        rt.bottom -= 4;
        rt.right = rt.left + (rb.right - rb.left) / 2;
        COLORREF tx = masClaro(p, rt);
        marca(contraste(tx, t.superficie) >= 4.5, e + "texto de los botones con contraste AA (" + std::to_string(contraste(tx, t.superficie)).substr(0, 4) + ":1)");
        // texto de la barra de estado
        RECT rs = {re.left + 6, re.top + 3, re.left + 200, re.bottom - 3};
        marca(contraste(masClaro(p, rs), t.superficie) >= 4.5, e + "texto de la barra de estado con contraste AA");
        // el estado habilitado/deshabilitado del boton Detener es distinguible y ambos legibles
        RECT rdet = {};
        SendMessageW(barra, TB_GETRECT, ID_EJECUTAR_DETENER, (LPARAM)&rdet);
        OffsetRect(&rdet, rb.left, rb.top);
        InflateRect(&rdet, -3, -6);
        COLORREF cdet = masClaro(p, rdet);
        bool activo = SendMessageW(barra, TB_ISBUTTONENABLED, ID_EJECUTAR_DETENER, 0) != 0;
        double ct = contraste(cdet, t.superficie);
        if (activo) marca(ct >= 4.5, e + "boton Detener habilitado: contraste AA (" + std::to_string(ct).substr(0, 4) + ":1)");
        else marca(ct >= 3.5 && ct < contraste(tx, t.superficie) - 1, e + "boton Detener deshabilitado: legible pero atenuado (" + std::to_string(ct).substr(0, 4) + ":1)");
    } else {
        marca(luminancia(cEstado) > 0.6, e + "barra de estado clara (" + hex(cEstado) + ")");
        marca(luminancia(cMenu) > 0.6, e + "barra de menu clara (" + hex(cMenu) + ")");
        marca(casi(cLista, t.fondo), e + "lista de variables clara (" + hex(cLista) + ")");
        marca(casi(cEditor, t.fondo), e + "editor claro (" + hex(cEditor) + ")");
        marca(casi(cConsola, t.fondo), e + "consola clara (" + hex(cConsola) + ")");
        marca(casi(cDiagrama, t.panelFondo), e + "diagrama claro (" + hex(cDiagrama) + ")");
        marca(luminancia(cTitulo) > 0.5, e + "barra de titulo clara (" + hex(cTitulo) + ")");
        marca(luminancia(cBarra) > 0.2, e + "barra de botones clara (" + hex(cBarra) + ")");
    }
}

// Pixeles clave de un dialogo propio (Buscar...) con el tema actual.
void comprobarDialogo(HWND dlg, const char* nombre, std::initializer_list<int> idsCampos, std::initializer_list<int> idsBotones) {
    const Tema& t = tema();
    const std::string e = std::string(nombre) + (t.oscuro ? " (oscuro): " : " (claro): ");
    Pixeles p = pixelesDeVentana(dlg);
    marca(!p.vacio(), e + "captura");
    if (p.vacio()) return;
    POINT o = origenCliente(dlg);
    RECT c;
    GetClientRect(dlg, &c);
    COLORREF fondo = p.en(o.x + c.right - 4, o.y + 4);
    if (t.oscuro) marca(casi(fondo, t.superficie), e + "fondo del dialogo (" + hex(fondo) + ")");
    else marca(luminancia(fondo) > 0.6, e + "fondo del dialogo claro (" + hex(fondo) + ")");
    for (int id : idsCampos) {
        RECT r = relativoA(dlg, GetDlgItem(dlg, id));
        COLORREF cc = p.en(r.right - 8, (r.top + r.bottom) / 2);
        if (t.oscuro) marca(casi(cc, t.campo), e + "campo de texto " + std::to_string(id) + " oscuro (" + hex(cc) + ")");
        else marca(luminancia(cc) > 0.6, e + "campo de texto " + std::to_string(id) + " claro");
    }
    for (int id : idsBotones) {
        RECT r = relativoA(dlg, GetDlgItem(dlg, id));
        COLORREF cc = p.en(r.left + 10, (r.top + r.bottom) / 2);
        if (t.oscuro) marca(luminancia(cc) < 0.15, e + "boton " + std::to_string(id) + " oscuro (" + hex(cc) + ")");
        else marca(luminancia(cc) > 0.5, e + "boton " + std::to_string(id) + " claro");
    }
}

// ---------------------------------------------------------------- escenario completo

void probarTemaOscuro(Ventana& v, const std::wstring& salida, const std::function<void(const char*)>& foto) {
    auto ruta = [&](const char* n) { return salida + L".oscuro_" + aAncha(n) + L".png"; };
    marca(!v.temaOscuro(), "v0.6: se parte del tema claro");
    // un algoritmo con variables y una ejecucion paso a paso en curso (linea marcada y lista con datos)
    ponerCodigo(v,
                "Algoritmo: tema oscuro\n"
                "Poner suma en 0.\n"
                "Poner nombre en \"Ana\".\n"
                "Para i desde 1 hasta 3:\n"
                "    Sumar i a suma.\n"
                "Si suma es mayor que 5, mostrar \"grande\".\n"
                "Si no, mostrar \"pequeno\".\n"
                "Mostrar \"Suma:\", suma.\n");
    v.procesarMensajes(400);
    v.comandoPaso();
    v.procesarMensajes(250);
    for (int i = 0; i < 6; ++i) {
        v.comandoPaso();
        v.procesarMensajes(150);
    }
    marca(v.hayEjecucion() && ListView_GetItemCount(v.variables_.lista()) >= 2, "v0.6: ejecucion paso a paso en curso con variables");

    // --- tema claro de referencia (no debe haber cambiado)
    comprobarColoresVentana(v, "claro inicial");
    foto("claro_referencia");

    // --- paso a oscuro: todo cambia a la vez
    v.comandoMenu(ID_VER_TEMA_OSCURO);
    marca(v.temaOscuro(), "v0.6: Ver > Tema oscuro activa el tema");
    comprobarColoresVentana(v, "oscuro");
    foto("oscuro_ejecucion");

    // --- alternar claro y volver a oscuro lo restablece todo
    v.comandoMenu(ID_VER_TEMA_OSCURO);
    comprobarColoresVentana(v, "de vuelta a claro");
    v.comandoMenu(ID_VER_TEMA_OSCURO);
    comprobarColoresVentana(v, "oscuro otra vez");

    // --- Buscar y reemplazar (dialogo no modal) toma el tema y lo sigue al cambiar con el dialogo abierto
    v.buscador_.mostrar(true);
    v.buscador_.establecer(L"suma", L"total", false, false);
    v.procesarMensajes(250);
    HWND b = v.buscador_.hwnd();
    comprobarDialogo(b, "Buscar y reemplazar", {ID_BUS_TEXTO, ID_BUS_REEMPLAZO}, {ID_BUS_ANTERIOR, ID_BUS_REEMPLAZAR_TODO});
    marca(guardarPixeles(pixelesDeVentana(b), ruta("buscar")), "captura Buscar y reemplazar (oscuro)");
    {
        Pixeles pb = pixelesDeVentana(b);
        marca(luminancia(pb.en(pb.w / 2 + 40, 12)) < 0.05, "Buscar y reemplazar: barra de titulo oscura");
    }
    v.comandoMenu(ID_VER_TEMA_OSCURO);   // claro con el dialogo abierto
    v.procesarMensajes(200);
    comprobarDialogo(b, "Buscar y reemplazar", {ID_BUS_TEXTO, ID_BUS_REEMPLAZO}, {ID_BUS_ANTERIOR, ID_BUS_REEMPLAZAR_TODO});
    marca(guardarPixeles(pixelesDeVentana(b), ruta("buscar_claro")), "captura Buscar y reemplazar (claro, abierto durante el cambio)");
    v.comandoMenu(ID_VER_TEMA_OSCURO);   // y otra vez oscuro
    v.procesarMensajes(200);
    comprobarDialogo(b, "Buscar y reemplazar", {ID_BUS_TEXTO, ID_BUS_REEMPLAZO}, {ID_BUS_ANTERIOR, ID_BUS_REEMPLAZAR_TODO});
    ShowWindow(b, SW_HIDE);

    // --- dialogos modales propios: se capturan con el gancho (justo despues de mostrarlos) y se cierran con una orden
    struct Cierre {
        int comando;
        const char* nombre;
        bool comprobar;
    };
    auto modal = [&](const char* nombre, int comando, const std::function<void()>& abrir) {
        bool visto = false;
        g_alMostrarModal = [&](HWND dlg) {
            v.procesarMensajes(150);
            visto = true;
            guardarPixeles(pixelesDeVentana(dlg), ruta(nombre));
            Pixeles p = pixelesDeVentana(dlg);
            POINT o = origenCliente(dlg);
            RECT c;
            GetClientRect(dlg, &c);
            COLORREF fondo = p.en(o.x + c.right - 6, o.y + 6);
            marca(luminancia(fondo) < 0.05 && luminancia(p.en(p.w / 2, 10)) < 0.05,
                  std::string(nombre) + ": fondo y barra de titulo oscuros (" + hex(fondo) + ")");
            PostMessageW(dlg, WM_COMMAND, (WPARAM)comando, 0);
        };
        abrir();
        g_alMostrarModal = nullptr;
        marca(visto, std::string(nombre) + ": se mostro con el tema (cuadro propio)");
    };
    {
        // Editar frase: la ventana principal tiene una figura seleccionada
        v.seleccionarLinea(2);
        modal("editar_frase", IDCANCEL, [&] { v.editarFrase(2); });
        modal("acerca_de", IDOK, [&] { mostrarAcercaDe(v.hwnd_); });
        RespuestaGuardar r1 = RespuestaGuardar::Cancelar;
        modal("guardar_cambios", 101, [&] { r1 = preguntarGuardar(v.hwnd_, L"mi algoritmo.alg"); });
        marca(r1 == RespuestaGuardar::NoGuardar, "cuadro propio 'Guardar cambios': 'No guardar' devuelve NoGuardar");
        modal("guardar_cambios_g", 100, [&] { r1 = preguntarGuardar(v.hwnd_, L"mi algoritmo.alg"); });
        marca(r1 == RespuestaGuardar::Guardar, "cuadro propio 'Guardar cambios': 'Guardar' devuelve Guardar");
        modal("guardar_cambios_c", IDCANCEL, [&] { r1 = preguntarGuardar(v.hwnd_, L"mi algoritmo.alg"); });
        marca(r1 == RespuestaGuardar::Cancelar, "cuadro propio 'Guardar cambios': Esc/Cancelar devuelve Cancelar");
        bool si = false;
        modal("pregunta_si_no", IDYES, [&] { si = preguntarSiNo(v.hwnd_, L"Eliminar", L"Se van a eliminar 3 lineas.\n\n¿Quieres continuar?", true); });
        marca(si, "cuadro propio Si/No: 'Si' devuelve true");
        modal("pregunta_si_no_esc", IDCANCEL, [&] { si = preguntarSiNo(v.hwnd_, L"Eliminar", L"¿Quieres continuar?", true); });
        marca(!si, "cuadro propio Si/No: Esc devuelve false (No)");
        modal("aviso_error", IDOK, [&] { mensaje(v.hwnd_, L"Guardar", L"No se pudo guardar el archivo:\nC:\\carpeta\\algoritmo.alg", true); });
    }

    // --- ventanas no modales: Frases disponibles y codigo exportado
    {
        mostrarFrases(v.hwnd_, [](const std::string&) {});
        v.procesarMensajes(300);
        HWND fr = FindWindowW(L"AlglenFrases", nullptr);
        marca(fr != nullptr, "ventana 'Frases disponibles' abierta");
        if (fr) {
            Pixeles p = pixelesDeVentana(fr);
            marca(guardarPixeles(p, ruta("frases")), "captura 'Frases disponibles' (oscuro)");
            POINT o = origenCliente(fr);
            RECT c;
            GetClientRect(fr, &c);
            marca(casi(p.en(o.x + c.right - 3, o.y + 3), tema().superficie) && luminancia(p.en(p.w / 2, 10)) < 0.05,
                  "Frases disponibles: fondo y titulo oscuros");
            DestroyWindow(fr);
        }
        ponerCodigo(v, "Poner x en 1.\nMostrar x.\n");
        mostrarCodigo(v.hwnd_, L"Codigo C++", "int main() {\n    return 0;\n}\n", L"cpp", L"programa.cpp");
        v.procesarMensajes(300);
        HWND co = FindWindowW(L"AlglenCodigo", nullptr);
        marca(co != nullptr, "ventana de codigo C++ abierta");
        if (co) {
            Pixeles p = pixelesDeVentana(co);
            marca(guardarPixeles(p, ruta("codigo")), "captura de la ventana de codigo (oscuro)");
            POINT o = origenCliente(co);
            RECT c;
            GetClientRect(co, &c);
            marca(casi(p.en(o.x + c.right - 3, o.y + c.bottom - 3), tema().superficie) && luminancia(p.en(p.w / 2, 10)) < 0.05,
                  "ventana de codigo: fondo y titulo oscuros");
            DestroyWindow(co);
        }
    }

    // --- menus desplegables (dibujados por el programa): barra con Alt+letra, Ver con la casilla, contextuales
    {
        ponerCodigo(v, "Poner x en 1.\nSi x es mayor que 0, mostrar \"positivo\".\n");
        v.procesarMensajes(300);
        // Alt+A (Archivo): WM_SYSCOMMAND/SC_KEYMENU con el caracter es lo que Windows genera con Alt+letra
        // los menus dependen del primer plano y de la carga del equipo: hasta 3 intentos
        auto abrirMenu = [&](const char* n, const std::function<void()>& abrir, std::vector<WORD> teclas = {}) {
            for (int k = 0; k < 3 && !g_menu.visto; ++k) {
                SetForegroundWindow(v.hwnd_);
                v.procesarMensajes(150);
                programarCapturaMenu(v, ruta(n), teclas);
                abrir();
                if (!g_menu.visto) KillTimer(nullptr, g_menuTimer);
            }
            return g_menu.visto;
        };
        g_menu = CapturaMenu();
        abrirMenu("menu_archivo", [&] { SendMessageW(v.hwnd_, WM_SYSCOMMAND, SC_KEYMENU, 'a'); });
        marca(g_menu.visto, "menu: Alt+A abre el desplegable Archivo (atajo de teclado de la barra)");
        if (g_menu.visto) {
            const Pixeles& m = g_menu.px;
            marca(casi(m.en(m.w - 14, 20), tema().menuFondo, 4) || casi(m.en(m.w - 14, 20), tema().menuSel, 4),
                  "menu Archivo oscuro (" + hex(m.en(m.w - 14, 20)) + ")");
        }
        g_menu = CapturaMenu();
        abrirMenu("menu_ver", [&] { SendMessageW(v.hwnd_, WM_SYSCOMMAND, SC_KEYMENU, 'v'); });
        marca(g_menu.visto, "menu: Alt+V abre el desplegable Ver (con 'Tema oscuro' marcado)");
        // los atajos de letra DENTRO de un desplegable los resuelve WM_MENUCHAR
        HMENU barra = GetMenu(v.hwnd_);
        HMENU archivo = GetSubMenu(barra, 0);
        LRESULT rm = SendMessageW(v.hwnd_, WM_MENUCHAR, MAKEWPARAM(L'g', MF_POPUP), (LPARAM)archivo);
        MENUITEMINFOW mi = {};
        mi.cbSize = sizeof mi;
        mi.fMask = MIIM_ID;
        GetMenuItemInfoW(archivo, (UINT)HIWORD(rm), TRUE, &mi);
        marca(LOWORD(rm) == MNC_EXECUTE && (int)mi.wID == ID_ARCHIVO_GUARDAR, "menu: WM_MENUCHAR 'G' ejecuta Guardar en el desplegable oscuro");
        // contextual del diagrama (clic derecho sobre una figura) con submenu abierto
        {
            GolpeDiagrama g;
            g.tipo = GolpeDiagrama::Tipo::Figura;
            g.linea = 2;
            POINT pt = {0, 0};
            ClientToScreen(v.diagrama_.hwnd(), &pt);
            pt.x += 200;
            pt.y += 120;
            g_menu = CapturaMenu();
            abrirMenu("menu_contextual", [&] { v.menuDiagrama(g, pt); }, {VK_DOWN, VK_DOWN, VK_DOWN, VK_RIGHT});
            marca(g_menu.visto, "menu contextual del diagrama oscuro (con submenu abierto)");
            if (g_menu.visto) marca(g_menu.px.w > 100 && g_menu.px.h > 100, "menu contextual: captura " + std::to_string(g_menu.px.w) + "x" + std::to_string(g_menu.px.h));
        }
        // contextual de la pestana
        g_menu = CapturaMenu();
        abrirMenu("menu_pestana", [&] { SendMessageW(v.hwnd_, WM_APP_PESTANA, PEST_MENU, v.barra_.idDe(v.indiceActivo())); });
        marca(g_menu.visto, "menu contextual de la pestana oscuro");
    }

    // --- globos de ayuda de las pestanas con colores oscuros (el del sistema no se puede forzar sin quitarle el estilo visual)
    {
        struct B {
            HWND tt = nullptr;
            HWND barra;
        } b2;
        b2.barra = v.barra_.hwnd();
        EnumThreadWindows(GetCurrentThreadId(), [](HWND h, LPARAM l) -> BOOL {
            wchar_t c[64] = {};
            GetClassNameW(h, c, 64);
            B* d = reinterpret_cast<B*>(l);
            if (wcscmp(c, L"tooltips_class32") == 0 && GetWindow(h, GW_OWNER) == GetAncestor(d->barra, GA_ROOT)) d->tt = h;   // el globo de un hijo pertenece a la ventana superior
            return TRUE;
        }, reinterpret_cast<LPARAM>(&b2));
        marca(b2.tt != nullptr, "globo de ayuda de las pestanas localizado");
        if (b2.tt) {
            COLORREF bk = (COLORREF)SendMessageW(b2.tt, TTM_GETTIPBKCOLOR, 0, 0), tx = (COLORREF)SendMessageW(b2.tt, TTM_GETTIPTEXTCOLOR, 0, 0);
            marca(luminancia(bk) < 0.1 && contraste(bk, tx) >= 4.5, "globo de ayuda de las pestanas: colores oscuros con contraste AA");
        }
    }

    // --- estado final: detener y volver al claro dejando todo como estaba
    v.detener(false);
    v.procesarMensajes(150);
    comprobarColoresVentana(v, "oscuro sin ejecucion");
    foto("oscuro_final");
    v.comandoMenu(ID_VER_TEMA_OSCURO);
    comprobarColoresVentana(v, "claro final");
    marca(!v.temaOscuro(), "v0.6: la autoprueba termina en tema claro");
}
