#include "buscar.h"
#include "tema_win.h"

namespace ui {

static const wchar_t* kClaseBuscar = L"AlglenBuscar";

void Buscador::registrarClase() {
    static bool hecho = false;
    if (hecho) return;
    hecho = true;
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = &Buscador::proc;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = kClaseBuscar;
    wc.hIcon = crearIcono(32);
    wc.hIconSm = crearIcono(16);
    RegisterClassExW(&wc);
}

void Buscador::iniciar(HWND dueno, Editor* editor, std::function<void(const std::wstring&)> estado) {
    dueno_ = dueno;
    editor_ = editor;
    estado_ = std::move(estado);
}

LRESULT CALLBACK Buscador::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Buscador* b;
    if (m == WM_NCCREATE) {
        b = static_cast<Buscador*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        b->h_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)b);
    } else {
        b = reinterpret_cast<Buscador*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return b ? b->msg(m, w, l) : DefWindowProcW(h, m, w, l);
}

void Buscador::crear() {
    if (h_) return;
    registrarClase();
    RECT r = {0, 0, esc(470), esc(186)};
    DWORD estilo = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRectEx(&r, estilo, FALSE, WS_EX_TOOLWINDOW);
    int ancho = r.right - r.left, alto = r.bottom - r.top;
    // arriba a la derecha de la ventana principal, para no tapar el editor
    RECT pr;
    GetWindowRect(dueno_, &pr);
    int x = std::max((int)pr.left, (int)pr.right - ancho - esc(30)), y = pr.top + esc(110);
    CreateWindowExW(WS_EX_TOOLWINDOW, kClaseBuscar, L"Buscar y reemplazar", estilo, x, y, ancho, alto, dueno_, nullptr,
                    instancia(), this);
    if (h_) temaRegistrar(h_);   // titulo oscuro y controles con el tema (la ventana aun no esta visible)
}

LRESULT Buscador::msg(UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE: {
            auto hijo = [&](const wchar_t* clase, const wchar_t* texto, DWORD estilo, int id, DWORD ex = 0) {
                HWND c = CreateWindowExW(ex, clase, texto, WS_CHILD | WS_VISIBLE | estilo, 0, 0, 10, 10, h_, (HMENU)(INT_PTR)id,
                                         instancia(), nullptr);
                SendMessageW(c, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
                return c;
            };
            hijo(L"STATIC", L"&Buscar:", SS_LEFT | SS_CENTERIMAGE, 3100);
            etBuscar_ = hijo(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, ID_BUS_TEXTO, WS_EX_CLIENTEDGE);
            hijo(L"STATIC", L"Reem&plazar por:", SS_LEFT | SS_CENTERIMAGE, 3101);
            etReemplazo_ = hijo(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, ID_BUS_REEMPLAZO, WS_EX_CLIENTEDGE);
            chMay_ = hijo(L"BUTTON", L"Coincidir &mayúsculas", WS_TABSTOP | BS_AUTOCHECKBOX, ID_BUS_MAYUSCULAS);
            chPal_ = hijo(L"BUTTON", L"Palabra comp&leta", WS_TABSTOP | BS_AUTOCHECKBOX, ID_BUS_PALABRA);
            hijo(L"BUTTON", L"&Anterior", WS_TABSTOP | BS_PUSHBUTTON, ID_BUS_ANTERIOR);
            hijo(L"BUTTON", L"&Siguiente", WS_TABSTOP | BS_DEFPUSHBUTTON, ID_BUS_SIGUIENTE);
            hijo(L"BUTTON", L"&Reemplazar", WS_TABSTOP | BS_PUSHBUTTON, ID_BUS_REEMPLAZAR);
            hijo(L"BUTTON", L"Reemplazar &todo", WS_TABSTOP | BS_PUSHBUTTON, ID_BUS_REEMPLAZAR_TODO);
            lbl_ = hijo(L"STATIC", L"", SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, ID_BUS_RESULTADO);
            distribuir();
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(w), cod = HIWORD(w);
            if (ajustando_) return 0;
            if (id == ID_BUS_TEXTO && cod == EN_CHANGE) {
                leer();
                if (termino_.empty()) ponerEtiqueta(L"");
                else {
                    bool vuelta = false;
                    editor_->buscar(termino_, op_, false, true, &vuelta);   // busca mientras se escribe
                    ponerEtiqueta(textoResultado(vuelta));
                }
            } else if ((id == ID_BUS_MAYUSCULAS || id == ID_BUS_PALABRA) && cod == BN_CLICKED) {
                leer();
                if (!termino_.empty()) buscarYMostrar(false, true);
            } else if (cod == BN_CLICKED) {
                switch (id) {
                    case ID_BUS_SIGUIENTE: leer(); buscarYMostrar(false, false); break;
                    case ID_BUS_ANTERIOR: leer(); buscarYMostrar(true, false); break;
                    case ID_BUS_REEMPLAZAR: leer(); reemplazarUna(); break;
                    case ID_BUS_REEMPLAZAR_TODO: leer(); reemplazarTodas(); break;
                }
            }
            return 0;
        }
        case WM_ERASEBKGND:
            if (temaFondoDialogo(h_, (HDC)w)) return 1;
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            LRESULT r;
            if (temaCtlColor(m, w, l, r)) return r;
            break;
        }
        case WM_CLOSE:
            ocultar();
            return 0;
        case WM_ACTIVATE:
            return DefWindowProcW(h_, m, w, l);
    }
    return DefWindowProcW(h_, m, w, l);
}

