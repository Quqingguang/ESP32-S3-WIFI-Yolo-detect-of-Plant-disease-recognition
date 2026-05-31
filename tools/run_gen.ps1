$symbols = [System.IO.File]::ReadAllText("D:\ProDemo\Final3\tools\symbols_final.txt", [System.Text.Encoding]::UTF8)
$env:SYMBOLS = $symbols
npx lv_font_conv --font "D:\ProDemo\Final3\src\font.ttf" --size 12 --bpp 1 --format lvgl --output "D:\ProDemo\Final3\src\device\cn_font.c" --symbols $env:SYMBOLS --lv-include "lvgl.h" --lv-font-name cn_font_12 --no-compress
