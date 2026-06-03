Add-Type -AssemblyName System.Drawing

$bmp = New-Object System.Drawing.Bitmap(200, 200)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = "AntiAlias"
$font = New-Object System.Drawing.Font("Segoe UI Emoji", 72)
$white = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::White)
$accent = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(236, 65, 65))

# Cover image
$g.Clear([System.Drawing.Color]::FromArgb(45, 45, 70))
$g.DrawString("🎵", $font, $white, 50, 40)
$pen = New-Object System.Drawing.Pen($accent, 4)
$g.DrawEllipse($pen, 30, 30, 140, 140)
$bmp.Save("d:\AI\Trae\working\0425\resources\images\default-cover.png", [System.Drawing.Imaging.ImageFormat]::Png)
Write-Host "[OK] default-cover.png"

# Album image
$g.Clear([System.Drawing.Color]::FromArgb(60, 60, 90))
$g.DrawString("💿", $font, $white, 50, 40)
$g.DrawRectangle($pen, 20, 20, 160, 160)
$bmp.Save("d:\AI\Trae\working\0425\resources\images\default-album.png", [System.Drawing.Imaging.ImageFormat]::Png)
Write-Host "[OK] default-album.png"

# Playlist image
$g.Clear([System.Drawing.Color]::FromArgb(75, 75, 110))
$g.DrawString("📋", $font, $white, 50, 40)
$points = @(
    (New-Object System.Drawing.Point(100, 20)),
    (New-Object System.Drawing.Point(180, 80)),
    (New-Object System.Drawing.Point(150, 180)),
    (New-Object System.Drawing.Point(50, 180)),
    (New-Object System.Drawing.Point(20, 80))
)
$g.DrawPolygon($pen, $points)
$bmp.Save("d:\AI\Trae\working\0425\resources\images\default-playlist.png", [System.Drawing.Imaging.ImageFormat]::Png)
Write-Host "[OK] default-playlist.png"

$g.Dispose()
$bmp.Dispose()

Get-ChildItem "d:\AI\Trae\working\0425\resources\images\" | Select-Object Name, Length
