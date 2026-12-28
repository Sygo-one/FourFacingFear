# Starts two copies of the game side by side. Run it with TestLocal.bat.

$ErrorActionPreference = 'Stop'

$Editor = 'M:\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe'
$Project = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\FourFacingFear.uproject'))

if (-not (Test-Path -LiteralPath $Editor)) {
    Write-Host "Unreal was not found: $Editor"
    exit 1
}

Add-Type @'
using System;
using System.Runtime.InteropServices;
using System.Text;

public static class GameWindow
{
    [StructLayout(LayoutKind.Sequential)]
    public struct Rect { public int Left, Top, Right, Bottom; }

    [DllImport("user32.dll")]
    public static extern bool SetProcessDPIAware();

    [DllImport("user32.dll")]
    static extern bool SystemParametersInfo(uint action, uint param, out Rect rect, uint flags);

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern int GetClassName(IntPtr window, StringBuilder name, int size);

    [DllImport("user32.dll")]
    static extern bool GetWindowRect(IntPtr window, out Rect rect);

    [DllImport("user32.dll")]
    static extern bool MoveWindow(IntPtr window, int x, int y, int width, int height, bool repaint);

    [DllImport("dwmapi.dll")]
    static extern int DwmGetWindowAttribute(IntPtr window, int attribute, out Rect rect, int size);

    // Screen without the taskbar, in pixels
    public static Rect GetWorkArea()
    {
        Rect area;
        SystemParametersInfo(0x0030, 0, out area, 0);
        return area;
    }

    // False for the loading image, which is another kind of window
    public static bool IsGame(IntPtr window)
    {
        StringBuilder name = new StringBuilder(64);
        GetClassName(window, name, name.Capacity);
        return name.ToString() == "UnrealWindow";
    }

    // Fits the visible part of the window, without the invisible borders added by Windows
    public static void Fit(IntPtr window, int x, int y, int width, int height)
    {
        Rect outer, visible;
        if (!GetWindowRect(window, out outer)) { return; }
        if (DwmGetWindowAttribute(window, 9, out visible, Marshal.SizeOf(typeof(Rect))) != 0) { visible = outer; }

        if (visible.Left == x && visible.Top == y && visible.Right == x + width && visible.Bottom == y + height) { return; }

        int left = visible.Left - outer.Left;
        int top = visible.Top - outer.Top;
        int right = outer.Right - visible.Right;
        int bottom = outer.Bottom - visible.Bottom;
        MoveWindow(window, x - left, y - top, width + left + right, height + top + bottom, true);
    }
}
'@

[void][GameWindow]::SetProcessDPIAware()
$Area = [GameWindow]::GetWorkArea()
$Width = [int][Math]::Floor(($Area.Right - $Area.Left) / 2)
$Height = $Area.Bottom - $Area.Top

$Games = @()
foreach ($Index in 0, 1) {
    $X = $Area.Left + $Index * $Width
    $Arguments = "`"$Project`" -game -nosteam -windowed -ResX=$Width -ResY=$Height -WinX=$X -WinY=$($Area.Top)"
    $Process = Start-Process -FilePath $Editor -ArgumentList $Arguments -PassThru
    $Games += [PSCustomObject]@{ Process = $Process; X = $X; FitUntil = $null }

    # Lets the first one start, so that both players get a different name
    if ($Index -eq 0) { Start-Sleep -Seconds 5 }
}

Write-Host 'Starting two games. This window closes by itself.'

# The game sets its own size while loading: keep fitting it for a few seconds
$Deadline = (Get-Date).AddMinutes(5)
while ((Get-Date) -lt $Deadline) {
    $NumPending = 0

    foreach ($Game in $Games) {
        if ($Game.Process.HasExited -or ($Game.FitUntil -and (Get-Date) -gt $Game.FitUntil)) { continue }
        $NumPending++

        $Game.Process.Refresh()
        $Window = $Game.Process.MainWindowHandle
        if ($Window -ne [IntPtr]::Zero -and [GameWindow]::IsGame($Window)) {
            if (-not $Game.FitUntil) { $Game.FitUntil = (Get-Date).AddSeconds(10) }
            [GameWindow]::Fit($Window, $Game.X, $Area.Top, $Width, $Height)
        }
    }

    if ($NumPending -eq 0) { break }
    Start-Sleep -Milliseconds 500
}
