# Black Tide brand kit

![Black Tide banner](black-tide-banner.jpg)

A solo bounty hunt for native OpenXR and desktop.

The red disc and two wave cuts recall the setting sun, the flooded district and the trail left by a passing ship. Use the full logo on a title page and the square icon in launchers. The banner is promotional artwork. For gameplay footage, see the [gameplay video](https://youtu.be/u6DBoWiZygs).

| Asset | File |
| --- | --- |
| Windows desktop and application icon | [ICO with 10 sizes](black-tide.ico) |
| Square avatar | [1024 px PNG](black-tide-icon.png) · [SVG](black-tide-icon.svg) |
| Transparent symbol | [SVG](black-tide-mark.svg) · [256 px PNG](black-tide-mark.png) |
| Logo on dark backgrounds | [Stacked logo](black-tide-wordmark.svg) |
| Logo on light backgrounds | [SVG](black-tide-on-light.svg) |
| Wide cover | [2172 × 724 JPEG](black-tide-banner.jpg) · [Vector foreground](black-tide-cover.svg) · [Key art](black-tide-art.png) |
| Production record | [Artwork prompt](PROMPT.md) |

## Use on Windows

The source build embeds the icon in `Riftline.exe`, the launcher for the DX11 and DX12 clients. To use it on a desktop shortcut, keep the ICO in a stable folder, open the shortcut's **Properties**, choose **Change Icon** and browse to `black-tide.ico`. The file contains 16, 20, 24, 32, 40, 48, 64, 96, 128 and 256 px images.

## Colors and reproduction

Harbor black `#07151A`, warm white `#F4F1E7` and signal red `#FF3928`. The lettering needs no external font. Keep the original proportions and leave clear space around the symbol.

The SVG files are the editable vector masters. The key art is a separate raster image. Rebuild the PNG, ICO and banner from the repository root with ImageMagick 7 and SVG support in PowerShell.

```powershell
.\engine\tools\Export-Brand.ps1 -Folder .\games\black-tide\brand -Name black-tide
```

The game and SDK build from the checked-in Windows icons without ImageMagick. The project supplies these assets under its [MIT license](../../../LICENSE).
