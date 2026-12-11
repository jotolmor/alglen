# Genera ui/alglen.ico (icono de Alglen): un diagrama de flujo blanco sobre un cuadrado azul.
# Uso (desde la carpeta del proyecto):  powershell -ExecutionPolicy Bypass -File tools\generar_icono.ps1
Add-Type -AssemblyName System.Drawing

function Dibujar([int]$n) {
    $bmp = New-Object System.Drawing.Bitmap $n, $n, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.Clear([System.Drawing.Color]::Transparent)
    $u = $n / 256.0

    # Fondo: cuadrado redondeado con degradado azul
    $r = 52 * $u
    $x0 = 8 * $u; $w = 240 * $u
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $path.AddArc($x0, $x0, 2 * $r, 2 * $r, 180, 90)
    $path.AddArc($x0 + $w - 2 * $r, $x0, 2 * $r, 2 * $r, 270, 90)
    $path.AddArc($x0 + $w - 2 * $r, $x0 + $w - 2 * $r, 2 * $r, 2 * $r, 0, 90)
    $path.AddArc($x0, $x0 + $w - 2 * $r, 2 * $r, 2 * $r, 90, 90)
    $path.CloseFigure()
    $rect = New-Object System.Drawing.RectangleF $x0, $x0, $w, $w
    $deg = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rect, ([System.Drawing.Color]::FromArgb(255, 46, 125, 214)), ([System.Drawing.Color]::FromArgb(255, 22, 70, 150)), 90.0
    $g.FillPath($deg, $path)

    $blanco = [System.Drawing.Brushes]::White
    $lapiz = New-Object System.Drawing.Pen ([System.Drawing.Color]::White), ([Math]::Max(1.0, 9 * $u))
    $lapiz.EndCap = 'Flat'

    # Inicio: rectangulo redondeado (terminador)
    $tr = New-Object System.Drawing.Drawing2D.GraphicsPath
    $tx = 88 * $u; $ty = 34 * $u; $tw = 80 * $u; $th = 36 * $u; $d = $th
    $tr.AddArc($tx, $ty, $d, $d, 90, 180)
    $tr.AddArc($tx + $tw - $d, $ty, $d, $d, 270, 180)
    $tr.CloseFigure()
    $g.FillPath($blanco, $tr)

    # Flechas
    $g.DrawLine($lapiz, 128 * $u, 70 * $u, 128 * $u, 94 * $u)
    $g.DrawLine($lapiz, 128 * $u, 168 * $u, 128 * $u, 190 * $u)
    $punta1 = [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF (112 * $u), (90 * $u)), (New-Object System.Drawing.PointF (144 * $u), (90 * $u)), (New-Object System.Drawing.PointF (128 * $u), (108 * $u)))
    $g.FillPolygon($blanco, $punta1)

    # Decision: rombo
    $rombo = [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF (128 * $u), (106 * $u)), (New-Object System.Drawing.PointF (184 * $u), (138 * $u)), (New-Object System.Drawing.PointF (128 * $u), (170 * $u)), (New-Object System.Drawing.PointF (72 * $u), (138 * $u)))
    $g.FillPolygon($blanco, $rombo)

    # Proceso: rectangulo
    $g.FillRectangle($blanco, 84 * $u, 190 * $u, 88 * $u, 36 * $u)

    $g.Dispose()
    return $bmp
}

$tamanos = 16, 24, 32, 48, 64, 128, 256
$png = @()
foreach ($t in $tamanos) {
    $b = Dibujar $t
    $ms = New-Object System.IO.MemoryStream
    $b.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $png += , $ms.ToArray()
    $b.Dispose()
}

$salida = Join-Path (Split-Path $PSScriptRoot -Parent) 'ui\alglen.ico'
$fs = [System.IO.File]::Create($salida)
$bw = New-Object System.IO.BinaryWriter $fs
$bw.Write([uint16]0); $bw.Write([uint16]1); $bw.Write([uint16]$tamanos.Count)
$offset = 6 + 16 * $tamanos.Count
for ($i = 0; $i -lt $tamanos.Count; $i++) {
    $t = $tamanos[$i]
    $bw.Write([byte]($(if ($t -ge 256) { 0 } else { $t })))
    $bw.Write([byte]($(if ($t -ge 256) { 0 } else { $t })))
    $bw.Write([byte]0); $bw.Write([byte]0)
    $bw.Write([uint16]1); $bw.Write([uint16]32)
    $bw.Write([uint32]$png[$i].Length)
    $bw.Write([uint32]$offset)
    $offset += $png[$i].Length
}
foreach ($p in $png) { $bw.Write($p) }
$bw.Close(); $fs.Close()
Write-Host "Generado $salida"
