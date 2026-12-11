// Alglen - punto de entrada de la interfaz grafica
#include "comun.h"

#include <ole2.h>
#include <shellapi.h>

#include "ventana.h"

namespace ui {
int ejecutarAutoprueba(const std::wstring& archivoSalida);   // autoprueba.cpp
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
    if (!autoprueba.empty()) {
        codigo = ui::ejecutarAutoprueba(autoprueba);
    } else if (ui::Ventana* v = ui::Ventana::crear(mostrar, archivos)) {
        codigo = v->bucle();
    }

    Gdiplus::GdiplusShutdown(gdiToken);
    if (SUCCEEDED(hrOle)) OleUninitialize();
    return codigo;
}
