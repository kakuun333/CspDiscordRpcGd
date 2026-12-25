#Requires -Version 5.1

<#
.SYNOPSIS
    Build and export CspDiscordRpcGd interactively or without prompts.
.DESCRIPTION
    Run without arguments for the interactive menu. Pass -NonInteractive
    to supply stable named options for automation and AI agents. In this
    mode, missing prerequisites and occupied export files are errors.
    Exports are written to Export/<Platform>/<Architecture>/<Configuration>/.
    CMake build trees are stored in Extensions/CspDiscordRpcGdCpp/Build/CMake/<Generator>/<Platform>/<Architecture>/<Configuration>/.
    GDExtension artifacts are stored in Extensions/CspDiscordRpcGdCpp/Build/<Platform>/<Architecture>/<Configuration>/.
.PARAMETER NonInteractive
    Disable all input prompts and use the provided options or defaults.
.PARAMETER Operation
    BuildAndExport, BuildOnly, RebuildGodotCpp, or CleanAndExport.
.PARAMETER Platform
    Windows or macOS. Defaults to the current operating system. Linux is not implemented.
.PARAMETER Configuration
    Release (default) or Debug. RebuildGodotCpp always builds both variants.
.PARAMETER GodotPath
    Path to the Godot executable. Defaults to GODOT_PATH, then PATH.
.PARAMETER GodotCppRebuildMode
    Clean (default) or Incremental, for the standalone RebuildGodotCpp operation.
.PARAMETER DebugSymbolsForRelease
    Include debugging symbols when explicitly rebuilding the Release godot-cpp library.
.PARAMETER MacOSArchitecture
    universal (default), x86_64, or arm64 for standalone macOS godot-cpp builds.
.PARAMETER MacOSDeploymentTarget
    Minimum macOS version for an explicit macOS godot-cpp rebuild. Defaults to 10.15.
.EXAMPLE
    .\Scripts\BuildProject.ps1
.EXAMPLE
    .\Scripts\BuildProject.ps1 -NonInteractive -Platform Windows -Operation BuildOnly -Configuration Debug
.EXAMPLE
    .\Scripts\BuildProject.ps1 -NonInteractive -Platform Windows -Operation BuildAndExport -Configuration Release -GodotPath "C:\Godot\godot.exe"
#>
[CmdletBinding()]
param(
    [switch]$NonInteractive,

    [ValidateSet("Windows", "macOS", "Linux")]
    [string]$Platform,

    [ValidateSet("BuildAndExport", "BuildOnly", "RebuildGodotCpp", "CleanAndExport")]
    [string]$Operation = "BuildAndExport",

    [ValidateSet("Release", "Debug")]
    [string]$Configuration = "Release",

    [ValidateRange(1, 1024)]
    [int]$Jobs = [Environment]::ProcessorCount,

    [string]$GodotPath = $env:GODOT_PATH,

    [string]$CMakeGenerator,

    [string]$CMakeToolchainFile,

    [ValidateSet("Clean", "Incremental")]
    [string]$GodotCppRebuildMode = "Clean",

    [switch]$DebugSymbolsForRelease,

    [ValidateSet("universal", "x86_64", "arm64")]
    [string]$MacOSArchitecture = "universal",

    [ValidatePattern('^\d+\.\d+(\.\d+)?$')]
    [string]$MacOSDeploymentTarget = "10.15"
)

$ErrorActionPreference = "Stop"
$automationOptions = @("Platform", "Operation", "Configuration", "Jobs", "GodotPath", "CMakeGenerator", "CMakeToolchainFile", "GodotCppRebuildMode", "DebugSymbolsForRelease", "MacOSArchitecture", "MacOSDeploymentTarget")
if (-not $NonInteractive -and @($PSBoundParameters.Keys | Where-Object { $_ -in $automationOptions }).Count -gt 0) {
    throw "Named build options require -NonInteractive. Run without arguments for the interactive menu."
}
$projectRoot = Split-Path -Parent $PSScriptRoot
$exportRoot = Join-Path $projectRoot "Export"
$extensionRoot = Join-Path $projectRoot "Extensions/CspDiscordRpcGdCpp"
$extensionBuildRoot = Join-Path $extensionRoot "Build"
$godotCppRoot = Join-Path $extensionRoot "Dependencies/godot-cpp"
$projectBin = Join-Path $projectRoot "bin"

function Read-InteractiveInput {
    param([string]$Prompt)
    if ($NonInteractive) {
        throw "Unexpected input prompt in non-interactive mode: $Prompt"
    }
    return Read-Host $Prompt
}
function Read-MenuChoice {
    param(
        [string]$Title,
        [string[]]$Options,
        [int]$Default = 1
    )

    Write-Host ""
    Write-Host $Title -ForegroundColor Cyan
    for ($i = 0; $i -lt $Options.Count; $i++) {
        $number = $i + 1
        $marker = if ($number -eq $Default) { " [default]" } else { "" }
        Write-Host "  $number) $($Options[$i])$marker"
    }
    Write-Host "  0) Cancel"

    while ($true) {
        $answer = (Read-InteractiveInput "Select [$Default]").Trim()
        if (-not $answer) { return $Default }
        $number = 0
        if ([int]::TryParse($answer, [ref]$number) -and $number -ge 0 -and $number -le $Options.Count) {
            return $number
        }
        Write-Host "Invalid choice. Enter a number from 0 to $($Options.Count)." -ForegroundColor Yellow
    }
}

