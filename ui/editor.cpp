#include "editor.h"
#include "tema_win.h"

#include <commctrl.h>
#include <shellapi.h>
#include <windowsx.h>

#include <ole2.h>
#include <richole.h>
#include <tom.h>

#include <cwctype>

#include "resaltado.h"

namespace ui {

static const wchar_t* kClaseEditor = L"AlglenEditor";
static const wchar_t* kClaseGutter = L"AlglenGutter";
static const int kPtEditor = 11;
static const UINT_PTR kTimerRepintar = 1;

// IID_ITextDocument definido aqui para no depender de -luuid.
static const GUID kIidTextDocument = {0x8CC497C0, 0xA1DF, 0x11CE, {0x80, 0x98, 0x00, 0xAA, 0x00, 0x47, 0xBE, 0x5D}};

void Editor::registrarClases() {
    static bool hecho = false;
    if (hecho) return;
    hecho = true;
    LoadLibraryW(L"Msftedit.dll");
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = &Editor::procContenedor;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = kClaseEditor;
    RegisterClassExW(&wc);
    wc.lpfnWndProc = &Editor::procGutter;
    wc.lpszClassName = kClaseGutter;
    RegisterClassExW(&wc);
}

HWND Editor::crear(HWND padre, int id) {
    registrarClases();
    cont_ = CreateWindowExW(WS_EX_CLIENTEDGE, kClaseEditor, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 100, 100,
                            padre, (HMENU)(INT_PTR)id, instancia(), this);
    return cont_;
}

LRESULT CALLBACK Editor::procContenedor(HWND h, UINT m, WPARAM w, LPARAM l) {
    Editor* e;
    if (m == WM_NCCREATE) {
        e = static_cast<Editor*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        e->cont_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)e);
    } else {
        e = reinterpret_cast<Editor*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return e ? e->msgContenedor(m, w, l) : DefWindowProcW(h, m, w, l);
}

LRESULT CALLBACK Editor::procGutter(HWND h, UINT m, WPARAM w, LPARAM l) {
    Editor* e = reinterpret_cast<Editor*>(GetWindowLongPtrW(GetParent(h), GWLP_USERDATA));
    if (e && m == WM_PAINT) {
        e->pintarGutter(h);
        return 0;
    }
    if (m == WM_ERASEBKGND) return 1;
    if (e && m == WM_LBUTTONDOWN) {
        POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        POINTL pt = {2, p.y};  // RichEdit exige un puntero a POINTL, no coordenadas empaquetadas
        LRESULT idx = SendMessageW(e->ed_, EM_CHARFROMPOS, 0, reinterpret_cast<LPARAM>(&pt));
        int linea = (int)SendMessageW(e->ed_, EM_EXLINEFROMCHAR, 0, idx);
        e->irALinea(linea + 1);
        SetFocus(e->ed_);
        return 0;
    }
    if (e && m == WM_MOUSEWHEEL) return SendMessageW(e->ed_, m, w, l);
    return DefWindowProcW(h, m, w, l);
}

