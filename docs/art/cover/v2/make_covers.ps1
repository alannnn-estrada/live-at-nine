Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path
$out = $PSScriptRoot
$ink = [System.Drawing.ColorTranslator]::FromHtml('#1B1F3B')
$cream = [System.Drawing.ColorTranslator]::FromHtml('#FFF6E5')
$light = [System.Drawing.ColorTranslator]::FromHtml('#FFE3B0')
$pink = [System.Drawing.ColorTranslator]::FromHtml('#FF8FB8')
$orange = [System.Drawing.ColorTranslator]::FromHtml('#FF5A3C')
$blue = [System.Drawing.ColorTranslator]::FromHtml('#7C8CFF')
$fonts = [System.Drawing.Text.PrivateFontCollection]::new()
$fonts.AddFontFile((Join-Path $root 'RawAssets\fonts\Bungee-Regular.ttf'))
$fonts.AddFontFile((Join-Path $root 'RawAssets\fonts\Nunito-Bold.ttf'))
$bungee = $fonts.Families | Where-Object Name -eq 'Bungee' | Select-Object -First 1
$nunito = $fonts.Families | Where-Object Name -eq 'Nunito' | Select-Object -First 1
$sources = Join-Path $root 'docs\art\2026-11-12'

function New-Canvas {
    $bmp = [System.Drawing.Bitmap]::new(1260, 1000)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.InterpolationMode = 'HighQualityBicubic'
    $g.PixelOffsetMode = 'HighQuality'
    $g.Clear($ink)
    return @($bmp, $g)
}