function Resolve-GodotExecutable {
    param([string]$Executable)

    $command = Get-Command $Executable -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $command) { return }

    # Official Windows builds ship a console wrapper beside the GUI executable.
    # Prefer it for CLI output, even if the user selects the GUI executable.
    if ($env:OS -eq "Windows_NT" -and $command.Source -match '\.exe$' -and $command.Source -notmatch '_console\.exe$') {
        $consolePath = Join-Path (Split-Path -Parent $command.Source) ([IO.Path]::GetFileNameWithoutExtension($command.Source) + "_console.exe")
        if (Test-Path -LiteralPath $consolePath -PathType Leaf) {
            return Get-Command $consolePath -CommandType Application -ErrorAction Stop | Select-Object -First 1
        }
    }

    return $command
}

function Find-GodotExecutable {
    param([string]$PreferredPath)

    if ($PreferredPath) {
        $found = Resolve-GodotExecutable $PreferredPath
        if ($found) { return $found }
    }

    foreach ($name in @("godot_console", "godot4_console", "godot", "godot4")) {
        $found = Resolve-GodotExecutable $name
        if ($found) { return $found }
    }
}

function Invoke-GodotExport {
    param(
        [string]$Executable,
        [string[]]$CommandArguments
    )

    if ($env:OS -eq "Windows_NT") {
        # GUI-subsystem executables may return control to PowerShell before exit.
        # Start-Process waits for the process and its children instead of relying on
        # the call operator or a potentially stale LASTEXITCODE.
        $argumentLine = ($CommandArguments | ForEach-Object {
            '"' + ($_ -replace '(\\+)$', '$1$1') + '"'
        }) -join ' '
        $process = Start-Process -FilePath $Executable -ArgumentList $argumentLine -NoNewWindow -Wait -PassThru
        if ($process.ExitCode -ne 0) {
            throw "Godot export failed with exit code $($process.ExitCode)."
        }
    } else {
        Invoke-CheckedCommand $Executable $CommandArguments "Godot export"
    }
}

function Wait-ForExportToBeAvailable {
    param([string]$OutputPath)

    if ($env:OS -ne "Windows_NT" -or [IO.Path]::GetExtension($OutputPath) -ne ".exe") {
        return $true
    }

    $processName = [IO.Path]::GetFileNameWithoutExtension($OutputPath)
    while ($true) {
        $running = @(Get-Process -Name $processName -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $OutputPath })
        if ($running.Count -eq 0) {
            return $true
        }

        if ($NonInteractive) {
            throw "The exported application is still running: $OutputPath. Close it before exporting."
        }
        Write-Host "The exported application is still running: $OutputPath" -ForegroundColor Yellow
        Write-Host "Close the application before overwriting it. The script will not terminate it automatically."
        $answer = Read-InteractiveInput "Press Enter to retry, or 0 to cancel"
        if ($null -eq $answer -or $answer.Trim() -eq "0") {
            return $false
        }
    }
}
function Read-ToolchainFile {
    param([bool]$Required)

    if ($Required) {
        Write-Host "Cross-compiling requires a CMake toolchain file and matching godot-cpp libraries." -ForegroundColor Yellow
    }

    while ($true) {
        $prompt = if ($Required) { "CMake toolchain file (0 to cancel)" } else { "CMake toolchain file (Enter for none, 0 to cancel)" }
        $answer = (Read-InteractiveInput $prompt).Trim().Trim('"')
        if ($answer -eq "0") { return $null }
        if (-not $answer -and -not $Required) { return "" }
        if ($answer -and (Test-Path -LiteralPath $answer -PathType Leaf)) {
            return (Resolve-Path -LiteralPath $answer).Path
        }
        Write-Host "Toolchain file not found. Enter a valid file path." -ForegroundColor Yellow
    }
}
function Invoke-CheckedCommand {
    param(
        [string]$Executable,
        [string[]]$CommandArguments,
        [string]$Description
    )

    & $Executable @CommandArguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Description failed with exit code $LASTEXITCODE."
    }
}

function Get-TargetArchitecture {
    param([string]$TargetPlatform)

    if ($TargetPlatform -eq "macos") { return "universal" }
    return "x86_64"
}

function Get-GodotCppLibraryPaths {
    param([string]$TargetPlatform, [string]$TargetConfiguration, [string]$Architecture)

    $target = "template_$($TargetConfiguration.ToLowerInvariant())"
    $libraryDirectory = Join-Path $godotCppRoot "bin"
    foreach ($prefix in @("libgodot-cpp", "godot-cpp")) {
        foreach ($suffix in @("", ".dev")) {
            foreach ($extension in @(".lib", ".a")) {
                Join-Path $libraryDirectory "$prefix.$TargetPlatform.$target$suffix.$Architecture$extension"
            }
        }
    }
}