LRESULT Editor::msgContenedor(UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE: {
            gutter_ = CreateWindowExW(0, kClaseGutter, L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, cont_, nullptr,
                                      instancia(), nullptr);
            ed_ = CreateWindowExW(0, L"RICHEDIT50W", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE |
                                  ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN | ES_NOHIDESEL,
                                  0, 0, 10, 10, cont_, (HMENU)(INT_PTR)1, instancia(), nullptr);
            if (!ed_) return -1;
            DragAcceptFiles(ed_, TRUE);   // el RichEdit avisa con EN_DROPFILES
            SendMessageW(ed_, EM_SETTARGETDEVICE, 0, 1);   // sin ajuste de linea
            SendMessageW(ed_, EM_SETUNDOLIMIT, 200, 0);
            SendMessageW(ed_, EM_EXLIMITTEXT, 0, 4 * 1024 * 1024);
            SetWindowSubclass(ed_, &Editor::subEdicion, 1, (DWORD_PTR)this);
            aplicarFuente();
            aplicarTema();
            // el aviso de cambios se activa al final: el formato inicial no cuenta como una edicion del usuario
            SendMessageW(ed_, EM_SETEVENTMASK, 0, ENM_CHANGE | ENM_SELCHANGE | ENM_SCROLL | ENM_DROPFILES);
            return 0;
        }
        case WM_SIZE: distribuir(); return 0;
        case WM_NCPAINT:
            if (tema().oscuro) {   // borde del panel con los colores del tema (sin 3D claro)
                temaBordeNC(cont_, tema().ventana, tema().borde);
                return 0;
            }
            break;
        case WM_SETFOCUS: SetFocus(ed_); return 0;
        case WM_TIMER:
            if (w == kTimerRepintar) {
                KillTimer(cont_, kTimerRepintar);
                repintar();
            }
            return 0;
        case WM_COMMAND:
            if ((HWND)l == ed_) {
                switch (HIWORD(w)) {
                    case EN_CHANGE:
                        if (!repintando_) alCambiar();
                        break;
                    case EN_VSCROLL:
                    case EN_HSCROLL:
                        InvalidateRect(gutter_, nullptr, FALSE);
                        break;
                }
            }
            return 0;
        case WM_NOTIFY: {
            NMHDR* n = reinterpret_cast<NMHDR*>(l);
            if (n->hwndFrom == ed_ && n->code == EN_DROPFILES) {
                // Se sueltan archivos sobre el editor: cada uno se abre en su pestana (la ventana los recibe en orden).
                ENDROPFILES* d = reinterpret_cast<ENDROPFILES*>(l);
                wchar_t ruta[MAX_PATH * 4];
                UINT cuantos = DragQueryFileW((HDROP)d->hDrop, 0xFFFFFFFF, nullptr, 0);
                for (UINT k = 0; k < cuantos; ++k)
                    if (DragQueryFileW((HDROP)d->hDrop, k, ruta, (UINT)(sizeof ruta / sizeof ruta[0])) > 0)
                        PostMessageW(GetParent(cont_), WM_APP_ABRIR, 0, (LPARAM) new std::wstring(ruta));
                return 1;   // ya lo gestionamos: que el control no inserte nada
            }
            if (n->hwndFrom == ed_ && n->code == EN_SELCHANGE && !repintando_) {
                InvalidateRect(gutter_, nullptr, FALSE);
                PostMessageW(GetParent(cont_), WM_APP_POS, (WPARAM)cont_, 0);
            }
            return 0;
        }
        case WM_DESTROY:
            cerrarPopup();
            KillTimer(cont_, kTimerRepintar);
            return 0;
    }
    return DefWindowProcW(cont_, m, w, l);
}

// ---------------------------------------------------------------- disposicion y fuentes

int Editor::anchoGutterNecesario() const {
    int lineas = (int)SendMessageW(ed_, EM_GETLINECOUNT, 0, 0);
    int digitos = 3;
    for (int n = lineas; n >= 1000; n /= 10) ++digitos;
    HDC dc = GetDC(gutter_);
    HGDIOBJ vieja = SelectObject(dc, fuenteMono(10));
    SIZE sz = {0, 0};
    GetTextExtentPoint32W(dc, L"0", 1, &sz);
    SelectObject(dc, vieja);
    ReleaseDC(gutter_, dc);
    return sz.cx * digitos + esc(30);
}

void Editor::distribuir() {
    if (!ed_) return;
    RECT r;
    GetClientRect(cont_, &r);
    anchoGutter_ = anchoGutterNecesario();
    MoveWindow(gutter_, 0, 0, anchoGutter_, r.bottom, TRUE);
    MoveWindow(ed_, anchoGutter_, 0, std::max(0, (int)r.right - anchoGutter_), r.bottom, TRUE);
}

