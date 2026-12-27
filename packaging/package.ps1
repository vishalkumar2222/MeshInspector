# Makes a download for people without Qt, VTK or Visual Studio:
#   build/release/MeshInspector-<version>-win64.zip   attach this to a GitHub release
#   build/release/repository/                         files for the public repository
# Neither contains source code. Nothing is uploaded.
param([string]$Version = '0.1.0')
$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot
$build = Join-Path $root 'build'
$bin = Join-Path $build 'bin\Release'
$release = Join-Path $build 'release'
$name = "MeshInspector-$Version-win64"
$app = Join-Path $release $name
$repository = Join-Path $release 'repository'

function Get-CachePath($variable) {
    $line = Select-String -Path (Join-Path $build 'CMakeCache.txt') -Pattern "^${variable}:[^=]*=(.+)$"
    if (-not $line) { throw "$variable is not in CMakeCache.txt. Run: cmake --preset default" }
    $line.Matches[0].Groups[1].Value
}

cmake --build $build --config Release --parallel --target MeshInspector
if ($LASTEXITCODE -ne 0) { throw 'The build failed.' }

# These folders hold only what this script put there.
foreach ($folder in $app, $repository) {
    if (Test-Path $folder) { Remove-Item $folder -Recurse -Force }
}
New-Item -ItemType Directory -Force $app, $repository, "$app\licenses\Qt" | Out-Null

# The application. The Direct3D compiler and the software OpenGL DLL are not needed.
Copy-Item "$bin\MeshInspector.exe", "$bin\Qt6*.dll", "$bin\vtk*.dll" $app
foreach ($plugin in 'platforms\qwindows.dll', 'styles\qmodernwindowsstyle.dll',
                    'iconengines\qsvgicon.dll', 'imageformats\qsvg.dll') {
    New-Item -ItemType Directory -Force (Split-Path "$app\$plugin") | Out-Null
    Copy-Item "$bin\$plugin" "$app\$plugin"
}

# The C++ runtime, so that nothing has to be installed.
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$studio = & $vswhere -latest -prerelease -products * -property installationPath
$runtime = Get-ChildItem "$studio\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory |
    Sort-Object FullName | Select-Object -Last 1
if (-not $runtime) { throw 'The Visual C++ runtime files were not found.' }
Copy-Item "$($runtime.FullName)\*.dll" $app

# Licenses and samples.
Copy-Item "$root\LICENSE" "$app\LICENSE.txt"
$qt = (Resolve-Path "$(Get-CachePath 'Qt6_DIR')\..\..\..").Path
$vtk = (Resolve-Path "$(Get-CachePath 'VTK_DIR')\..\..\..").Path
Copy-Item (Join-Path $qt '..\..\Licenses\LICENSE') "$app\licenses\Qt"
Copy-Item "$qt\sbom\qtbase-*.spdx", "$qt\sbom\qtsvg-*.spdx" "$app\licenses\Qt" -Exclude '*.source.spdx'
Copy-Item "$vtk\share\licenses\VTK" "$app\licenses\VTK" -Recurse
Copy-Item "$PSScriptRoot\THIRD-PARTY-NOTICES.txt", "$PSScriptRoot\samples" $app -Recurse

Compress-Archive $app "$app.zip" -Force
Copy-Item "$PSScriptRoot\README.md", "$PSScriptRoot\THIRD-PARTY-NOTICES.txt", "$PSScriptRoot\images" $repository -Recurse

$size = [math]::Round((Get-Item "$app.zip").Length / 1MB, 1)
Write-Host "Made $app.zip ($size MB)"
Write-Host "SHA-256: $((Get-FileHash "$app.zip" -Algorithm SHA256).Hash)"