function Test-GodotCppLibrary {
    param([string]$TargetPlatform, [string]$TargetConfiguration, [string]$Architecture)

    foreach ($path in (Get-GodotCppLibraryPaths $TargetPlatform $TargetConfiguration $Architecture)) {
        if (Test-Path -LiteralPath $path -PathType Leaf) { return $true }
    }
    return $false
}

function Get-GodotCppSConsArguments {
    param(
        [string]$TargetPlatform,
        [string]$Architecture,
        [string]$Variant,
        [bool]$ReleaseDebugSymbols,
        [string]$DeploymentTarget
    )

    $isDebug = $Variant -eq "Debug"
    $sconsArgs = @(
        "platform=$TargetPlatform",
        "arch=$Architecture",
        "target=template_$($Variant.ToLowerInvariant())",
        "dev_build=$(if ($isDebug) { 'yes' } else { 'no' })",
        "debug_symbols=$(if ($isDebug -or $ReleaseDebugSymbols) { 'yes' } else { 'no' })",
        "use_static_cpp=yes",
        "-j$Jobs"
    )
    if ($TargetPlatform -eq "macos") {
        $sconsArgs += "macos_deployment_target=$DeploymentTarget"
    }
    return $sconsArgs
}

function Initialize-GodotCpp {
    param(
        [string]$TargetPlatform,
        [string]$Architecture,
        [bool]$CrossCompile,
        [switch]$ForceBuild,
        [switch]$Clean,
        [bool]$ReleaseDebugSymbols = $false,
        [string]$DeploymentTarget = "10.15"
    )

    # Multi-config CMake generators need both variants, and the editor uses Debug.
    # Explicit rebuilds also build both variants, as in the old standalone script.
    $variantsToBuild = @()
    foreach ($variant in @("Debug", "Release")) {
        $hasLibrary = Test-GodotCppLibrary $TargetPlatform $variant $Architecture
        $hasBindings = Test-Path -LiteralPath (Join-Path $godotCppRoot "gen/include/godot_cpp/classes/object.hpp") -PathType Leaf
        if (-not $ForceBuild -and $hasLibrary -and $hasBindings) {
            Write-Host "Using existing godot-cpp ($TargetPlatform/$Architecture/$variant)."
            continue
        }
        if ($CrossCompile -and -not $ForceBuild) {
            throw "Missing godot-cpp library or bindings for $TargetPlatform/$Architecture/$variant. Select 'Rebuild godot-cpp only' and use a matching SCons cross-compiler."
        }
        $variantsToBuild += $variant
    }
    if ($variantsToBuild.Count -eq 0) { return }

    $scons = Get-Command scons -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $scons) {
        throw "SCons is required to build godot-cpp. Install SCons and add it to PATH."
    }

    $previousEnvironment = $null
    try {
        if ($TargetPlatform -eq "windows" -and $hostPlatform -eq "windows" -and -not $CrossCompile -and -not $env:CC -and -not $env:CXX) {
            if (-not (Get-Command cl -CommandType Application -ErrorAction SilentlyContinue)) {
                $devCmd = Get-VisualStudioDevCmd
                if ($devCmd) {
                    Write-Host "Initializing Visual Studio x64 build environment..."
                    $previousEnvironment = Enter-MsvcEnvironment $devCmd
                }
            }
        }

        Push-Location $godotCppRoot
        try {
            if ($Clean) {
                # Clean only selected-platform SCons targets, not the other
                # platforms' static libraries or the entire shared bin directory.
                foreach ($variant in $variantsToBuild) {
                    $sconsArgs = @(Get-GodotCppSConsArguments $TargetPlatform $Architecture $variant $ReleaseDebugSymbols $DeploymentTarget)
                    Write-Host "Cleaning godot-cpp ($TargetPlatform/$Architecture/$variant)..."
                    Invoke-CheckedCommand $scons.Source ($sconsArgs + "--clean") "godot-cpp $variant clean"

                    # Remove alternate matching library flavors left by older builds
                    # so CMake cannot pick a stale non-dev or dev library.
                    foreach ($libraryPath in (Get-GodotCppLibraryPaths $TargetPlatform $variant $Architecture)) {
                        if (Test-Path -LiteralPath $libraryPath -PathType Leaf) {
                            Remove-Item -LiteralPath $libraryPath -Force
                        }
                    }
                }
            }

            foreach ($variant in $variantsToBuild) {
                $sconsArgs = @(Get-GodotCppSConsArguments $TargetPlatform $Architecture $variant $ReleaseDebugSymbols $DeploymentTarget)
                Write-Host "Building godot-cpp ($TargetPlatform/$Architecture/$variant)..."
                Invoke-CheckedCommand $scons.Source $sconsArgs "godot-cpp $variant build"
                if (-not (Test-GodotCppLibrary $TargetPlatform $variant $Architecture)) {
                    throw "SCons did not produce the expected godot-cpp $variant library."
                }
            }
        }
        finally {
            Pop-Location
        }
    }
    finally {
        if ($previousEnvironment) {
            foreach ($name in $previousEnvironment.Keys) {
                [Environment]::SetEnvironmentVariable($name, $previousEnvironment[$name], "Process")
            }
        }
    }
}

