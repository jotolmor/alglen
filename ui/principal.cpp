// Alglen - punto de entrada de la interfaz grafica
#include "comun.h"

#include <ole2.h>
#include <shellapi.h>

#include "ventana.h"

namespace ui {
int ejecutarAutoprueba(const std::wstring& archivoSalida);   // autoprueba.cpp
}

// Si ya hay un Alglen abierto, le pasa los archivos (se abren en pestanas de esa ventana).
// Devuelve true si el otro Alglen los acepto; si no (no hay ventana, esta ocupada o no responde), false.
static bool reenviarAVentanaAbierta(const std::vector<std::wstring>& archivos) {
    HWND h = FindWindowW(ALGLEN_CLASE_VENTANA, nullptr);
    if (!h) return false;
    std::wstring carga;
    for (const auto& a : archivos) {
        wchar_t buf[MAX_PATH * 4];
        DWORD n = GetFullPathNameW(a.c_str(), (DWORD)(sizeof buf / sizeof buf[0]), buf, nullptr);
        carga += (n > 0 && n < sizeof buf / sizeof buf[0]) ? std::wstring(buf, n) : a;
        carga.push_back(L'\0');
    }
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    AllowSetForegroundWindow(pid);   // para que la ventana abierta pueda pasar al frente
    COPYDATASTRUCT cds = {};
    cds.dwData = ALGLEN_COPYDATA_ARCHIVOS;
    cds.cbData = (DWORD)(carga.size() * sizeof(wchar_t));
    cds.lpData = const_cast<wchar_t*>(carga.data());
    DWORD_PTR res = 0;
    LRESULT ok = SendMessageTimeoutW(h, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&cds), SMTO_ABORTIFHUNG | SMTO_NORMAL, 3000, &res);
    return ok != 0 && res != 0;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int mostrar) {
    ui::ponerInstancia(hInst);
    INITCOMMONCONTROLSEX icc = {sizeof icc, ICC_WIN95_CLASSES | ICC_BAR_CLASSES | ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES |
                                                ICC_TAB_CLASSES | ICC_COOL_CLASSES};
    InitCommonControlsEx(&icc);
    HRESULT hrOle = OleInitialize(nullptr);

    ULONG_PTR gdiToken = 0;
    Gdiplus::GdiplusStartupInput entrada;
    Gdiplus::GdiplusStartup(&gdiToken, &entrada, nullptr);

    std::wstring autoprueba;
    std::vector<std::wstring> archivos;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; argv && i < argc; ++i) {
        std::wstring a = argv[i];
        if (a == L"--autoprueba" && i + 1 < argc) autoprueba = argv[++i];
        else archivos.push_back(a);
    }
    if (argv) LocalFree(argv);

    int codigo = 1;
    if (autoprueba.empty() && !archivos.empty() && reenviarAVentanaAbierta(archivos)) {
        codigo = 0;   // los abrio la ventana que ya estaba abierta
    } else if (!autoprueba.empty()) {
        codigo = ui::ejecutarAutoprueba(autoprueba);
    } else {
        // v0.5: solo la primera ventana abierta (la principal) restaura y guarda la sesion; las demas arrancan limpias y no la tocan.
        HANDLE principal = CreateMutexW(nullptr, FALSE, L"Local\\AlglenInstanciaPrincipal");
        bool esPrincipal = principal != nullptr && GetLastError() != ERROR_ALREADY_EXISTS;
        if (principal && !esPrincipal) {
            CloseHandle(principal);   // no la retenemos: si la principal se cierra, la siguiente ventana nueva pasa a serlo
            principal = nullptr;
        }
        ui::OpcionesSesion ses;
        ses.activa = true;
        ses.principal = esPrincipal;
        if (ui::Ventana* v = ui::Ventana::crear(mostrar, archivos, &ses)) codigo = v->bucle();
        if (principal) CloseHandle(principal);
    }

    Gdiplus::GdiplusShutdown(gdiToken);
    if (SUCCEEDED(hrOle)) OleUninitialize();
    return codigo;
}