void Editor::aplicarFuente() {
    if (!ed_) return;
    CHARFORMAT2W cf = {};
    cf.cbSize = sizeof cf;
    cf.dwMask = CFM_FACE | CFM_SIZE | CFM_CHARSET;
    cf.yHeight = kPtEditor * 20;
    cf.bCharSet = DEFAULT_CHARSET;
    wcscpy(cf.szFaceName, L"Consolas");
    SendMessageW(ed_, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
    SendMessageW(ed_, EM_SETCHARFORMAT, SCF_DEFAULT, (LPARAM)&cf);
    // tabulador visual de 4 espacios
    PARAFORMAT2 pf = {};
    pf.cbSize = sizeof pf;
    SendMessageW(ed_, EM_SETSEL, 0, 0);
    distribuir();
    InvalidateRect(gutter_, nullptr, TRUE);
}

void Editor::aplicarTema() {
    if (!ed_) return;
    const Tema& t = tema();
    SendMessageW(ed_, EM_SETBKGNDCOLOR, 0, t.fondo);
    temaVisual(ed_);   // barras de desplazamiento oscuras (DarkMode_Explorer) o las del sistema
    repintar();
    InvalidateRect(gutter_, nullptr, TRUE);
}

// ---------------------------------------------------------------- texto

std::wstring Editor::textoAncho() const {
    GETTEXTLENGTHEX gl = {GTL_DEFAULT, 1200};
    LRESULT n = SendMessageW(ed_, EM_GETTEXTLENGTHEX, (WPARAM)&gl, 0);
    if (n <= 0) return std::wstring();
    std::wstring t((size_t)n + 1, L'\0');
    GETTEXTEX gt = {};
    gt.cb = (DWORD)((n + 1) * sizeof(wchar_t));
    gt.flags = GT_DEFAULT;
    gt.codepage = 1200;
    LRESULT got = SendMessageW(ed_, EM_GETTEXTEX, (WPARAM)&gt, (LPARAM)&t[0]);
    t.resize((size_t)got);
    return t;
}

std::string Editor::texto() const { return aUtf8(saltosAMotor(textoAncho())); }

void Editor::ponerTexto(const std::string& utf8, bool colorear) {
    std::wstring t = saltosARichEdit(aAncha(utf8));
    if (!t.empty() && t[0] == 0xFEFF) t.erase(0, 1);   // BOM
    cargando_ = true;
    repintando_ = true;
    SETTEXTEX st = {ST_DEFAULT, 1200};
    SendMessageW(ed_, EM_SETTEXTEX, (WPARAM)&st, (LPARAM)t.c_str());
    SendMessageW(ed_, EM_SETSEL, 0, 0);
    repintando_ = false;
    cargando_ = false;
    sucio_ = false;
    errores_.clear();
    lineaEjec_ = 0;
    colorPendiente_ = !colorear;
    if (colorear) repintar();
    distribuir();
    SendMessageW(ed_, EM_SCROLLCARET, 0, 0);
    PostMessageW(GetParent(cont_), WM_APP_POS, (WPARAM)cont_, 0);
}

void Editor::alCambiar() {
    if (!cargando_) sucio_ = true;
    PostMessageW(GetParent(cont_), WM_APP_CAMBIO, (WPARAM)cont_, 0);
    SetTimer(cont_, kTimerRepintar, 120, nullptr);
    int lineas = (int)SendMessageW(ed_, EM_GETLINECOUNT, 0, 0);
    if (lineas != lineasPrevias_) {
        lineasPrevias_ = lineas;
        if (anchoGutterNecesario() != anchoGutter_) distribuir();
    }
    InvalidateRect(gutter_, nullptr, FALSE);
}

void Editor::posicion(int& linea, int& columna) const {
    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    int l = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, sel.cpMax);
    int ini = (int)SendMessageW(ed_, EM_LINEINDEX, l, 0);
    linea = l + 1;
    columna = sel.cpMax - ini + 1;
}

void Editor::irALinea(int linea) {
    int total = (int)SendMessageW(ed_, EM_GETLINECOUNT, 0, 0);
    if (linea < 1) linea = 1;
    if (linea > total) linea = total;
    int ini = (int)SendMessageW(ed_, EM_LINEINDEX, linea - 1, 0);
    int len = (int)SendMessageW(ed_, EM_LINELENGTH, ini, 0);
    CHARRANGE r = {ini, ini + len};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
    SendMessageW(ed_, EM_SCROLLCARET, 0, 0);
}

void Editor::ponerCursor(int linea, int columna) {
    int total = (int)SendMessageW(ed_, EM_GETLINECOUNT, 0, 0);
    linea = std::max(1, std::min(linea, total));
    int ini = (int)SendMessageW(ed_, EM_LINEINDEX, linea - 1, 0);
    int len = (int)SendMessageW(ed_, EM_LINELENGTH, ini, 0);
    int pos = ini + std::max(0, std::min(columna - 1, len));
    CHARRANGE r = {pos, pos};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
}

int Editor::primeraLineaVisible() const { return (int)SendMessageW(ed_, EM_GETFIRSTVISIBLELINE, 0, 0); }

void Editor::ponerPrimeraLinea(int indice) {
    int total = (int)SendMessageW(ed_, EM_GETLINECOUNT, 0, 0);
    indice = std::max(0, std::min(indice, total - 1));
    SendMessageW(ed_, EM_LINESCROLL, 0, indice - primeraLineaVisible());
    InvalidateRect(gutter_, nullptr, FALSE);
}

void Editor::insertarTexto(const std::wstring& t) {
    SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)saltosARichEdit(t).c_str());
    SetFocus(ed_);
}

// ---------------------------------------------------------------- formato / resaltado

void Editor::suspenderUndo(bool suspender) {
    IRichEditOle* ole = nullptr;
    if (SendMessageW(ed_, EM_GETOLEINTERFACE, 0, (LPARAM)&ole) && ole) {
        ITextDocument* doc = nullptr;
        if (SUCCEEDED(ole->QueryInterface(kIidTextDocument, (void**)&doc)) && doc) {
            long r = 0;
            doc->Undo(suspender ? tomSuspend : tomResume, &r);
            doc->Release();
        }
        ole->Release();
    }
}

