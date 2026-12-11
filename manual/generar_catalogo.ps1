# Alglen - regenera el catalogo de frases del manual desde catalogo() (fuente unica).
# Uso:  powershell -ExecutionPolicy Bypass -File manual\generar_catalogo.ps1
# Compila un programa minimo que imprime catalogo() en Markdown y sustituye lo que hay
# entre <!--CATALOGO--> y <!--/CATALOGO--> en manual.md. Si no se puede compilar (por ejemplo
# porque motor\catalogo.cpp aun no existe) deja el manual como esta: la tabla escrita a mano
# a partir de docs\lenguaje.md sigue siendo valida.
# Requiere g++ (MinGW-w64) en el PATH o en C:\msys64\ucrt64\bin.
param(
    [string]$Manual = (Join-Path $PSScriptRoot 'manual.md')
)
$ErrorActionPreference = 'Stop'
$raiz = Split-Path -Parent $PSScriptRoot
$catalogoCpp = Join-Path $raiz 'motor\catalogo.cpp'
if (-not (Test-Path $catalogoCpp)) {
    Write-Host 'Aviso: motor\catalogo.cpp todavia no existe; se mantiene el catalogo escrito a mano.'
    exit 0
}

$gpp = (Get-Command g++ -ErrorAction SilentlyContinue)
if ($gpp) { $gpp = $gpp.Source } elseif (Test-Path 'C:\msys64\ucrt64\bin\g++.exe') { $gpp = 'C:\msys64\ucrt64\bin\g++.exe' }
else { Write-Host 'Error: no encuentro g++ (instala MinGW-w64 o anade su carpeta bin al PATH).'; exit 1 }
$env:Path = (Split-Path -Parent $gpp) + ";" + $env:Path   # g++ necesita sus DLL a mano

$tmp = Join-Path ([System.IO.Path]::GetTempPath()) ('alglen_catalogo_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $tmp | Out-Null
try {
    $fuente = Join-Path $tmp 'volcar.cpp'
    $exe = Join-Path $tmp 'volcar.exe'
    $salida = Join-Path $tmp 'catalogo.md'
    $codigo = @'
#include <cstdio>
#include <string>
#include <vector>
#include "catalogo.h"
using namespace alglen;

static std::string celda(const std::string& s) {
    std::string r;
    for (char c : s) {
        if (c == '|') r += "\\|";
        else if (c == '\n') r += ' ';
        else r += c;
    }
    return r;
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    std::FILE* f = std::fopen(argv[1], "wb");
    if (!f) return 3;
    std::vector<std::string> cats;
    for (const auto& p : catalogo()) {
        bool esta = false;
        for (const auto& c : cats) if (c == p.categoria) esta = true;
        if (!esta) cats.push_back(p.categoria);
    }
    for (const auto& c : cats) {
        std::fprintf(f, "\n### %s\n\n| Frase | Qu\xC3\xA9 hace | Ejemplo |\n|---|---|---|\n", c.c_str());
        for (const auto& p : catalogo()) {
            if (p.categoria != c) continue;
            std::fprintf(f, "| `%s` | %s | `%s` |\n", celda(p.patron).c_str(), celda(p.descripcion).c_str(),
                         celda(p.ejemplo).c_str());
        }
    }
    std::fclose(f);
    return 0;
}
'@
    [System.IO.File]::WriteAllText($fuente, $codigo, (New-Object System.Text.UTF8Encoding($false)))
    & $gpp -std=c++17 -I (Join-Path $raiz 'motor') -o $exe $fuente $catalogoCpp
    if ($LASTEXITCODE -ne 0) { Write-Host 'Error: no se pudo compilar el volcado del catalogo; el manual no se ha tocado.'; exit 1 }
    & $exe $salida
    if ($LASTEXITCODE -ne 0) { Write-Host 'Error: fallo al volcar el catalogo.'; exit 1 }

    $utf8 = New-Object System.Text.UTF8Encoding($false)
    $tabla = [System.IO.File]::ReadAllText($salida, $utf8)
    $md = [System.IO.File]::ReadAllText($Manual, $utf8)
    $patron = '(?s)<!--CATALOGO-->.*?<!--/CATALOGO-->'
    if ($md -notmatch $patron) { Write-Host 'Error: no encuentro los marcadores <!--CATALOGO--> y <!--/CATALOGO--> en manual.md.'; exit 1 }
    $nuevo = '<!--CATALOGO-->' + "`n" + $tabla.TrimEnd() + "`n`n" + '<!--/CATALOGO-->'
    $ev = [System.Text.RegularExpressions.MatchEvaluator]{ param($m) $nuevo }
    $md = [regex]::Replace($md, $patron, $ev)
    [System.IO.File]::WriteAllText($Manual, $md, $utf8)
    Write-Host 'Catalogo regenerado en manual.md. Ejecuta generar_html.ps1 para actualizar manual.html.'
}
finally {
    Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue
}
