$ErrorActionPreference = 'Stop'
$demoRoot = $PSScriptRoot
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install Visual Studio C++ desktop build tools and a Windows SDK.' }
$devcmd = Join-Path $vs 'Common7\Tools\VsDevCmd.bat'
$out = Join-Path $demoRoot '..\dist'
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $demoRoot
try {
  $command = 'call "{0}" -arch=x64 -host_arch=x64 >nul && cl /nologo /std:c++17 /EHsc /O2 /MT /utf-8 /I vendor\imgui /I vendor\imgui\backends src\main.cpp src\ui.cpp vendor\imgui\imgui.cpp vendor\imgui\imgui_draw.cpp vendor\imgui\imgui_tables.cpp vendor\imgui\imgui_widgets.cpp vendor\imgui\backends\imgui_impl_win32.cpp vendor\imgui\backends\imgui_impl_dx11.cpp /Fe:"{1}\ScreenshotUI.exe" /link /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup d3d11.lib dxgi.lib d3dcompiler.lib dwmapi.lib' -f $devcmd,$out
  $batch = Join-Path $demoRoot "build-local.cmd"
  [System.IO.File]::WriteAllText($batch, "@echo off`r`n" + $command + "`r`n")
  & $env:ComSpec /d /c $batch
  if ($LASTEXITCODE -ne 0) { throw 'C++ build failed.' }
} finally { Pop-Location }