void Editor::formato(int ini, int fin, DWORD mascara, DWORD efectos, COLORREF color, COLORREF fondo, bool ondulado) {
    CHARRANGE r = {ini, fin};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
    CHARFORMAT2W cf = {};
    cf.cbSize = sizeof cf;
    cf.dwMask = mascara;
    cf.dwEffects = efectos;
    cf.crTextColor = color;
    cf.crBackColor = fondo;
    if (ondulado) {
        cf.dwMask |= CFM_UNDERLINE | CFM_UNDERLINETYPE;
        cf.dwEffects |= CFE_UNDERLINE;
        cf.bUnderlineType = CFU_UNDERLINEWAVE;
        cf.bUnderlineColor = 0x06;   // rojo (la tabla de colores de RichEdit empieza en 1 = negro)
    }
    SendMessageW(ed_, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
}

void Editor::repintar() {
    if (!ed_ || repintando_) return;
    repintando_ = true;
    colorPendiente_ = false;
    const Tema& t = tema();
    std::wstring texto = textoAncho();

    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    int prim = (int)SendMessageW(ed_, EM_GETFIRSTVISIBLELINE, 0, 0);
    POINT desplazamiento = {0, 0};   // formatear mueve la seleccion y el RichEdit se desplaza tambien en horizontal
    SendMessageW(ed_, EM_GETSCROLLPOS, 0, (LPARAM)&desplazamiento);
    LRESULT mascara = SendMessageW(ed_, EM_GETEVENTMASK, 0, 0);
    SendMessageW(ed_, EM_SETEVENTMASK, 0, 0);
    SendMessageW(ed_, WM_SETREDRAW, FALSE, 0);
    SendMessageW(ed_, EM_HIDESELECTION, TRUE, 0);
    suspenderUndo(true);

    int n = (int)texto.size();
    // 1) todo a formato base
    formato(0, n, CFM_COLOR | CFM_BOLD | CFM_ITALIC | CFM_BACKCOLOR | CFM_UNDERLINE | CFM_UNDERLINETYPE,
            CFE_AUTOBACKCOLOR, t.texto);
    std::vector<std::pair<int, int>> lineas;
    rangosDeLineas(texto, lineas);
    // 2) linea en ejecucion
    if (lineaEjec_ >= 1 && lineaEjec_ <= (int)lineas.size()) {
        auto rg = lineas[lineaEjec_ - 1];
        int fin = std::min(n, rg.second + 1);   // incluye el salto para pintar toda la fila
        if (fin > rg.first) formato(rg.first, fin, CFM_BACKCOLOR, 0, 0, t.lineaEjec);
    }
    // 3) colores de sintaxis
    // Los textos muy grandes (> ~48.000 caracteres) no se colorean por sintaxis: cada tramo cuesta ~1 ms en el RichEdit y el
    // coloreado completo de un archivo de 1 MB tardaba mas de un minuto.
    std::vector<Tramo> tramos;
    if (n <= 48000) tokenizar(texto, tramos);
    for (const Tramo& tr : tramos) {
        COLORREF c = t.texto;
        DWORD efectos = 0;
        switch (tr.tipo) {
            case Tramo::Verbo: c = t.verbo; efectos = CFE_BOLD; break;
            case Tramo::Clave: c = t.clave; break;
            case Tramo::Literal: c = t.literal; efectos = CFE_BOLD; break;
            case Tramo::Cadena: c = t.cadena; break;
            case Tramo::Numero: c = t.numero; break;
            case Tramo::Comentario: c = t.comentario; efectos = CFE_ITALIC; break;
        }
        formato(tr.ini, tr.fin, CFM_COLOR | CFM_BOLD | CFM_ITALIC, efectos, c);
    }
    // 4) subrayado ondulado en lineas con error
    for (const auto& e : errores_) {
        int ln = e.first;
        if (ln < 1 || ln > (int)lineas.size()) continue;
        int ini = lineas[ln - 1].first, fin = lineas[ln - 1].second;
        while (ini < fin && (texto[ini] == L' ' || texto[ini] == L'\t')) ++ini;
        if (fin > ini) formato(ini, fin, 0, 0, 0, 0, true);
    }

    suspenderUndo(false);
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&sel);
    SendMessageW(ed_, EM_SETSCROLLPOS, 0, (LPARAM)&desplazamiento);
    int ahora = (int)SendMessageW(ed_, EM_GETFIRSTVISIBLELINE, 0, 0);
    if (ahora != prim) SendMessageW(ed_, EM_LINESCROLL, 0, prim - ahora);
    SendMessageW(ed_, EM_HIDESELECTION, FALSE, 0);
    SendMessageW(ed_, WM_SETREDRAW, TRUE, 0);
    SendMessageW(ed_, EM_SETEVENTMASK, 0, mascara);
    RedrawWindow(ed_, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
    repintando_ = false;
    InvalidateRect(gutter_, nullptr, FALSE);
}

void Editor::marcarErrores(const std::vector<alglen::Diagnostico>& d) {
    std::map<int, std::wstring> nuevos;
    for (const auto& x : d) {
        if (x.linea <= 0 || !x.esError || nuevos.count(x.linea)) continue;
        std::wstring m = aAncha(x.mensaje);
        if (!x.sugerencia.empty()) m += L"  (¿quisiste decir: «" + aAncha(x.sugerencia) + L"»?)";
        nuevos[x.linea] = m;
    }
    if (nuevos == errores_) return;
    errores_ = nuevos;
    repintar();
}

std::wstring Editor::mensajeDeLinea(int linea) const {
    auto it = errores_.find(linea);
    return it == errores_.end() ? std::wstring() : it->second;
}

void Editor::mostrarLinea(int linea) {
    int primera = (int)SendMessageW(ed_, EM_GETFIRSTVISIBLELINE, 0, 0);
    RECT r;
    GetClientRect(ed_, &r);
    int ini0 = (int)SendMessageW(ed_, EM_LINEINDEX, 0, 0);
    int ini1 = (int)SendMessageW(ed_, EM_LINEINDEX, 1, 0);
    POINTL p0 = {0, 0}, p1 = {0, 0};
    SendMessageW(ed_, EM_POSFROMCHAR, (WPARAM)&p0, ini0);
    SendMessageW(ed_, EM_POSFROMCHAR, (WPARAM)&p1, ini1 < 0 ? ini0 : ini1);
    int alto = p1.y - p0.y;
    if (alto <= 0) alto = esc(18);
    int visibles = std::max(1, (int)(r.bottom / alto) - 1);
    int idx = linea - 1;
    if (idx < primera) SendMessageW(ed_, EM_LINESCROLL, 0, idx - primera - visibles / 3);
    else if (idx >= primera + visibles) SendMessageW(ed_, EM_LINESCROLL, 0, idx - primera - visibles * 2 / 3);
}

void Editor::marcarLineaActual(int linea) {
    if (linea == lineaEjec_) return;   // nada que cambiar: evita recolorear todo el texto sin necesidad
    lineaEjec_ = linea;
    repintar();
    if (linea > 0) mostrarLinea(linea);
    InvalidateRect(gutter_, nullptr, FALSE);
}

// ---------------------------------------------------------------- buscar y reemplazar

std::wstring Editor::seleccion() const {
    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    if (sel.cpMax <= sel.cpMin) return std::wstring();
    std::wstring t = textoAncho();
    if ((size_t)sel.cpMin >= t.size()) return std::wstring();
    return t.substr((size_t)sel.cpMin, (size_t)(sel.cpMax - sel.cpMin));
}

int Editor::contarCoincidencias(const std::wstring& q, const OpcionesBusqueda& op, int* actual) const {
    if (actual) *actual = 0;
    if (q.empty()) return 0;
    auto todas = todasLasCoincidencias(textoAncho(), q, op);
    if (actual) {
        CHARRANGE sel;
        SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
        for (size_t i = 0; i < todas.size(); ++i)
            if (todas[i].first == sel.cpMin && todas[i].second == sel.cpMax) *actual = (int)i + 1;
    }
    return (int)todas.size();
}

bool Editor::buscar(const std::wstring& q, const OpcionesBusqueda& op, bool atras, bool incluirSeleccion, bool* dioVuelta) {
    if (dioVuelta) *dioVuelta = false;
    if (q.empty()) return false;
    std::wstring t = textoAncho();
    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    int ini;
    if (!atras) {
        ini = buscarDesde(t, q, op, incluirSeleccion ? (int)sel.cpMin : (int)sel.cpMax);
        if (ini < 0) {
            ini = buscarDesde(t, q, op, 0);
            if (ini >= 0 && dioVuelta) *dioVuelta = true;
        }
    } else {
        ini = buscarAntes(t, q, op, (int)sel.cpMin);
        if (ini < 0) {
            ini = buscarAntes(t, q, op, (int)t.size());
            if (ini >= 0 && dioVuelta) *dioVuelta = true;
        }
    }
    if (ini < 0) return false;
    CHARRANGE r = {ini, ini + (LONG)q.size()};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
    mostrarLinea((int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, ini) + 1);
    SendMessageW(ed_, EM_SCROLLCARET, 0, 0);
    InvalidateRect(gutter_, nullptr, FALSE);
    return true;
}

bool Editor::reemplazarActual(const std::wstring& q, const std::wstring& r, const OpcionesBusqueda& op) {
    if (q.empty()) return false;
    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    if ((size_t)(sel.cpMax - sel.cpMin) != q.size() || !coincideEn(textoAncho(), (size_t)sel.cpMin, q, op)) return false;
    SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)saltosARichEdit(r).c_str());
    return true;
}