function Get-VisualStudioDevCmd {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio/Installer/vswhere.exe"
    if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) { return }

    $installations = @(& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
    $installationPath = $installations | Select-Object -First 1
    if ($LASTEXITCODE -ne 0 -or -not $installationPath) { return }

    $devCmd = Join-Path $installationPath "Common7/Tools/VsDevCmd.bat"
    if (Test-Path -LiteralPath $devCmd -PathType Leaf) { return $devCmd }
}

function Enter-MsvcEnvironment {
    param([string]$DevCmd)

    $previousEnvironment = @{}
    $batchPath = Join-Path ([IO.Path]::GetTempPath()) ("csp-export-vs-" + [guid]::NewGuid().ToString("N") + ".cmd")

    try {
        @(
            "@echo off",
            ('call "{0}" -arch=x64 -host_arch=x64 >nul' -f $DevCmd),
            "if errorlevel 1 exit /b 1",
            "set"
        ) | Set-Content -LiteralPath $batchPath -Encoding ascii

        $environmentLines = & $env:ComSpec /d /c $batchPath
        if ($LASTEXITCODE -ne 0) {
            throw "Visual Studio developer environment initialization failed."
        }

        foreach ($line in $environmentLines) {
            if ($line -match '^([^=]+)=(.*)$') {
                $name = $Matches[1]
                $value = $Matches[2]
                $oldValue = [Environment]::GetEnvironmentVariable($name, "Process")
                if ($oldValue -cne $value) {
                    $previousEnvironment[$name] = $oldValue
                    [Environment]::SetEnvironmentVariable($name, $value, "Process")
                }
            }
        }
    }
    finally {
        Remove-Item -LiteralPath $batchPath -Force -ErrorAction SilentlyContinue
    }
    return $previousEnvironment
}

function Resolve-CMakeGenerator {
    param([string]$RequestedGenerator)

    $generatorName = if ($RequestedGenerator) { $RequestedGenerator } else { $env:CMAKE_GENERATOR }
    if (-not $generatorName) {
        $helpLines = @(& $cmake.Source --help)
        if ($LASTEXITCODE -ne 0) {
            throw "Unable to determine the default CMake generator."
        }
        foreach ($line in $helpLines) {
            if ($line -match '^\s*\*\s+(.+?)\s*=') {
                $generatorName = $Matches[1]
                break
            }
        }
        if (-not $generatorName) {
            throw "Unable to determine the default CMake generator. Specify -CMakeGenerator."
        }
    }

    # CMake also accepts Visual Studio names without the year suffix. Resolve
    # them to the full generator name so CMake and the script use the same path.
    if ($generatorName -match '^Visual Studio \d+$') {
        $capabilities = & $cmake.Source -E capabilities | ConvertFrom-Json
        if ($LASTEXITCODE -ne 0) {
            throw "Unable to query CMake generator names."
        }
        $fullName = $capabilities.generators.name | Where-Object { $_ -like "$generatorName *" } | Select-Object -First 1
        if ($fullName) { $generatorName = $fullName }
    }

    return $generatorName
}

