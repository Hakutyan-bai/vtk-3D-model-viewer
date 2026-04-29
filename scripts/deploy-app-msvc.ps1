$ErrorActionPreference = "Stop"

$appDir = "F:\VTK-Project\build-app-msvc\Release"
$appExe = Join-Path $appDir "ModelScope3D.exe"
$qtBin = "C:\Qt\6.11.0\msvc2022_64\bin"
$vtkBin = "F:\VTK-Project\vtk-build-msvc\bin\Release"

if (-not (Test-Path $appExe)) {
  throw "Application executable not found: $appExe"
}

& (Join-Path $qtBin "windeployqt.exe") `
  --release `
  --compiler-runtime `
  --no-translations `
  $appExe

Get-ChildItem $vtkBin -Filter "*.dll" | ForEach-Object {
  Copy-Item $_.FullName -Destination $appDir -Force
}