int Editor::reemplazarTodo(const std::wstring& q, const std::wstring& r, const OpcionesBusqueda& op) {
    std::wstring t = textoAncho();
    auto todas = todasLasCoincidencias(t, q, op);
    if (todas.empty()) return 0;
    std::wstring rep = saltosARichEdit(r);
    // Se sustituye de una vez el tramo que va de la primera a la ultima coincidencia: una sola
    // operacion en el historial, asi un Ctrl+Z lo deshace todo.
    int a = todas.front().first, b = todas.back().second;
    std::wstring nuevo;
    int pos = a;
    for (const auto& p : todas) {
        nuevo.append(t, (size_t)pos, (size_t)(p.first - pos));
        nuevo += rep;
        pos = p.second;
    }
    int prim = (int)SendMessageW(ed_, EM_GETFIRSTVISIBLELINE, 0, 0);
    CHARRANGE rg = {a, b};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&rg);
    SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)nuevo.c_str());
    CHARRANGE fin = {a, a + (LONG)rep.size()};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&fin);
    int ahora = (int)SendMessageW(ed_, EM_GETFIRSTVISIBLELINE, 0, 0);
    if (ahora != prim) SendMessageW(ed_, EM_LINESCROLL, 0, prim - ahora);
    InvalidateRect(gutter_, nullptr, FALSE);
    return (int)todas.size();
}