void Buscador::distribuir() {
    int m = esc(12), colEt = esc(112), alto = esc(24);
    RECT r;
    GetClientRect(h_, &r);
    int W = r.right;
    auto mover = [&](int id, int x, int y, int w, int h) { MoveWindow(GetDlgItem(h_, id), x, y, w, h, TRUE); };
    mover(3100, m, esc(12), colEt - m, alto);
    mover(ID_BUS_TEXTO, colEt, esc(12), W - colEt - m, alto);
    mover(3101, m, esc(44), colEt - m, alto);
    mover(ID_BUS_REEMPLAZO, colEt, esc(44), W - colEt - m, alto);
    mover(ID_BUS_MAYUSCULAS, colEt, esc(82), esc(170), esc(22));
    mover(ID_BUS_PALABRA, colEt + esc(178), esc(82), esc(150), esc(22));
    int by = esc(114), bh = esc(28), bw1 = esc(96), bw2 = esc(108), bw3 = esc(122), g = esc(6);
    mover(ID_BUS_ANTERIOR, m, by, bw1, bh);
    mover(ID_BUS_SIGUIENTE, m + bw1 + g, by, bw1, bh);
    mover(ID_BUS_REEMPLAZAR, m + 2 * (bw1 + g), by, bw2, bh);
    mover(ID_BUS_REEMPLAZAR_TODO, m + 2 * (bw1 + g) + bw2 + g, by, bw3, bh);
    mover(ID_BUS_RESULTADO, m, esc(152), W - 2 * m, esc(22));
}

// ---------------------------------------------------------------- estado y acciones