function Round-Rect($g, [System.Drawing.Color]$color, [int]$x, [int]$y, [int]$w, [int]$h, [int]$r) {
    $path = [System.Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddArc($x,$y,$r,$r,180,90); $path.AddArc($x+$w-$r,$y,$r,$r,270,90)
    $path.AddArc($x+$w-$r,$y+$h-$r,$r,$r,0,90); $path.AddArc($x,$y+$h-$r,$r,$r,90,90); $path.CloseFigure()
    $g.FillPath([System.Drawing.SolidBrush]::new($color),$path)
    $path.Dispose()
}

function Stroke-Round($g, [System.Drawing.Color]$color, [int]$x, [int]$y, [int]$w, [int]$h, [int]$r, [float]$width) {
    $path = [System.Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddArc($x,$y,$r,$r,180,90); $path.AddArc($x+$w-$r,$y,$r,$r,270,90)
    $path.AddArc($x+$w-$r,$y+$h-$r,$r,$r,0,90); $path.AddArc($x,$y+$h-$r,$r,$r,90,90); $path.CloseFigure()
    $pen = [System.Drawing.Pen]::new($color,$width)
    $g.DrawPath($pen,$path); $pen.Dispose(); $path.Dispose()
}

function Draw-Crop($g, [string]$file, [System.Drawing.Rectangle]$src, [System.Drawing.Rectangle]$dst) {
    $im = [System.Drawing.Bitmap]::FromFile($file)
    $g.DrawImage($im,$dst,$src.X,$src.Y,$src.Width,$src.Height,[System.Drawing.GraphicsUnit]::Pixel)
    $im.Dispose()
}

function Get-CatCutout {
    $source = [System.Drawing.Bitmap]::FromFile((Join-Path $sources 'asset_toy_cat_sit.png'))
    $cutout = [System.Drawing.Bitmap]::new($source.Width,$source.Height,[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    for ($y=0; $y -lt $source.Height; $y++) {
        for ($x=0; $x -lt $source.Width; $x++) {
            $c = $source.GetPixel($x,$y)
            $spread = [Math]::Max($c.R,[Math]::Max($c.G,$c.B)) - [Math]::Min($c.R,[Math]::Min($c.G,$c.B))
            $alpha = if ($spread -lt 12) { 0 } elseif ($spread -lt 28) { [int](($spread-12)*16) } else { 255 }
            $cutout.SetPixel($x,$y,[System.Drawing.Color]::FromArgb($alpha,$c.R,$c.G,$c.B))
        }
    }
    $source.Dispose()
    return $cutout
}

function Draw-Wordmark($g, [int]$y, [int]$maxWidth, [int]$fontSize, [int]$badgeX = 520) {
    $badge = [System.Drawing.RectangleF]::new($badgeX,$y-65,220,58)
    Round-Rect $g $orange $badge.X $badge.Y $badge.Width $badge.Height 16
    $badgeFormat = [System.Drawing.StringFormat]::new(); $badgeFormat.Alignment='Center'; $badgeFormat.LineAlignment='Center'
    $badgeFont = [System.Drawing.Font]::new($bungee,31,[System.Drawing.FontStyle]::Regular)
    $g.DrawString('LIVE',$badgeFont,[System.Drawing.SolidBrush]::new($cream),$badge,$badgeFormat)
    $badgeFont.Dispose(); $badgeFormat.Dispose()
    $fmt = [System.Drawing.StringFormat]::new(); $fmt.Alignment='Center'; $fmt.LineAlignment='Center'
    $title = if ($stacked) { 'LIVE AT NINE' } else { 'LIVE AT NINE' }
    $size = [single]$fontSize
    $rect = [System.Drawing.RectangleF]::new((1260-$maxWidth)/2,$y,$maxWidth,150)
    $path = [System.Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddString($title,$bungee,[int][System.Drawing.FontStyle]::Regular,$size,$rect,$fmt)
    $outline = [System.Drawing.Pen]::new($ink,12); $outline.LineJoin='Round'; $g.DrawPath($outline,$path)
    $g.FillPath([System.Drawing.SolidBrush]::new($cream),$path)
    $path.Dispose(); $outline.Dispose(); $fmt.Dispose()
}

function Save-Set($bmp, [string]$name) {
    $large = Join-Path $out ($name + '_1260x1000.png')
    $small = Join-Path $out ($name + '_630x500.png')
    $bmp.Save($large,[System.Drawing.Imaging.ImageFormat]::Png)
    $half = [System.Drawing.Bitmap]::new(630,500)
    $g2 = [System.Drawing.Graphics]::FromImage($half); $g2.InterpolationMode='HighQualityBicubic'; $g2.PixelOffsetMode='HighQuality'
    $g2.DrawImage($bmp,0,0,630,500); $half.Save($small,[System.Drawing.Imaging.ImageFormat]::Png)
    $g2.Dispose(); $half.Dispose(); $bmp.Dispose()
}

# Recommended: a real hurricane broadcast scene framed by the game's retro-TV motif.
$pair = New-Canvas; $bmp=$pair[0]; $g=$pair[1]
$g.Clear([System.Drawing.Color]::FromArgb(255,34,39,72))
Round-Rect $g ([System.Drawing.Color]::FromArgb(255,12,15,35)) 64 55 1132 733 56
Stroke-Round $g $cream 64 55 1132 733 56 10
Round-Rect $g $cream 100 90 1060 650 40
Round-Rect $g $ink 132 121 996 588 32
Draw-Crop $g (Join-Path $sources 'hurricane_v4.png') ([System.Drawing.Rectangle]::new(100,160,700,385)) ([System.Drawing.Rectangle]::new(145,134,970,562))
Stroke-Round $g $ink 132 121 996 588 32 10
Round-Rect $g $orange 1034 728 30 30 15
$g.FillEllipse([System.Drawing.SolidBrush]::new($orange),[System.Drawing.Rectangle]::new(1034,728,30,30))
Round-Rect $g $blue 1085 723 52 40 12
Stroke-Round $g $ink 1085 723 52 40 12 6
$g.FillEllipse([System.Drawing.SolidBrush]::new($ink),[System.Drawing.Rectangle]::new(1099,734,24,18))
Draw-Wordmark $g 835 1170 128
Save-Set $bmp 'cover'

# Alternative 1: the exact pink cat figurine sits in front of a real Fernwick city crop.
$pair = New-Canvas; $bmp=$pair[0]; $g=$pair[1]
$g.Clear($ink)
Draw-Crop $g (Join-Path $sources 'city_continuous_recon.png') ([System.Drawing.Rectangle]::new(170,165,650,500)) ([System.Drawing.Rectangle]::new(0,35,1260,950))
$fade = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(235,27,31,59)); $g.FillRectangle($fade,0,0,660,800); $fade.Dispose()
$g.FillRectangle([System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(115,255,143,184)),25,45,12,680)
$cat = Get-CatCutout
$g.DrawImage($cat,[System.Drawing.Rectangle]::new(820,250,390,390),0,0,$cat.Width,$cat.Height,[System.Drawing.GraphicsUnit]::Pixel)
$cat.Dispose()
Draw-Wordmark $g 190 600 76 220
$tagFont = [System.Drawing.Font]::new($nunito,29,[System.Drawing.FontStyle]::Bold)
$tagFmt = [System.Drawing.StringFormat]::new(); $tagFmt.Alignment='Center'; $tagFmt.LineAlignment='Center'
$tagRect = [System.Drawing.RectangleF]::new(30,390,540,150)
$g.DrawString("Edit the news.`nThe city becomes what you air.",$tagFont,[System.Drawing.SolidBrush]::new($light),$tagRect,$tagFmt)
$tagFont.Dispose(); $tagFmt.Dispose()
Save-Set $bmp 'alt1'

# Alternative 2: UFO beam and toy rooftops shown as a close, full-width TV picture.
$pair = New-Canvas; $bmp=$pair[0]; $g=$pair[1]
$g.Clear([System.Drawing.Color]::FromArgb(255,124,140,255))
Round-Rect $g $ink 52 45 1156 760 72
Stroke-Round $g $cream 52 45 1156 760 72 12
Round-Rect $g ([System.Drawing.Color]::FromArgb(255,255,246,229)) 86 79 1088 680 50
Round-Rect $g $ink 117 108 1026 620 38
Draw-Crop $g (Join-Path $sources 'ufo_v2.png') ([System.Drawing.Rectangle]::new(230,90,560,330)) ([System.Drawing.Rectangle]::new(130,121,1000,594))
$cat = Get-CatCutout
$g.DrawImage($cat,[System.Drawing.Rectangle]::new(830,405,255,255),0,0,$cat.Width,$cat.Height,[System.Drawing.GraphicsUnit]::Pixel)
$cat.Dispose()
Stroke-Round $g $ink 117 108 1026 620 38 9
$g.FillEllipse([System.Drawing.SolidBrush]::new($orange),[System.Drawing.Rectangle]::new(1076,790,28,28))
Draw-Wordmark $g 850 1170 124
Save-Set $bmp 'alt2'

# The listing-size thumbnail is generated from the recommended 630x500 art.
$cover = [System.Drawing.Bitmap]::FromFile((Join-Path $out 'cover_630x500.png'))
$thumb = [System.Drawing.Bitmap]::new(315,250)
$gt = [System.Drawing.Graphics]::FromImage($thumb); $gt.InterpolationMode='HighQualityBicubic'; $gt.PixelOffsetMode='HighQuality'
$gt.DrawImage($cover,0,0,315,250); $thumb.Save((Join-Path $out 'cover_thumb_315x250.png'),[System.Drawing.Imaging.ImageFormat]::Png)
$gt.Dispose(); $thumb.Dispose(); $cover.Dispose()

foreach ($file in @('cover_1260x1000.png','alt1_1260x1000.png','alt2_1260x1000.png')) {
    $im = [System.Drawing.Bitmap]::FromFile((Join-Path $out $file))
    if ($im.Width -ne 1260 -or $im.Height -ne 1000) { throw "Unexpected dimensions: $file ($($im.Width)x$($im.Height))" }
    $im.Dispose()
}
foreach ($file in @('cover_630x500.png','alt1_630x500.png','alt2_630x500.png')) {
    $im = [System.Drawing.Bitmap]::FromFile((Join-Path $out $file))
    if ($im.Width -ne 630 -or $im.Height -ne 500) { throw "Unexpected dimensions: $file ($($im.Width)x$($im.Height))" }
    $im.Dispose()
}
$im = [System.Drawing.Bitmap]::FromFile((Join-Path $out 'cover_thumb_315x250.png'))
if ($im.Width -ne 315 -or $im.Height -ne 250) { throw "Unexpected thumbnail dimensions: $($im.Width)x$($im.Height)" }
$im.Dispose()