// ---------------------------------------------------------------- gutter

void Editor::pintarGutter(HWND g) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(g, &ps);
    RECT r;
    GetClientRect(g, &r);
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, r.right, r.bottom);
    HGDIOBJ vb = SelectObject(mem, bmp);
    const Tema& t = tema();
    HBRUSH fondo = CreateSolidBrush(t.gutterFondo);
    FillRect(mem, &r, fondo);
    DeleteObject(fondo);
    HPEN borde = CreatePen(PS_SOLID, 1, t.oscuro ? t.borde : RGB(215, 215, 215));
    HGDIOBJ vp = SelectObject(mem, borde);
    MoveToEx(mem, r.right - 1, 0, nullptr);
    LineTo(mem, r.right - 1, r.bottom);
    SelectObject(mem, vp);
    DeleteObject(borde);

    HGDIOBJ vf = SelectObject(mem, fuenteMono(10));
    SetBkMode(mem, TRANSPARENT);
    int total = (int)SendMessageW(ed_, EM_GETLINECOUNT, 0, 0);
    int primera = (int)SendMessageW(ed_, EM_GETFIRSTVISIBLELINE, 0, 0);
    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    int lineaCursor = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, sel.cpMax);
    int altoPrev = esc(18);
    for (int ln = primera; ln < total; ++ln) {
        int ini = (int)SendMessageW(ed_, EM_LINEINDEX, ln, 0);
        POINTL p = {0, 0};
        SendMessageW(ed_, EM_POSFROMCHAR, (WPARAM)&p, ini);
        if (p.y >= r.bottom) break;
        int alto = altoPrev;
        if (ln + 1 < total) {
            POINTL q = {0, 0};
            SendMessageW(ed_, EM_POSFROMCHAR, (WPARAM)&q, (LPARAM)SendMessageW(ed_, EM_LINEINDEX, ln + 1, 0));
            if (q.y > p.y) alto = q.y - p.y;
        }
        altoPrev = alto;
        RECT rl = {esc(18), p.y, r.right - esc(8), p.y + alto};
        wchar_t num[16];
        swprintf(num, 16, L"%d", ln + 1);
        bool actual = ln == lineaCursor;
        SetTextColor(mem, actual ? t.texto : t.gutterTexto);
        DrawTextW(mem, num, -1, &rl, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_NOPREFIX);
        int cy = p.y + alto / 2;
        if (errores_.count(ln + 1)) {
            HBRUSH b = CreateSolidBrush(t.error);
            HGDIOBJ vb2 = SelectObject(mem, b);
            HGDIOBJ vp2 = SelectObject(mem, GetStockObject(NULL_PEN));
            int d = esc(9);
            Ellipse(mem, esc(4), cy - d / 2, esc(4) + d, cy + d / 2 + 1);
            SelectObject(mem, vp2);
            SelectObject(mem, vb2);
            DeleteObject(b);
        }
        if (ln + 1 == lineaEjec_) {
            HBRUSH b = CreateSolidBrush(t.oscuro ? RGB(255, 190, 40) : RGB(230, 120, 0));
            HGDIOBJ vb2 = SelectObject(mem, b);
            HGDIOBJ vp2 = SelectObject(mem, GetStockObject(NULL_PEN));
            int a = esc(5);
            POINT tri[3] = {{esc(8) - a / 2 + esc(5), cy}, {esc(8) - a / 2 - esc(1), cy - a - 1}, {esc(8) - a / 2 - esc(1), cy + a + 1}};
            Polygon(mem, tri, 3);
            SelectObject(mem, vp2);
            SelectObject(mem, vb2);
            DeleteObject(b);
        }
    }
    SelectObject(mem, vf);
    BitBlt(dc, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, vb);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(g, &ps);
}

