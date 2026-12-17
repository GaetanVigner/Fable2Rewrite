# Builds fable2.exe (Release) into out\build with Visual Studio's Clang, against the ReXGlue SDK install given by -Sdk
# and the Any360 checkout given by -Any360.
param(
    [string]$Sdk = 'F:\Crackdown\crackdown-xbox360-recompiled\tools\rexglue\win-amd64',
    [string]$Config = 'Release',
    [string]$BuildDir = 'out\build',
    [string]$Any360 = 'F:\Any360\any360',
    # FFmpeg's headers (thirdparty\FFmpeg of the ReXGlue SDK's source) for any360::sys's XMA decoder; without them the
    # audio group of the system binding stays on the runtime.
    [string]$FFmpeg = 'F:\Crackdown\ffmpeg-headers',
    [string]$Target = '',  # one target only (for example fable2_dump_image)
    [switch]$Asan  # AddressSanitizer over Any360 and the glue (use another -BuildDir)
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = "$(& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Llvm.Clang -property installationPath)".Trim()
$llvm = Join-Path $vs 'VC\Tools\Llvm\x64\bin'
$cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$ninja = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe'

# The MSVC environment (headers, libraries) for clang++.
$envLines = cmd /c "`"$(Join-Path $vs 'Common7\Tools\VsDevCmd.bat')`" -arch=amd64 -host_arch=amd64 >nul && set"
foreach ($line in $envLines) {
    if ($line -match '^([^=]+)=(.*)$') { Set-Item -LiteralPath "Env:$($Matches[1])" -Value $Matches[2] }
}

$build = Join-Path $root $BuildDir
& $cmake -S $root -B $build -G Ninja "-DCMAKE_BUILD_TYPE=$Config" `
    "-DCMAKE_CXX_COMPILER:FILEPATH=$(Join-Path $llvm 'clang++.exe')" `
    "-DCMAKE_C_COMPILER:FILEPATH=$(Join-Path $llvm 'clang.exe')" `
    "-DCMAKE_LINKER:FILEPATH=$(Join-Path $llvm 'lld-link.exe')" `
    "-DCMAKE_MAKE_PROGRAM:FILEPATH=$ninja" "-DCMAKE_PREFIX_PATH=$Sdk" `
    "-DANY360_REFERENCE_SDK=$Sdk" "-DFABLE2_ANY360_DIR=$Any360" "-DANY360_FFMPEG_INCLUDE=$FFmpeg" `
    "-DFABLE2_ASAN=$(if ($Asan) { 'ON' } else { 'OFF' })"
if ($LASTEXITCODE) { throw "CMake configure failed ($LASTEXITCODE)" }
if ($Target) { & $cmake --build $build --target $Target } else { & $cmake --build $build }
if ($LASTEXITCODE) { throw "Build failed ($LASTEXITCODE)" }
# The runtime next to the executable.
Copy-Item (Join-Path $Sdk 'bin\rexruntime.dll'), (Join-Path $Sdk 'bin\rexgpu-xenos.dll') $build -Force
Write-Host "Built $(Join-Path $build 'fable2.exe')"
