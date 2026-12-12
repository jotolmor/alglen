// Cuadro de mensaje propio con el tema oscuro (los MessageBox / TaskDialog del sistema no se pueden tematizar).
#include "tema_win.h"

namespace ui {

namespace {

const wchar_t* kClaseCuadro = L"AlglenCuadro";

struct DatosCuadro {
    std::wstring instruccion, texto;
    IconoCuadro icono = IconoCuadro::Ninguno;
    int resultado = 0, cancelar = 0, defecto = 0;
    bool terminado = false;
    RECT rIcono = {}, rInstr = {}, rTexto = {};
    int altoCuerpo = 0;
    std::vector<HWND> botones;
};

HICON iconoDe(IconoCuadro i) {
    switch (i) {
        case IconoCuadro::Info: return LoadIconW(nullptr, IDI_INFORMATION);
        case IconoCuadro::Aviso: return LoadIconW(nullptr, IDI_WARNING);
        case IconoCuadro::Error: return LoadIconW(nullptr, IDI_ERROR);
        case IconoCuadro::Pregunta: return LoadIconW(nullptr, IDI_QUESTION);
        default: return nullptr;
    }
}

LRESULT CALLBACK procCuadro(HWND h, UINT m, WPARAM w, LPARAM l) {
    DatosCuadro* d = reinterpret_cast<DatosCuadro*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (m) {
        case WM_NCCREATE:
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            break;
        case WM_ERASEBKGND: return 1;
        case DM_GETDEFID: return d && d->defecto ? MAKELONG(d->defecto, DC_HASDEFID) : 0;
        case WM_PAINT: {
            if (!d) break;
            const Tema& t = tema();
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            RECT c;
            GetClientRect(h, &c);
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bmp = CreateCompatibleBitmap(dc, c.right, c.bottom);
            HGDIOBJ vb = SelectObject(mem, bmp);
            RECT cuerpo = {0, 0, c.right, d->altoCuerpo}, pie = {0, d->altoCuerpo, c.right, c.bottom};
            FillRect(mem, &cuerpo, temaPincel(t.superficie));
            FillRect(mem, &pie, temaPincel(t.ventana));
            RECT linea = {0, d->altoCuerpo, c.right, d->altoCuerpo + 1};
            FillRect(mem, &linea, temaPincel(t.borde));
            if (HICON ic = iconoDe(d->icono)) {
                int s = d->rIcono.right - d->rIcono.left;
                DrawIconEx(mem, d->rIcono.left, d->rIcono.top, ic, s, s, 0, nullptr, DI_NORMAL);
            }
            SetBkMode(mem, TRANSPARENT);
            SetTextColor(mem, t.texto);
            if (!d->instruccion.empty()) {
                HGDIOBJ vf = SelectObject(mem, fuenteNegrita());
                DrawTextW(mem, d->instruccion.c_str(), -1, &d->rInstr, DT_WORDBREAK | DT_NOPREFIX | DT_LEFT);
                SelectObject(mem, vf);
            }
            if (!d->texto.empty()) {
                HGDIOBJ vf = SelectObject(mem, fuenteUI());
                SetTextColor(mem, d->instruccion.empty() ? t.texto : mezclarColor(t.texto, t.superficie, 12));
                DrawTextW(mem, d->texto.c_str(), -1, &d->rTexto, DT_WORDBREAK | DT_NOPREFIX | DT_LEFT);
                SelectObject(mem, vf);
            }
            BitBlt(dc, 0, 0, c.right, c.bottom, mem, 0, 0, SRCCOPY);
            SelectObject(mem, vb);
            DeleteObject(bmp);
            DeleteDC(mem);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC dc = (HDC)w;
            SetBkColor(dc, tema().ventana);
            SetTextColor(dc, tema().texto);
            return (LRESULT)temaPincel(tema().ventana);
        }
        case WM_COMMAND:
            if (!d) break;
            if (LOWORD(w) == IDCANCEL && d->cancelar != 0) d->resultado = d->cancelar;
            else d->resultado = LOWORD(w);
            d->terminado = true;
            return 0;
        case WM_CLOSE:
            if (d) {
                d->resultado = d->cancelar;
                d->terminado = true;
            }
            return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

}  // namespace

int cuadroTema(HWND padre, const std::wstring& titulo, const std::wstring& instruccion, const std::wstring& texto, IconoCuadro icono,
               const std::vector<BotonCuadro>& botones, int defecto, int cancelar) {
    static bool registrada = false;
    if (!registrada) {
        registrada = true;
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof wc;
        wc.lpfnWndProc = procCuadro;
        wc.hInstance = instancia();
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hIcon = crearIcono(32);
        wc.hIconSm = crearIcono(16);
        wc.lpszClassName = kClaseCuadro;
        RegisterClassExW(&wc);
    }
    DatosCuadro d;
    d.instruccion = instruccion;
    d.texto = texto;
    d.icono = icono;
    d.defecto = defecto;
    d.cancelar = cancelar != 0 ? cancelar : (botones.empty() ? IDOK : botones.back().id);

    // ---- medidas
    const int margen = esc(20), anchoIcono = icono == IconoCuadro::Ninguno ? 0 : esc(32), sepIcono = anchoIcono ? esc(16) : 0;
    const int maxTexto = esc(430), minTexto = esc(240);
    HDC dc = GetDC(nullptr);
    auto medir = [&](const std::wstring& s, HFONT f, int ancho) {
        HGDIOBJ vf = SelectObject(dc, f);
        RECT r = {0, 0, ancho, 0};
        DrawTextW(dc, s.c_str(), -1, &r, DT_WORDBREAK | DT_NOPREFIX | DT_LEFT | DT_CALCRECT);
        SelectObject(dc, vf);
        return r;
    };
    RECT mi = {0, 0, 0, 0}, mt = {0, 0, 0, 0};
    if (!instruccion.empty()) mi = medir(instruccion, fuenteNegrita(), maxTexto);
    if (!texto.empty()) mt = medir(texto, fuenteUI(), maxTexto);
    int anchoBot = 0;
    const int bh = esc(30), gap = esc(8);
    std::vector<int> anchos;
    for (const auto& b : botones) {
        HGDIOBJ vf = SelectObject(dc, fuenteUI());
        RECT r = {0, 0, 0, 0};
        DrawTextW(dc, b.texto, -1, &r, DT_SINGLELINE | DT_CALCRECT);
        SelectObject(dc, vf);
        int bw = std::max(esc(92), (int)(r.right - r.left) + esc(32));
        anchos.push_back(bw);
        anchoBot += bw + (anchoBot ? gap : 0);
    }
    ReleaseDC(nullptr, dc);
    int anchoTexto = std::max(std::max((int)(mi.right - mi.left), (int)(mt.right - mt.left)), minTexto);
    int clienteW = std::max(margen * 2 + anchoIcono + sepIcono + anchoTexto, anchoBot + 2 * margen);
    int altoTexto = (int)(mi.bottom - mi.top) + (!instruccion.empty() && !texto.empty() ? esc(8) : 0) + (int)(mt.bottom - mt.top);
    int altoContenido = std::max(altoTexto, anchoIcono);
    d.altoCuerpo = margen + altoContenido + margen;
    int pieAlto = esc(58);
    int clienteH = d.altoCuerpo + pieAlto;
    int xTexto = margen + anchoIcono + sepIcono, yTexto = margen + (altoContenido - altoTexto) / 2;
    d.rIcono = {margen, margen, margen + anchoIcono, margen + anchoIcono};
    d.rInstr = {xTexto, yTexto, clienteW - margen, yTexto + (int)(mi.bottom - mi.top)};
    int yDetalle = yTexto + (int)(mi.bottom - mi.top) + (!instruccion.empty() ? esc(8) : 0);
    d.rTexto = {xTexto, yDetalle, clienteW - margen, yDetalle + (int)(mt.bottom - mt.top)};

    RECT r = {0, 0, clienteW, clienteH};
    DWORD estilo = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, ex = WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT;
    AdjustWindowRectExForDpi(&r, estilo, FALSE, ex, (UINT)dpi());
    int w = r.right - r.left, h = r.bottom - r.top;
    RECT pr = {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    if (padre) GetWindowRect(padre, &pr);
    int x = pr.left + ((pr.right - pr.left) - w) / 2, y = pr.top + ((pr.bottom - pr.top) - h) / 3;
    HWND dlg = CreateWindowExW(ex, kClaseCuadro, titulo.c_str(), estilo, x, y, w, h, padre, nullptr, instancia(), &d);
    if (!dlg) return d.cancelar;

    // ---- botones (alineados a la derecha en el pie)
    int bx = clienteW - margen - anchoBot, by = d.altoCuerpo + (pieAlto - bh) / 2;
    HWND dflt = nullptr;
    for (size_t i = 0; i < botones.size(); ++i) {
        bool esDef = botones[i].id == defecto;
        HWND b = CreateWindowExW(0, L"BUTTON", botones[i].texto, WS_CHILD | WS_VISIBLE | WS_TABSTOP | (esDef ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), bx,
                                 by, anchos[i], bh, dlg, (HMENU)(INT_PTR)botones[i].id, instancia(), nullptr);
        SendMessageW(b, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
        if (esDef) dflt = b;
        d.botones.push_back(b);
        bx += anchos[i] + gap;
    }
    if (!dflt && !d.botones.empty()) dflt = d.botones[0];
    temaRegistrar(dlg);
    if (padre) EnableWindow(padre, FALSE);
    ShowWindow(dlg, SW_SHOW);
    SetForegroundWindow(dlg);
    if (dflt) SetFocus(dflt);
    if (g_alMostrarModal) g_alMostrarModal(dlg);
    MSG m;
    while (!d.terminado && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (IsDialogMessageW(dlg, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    if (!d.terminado) PostQuitMessage((int)m.wParam);   // WM_QUIT: se reenvia al bucle principal
    if (padre) {
        EnableWindow(padre, TRUE);
        SetForegroundWindow(padre);
    }
    DestroyWindow(dlg);
    return d.resultado ? d.resultado : d.cancelar;
}

}  // namespace ui
