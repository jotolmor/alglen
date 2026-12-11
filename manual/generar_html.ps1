# Alglen - convierte manual.md en manual.html (autocontenido, sin dependencias externas).
# Uso:  powershell -ExecutionPolicy Bypass -File manual\generar_html.ps1
# Soporta: encabezados, parrafos, listas (con y sin numeros), tablas, bloques de codigo,
# citas, negrita, cursiva, codigo en linea y enlaces. (Script solo ASCII: los acentos del
# HTML generado salen del manual.md, que se lee como UTF-8.)
param(
    [string]$Entrada = (Join-Path $PSScriptRoot 'manual.md'),
    [string]$Salida  = (Join-Path $PSScriptRoot 'manual.html')
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2

$utf8 = New-Object System.Text.UTF8Encoding($false)
$texto = [System.IO.File]::ReadAllText($Entrada, $utf8)
if ($texto.Length -gt 0 -and $texto[0] -eq [char]0xFEFF) { $texto = $texto.Substring(1) }
$lineas = ($texto -replace "`r`n", "`n" -replace "`r", "`n") -split "`n"

# ---------- utilidades ----------
function Esc([string]$t) { return $t.Replace('&', '&amp;').Replace('<', '&lt;').Replace('>', '&gt;') }

function Slug([string]$t) {
    $n = $t.Normalize([System.Text.NormalizationForm]::FormD)
    $sb = New-Object System.Text.StringBuilder
    foreach ($c in $n.ToCharArray()) {
        if ([System.Globalization.CharUnicodeInfo]::GetUnicodeCategory($c) -ne [System.Globalization.UnicodeCategory]::NonSpacingMark) { [void]$sb.Append($c) }
    }
    $s = ($sb.ToString().ToLowerInvariant() -replace '[^a-z0-9]+', '-').Trim('-')
    if ($s -eq '') { $s = 'seccion' }
    return $s
}

$script:codigos = New-Object System.Collections.ArrayList
$script:mc = [string][char]1
$script:mf = [string][char]2

function Inline([string]$t) {
    $script:codigos.Clear()
    $ev = [System.Text.RegularExpressions.MatchEvaluator]{
        param($m)
        [void]$script:codigos.Add('<code>' + (Esc $m.Groups[1].Value) + '</code>')
        return $script:mc + ($script:codigos.Count - 1) + $script:mf
    }
    $t = [regex]::Replace($t, '`([^`]+)`', $ev)
    $t = Esc $t
    $t = [regex]::Replace($t, '\[([^\]]+)\]\(([^)\s]+)\)', '<a href="$2">$1</a>')
    $t = [regex]::Replace($t, '\*\*(.+?)\*\*', '<strong>$1</strong>')
    $t = [regex]::Replace($t, '(?<![\w*])\*([^\s*][^*]*?)\*(?![\w*])', '<em>$1</em>')
    $ev2 = [System.Text.RegularExpressions.MatchEvaluator]{
        param($m)
        return $script:codigos[[int]$m.Groups[1].Value]
    }
    $t = [regex]::Replace($t, $script:mc + '(\d+)' + $script:mf, $ev2)
    return $t
}

$palabrasClave = 'Algoritmo|Si no, si|Si no|Si|Seg\wn|Cuando|En otro caso|Repetir|Para|Mientras|Hasta que|Definir funci\wn|Devolver|Llamar a|Crear la lista|Agregar|Quitar el elemento|Quitar|Poner|Calcular|Sumar|Restar|Multiplicar|Dividir|Incrementar|Disminuir|Mostrar|Escribir|Imprimir|Decir|Pedir|Leer|Preguntar|Guardar|Asignar|Terminar|Salir del bucle'

function ResaltarAlg([string]$codigo) {
    $e = Esc $codigo
    $ev = [System.Text.RegularExpressions.MatchEvaluator]{
        param($m)
        if ($m.Groups[1].Success) { return '<span class="c">' + $m.Groups[1].Value + '</span>' }
        return '<span class="s">' + $m.Groups[2].Value + '</span>'
    }
    $e = [regex]::Replace($e, '(//[^\n]*)|("[^"\n]*")', $ev)
    $e = [regex]::Replace($e, '(?mi)^(\s*)(' + $palabrasClave + ')(?=[\s.:,]|$)', '$1<span class="k">$2</span>')
    return $e
}

function Celdas([string]$l) {
    $l = $l.Trim()
    if ($l.StartsWith('|')) { $l = $l.Substring(1) }
    if ($l.EndsWith('|') -and -not $l.EndsWith('\|')) { $l = $l.Substring(0, $l.Length - 1) }
    $out = New-Object System.Collections.ArrayList
    $cur = New-Object System.Text.StringBuilder
    for ($k = 0; $k -lt $l.Length; $k++) {
        $c = $l[$k]
        if ($c -eq '\' -and ($k + 1) -lt $l.Length -and $l[$k + 1] -eq '|') { [void]$cur.Append('|'); $k++ }
        elseif ($c -eq '|') { [void]$out.Add($cur.ToString().Trim()); [void]$cur.Clear() }
        else { [void]$cur.Append($c) }
    }
    [void]$out.Add($cur.ToString().Trim())
    return , @($out.ToArray())
}

function EsInicioBloque([string]$l, [string]$sig) {
    if ($l -match '^```') { return $true }
    if ($l -match '^(#{1,4})\s+') { return $true }
    if ($l -match '^-{3,}\s*$') { return $true }
    if ($l -match '^>\s?') { return $true }
    if ($l -match '^\s*([-*]|\d+\.)\s+') { return $true }
    if ($l -match '^\|' -and $sig -match '^\|[\s:\-|]+\|\s*$') { return $true }
    if ($l -match '^\s*<!--.*-->\s*$') { return $true }
    return $false
}

# ---------- conversion ----------
$html = New-Object System.Text.StringBuilder
$toc = New-Object System.Collections.ArrayList
$usados = @{}
$tituloDoc = 'Manual de Alglen'
$primerH1 = $true
$etiquetas = @{ 'alg' = 'Alglen'; 'text' = 'Resultado'; 'cpp' = 'C++'; 'python' = 'Python' }

$i = 0
$n = $lineas.Count
while ($i -lt $n) {
    $l = $lineas[$i]
    $sig = ''
    if ($i + 1 -lt $n) { $sig = $lineas[$i + 1] }

    if ($l -match '^```(\w*)\s*$') {
        $lang = $Matches[1]
        $buf = New-Object System.Collections.ArrayList
        $i++
        while ($i -lt $n -and $lineas[$i] -notmatch '^```\s*$') { [void]$buf.Add($lineas[$i]); $i++ }
        $i++
        $codigo = ($buf -join "`n")
        $et = ''
        if ($etiquetas.ContainsKey($lang)) { $et = $etiquetas[$lang] }
        if ($lang -eq 'alg') { $cuerpo = ResaltarAlg $codigo } else { $cuerpo = Esc $codigo }
        [void]$html.AppendLine('<pre class="bloque ' + $lang + '" data-etiqueta="' + $et + '"><code>' + $cuerpo + '</code></pre>')
        continue
    }
    if ($l -match '^\s*<!--.*-->\s*$') { $i++; continue }
    if ($l -match '^(#{1,4})\s+(.*)$') {
        $nivel = $Matches[1].Length
        $titulo = $Matches[2].Trim()
        $id = Slug $titulo
        $base = $id; $c = 2
        while ($usados.ContainsKey($id)) { $id = $base + '-' + $c; $c++ }
        $usados[$id] = $true
        $plano = ($titulo -replace '`', '')
        if ($nivel -eq 1 -and $primerH1) {
            $primerH1 = $false
            $tituloDoc = $plano
            [void]$html.AppendLine('<h1 class="portada" id="' + $id + '">' + (Inline $titulo) + '</h1>')
        } else {
            if ($nivel -le 2) { [void]$toc.Add([pscustomobject]@{ Nivel = $nivel; Texto = (Esc $plano); Id = $id }) }
            [void]$html.AppendLine('<h' + $nivel + ' id="' + $id + '">' + (Inline $titulo) + '<a class="ancla" href="#' + $id + '" aria-label="Enlace a esta seccion">#</a></h' + $nivel + '>')
        }
        $i++; continue
    }
    if ($l -match '^-{3,}\s*$') { [void]$html.AppendLine('<hr>'); $i++; continue }
    if ($l -match '^\|' -and $sig -match '^\|[\s:\-|]+\|\s*$') {
        $cab = Celdas $l
        $i += 2
        [void]$html.AppendLine('<div class="tabla"><table>')
        $fila = '<thead><tr>'
        foreach ($c in $cab) { $fila += '<th>' + (Inline $c) + '</th>' }
        [void]$html.AppendLine($fila + '</tr></thead><tbody>')
        while ($i -lt $n -and $lineas[$i] -match '^\|') {
            $cs = Celdas $lineas[$i]
            $fila = '<tr>'
            foreach ($c in $cs) { $fila += '<td>' + (Inline $c) + '</td>' }
            [void]$html.AppendLine($fila + '</tr>')
            $i++
        }
        [void]$html.AppendLine('</tbody></table></div>')
        continue
    }
    if ($l -match '^>\s?') {
        $q = New-Object System.Collections.ArrayList
        while ($i -lt $n -and $lineas[$i] -match '^>\s?(.*)$') { [void]$q.Add($Matches[1]); $i++ }
        [void]$html.AppendLine('<blockquote><p>' + (Inline ($q -join ' ')) + '</p></blockquote>')
        continue
    }
    if ($l -match '^\s*([-*])\s+(.*)$' -or $l -match '^\s*(\d+)\.\s+(.*)$') {
        $ordenada = ($l -match '^\s*\d+\.\s+')
        $items = New-Object System.Collections.ArrayList
        while ($i -lt $n) {
            $x = $lineas[$i]
            if ($ordenada -and $x -match '^\s*\d+\.\s+(.*)$') { [void]$items.Add($Matches[1]) }
            elseif ((-not $ordenada) -and $x -match '^\s*[-*]\s+(.*)$') { [void]$items.Add($Matches[1]) }
            elseif ($x -match '^\s{2,}\S' -and $items.Count -gt 0 -and -not (EsInicioBloque $x '')) { $items[$items.Count - 1] = $items[$items.Count - 1] + ' ' + $x.Trim() }
            else { break }
            $i++
        }
        $tag = 'ul'; if ($ordenada) { $tag = 'ol' }
        [void]$html.AppendLine('<' + $tag + '>')
        foreach ($it in $items) { [void]$html.AppendLine('<li>' + (Inline $it) + '</li>') }
        [void]$html.AppendLine('</' + $tag + '>')
        continue
    }
    if ($l -match '^\s*$') { $i++; continue }

    # parrafo
    $p = New-Object System.Collections.ArrayList
    while ($i -lt $n -and $lineas[$i] -notmatch '^\s*$') {
        $sg = ''
        if ($i + 1 -lt $n) { $sg = $lineas[$i + 1] }
        if ($p.Count -gt 0 -and (EsInicioBloque $lineas[$i] $sg)) { break }
        [void]$p.Add($lineas[$i].Trim())
        $i++
    }
    [void]$html.AppendLine('<p>' + (Inline ($p -join ' ')) + '</p>')
}

# ---------- indice lateral ----------
$nav = New-Object System.Text.StringBuilder
[void]$nav.AppendLine('<ul class="indice">')
$abierto = $false
foreach ($t in $toc) {
    if ($t.Nivel -eq 1) {
        if ($abierto) { [void]$nav.AppendLine('</ul></details></li>'); $abierto = $false }
        [void]$nav.AppendLine('<li class="cap"><details><summary><a href="#' + $t.Id + '">' + $t.Texto + '</a></summary><ul class="sub">')
        $abierto = $true
    } else {
        if (-not $abierto) { [void]$nav.AppendLine('<li class="cap"><details><summary>Inicio</summary><ul class="sub">'); $abierto = $true }
        [void]$nav.AppendLine('<li><a href="#' + $t.Id + '">' + $t.Texto + '</a></li>')
    }
}
if ($abierto) { [void]$nav.AppendLine('</ul></details></li>') }
[void]$nav.AppendLine('</ul>')

$css = @'
:root{--fondo:#fbfbfa;--texto:#1f2933;--suave:#5f6b7a;--borde:#dfe3e8;--acento:#1f6feb;--panel:#f3f5f8;--cod:#eef1f6;--codtxt:#1b2a41;--salida:#14213d;--salidatxt:#e8eefc;--coment:#6a7f93;--cadena:#0b7a4b;--clave:#9b2c8a}
@media (prefers-color-scheme:dark){:root{--fondo:#14171c;--texto:#e6e9ee;--suave:#9aa5b4;--borde:#2c333d;--acento:#6cb0ff;--panel:#1b1f26;--cod:#1d232c;--codtxt:#dbe4f0;--salida:#0b0e13;--salidatxt:#d6e2f5;--coment:#7d8ea3;--cadena:#6fd3a0;--clave:#e29bd6}}
*{box-sizing:border-box}
html{scroll-behavior:smooth;scroll-padding-top:16px}
body{margin:0;background:var(--fondo);color:var(--texto);font:17px/1.65 "Segoe UI",system-ui,-apple-system,Roboto,sans-serif;display:flex}
nav#toc{position:sticky;top:0;align-self:flex-start;height:100vh;overflow:auto;width:310px;flex:none;padding:20px 14px 40px 20px;border-right:1px solid var(--borde);background:var(--panel);font-size:14.5px;line-height:1.4}
nav#toc .marca{font-size:20px;font-weight:700;margin-bottom:2px}
nav#toc .lema{color:var(--suave);margin-bottom:14px;font-size:13px}
nav#toc ul{list-style:none;margin:0;padding:0}
nav#toc li.cap{margin:2px 0}
nav#toc summary{cursor:pointer;padding:4px 6px;border-radius:6px}
nav#toc summary:hover{background:var(--cod)}
nav#toc summary a{font-weight:600}
nav#toc ul.sub{margin:2px 0 8px 14px;border-left:2px solid var(--borde);padding-left:10px}
nav#toc ul.sub li{padding:2px 0}
nav#toc a{color:var(--texto);text-decoration:none}
nav#toc a:hover{color:var(--acento)}
nav#toc a.activo{color:var(--acento);font-weight:700}
main{flex:1;min-width:0;max-width:880px;margin:0 auto;padding:36px 36px 90px}
h1,h2,h3,h4{line-height:1.25;font-weight:700}
h1.portada{font-size:2.6rem;margin:0 0 .3em;letter-spacing:-.5px}
h1{font-size:2rem;margin:2.4em 0 .6em;padding-bottom:.3em;border-bottom:2px solid var(--borde)}
h2{font-size:1.45rem;margin:1.9em 0 .5em}
h3{font-size:1.15rem;margin:1.5em 0 .4em}
h4{font-size:1rem;margin:1.2em 0 .3em}
a{color:var(--acento)}
a.ancla{margin-left:.4em;text-decoration:none;opacity:0;font-weight:400}
h1:hover a.ancla,h2:hover a.ancla{opacity:.6}
p{margin:.8em 0}
hr{border:none;border-top:1px solid var(--borde);margin:2.2em 0}
ul,ol{padding-left:1.5em}
li{margin:.3em 0}
code{font-family:Consolas,"Cascadia Mono","Courier New",monospace;font-size:.9em;background:var(--cod);color:var(--codtxt);padding:.1em .38em;border-radius:5px}
pre.bloque{position:relative;margin:1.1em 0;padding:1.6em 1em .9em 1em;border-radius:10px;overflow:auto;background:var(--cod);color:var(--codtxt);border:1px solid var(--borde);border-left:5px solid var(--acento);line-height:1.5}
pre.bloque code{background:none;padding:0;font-size:.92em;color:inherit;white-space:pre}
pre.bloque::before{content:attr(data-etiqueta);position:absolute;top:4px;right:10px;font:600 11px "Segoe UI",sans-serif;letter-spacing:.06em;text-transform:uppercase;color:var(--suave)}
pre.text{background:var(--salida);color:var(--salidatxt);border-color:var(--salida);border-left-color:#43c59e}
pre.text::before{color:#8fa3c4}
pre.cpp,pre.python{border-left-color:#e0a030}
.c{color:var(--coment);font-style:italic}
.s{color:var(--cadena)}
.k{color:var(--clave);font-weight:600}
.tabla{overflow-x:auto;margin:1.1em 0}
table{border-collapse:collapse;width:100%;font-size:.95em}
th,td{border:1px solid var(--borde);padding:.45em .7em;text-align:left;vertical-align:top}
th{background:var(--panel)}
tr:nth-child(even) td{background:rgba(127,127,127,.05)}
blockquote{margin:1em 0;padding:.2em 1em;border-left:4px solid #e0a030;background:var(--panel);border-radius:0 8px 8px 0;color:var(--suave)}
@media (max-width:900px){body{display:block}nav#toc{position:static;width:auto;height:auto;max-height:46vh;border-right:none;border-bottom:1px solid var(--borde)}main{padding:22px 16px 60px}}
@media print{nav#toc{display:none}body{display:block}main{max-width:none;padding:0}pre.bloque{break-inside:avoid}h1{break-before:page}h1.portada{break-before:auto}}
'@

$js = @'
(function(){
  var enlaces = document.querySelectorAll('nav#toc a');
  var mapa = {};
  enlaces.forEach(function(a){ mapa[a.getAttribute('href').slice(1)] = a; });
  var cabs = document.querySelectorAll('main h1[id], main h2[id]');
  if (!('IntersectionObserver' in window)) return;
  var obs = new IntersectionObserver(function(es){
    es.forEach(function(e){
      if (!e.isIntersecting) return;
      enlaces.forEach(function(a){ a.classList.remove('activo'); });
      var a = mapa[e.target.id];
      if (a) {
        a.classList.add('activo');
        var d = a.closest('details'); if (d) d.open = true;
      }
    });
  }, { rootMargin: '0px 0px -75% 0px' });
  cabs.forEach(function(h){ obs.observe(h); });
})();
'@

$sal = New-Object System.Text.StringBuilder
[void]$sal.AppendLine('<!DOCTYPE html>')
[void]$sal.AppendLine('<html lang="es"><head><meta charset="utf-8">')
[void]$sal.AppendLine('<meta name="viewport" content="width=device-width, initial-scale=1">')
[void]$sal.AppendLine('<title>' + (Esc $tituloDoc) + '</title>')
[void]$sal.AppendLine('<style>' + $css + '</style></head><body>')
[void]$sal.AppendLine('<nav id="toc"><div class="marca">Alglen</div><div class="lema">Manual del curso &middot; Contenido</div>')
[void]$sal.AppendLine($nav.ToString())
[void]$sal.AppendLine('</nav>')
[void]$sal.AppendLine('<main>')
[void]$sal.AppendLine($html.ToString())
[void]$sal.AppendLine('</main>')
[void]$sal.AppendLine('<script>' + $js + '</script>')
[void]$sal.AppendLine('</body></html>')

[System.IO.File]::WriteAllText($Salida, $sal.ToString(), $utf8)
Write-Host ('Generado ' + $Salida + ' (' + $toc.Count + ' entradas de indice)')