// ---------------------------------------------------------------- comandos de edicion

void Editor::deshacer() { SendMessageW(ed_, EM_UNDO, 0, 0); }
void Editor::rehacer() { SendMessageW(ed_, EM_REDO, 0, 0); }
void Editor::cortar() { SendMessageW(ed_, WM_CUT, 0, 0); }
void Editor::copiar() { SendMessageW(ed_, WM_COPY, 0, 0); }
void Editor::pegar() { SendMessageW(ed_, EM_PASTESPECIAL, CF_UNICODETEXT, 0); }
void Editor::seleccionarTodo() { SendMessageW(ed_, EM_SETSEL, 0, -1); }

// ---------------------------------------------------------------- teclado del editor

void Editor::sangriaAutomatica() {
    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    std::wstring t = textoAncho();
    int linea = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, sel.cpMin);
    int ini = (int)SendMessageW(ed_, EM_LINEINDEX, linea, 0);
    std::wstring antes = t.substr((size_t)ini, (size_t)std::max(0, (int)(sel.cpMin - ini)));
    size_t k = 0;
    while (k < antes.size() && (antes[k] == L' ' || antes[k] == L'\t')) ++k;
    std::wstring sangria = antes.substr(0, k);
    // si la linea abre un bloque (termina en ':' o 'entonces'), una sangria mas
    size_t fin = antes.size();
    while (fin > k && (antes[fin - 1] == L' ' || antes[fin - 1] == L'\t')) --fin;
    std::wstring cuerpo = normalizar(antes.substr(k, fin - k));
    bool abre = !cuerpo.empty() && (cuerpo.back() == L':' || (cuerpo.size() >= 8 && cuerpo.compare(cuerpo.size() - 8, 8, L"entonces") == 0));
    if (abre) sangria += L"    ";
    std::wstring ins = L"\r" + sangria;
    SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)ins.c_str());
    SendMessageW(ed_, EM_SCROLLCARET, 0, 0);
}

void Editor::insertarEspacios() {
    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    int l0 = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, sel.cpMin);
    int l1 = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, sel.cpMax);
    if (l0 == l1 || sel.cpMin == sel.cpMax) {
        int ini = (int)SendMessageW(ed_, EM_LINEINDEX, l0, 0);
        int col = sel.cpMin - ini;
        int n = 4 - col % 4;
        std::wstring esp((size_t)n, L' ');
        SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)esp.c_str());
        return;
    }
    // varias lineas: sangrar cada una
    std::wstring t = textoAncho();
    int ini = (int)SendMessageW(ed_, EM_LINEINDEX, l0, 0);
    int finl = (int)SendMessageW(ed_, EM_LINEINDEX, l1, 0);
    int fin = finl + (int)SendMessageW(ed_, EM_LINELENGTH, finl, 0);
    std::wstring bloque = t.substr((size_t)ini, (size_t)(fin - ini)), nuevo = L"    ";
    for (wchar_t c : bloque) {
        nuevo.push_back(c);
        if (c == L'\r') nuevo += L"    ";
    }
    CHARRANGE r = {ini, fin};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
    SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)nuevo.c_str());
    CHARRANGE nr = {ini, ini + (int)nuevo.size()};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&nr);
}

LRESULT CALLBACK Editor::subEdicion(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR dato) {
    Editor* e = reinterpret_cast<Editor*>(dato);
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, &Editor::subEdicion, 1);
    return e->msgEdicion(h, m, w, l);
}