void Buscador::leer() {
    auto texto = [](HWND c) {
        int n = GetWindowTextLengthW(c);
        std::wstring t((size_t)n + 1, L'\0');
        GetWindowTextW(c, &t[0], n + 1);
        t.resize((size_t)n);
        return t;
    };
    if (!h_) return;
    termino_ = texto(etBuscar_);
    reemplazo_ = texto(etReemplazo_);
    op_.mayusculas = SendMessageW(chMay_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    op_.palabra = SendMessageW(chPal_, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void Buscador::ponerEtiqueta(const std::wstring& t) {
    if (lbl_) SetWindowTextW(lbl_, t.c_str());
}

std::wstring Buscador::etiqueta() const {
    if (!lbl_) return L"";
    int n = GetWindowTextLengthW(lbl_);
    std::wstring t((size_t)n + 1, L'\0');
    GetWindowTextW(lbl_, &t[0], n + 1);
    t.resize((size_t)n);
    return t;
}

std::wstring Buscador::termino() const {
    if (!etBuscar_) return L"";
    int n = GetWindowTextLengthW(etBuscar_);
    std::wstring t((size_t)n + 1, L'\0');
    GetWindowTextW(etBuscar_, &t[0], n + 1);
    t.resize((size_t)n);
    return t;
}

// "Sin resultados", "3 coincidencias" o "2 de 3 coincidencias" (si la seleccion es una de ellas).
std::wstring Buscador::textoResultado(bool dioVuelta) {
    if (termino_.empty()) return L"";
    int actual = 0;
    int n = editor_->contarCoincidencias(termino_, op_, &actual);
    if (n == 0) return L"Sin resultados";
    std::wstring t;
    if (actual > 0) t = std::to_wstring(actual) + L" de " + std::to_wstring(n) + (n == 1 ? L" coincidencia" : L" coincidencias");
    else t = std::to_wstring(n) + (n == 1 ? L" coincidencia" : L" coincidencias");
    if (dioVuelta) t += L" (dio la vuelta al texto)";
    return t;
}

void Buscador::refrescar() {
    if (!visible()) return;
    leer();
    ponerEtiqueta(textoResultado(false));
}

void Buscador::buscarYMostrar(bool atras, bool incluirSeleccion) {
    if (termino_.empty()) {
        ponerEtiqueta(L"Escribe el texto que quieres buscar");
        return;
    }
    bool vuelta = false;
    bool ok = editor_->buscar(termino_, op_, atras, incluirSeleccion, &vuelta);
    std::wstring t = ok ? textoResultado(vuelta) : L"Sin resultados";
    ponerEtiqueta(t);
    if (estado_) estado_(ok ? t : L"Sin resultados para «" + termino_ + L"»");
}

void Buscador::reemplazarUna() {
    if (termino_.empty()) {
        ponerEtiqueta(L"Escribe el texto que quieres buscar");
        return;
    }
    bool hecho = editor_->reemplazarActual(termino_, reemplazo_, op_);
    bool vuelta = false;
    bool hay = editor_->buscar(termino_, op_, false, false, &vuelta);   // pasa a la siguiente
    std::wstring t = hay ? textoResultado(vuelta) : L"Sin más resultados";
    if (hecho) t = L"Reemplazada. " + t;
    ponerEtiqueta(t);
    if (estado_) estado_(t);
}

void Buscador::reemplazarTodas() {
    if (termino_.empty()) {
        ponerEtiqueta(L"Escribe el texto que quieres buscar");
        return;
    }
    int n = editor_->reemplazarTodo(termino_, reemplazo_, op_);
    std::wstring t = n == 0 ? L"Sin resultados" : L"Se reemplazaron " + std::to_wstring(n) + (n == 1 ? L" coincidencia" : L" coincidencias");
    ponerEtiqueta(t);
    if (estado_) estado_(n == 0 ? L"Sin resultados para «" + termino_ + L"»" : t + L" (Ctrl+Z lo deshace todo)");
}

void Buscador::ocultar() {
    if (!h_) return;
    ShowWindow(h_, SW_HIDE);
    if (editor_ && editor_->edicion()) SetFocus(editor_->edicion());
}

// ---------------------------------------------------------------- comandos publicos

void Buscador::mostrar(bool conReemplazo) {
    crear();
    if (!h_) return;
    std::wstring sel = editor_->seleccion();
    if (!sel.empty() && sel.size() <= 200 && sel.find(L'\r') == std::wstring::npos && sel.find(L'\n') == std::wstring::npos) {
        ajustando_ = true;
        SetWindowTextW(etBuscar_, sel.c_str());
        ajustando_ = false;
    }
    if (!IsWindowVisible(h_)) ShowWindow(h_, SW_SHOW);
    SetForegroundWindow(h_);
    HWND foco = conReemplazo ? etReemplazo_ : etBuscar_;
    SetFocus(foco);
    SendMessageW(foco, EM_SETSEL, 0, -1);
    leer();
    ponerEtiqueta(textoResultado(false));
}

void Buscador::siguiente(bool atras) {
    leer();
    if (termino_.empty()) {
        mostrar(false);
        return;
    }
    buscarYMostrar(atras, false);
}

void Buscador::establecer(const std::wstring& b, const std::wstring& r, bool mayusculas, bool palabra) {
    crear();
    if (!h_) return;
    ajustando_ = true;
    SetWindowTextW(etBuscar_, b.c_str());
    SetWindowTextW(etReemplazo_, r.c_str());
    SendMessageW(chMay_, BM_SETCHECK, mayusculas ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(chPal_, BM_SETCHECK, palabra ? BST_CHECKED : BST_UNCHECKED, 0);
    ajustando_ = false;
    if (!IsWindowVisible(h_)) ShowWindow(h_, SW_SHOWNOACTIVATE);
    leer();
    ponerEtiqueta(textoResultado(false));
}

void Buscador::pulsar(int idControl) {
    if (h_) SendMessageW(h_, WM_COMMAND, MAKEWPARAM(idControl, BN_CLICKED), (LPARAM)GetDlgItem(h_, idControl));
}

// Teclado del dialogo: se llama desde los bucles de mensajes antes de despachar.
bool Buscador::procesarTecla(MSG* m) {
    if (!h_ || !IsWindowVisible(h_)) return false;
    if (m->hwnd != h_ && !IsChild(h_, m->hwnd)) return false;
    if (m->message == WM_KEYDOWN) {
        bool mayus = (GetKeyState(VK_SHIFT) & 0x8000) != 0, ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        switch (m->wParam) {
            case VK_ESCAPE: ocultar(); return true;
            case VK_RETURN: {
                // Enter en un boton lo pulsa; en el campo Buscar = siguiente (Mayus = anterior); en Reemplazar = reemplazar
                int id = GetDlgCtrlID(GetFocus());
                if (id == ID_BUS_ANTERIOR || id == ID_BUS_SIGUIENTE || id == ID_BUS_REEMPLAZAR || id == ID_BUS_REEMPLAZAR_TODO) pulsar(id);
                else if (id == ID_BUS_REEMPLAZO) pulsar(ID_BUS_REEMPLAZAR);
                else pulsar(mayus ? ID_BUS_ANTERIOR : ID_BUS_SIGUIENTE);
                return true;
            }
            case VK_F3: leer(); buscarYMostrar(mayus, false); return true;
            case 'F':
                if (ctrl) { mostrar(false); return true; }
                break;
            case 'H':
                if (ctrl) { mostrar(true); return true; }
                break;
        }
    }
    return IsDialogMessageW(h_, m) != 0;
}

}  // namespace ui
