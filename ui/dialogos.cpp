#include "dialogos.h"

#include <commdlg.h>

#include <algorithm>

#include "../motor/catalogo.h"
#include "archivos.h"
#include "tema_win.h"

namespace ui {

// ---------------------------------------------------------------- archivos y avisos

bool dialogoAbrir(HWND padre, std::wstring& ruta) {
    wchar_t buf[MAX_PATH * 2] = {};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof ofn;
    ofn.hwndOwner = padre;
    ofn.lpstrFilter = L"Algoritmos Alglen (*.alg)\0*.alg\0Archivos de texto (*.txt)\0*.txt\0Todos los archivos (*.*)\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = (DWORD)(sizeof buf / sizeof buf[0]);
    ofn.lpstrTitle = L"Abrir algoritmo";
    ofn.lpstrDefExt = L"alg";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER;
    if (!GetOpenFileNameW(&ofn)) return false;
    ruta = buf;
    return true;
}

std::vector<std::wstring> partirSeleccionMultiple(const wchar_t* buf, size_t cap) {
    std::vector<std::wstring> r;
    if (!buf || cap == 0) return r;
    // trozos separados por '\0'; el buffer acaba en doble '\0'
    std::vector<std::wstring> partes;
    size_t i = 0;
    while (i < cap && buf[i] != L'\0') {
        size_t f = i;
        while (f < cap && buf[f] != L'\0') ++f;
        if (f >= cap) break;   // sin terminador: se descarta el resto
        partes.emplace_back(buf + i, f - i);
        i = f + 1;
    }
    if (partes.empty()) return r;
    if (partes.size() == 1) {   // un solo archivo: ya viene con la ruta completa
        r.push_back(partes[0]);
        return r;
    }
    std::wstring dir = partes[0];
    if (!dir.empty() && dir.back() != L'\\' && dir.back() != L'/') dir += L'\\';
    for (size_t k = 1; k < partes.size(); ++k)
        if (!partes[k].empty()) r.push_back(dir + partes[k]);
    return r;
}

bool dialogoAbrirVarios(HWND padre, std::vector<std::wstring>& rutas) {
    rutas.clear();
    std::vector<wchar_t> buf(32768, L'\0');   // 32 K caracteres: caben cientos de archivos
    for (int intento = 0; intento < 2; ++intento) {
        OPENFILENAMEW ofn = {};
        ofn.lStructSize = sizeof ofn;
        ofn.hwndOwner = padre;
        ofn.lpstrFilter = L"Algoritmos Alglen (*.alg)\0*.alg\0Archivos de texto (*.txt)\0*.txt\0Todos los archivos (*.*)\0*.*\0";
        ofn.lpstrFile = buf.data();
        ofn.nMaxFile = (DWORD)buf.size();
        ofn.lpstrTitle = L"Abrir algoritmo (puedes elegir varios)";
        ofn.lpstrDefExt = L"alg";
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER | OFN_ALLOWMULTISELECT;
        if (GetOpenFileNameW(&ofn)) {
            rutas = partirSeleccionMultiple(buf.data(), buf.size());
            return !rutas.empty();
        }
        // buffer pequeno: el sistema deja en los 2 primeros bytes el tamano necesario (en caracteres)
        if (CommDlgExtendedError() == FNERR_BUFFERTOOSMALL && intento == 0) {
            size_t necesario = *reinterpret_cast<const WORD*>(buf.data());
            buf.assign(std::max<size_t>(necesario + 16, buf.size() * 4), L'\0');
            continue;
        }
        return false;
    }
    return false;
}

bool dialogoGuardar(HWND padre, const wchar_t* titulo, const wchar_t* filtro, const wchar_t* extension,
                    const std::wstring& sugerido, std::wstring& ruta) {
    wchar_t buf[MAX_PATH * 2] = {};
    wcsncpy(buf, sugerido.c_str(), MAX_PATH * 2 - 1);
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof ofn;
    ofn.hwndOwner = padre;
    ofn.lpstrFilter = filtro;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = (DWORD)(sizeof buf / sizeof buf[0]);
    ofn.lpstrTitle = titulo;
    ofn.lpstrDefExt = extension;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER;
    if (!GetSaveFileNameW(&ofn)) return false;
    ruta = buf;
    return true;
}

RespuestaGuardar preguntarGuardar(HWND padre, const std::wstring& nombre) {
    std::wstring texto = L"¿Quieres guardar los cambios de “" + nombre + L"”?";
    if (tema().oscuro) {   // el TaskDialog del sistema no se puede tematizar: cuadro propio con las mismas respuestas
        int r = cuadroTema(padre, L"Alglen", texto, L"Si no guardas, los cambios se perderán.", IconoCuadro::Aviso,
                           {{100, L"Guardar"}, {101, L"No guardar"}, {102, L"Cancelar"}}, 100, 102);
        return r == 100 ? RespuestaGuardar::Guardar : r == 101 ? RespuestaGuardar::NoGuardar : RespuestaGuardar::Cancelar;
    }
    TASKDIALOG_BUTTON botones[] = {{100, L"Guardar"}, {101, L"No guardar"}, {102, L"Cancelar"}};
    TASKDIALOGCONFIG cfg = {};
    cfg.cbSize = sizeof cfg;
    cfg.hwndParent = padre;
    cfg.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
    cfg.pszWindowTitle = L"Alglen";
    cfg.pszMainIcon = TD_WARNING_ICON;
    cfg.pszMainInstruction = texto.c_str();
    cfg.pszContent = L"Si no guardas, los cambios se perder\u00e1n.";
    cfg.cButtons = 3;
    cfg.pButtons = botones;
    cfg.nDefaultButton = 100;
    int pulsado = 102;
    if (FAILED(TaskDialogIndirect(&cfg, &pulsado, nullptr, nullptr))) {
        int r = MessageBoxW(padre, (texto + L"\n\nS\u00ed = Guardar, No = No guardar, Cancelar = volver.").c_str(), L"Alglen",
                            MB_YESNOCANCEL | MB_ICONWARNING);
        return r == IDYES ? RespuestaGuardar::Guardar : r == IDNO ? RespuestaGuardar::NoGuardar : RespuestaGuardar::Cancelar;
    }
    return pulsado == 100 ? RespuestaGuardar::Guardar : pulsado == 101 ? RespuestaGuardar::NoGuardar : RespuestaGuardar::Cancelar;
}

void mensaje(HWND padre, const std::wstring& titulo, const std::wstring& texto, bool error) {
    if (tema().oscuro) {
        cuadroTema(padre, titulo, L"", texto, error ? IconoCuadro::Error : IconoCuadro::Info, {{IDOK, L"Aceptar"}}, IDOK, IDOK);
        return;
    }
    MessageBoxW(padre, texto.c_str(), titulo.c_str(), MB_OK | (error ? MB_ICONERROR : MB_ICONINFORMATION));
}

bool preguntarSiNo(HWND padre, const std::wstring& titulo, const std::wstring& texto, bool defectoNo) {
    if (tema().oscuro)
        return cuadroTema(padre, titulo, L"", texto, IconoCuadro::Pregunta, {{IDYES, L"Sí"}, {IDNO, L"No"}}, defectoNo ? IDNO : IDYES, IDNO) == IDYES;
    return MessageBoxW(padre, texto.c_str(), titulo.c_str(), MB_YESNO | MB_ICONQUESTION | (defectoNo ? MB_DEFBUTTON2 : 0)) == IDYES;
}

bool copiarAlPortapapeles(HWND dueno, const std::wstring& texto) {
    if (!OpenClipboard(dueno)) return false;
    EmptyClipboard();
    size_t bytes = (texto.size() + 1) * sizeof(wchar_t);
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!g) {
        CloseClipboard();
        return false;
    }
    memcpy(GlobalLock(g), texto.c_str(), bytes);
    GlobalUnlock(g);
    SetClipboardData(CF_UNICODETEXT, g);
    CloseClipboard();
    return true;
}