function Build-GdExtension {
    param(
        [string]$TargetPlatform,
        [string]$TargetConfiguration,
        [string]$Generator,
        [string]$ToolchainFile,
        [switch]$CleanBuild,
        [string]$DeploymentTarget = "10.15"
    )

    $architecture = Get-TargetArchitecture $TargetPlatform
    $crossCompile = $TargetPlatform -ne $hostPlatform -or [bool]$ToolchainFile

    $previousEnvironment = $null
    try {
        # Prefer Ninja with MSVC on Windows when available. Load the developer
        # environment automatically, without requiring a Developer PowerShell.
        if ($TargetPlatform -eq "windows" -and -not $crossCompile -and -not $env:CC -and -not $env:CXX) {
            $requestedGenerator = if ($Generator) { $Generator } else { $env:CMAKE_GENERATOR }
            $ninjaAvailable = Get-Command ninja -CommandType Application -ErrorAction SilentlyContinue
            if ($ninjaAvailable -and (-not $requestedGenerator -or $requestedGenerator -like "Ninja*")) {
                $msvcAvailable = Get-Command cl -CommandType Application -ErrorAction SilentlyContinue
                if (-not $msvcAvailable) {
                    $devCmd = Get-VisualStudioDevCmd
                    if ($devCmd) {
                        Write-Host "Initializing Visual Studio x64 build environment..."
                        $previousEnvironment = Enter-MsvcEnvironment $devCmd
                        $msvcAvailable = Get-Command cl -CommandType Application -ErrorAction SilentlyContinue
                    }
                }
                if ($msvcAvailable -and -not $requestedGenerator) {
                    $Generator = "Ninja"
                }
            }
        }

        Initialize-GodotCpp $TargetPlatform $architecture $crossCompile -DeploymentTarget $DeploymentTarget

        $Generator = Resolve-CMakeGenerator $Generator
        $platformKey = switch ($TargetPlatform) {
            "windows" { "Windows" }
            "linux"   { "Linux" }
            "macos"   { "macOS" }
        }
        $generatorKey = $Generator -replace '[^a-zA-Z0-9_.-]', '-'
        $buildKey = "$platformKey/$architecture/$TargetConfiguration"
        $buildDirectory = Join-Path $extensionBuildRoot "CMake/$generatorKey/$buildKey"
        $libraryDirectory = Join-Path $extensionBuildRoot $buildKey

        # A generator/platform/architecture/configuration has one build tree. If the
        # toolchain changes, replace the cached configuration and rebuild.
        $resetBuild = [bool]$CleanBuild
        $cachePath = Join-Path $buildDirectory "CMakeCache.txt"
        if (-not $resetBuild -and (Test-Path -LiteralPath $cachePath -PathType Leaf)) {
            $cachedToolchain = Select-String -LiteralPath $cachePath -Pattern '^CMAKE_TOOLCHAIN_FILE:[^=]+=(.*)$' | Select-Object -First 1
            $previousToolchain = if ($cachedToolchain) { $cachedToolchain.Matches[0].Groups[1].Value } else { "" }
            $nextToolchain = if ($ToolchainFile) { $ToolchainFile } else { $env:CMAKE_TOOLCHAIN_FILE }
            if (([string]$previousToolchain).Replace('\', '/') -cne ([string]$nextToolchain).Replace('\', '/')) {
                Write-Host "CMake toolchain changed; refreshing the build tree." -ForegroundColor Yellow
                $resetBuild = $true
            }
        }
        $configureArgs = @(
            "-S", $extensionRoot,
            "-B", $buildDirectory,
            "-U", "GODOT_CPP_LIB_DEBUG",
            "-U", "GODOT_CPP_LIB_RELEASE",
            "-DCMAKE_BUILD_TYPE=$TargetConfiguration",
            "-DGODOT_PROJECT_BIN_DIR=$projectBin"
        )

        $configureArgs += @("-G", $Generator)
        if ($TargetPlatform -eq "windows" -and $Generator -like "Visual Studio*") {
            $configureArgs += @("-A", "x64")
        }
        if ($ToolchainFile) {
            $configureArgs += "-DCMAKE_TOOLCHAIN_FILE=$ToolchainFile"
        }
        if ($TargetPlatform -eq "macos") {
            $configureArgs += @("-DCMAKE_OSX_ARCHITECTURES=x86_64;arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=$DeploymentTarget")
        }

        if ($resetBuild) { $configureArgs += "--fresh" }

        Write-Host "Configuring C++ GDExtension ($TargetPlatform/$TargetConfiguration)..."
        Invoke-CheckedCommand $cmake.Source $configureArgs "CMake configure"

        Write-Host "Building C++ GDExtension ($TargetPlatform/$TargetConfiguration)..."
        $buildArgs = @(
            "--build", $buildDirectory,
            "--config", $TargetConfiguration,
            "--target", "CspDiscordRpcGdCppArtifacts",
            "--parallel", "$Jobs"
        )
        if ($resetBuild) { $buildArgs += "--clean-first" }
        Invoke-CheckedCommand $cmake.Source $buildArgs "CMake build"

        $extension = switch ($TargetPlatform) {
            "windows" { ".dll" }
            "linux"   { ".so" }
            "macos"   { ".dylib" }
        }
        $libraryName = "CspDiscordRpcGdCpp.$TargetPlatform.$($TargetConfiguration.ToLowerInvariant()).$architecture$extension"
        $libraryPath = Join-Path $libraryDirectory $libraryName

        if (-not (Test-Path -LiteralPath $libraryPath -PathType Leaf)) {
            throw "CMake did not produce the expected GDExtension library: $libraryPath"
        }

        Write-Host "GDExtension built: $libraryPath"

        # The artifacts target republishes the library even when the generator
        # did not need to relink, so both destinations must now exist.
        $deployedLibrary = Join-Path $projectBin $libraryName
        if (-not (Test-Path -LiteralPath $deployedLibrary -PathType Leaf)) {
            throw "CMake did not deploy the expected GDExtension library: $deployedLibrary"
        }
        Write-Host "GDExtension ready: $deployedLibrary"
    }
    finally {
        if ($previousEnvironment) {
            foreach ($name in $previousEnvironment.Keys) {
                [Environment]::SetEnvironmentVariable($name, $previousEnvironment[$name], "Process")
            }
        }
    }
}

if (-not (Test-Path -LiteralPath (Join-Path $projectRoot "project.godot") -PathType Leaf)) {
    throw "project.godot was not found in $projectRoot."
}

if ($env:OS -eq "Windows_NT") {
    $hostPlatform = "windows"
} elseif ($IsMacOS) {
    $hostPlatform = "macos"
} elseif ($IsLinux) {
    $hostPlatform = "linux"
} else {
    throw "Unsupported build host."
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host " CspDiscordRpcGd - Build & Export" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

$platformOptions = @("Windows", "macOS", "Linux")
$defaultPlatform = switch ($hostPlatform) {
    "windows" { 1 }
    "macos"   { 2 }
    "linux"   { 3 }
}

$operationOptions = @(
    "Build C++ GDExtension and export Godot project",
    "Build C++ GDExtension only",
    "Rebuild godot-cpp only",
    "Clean and rebuild everything, then export"
)
$operationNames = @("BuildAndExport", "BuildOnly", "RebuildGodotCpp", "CleanAndExport")

if ($NonInteractive) {
    if (-not $Platform) { $Platform = $platformOptions[$defaultPlatform - 1] }
    # ValidateSet accepts case-insensitive input; use canonical directory names.
    $Platform = $platformOptions | Where-Object { $_ -eq $Platform }
    if ($Platform -eq "Linux") {
        throw "Linux builds are not implemented."
    }
    $Configuration = @("Release", "Debug") | Where-Object { $_ -eq $Configuration }
    $operationIndex = switch ($Operation) {
        "BuildAndExport"    { 1 }
        "BuildOnly"         { 2 }
        "RebuildGodotCpp"   { 3 }
        "CleanAndExport"    { 4 }
    }
} else {
    $menuDefaultPlatform = if ($hostPlatform -eq "linux") { 1 } else { $defaultPlatform }
    while ($true) {
        $selection = Read-MenuChoice "Select target platform:" @("Windows (x86_64)", "macOS (Universal)", "Linux (not implemented)") $menuDefaultPlatform
        if ($selection -eq 0) { Write-Host "Cancelled."; return }
        $Platform = $platformOptions[$selection - 1]
        if ($Platform -ne "Linux") { break }
        Write-Host "Linux builds are not implemented. Select another platform." -ForegroundColor Yellow
    }

    $operationIndex = Read-MenuChoice "Select operation:" $operationOptions
    if ($operationIndex -eq 0) { Write-Host "Cancelled."; return }
    $Operation = $operationNames[$operationIndex - 1]
}

$targetPlatform = $Platform.ToLowerInvariant()
$GodotCppOnly = $operationIndex -eq 3
$CleanAndExport = $operationIndex -eq 4
$RebuildGodotCpp = $GodotCppOnly -or $CleanAndExport
$BuildOnly = $operationIndex -eq 2 -or $GodotCppOnly

$GodotCppArchitecture = Get-TargetArchitecture $targetPlatform
$CleanGodotCpp = $CleanAndExport -or ($GodotCppOnly -and $GodotCppRebuildMode -eq "Clean")
$customize = $false

if ($NonInteractive) {
    if ($GodotCppOnly -and $PSBoundParameters.ContainsKey("Configuration")) {
        throw "RebuildGodotCpp always builds Debug and Release; omit -Configuration."
    }
    if (-not $GodotCppOnly -and $PSBoundParameters.ContainsKey("GodotCppRebuildMode")) {
        throw "-GodotCppRebuildMode is only valid with -Operation RebuildGodotCpp."
    }
    if (-not $RebuildGodotCpp -and $DebugSymbolsForRelease) {
        throw "-DebugSymbolsForRelease requires -Operation RebuildGodotCpp or CleanAndExport."
    }
    if ($GodotCppOnly -and ($CMakeGenerator -or $CMakeToolchainFile)) {
        throw "RebuildGodotCpp uses SCons, not CMake; omit -CMakeGenerator and -CMakeToolchainFile."
    }
    if ($PSBoundParameters.ContainsKey("MacOSArchitecture") -and ($targetPlatform -ne "macos" -or -not $GodotCppOnly)) {
        throw "-MacOSArchitecture is only valid with -Platform macOS -Operation RebuildGodotCpp."
    }
    if ($PSBoundParameters.ContainsKey("MacOSDeploymentTarget") -and ($targetPlatform -ne "macos" -or -not $RebuildGodotCpp)) {
        throw "-MacOSDeploymentTarget requires a macOS godot-cpp rebuild."
    }
    if ($GodotCppOnly -and $targetPlatform -eq "macos") {
        $GodotCppArchitecture = $MacOSArchitecture
    }

    if (-not $GodotCppOnly -and $targetPlatform -ne $hostPlatform -and -not $CMakeToolchainFile) {
        throw "Cross-compiling $Platform from $hostPlatform requires -CMakeToolchainFile and a compatible godot-cpp library."
    }
    if ($CMakeToolchainFile) {
        if (-not (Test-Path -LiteralPath $CMakeToolchainFile -PathType Leaf)) {
            throw "CMake toolchain file not found: $CMakeToolchainFile"
        }
        $CMakeToolchainFile = (Resolve-Path -LiteralPath $CMakeToolchainFile).Path
    }
} else {
    if (-not $GodotCppOnly) {
        $selection = Read-MenuChoice "Select build type:" @("Release", "Debug")
        if ($selection -eq 0) { Write-Host "Cancelled."; return }
        $Configuration = @("Release", "Debug")[$selection - 1]
    }

    if ($GodotCppOnly) {
        $selection = Read-MenuChoice "Select godot-cpp rebuild mode:" @("Clean and rebuild Debug + Release", "Incremental rebuild (keep existing build cache)")
        if ($selection -eq 0) { Write-Host "Cancelled."; return }
        $CleanGodotCpp = $selection -eq 1
    }

    $selection = Read-MenuChoice "Build settings:" @("Automatic (recommended)", "Customize")
    if ($selection -eq 0) { Write-Host "Cancelled."; return }
    $customize = $selection -eq 2

    if ($customize) {
        while ($true) {
            $answer = (Read-InteractiveInput "Parallel build jobs [$Jobs]").Trim()
            if (-not $answer) { break }
            $number = 0
            if ([int]::TryParse($answer, [ref]$number) -and $number -ge 1 -and $number -le 1024) {
                $Jobs = $number
                break
            }
            Write-Host "Enter a number from 1 to 1024." -ForegroundColor Yellow
        }
        if (-not $GodotCppOnly) {
            $CMakeGenerator = (Read-InteractiveInput "CMake generator (Enter for automatic)").Trim()
        }

        if ($RebuildGodotCpp) {
            $selection = Read-MenuChoice "Include debug symbols in the godot-cpp Release library?" @("No", "Yes")
            if ($selection -eq 0) { Write-Host "Cancelled."; return }
            $DebugSymbolsForRelease = $selection -eq 2

            if ($targetPlatform -eq "macos") {
                if ($GodotCppOnly) {
                    $selection = Read-MenuChoice "Select macOS godot-cpp architecture:" @("Universal (x86_64 + arm64)", "x86_64", "arm64")
                    if ($selection -eq 0) { Write-Host "Cancelled."; return }
                    $GodotCppArchitecture = @("universal", "x86_64", "arm64")[$selection - 1]
                }
                while ($true) {
                    $answer = (Read-InteractiveInput "macOS deployment target [$MacOSDeploymentTarget]").Trim()
                    if (-not $answer) { break }
                    if ($answer -match '^\d+\.\d+(\.\d+)?$') {
                        $MacOSDeploymentTarget = $answer
                        break
                    }
                    Write-Host "Enter a version such as 10.15 or 11.0." -ForegroundColor Yellow
                }
            }
        }
    }

    if (-not $GodotCppOnly -and ($targetPlatform -ne $hostPlatform -or $customize)) {
        $selectedToolchain = Read-ToolchainFile ($targetPlatform -ne $hostPlatform)
        if ($null -eq $selectedToolchain) { Write-Host "Cancelled."; return }
        $CMakeToolchainFile = $selectedToolchain
    }
}

if ($CMakeToolchainFile -and -not $CMakeGenerator) {
    $CMakeGenerator = "Ninja"
}

if ($RebuildGodotCpp -and ($targetPlatform -ne $hostPlatform -or $CMakeToolchainFile)) {
    Write-Host "Cross-compiling godot-cpp requires compatible SCons compiler tools; CMake toolchain files do not configure SCons." -ForegroundColor Yellow
}

$dependencyFiles = @("Dependencies/godot-cpp/SConstruct")
if (-not $GodotCppOnly) {
    $dependencyFiles += @(
        "CMakeLists.txt",
        "Dependencies/fmt/CMakeLists.txt",
        "Dependencies/glaze/CMakeLists.txt",
        "Dependencies/discord-presence/CMakeLists.txt"
    )
}
foreach ($dependencyFile in $dependencyFiles) {
    if (-not (Test-Path -LiteralPath (Join-Path $extensionRoot $dependencyFile) -PathType Leaf)) {
        throw "Missing C++ dependency: $dependencyFile. Initialize the project dependencies before building."
    }
}

if (-not $GodotCppOnly) {
    $cmake = Get-Command cmake -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $cmake) {
        throw "CMake was not found. Install CMake 3.25 or newer and add it to PATH."
    }
}

if (-not $BuildOnly -and -not (Test-Path -LiteralPath (Join-Path $projectRoot "export_presets.cfg") -PathType Leaf)) {
    throw "export_presets.cfg was not found in $projectRoot."
}

if (-not $BuildOnly) {
    if ($NonInteractive) {
        # An explicitly configured executable must resolve successfully; do not
        # silently fall back to a different engine version.
        if ($GodotPath) {
            $godot = Resolve-GodotExecutable $GodotPath
        } else {
            $godot = Find-GodotExecutable ""
        }
        if (-not $godot) {
            throw "Godot executable not found. Set -GodotPath or GODOT_PATH to a valid Godot executable, or add Godot to PATH."
        }
    } else {
        $godot = Find-GodotExecutable $GodotPath

        if ($customize -or -not $godot) {
            if (-not $godot) {
                Write-Host "Godot was not found in PATH or GODOT_PATH." -ForegroundColor Yellow
            }

            while ($true) {
                $prompt = if ($godot) { "Godot executable [Enter for $($godot.Source)] (0 to cancel)" } else { "Godot executable path (0 to cancel)" }
                $answer = (Read-InteractiveInput $prompt).Trim().Trim('"')
                if ($answer -eq "0") { Write-Host "Cancelled."; return }
                if (-not $answer -and $godot) { break }
                if ($answer) {
                    $command = Resolve-GodotExecutable $answer
                    if ($command) { $godot = $command; break }
                }
                Write-Host "Godot executable not found. Enter a valid path." -ForegroundColor Yellow
            }
        }
    }
}

Write-Host ""
Write-Host "Build summary" -ForegroundColor Cyan
Write-Host "  Mode: $(if ($NonInteractive) { 'Non-interactive' } else { 'Interactive' })"
Write-Host "  Platform: $Platform"
Write-Host "  Build type: $(if ($GodotCppOnly) { 'Debug + Release' } else { $Configuration })"
Write-Host "  Operation: $($operationOptions[$operationIndex - 1])"
Write-Host "  Parallel jobs: $Jobs"
if (-not $GodotCppOnly) { Write-Host "  CMake generator: $(if ($CMakeGenerator) { $CMakeGenerator } else { 'Automatic' })" }
if ($RebuildGodotCpp) {
    Write-Host "  godot-cpp: $(if ($CleanGodotCpp) { 'Clean build' } else { 'Incremental rebuild' })"
    Write-Host "  godot-cpp architecture: $GodotCppArchitecture"
    Write-Host "  Release debug symbols: $DebugSymbolsForRelease"
    if ($targetPlatform -eq "macos") { Write-Host "  macOS deployment target: $MacOSDeploymentTarget" }
}
if ($CMakeToolchainFile) { Write-Host "  Toolchain: $CMakeToolchainFile" }
if (-not $BuildOnly) { Write-Host "  Godot: $($godot.Source)" }
Write-Host ""

if (-not $BuildOnly) {
    switch ($Platform) {
        "Windows" {
            $preset = "Windows Desktop"
            $fileName = "CspDiscordRpcGd.exe"
        }
        "Linux" {
            $preset = "Linux"
            $fileName = "CspDiscordRpcGd.x86_64"
        }
        "macOS" {
            $preset = "macOS"
            if ($IsMacOS) {
                $fileName = "CspDiscordRpcGd.dmg"
            } else {
                $fileName = "CspDiscordRpcGd.zip"
            }
        }
    }

    $exportArchitecture = Get-TargetArchitecture $targetPlatform
    $outputDirectory = Join-Path $exportRoot "$Platform/$exportArchitecture/$Configuration"
    $outputPath = Join-Path $outputDirectory $fileName
    $exportFlag = if ($Configuration -eq "Debug") { "--export-debug" } else { "--export-release" }

    Write-Host "Export destination: $outputPath"
    if (-not (Wait-ForExportToBeAvailable $outputPath)) { Write-Host "Cancelled."; return }
}

if ($RebuildGodotCpp) {
    $crossCompile = $targetPlatform -ne $hostPlatform -or [bool]$CMakeToolchainFile
    Initialize-GodotCpp $targetPlatform $GodotCppArchitecture $crossCompile -ForceBuild -Clean:$CleanGodotCpp -ReleaseDebugSymbols ([bool]$DebugSymbolsForRelease) -DeploymentTarget $MacOSDeploymentTarget
    Write-Host "godot-cpp Debug and Release builds completed successfully."
    if ($GodotCppOnly) { return }
}

# The headless editor needs the host's debug extension to load its classes.
# Build it before a release or cross-platform export.
if (-not $BuildOnly -and ($targetPlatform -ne $hostPlatform -or $Configuration -eq "Release" -or $CMakeToolchainFile)) {
    $hostGenerator = if (-not $CMakeToolchainFile) { $CMakeGenerator } else { "" }
    $hostDeploymentTarget = if ($hostPlatform -eq $targetPlatform) { $MacOSDeploymentTarget } else { "10.15" }
    Build-GdExtension $hostPlatform "Debug" $hostGenerator "" -CleanBuild:$CleanAndExport -DeploymentTarget $hostDeploymentTarget
}

Build-GdExtension $targetPlatform $Configuration $CMakeGenerator $CMakeToolchainFile -CleanBuild:$CleanAndExport -DeploymentTarget $MacOSDeploymentTarget

if ($BuildOnly) {
    Write-Host "C++ build completed. Skipping Godot export."
    return
}

# Do not include previously exported files or the application's local settings
# in a new Godot package. The export path itself remains writable by Godot.
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
$ignoreFile = Join-Path $exportRoot ".gdignore"
if (-not (Test-Path -LiteralPath $ignoreFile -PathType Leaf)) {
    New-Item -ItemType File -Path $ignoreFile -ErrorAction Stop | Out-Null
}

# The application might have been opened again during compilation.
if (-not (Wait-ForExportToBeAvailable $outputPath)) { Write-Host "Cancelled."; return }

Write-Host "Exporting $preset ($Configuration)..."
Invoke-GodotExport $godot.Source @("--headless", "--path", $projectRoot, $exportFlag, $preset, $outputPath)

if (-not (Test-Path -LiteralPath $outputPath -PathType Leaf)) {
    throw "Godot did not produce the expected file: $outputPath"
}

Write-Host "Export completed: $outputPath"