LRESULT Editor::msgEdicion(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case kMensajeAceptar:
            aceptarPopup();
            return 0;
        case WM_KEYDOWN:
            if (popupVisible() && teclaPopup(w)) return 0;
            if (w == VK_SPACE && (GetKeyState(VK_CONTROL) & 0x8000) && !(GetKeyState(VK_MENU) & 0x8000)) {
                autocompletar();   // Ctrl+Espacio (tambien si el acelerador no llega)
                return 0;
            }
            if (w == VK_TAB && (GetKeyState(VK_SHIFT) & 0x8000)) {
                // quitar sangria de la(s) linea(s) seleccionada(s)
                CHARRANGE sel;
                SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
                int l0 = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, sel.cpMin);
                int l1 = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, sel.cpMax);
                std::wstring t = textoAncho();
                int ini = (int)SendMessageW(ed_, EM_LINEINDEX, l0, 0);
                int finl = (int)SendMessageW(ed_, EM_LINEINDEX, l1, 0);
                int fin = finl + (int)SendMessageW(ed_, EM_LINELENGTH, finl, 0);
                std::wstring bloque = t.substr((size_t)ini, (size_t)(fin - ini)), nuevo;
                bool inicioLinea = true;
                int quitar = 0;
                for (wchar_t c : bloque) {
                    if (inicioLinea && c == L' ' && quitar < 4) { ++quitar; continue; }
                    if (inicioLinea && c == L'\t' && quitar == 0) { quitar = 4; continue; }
                    inicioLinea = (c == L'\r');
                    if (inicioLinea) quitar = 0;
                    nuevo.push_back(c);
                }
                CHARRANGE r = {ini, fin};
                SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
                SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)nuevo.c_str());
                CHARRANGE nr = {ini, ini + (int)nuevo.size()};
                if (l0 == l1) nr.cpMin = nr.cpMax = std::max(ini, (int)sel.cpMin - (int)(bloque.size() - nuevo.size()));
                SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&nr);
                return 0;
            }
            break;
        case WM_CHAR:
            if (w == L'\t') {
                if (popupVisible()) { aceptarPopup(); return 0; }
                if (!(GetKeyState(VK_SHIFT) & 0x8000)) insertarEspacios();
                return 0;
            }
            if (w == L'\r') {
                if (popupVisible()) { aceptarPopup(); return 0; }
                sangriaAutomatica();
                return 0;
            }
            if (w == 0x1B) return 0;
            if (w == 0x7F || (GetKeyState(VK_CONTROL) & 0x8000)) break;
            {
                LRESULT r = DefSubclassProc(h, m, w, l);
                if (popupVisible()) filtrarPopup();
                InvalidateRect(gutter_, nullptr, FALSE);
                return r;
            }
        case WM_PASTE:
            SendMessageW(ed_, EM_PASTESPECIAL, CF_UNICODETEXT, 0);
            return 0;
        case WM_KILLFOCUS:
            cerrarPopup();
            break;
        case WM_LBUTTONDOWN:
            cerrarPopup();
            break;
        case WM_MOUSEWHEEL:
            if (GET_KEYSTATE_WPARAM(w) & MK_CONTROL) return 0;   // sin zoom del RichEdit: desalinearia el margen
            break;
    }
    LRESULT r = DefSubclassProc(h, m, w, l);
    switch (m) {
        case WM_KEYDOWN:
            if (popupVisible() && (w == VK_BACK || w == VK_DELETE)) filtrarPopup();
            // fall through
        case WM_VSCROLL:
        case WM_HSCROLL:
        case WM_MOUSEWHEEL:
        case WM_SIZE:
        case EM_LINESCROLL:
        case WM_LBUTTONUP:
            InvalidateRect(gutter_, nullptr, FALSE);
            break;
    }
    return r;
}

}  // namespace ui

namespace ui {

void Editor::aplicarEdit(const std::string& textoActual, const alglen::Edit& e) {
    if (e.inicio > textoActual.size() || e.borrados > textoActual.size() - e.inicio) return;
    // texto() usa '\n' y el RichEdit '\r': ambos ocupan un caracter, asi que el desplazamiento UTF-16 es directo.
    const LONG a = (LONG)aAncha(textoActual.substr(0, e.inicio)).size();
    const LONG n = (LONG)aAncha(textoActual.substr(e.inicio, e.borrados)).size();
    CHARRANGE rg = {a, a + n};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&rg);
    // TRUE = se puede deshacer; la sustitucion entera es UNA sola entrada del historial.
    SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)saltosARichEdit(aAncha(e.nuevo)).c_str());
    InvalidateRect(gutter_, nullptr, FALSE);
}

}  // namespace ui