void mostrarAcercaDe(HWND padre) {
    const wchar_t* cuerpo = L"IDE para escribir algoritmos en espa\u00f1ol natural, ejecutarlos paso a paso, ver su diagrama de "
                            L"flujo y exportarlos a C++ y Python.\n\nPresiona F1 para abrir el manual.\n\nHecho con C++17, Win32 y GDI+.";
    if (tema().oscuro) {
        cuadroTema(padre, L"Acerca de Alglen", L"Alglen 0.6", cuerpo, IconoCuadro::Info, {{IDOK, L"Aceptar"}}, IDOK, IDOK);
        return;
    }
    mensaje(padre, L"Acerca de Alglen", std::wstring(L"Alglen 0.6\n\n") + cuerpo);
}

// ---------------------------------------------------------------- ventana de codigo

namespace {

const wchar_t* kClaseCodigo = L"AlglenCodigo";
const wchar_t* kClaseFrases = L"AlglenFrases";

struct DatosCodigo {
    std::wstring codigo, extension, sugerido;
    HWND rich = nullptr, bCopiar = nullptr, bGuardar = nullptr, bCerrar = nullptr;
};

void distribuirCodigo(HWND h, DatosCodigo* d) {
    RECT r;
    GetClientRect(h, &r);
    int alto = esc(34), margen = esc(8), bw = esc(110);
    MoveWindow(d->rich, 0, 0, r.right, std::max(0, (int)r.bottom - alto - margen), TRUE);
    int y = r.bottom - alto - margen / 2 + margen / 2;
    MoveWindow(d->bCopiar, margen, y, bw, alto - 4, TRUE);
    MoveWindow(d->bGuardar, margen * 2 + bw, y, bw, alto - 4, TRUE);
    MoveWindow(d->bCerrar, r.right - margen - bw, y, bw, alto - 4, TRUE);
}

LRESULT CALLBACK procCodigo(HWND h, UINT m, WPARAM w, LPARAM l) {
    DatosCodigo* d = reinterpret_cast<DatosCodigo*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (m) {
        case WM_NCCREATE:
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            break;
        case WM_CREATE: {
            d = reinterpret_cast<DatosCodigo*>(GetWindowLongPtrW(h, GWLP_USERDATA));
            d->rich = CreateWindowExW(WS_EX_CLIENTEDGE, L"RICHEDIT50W", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
                                      ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_NOHIDESEL, 0, 0, 10, 10,
                                      h, nullptr, instancia(), nullptr);
            SendMessageW(d->rich, EM_SETTARGETDEVICE, 0, 1);
            CHARFORMAT2W cf = {};
            cf.cbSize = sizeof cf;
            cf.dwMask = CFM_FACE | CFM_SIZE;
            cf.yHeight = 10 * 20;
            wcscpy(cf.szFaceName, L"Consolas");
            SendMessageW(d->rich, EM_SETCHARFORMAT, SCF_DEFAULT, (LPARAM)&cf);
            SendMessageW(d->rich, EM_SETBKGNDCOLOR, 0, tema().fondo);
            SETTEXTEX st = {ST_DEFAULT, 1200};
            SendMessageW(d->rich, EM_SETTEXTEX, (WPARAM)&st, (LPARAM)saltosARichEdit(d->codigo).c_str());
            cf.dwMask = CFM_COLOR;
            cf.crTextColor = tema().texto;
            SendMessageW(d->rich, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
            auto boton = [&](const wchar_t* t, int id) {
                HWND b = CreateWindowExW(0, L"BUTTON", t, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10, h,
                                         (HMENU)(INT_PTR)id, instancia(), nullptr);
                SendMessageW(b, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
                return b;
            };
            d->bCopiar = boton(L"Copiar", 1);
            d->bGuardar = boton(L"Guardar como...", 2);
            d->bCerrar = boton(L"Cerrar", 3);
            distribuirCodigo(h, d);
            temaRegistrar(h);
            return 0;
        }
        case WM_ERASEBKGND:
            if (temaFondoDialogo(h, (HDC)w)) return 1;
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            LRESULT r;
            if (temaCtlColor(m, w, l, r)) return r;
            break;
        }
        case WM_APP_TEMA:
            if (d) {   // cambio de tema con la ventana abierta: colores del cuadro de codigo
                SendMessageW(d->rich, EM_SETBKGNDCOLOR, 0, tema().fondo);
                CHARFORMAT2W cf = {};
                cf.cbSize = sizeof cf;
                cf.dwMask = CFM_COLOR;
                cf.crTextColor = tema().texto;
                SendMessageW(d->rich, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
            }
            return 0;
        case WM_SIZE:
            if (d) distribuirCodigo(h, d);
            return 0;
        case WM_COMMAND:
            if (!d) break;
            switch (LOWORD(w)) {
                case 1:
                    if (copiarAlPortapapeles(h, d->codigo)) {
                        SetWindowTextW(d->bCopiar, L"\u00a1Copiado!");
                        SetTimer(h, 1, 1500, nullptr);
                    }
                    return 0;
                case 2: {
                    std::wstring filtro = d->extension == L"py" ? std::wstring(L"Python (*.py)\0*.py\0Todos (*.*)\0*.*\0", 36)
                                                                : std::wstring(L"C++ (*.cpp)\0*.cpp\0Todos (*.*)\0*.*\0", 35);
                    std::wstring ruta;
                    if (dialogoGuardar(h, L"Guardar c\u00f3digo", filtro.c_str(), d->extension.c_str(), d->sugerido, ruta)) {
                        if (!escribirArchivoTexto(ruta, aUtf8(saltosAMotor(d->codigo))))
                            mensaje(h, L"Alglen", L"No se pudo guardar el archivo.", true);
                    }
                    return 0;
                }
                case 3: DestroyWindow(h); return 0;
            }
            break;
        case WM_TIMER:
            KillTimer(h, 1);
            if (d) SetWindowTextW(d->bCopiar, L"Copiar");
            return 0;
        case WM_KEYDOWN:
            if (w == VK_ESCAPE) DestroyWindow(h);
            return 0;
        case WM_CLOSE: DestroyWindow(h); return 0;
        case WM_NCDESTROY:
            delete d;
            SetWindowLongPtrW(h, GWLP_USERDATA, 0);
            break;
    }
    return DefWindowProcW(h, m, w, l);
}

// ---------------------------------------------------------------- ventana de frases

struct DatosFrases {
    HWND lv = nullptr, busca = nullptr, bInsertar = nullptr, bCerrar = nullptr, etiqueta = nullptr;
    std::function<void(const std::string&)> insertar;
    std::vector<size_t> visibles;   // indices en catalogo()
};
HWND g_ventanaFrases = nullptr;

void llenarFrases(DatosFrases* d) {
    wchar_t buf[256] = {};
    GetWindowTextW(d->busca, buf, 255);
    std::wstring q = normalizar(buf);
    ListView_DeleteAllItems(d->lv);
    d->visibles.clear();
    const auto& cat = alglen::catalogo();
    int fila = 0;
    for (size_t i = 0; i < cat.size(); ++i) {
        const auto& p = cat[i];
        std::wstring cat16 = aAncha(p.categoria), ej = aAncha(p.ejemplo), desc = aAncha(p.descripcion);
        if (!q.empty()) {
            std::wstring todo = normalizar(cat16 + L" " + ej + L" " + desc + L" " + aAncha(p.patron));
            if (todo.find(q) == std::wstring::npos) continue;
        }
        LVITEMW it = {};
        it.mask = LVIF_TEXT;
        it.iItem = fila;
        it.pszText = const_cast<wchar_t*>(cat16.c_str());
        SendMessageW(d->lv, LVM_INSERTITEMW, 0, (LPARAM)&it);
        ListView_SetItemText(d->lv, fila, 1, const_cast<wchar_t*>(ej.c_str()));
        ListView_SetItemText(d->lv, fila, 2, const_cast<wchar_t*>(desc.c_str()));
        d->visibles.push_back(i);
        ++fila;
    }
    wchar_t t[64];
    swprintf(t, 64, L"%d frases", fila);
    SetWindowTextW(d->etiqueta, t);
}

void insertarSeleccion(DatosFrases* d) {
    int sel = ListView_GetNextItem(d->lv, -1, LVNI_SELECTED);
    if (sel < 0 || sel >= (int)d->visibles.size() || !d->insertar) return;
    d->insertar(alglen::catalogo()[d->visibles[(size_t)sel]].ejemplo);
}

void distribuirFrases(HWND h, DatosFrases* d) {
    RECT r;
    GetClientRect(h, &r);
    int m = esc(8), alto = esc(26), bw = esc(150);
    MoveWindow(d->busca, m, m, r.right - 3 * m - esc(90), alto, TRUE);
    MoveWindow(d->etiqueta, r.right - m - esc(90), m, esc(90), alto, TRUE);
    MoveWindow(d->lv, m, 2 * m + alto, r.right - 2 * m, std::max(0, (int)r.bottom - 4 * m - 2 * alto), TRUE);
    MoveWindow(d->bInsertar, m, r.bottom - m - alto, bw, alto, TRUE);
    MoveWindow(d->bCerrar, r.right - m - esc(100), r.bottom - m - alto, esc(100), alto, TRUE);
    int total = r.right - 2 * m - GetSystemMetrics(SM_CXVSCROLL) - 4;
    ListView_SetColumnWidth(d->lv, 0, total * 15 / 100);
    ListView_SetColumnWidth(d->lv, 1, total * 45 / 100);
    ListView_SetColumnWidth(d->lv, 2, total * 40 / 100);
}

LRESULT CALLBACK procFrases(HWND h, UINT m, WPARAM w, LPARAM l) {
    DatosFrases* d = reinterpret_cast<DatosFrases*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (m) {
        case WM_NCCREATE:
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            break;
        case WM_CREATE: {
            d = reinterpret_cast<DatosFrases*>(GetWindowLongPtrW(h, GWLP_USERDATA));
            d->busca = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0,
                                       10, 10, h, (HMENU)1, instancia(), nullptr);
            SendMessageW(d->busca, EM_SETCUEBANNER, TRUE, (LPARAM)L"Buscar una frase...");
            d->etiqueta = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE, 0, 0, 10, 10, h,
                                          nullptr, instancia(), nullptr);
            d->lv = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT |
                                    LVS_SINGLESEL | LVS_SHOWSELALWAYS, 0, 0, 10, 10, h, (HMENU)2, instancia(), nullptr);
            ListView_SetExtendedListViewStyle(d->lv, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
            const wchar_t* cab[3] = {L"Categor\u00eda", L"Ejemplo", L"Qu\u00e9 hace"};
            for (int i = 0; i < 3; ++i) {
                LVCOLUMNW c = {};
                c.mask = LVCF_TEXT | LVCF_WIDTH;
                c.pszText = const_cast<wchar_t*>(cab[i]);
                c.cx = esc(150);
                SendMessageW(d->lv, LVM_INSERTCOLUMNW, (WPARAM)i, (LPARAM)&c);
            }
            auto boton = [&](const wchar_t* t, int id) {
                HWND b = CreateWindowExW(0, L"BUTTON", t, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10, h,
                                         (HMENU)(INT_PTR)id, instancia(), nullptr);
                SendMessageW(b, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
                return b;
            };
            d->bInsertar = boton(L"Insertar en el editor", 3);
            d->bCerrar = boton(L"Cerrar", 4);
            for (HWND c : {d->busca, d->etiqueta, d->lv}) SendMessageW(c, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
            distribuirFrases(h, d);
            llenarFrases(d);
            temaRegistrar(h);
            return 0;
        }
        case WM_ERASEBKGND:
            if (temaFondoDialogo(h, (HDC)w)) return 1;
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            LRESULT r;
            if (temaCtlColor(m, w, l, r)) return r;
            break;
        }
        case WM_SIZE:
            if (d) distribuirFrases(h, d);
            return 0;
        case WM_COMMAND:
            if (!d) break;
            if (LOWORD(w) == 1 && HIWORD(w) == EN_CHANGE) llenarFrases(d);
            else if (LOWORD(w) == 3) insertarSeleccion(d);
            else if (LOWORD(w) == 4) DestroyWindow(h);
            return 0;
        case WM_NOTIFY: {
            NMHDR* n = reinterpret_cast<NMHDR*>(l);
            if (d && n->hwndFrom == d->lv && n->code == NM_DBLCLK) insertarSeleccion(d);
            return 0;
        }
        case WM_CLOSE: DestroyWindow(h); return 0;
        case WM_NCDESTROY:
            delete d;
            SetWindowLongPtrW(h, GWLP_USERDATA, 0);
            g_ventanaFrases = nullptr;
            break;
    }
    return DefWindowProcW(h, m, w, l);
}

}  // namespace

void registrarClasesDialogos() {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hIcon = crearIcono(32);
    wc.hIconSm = crearIcono(16);
    wc.lpfnWndProc = procCodigo;
    wc.lpszClassName = kClaseCodigo;
    RegisterClassExW(&wc);
    wc.lpfnWndProc = procFrases;
    wc.lpszClassName = kClaseFrases;
    RegisterClassExW(&wc);
}

void mostrarCodigo(HWND padre, const std::wstring& titulo, const std::string& codigo, const wchar_t* extension,
                   const std::wstring& nombreSugerido) {
    auto* d = new DatosCodigo;
    d->codigo = aAncha(codigo);
    d->extension = extension;
    d->sugerido = nombreSugerido;
    RECT r;
    GetWindowRect(padre, &r);
    HWND h = CreateWindowExW(0, kClaseCodigo, titulo.c_str(), WS_OVERLAPPEDWINDOW | WS_VISIBLE, r.left + esc(60), r.top + esc(60),
                             esc(820), esc(620), padre, nullptr, instancia(), d);
    if (!h) delete d;
}

void mostrarFrases(HWND padre, std::function<void(const std::string&)> insertar) {
    if (g_ventanaFrases && IsWindow(g_ventanaFrases)) {
        SetForegroundWindow(g_ventanaFrases);
        return;
    }
    auto* d = new DatosFrases;
    d->insertar = std::move(insertar);
    RECT r;
    GetWindowRect(padre, &r);
    g_ventanaFrases = CreateWindowExW(0, kClaseFrases, L"Frases disponibles", WS_OVERLAPPEDWINDOW | WS_VISIBLE, r.left + esc(80),
                                      r.top + esc(80), esc(900), esc(600), padre, nullptr, instancia(), d);
    if (!g_ventanaFrases) delete d;
}

}  // namespace ui
