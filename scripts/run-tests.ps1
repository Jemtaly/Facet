$ErrorActionPreference = "Stop"

$compiler = if ($env:CXX) { $env:CXX } else { "g++" }
$rootDir = Split-Path -Parent $PSScriptRoot
$testsDir = Join-Path $rootDir "examples"
$includeArgs = @("-I", (Join-Path $rootDir "include"))
$buildDir = Join-Path $env:TEMP ("facet-examples-" + [guid]::NewGuid().ToString("N"))

New-Item -ItemType Directory -Path $buildDir | Out-Null

function Invoke-Compiler {
    param([string[]]$Arguments)
    & $compiler @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Compiler failed with exit code $LASTEXITCODE"
    }
}

function Invoke-TestProgram {
    param([string]$Program)
    & $Program
    if ($LASTEXITCODE -ne 0) {
        throw "Test program '$Program' failed with exit code $LASTEXITCODE"
    }
}

function Build-And-RunProject {
    param([string]$Name, [string]$Project, [string[]]$CompilerFlags)

    $projectPath = Join-Path $testsDir $Project
    $program = Join-Path $buildDir "$Name.exe"

    Write-Host "Building and running project: $Name"
    Invoke-Compiler (
        $includeArgs + $CompilerFlags + @(
            (Join-Path $projectPath "main.cpp"),
            "-o", $program
        )
    )
    Invoke-TestProgram $program
}

function Build-And-RunSharedProject {
    param([string]$Name, [string]$Project, [string[]]$CompilerFlags)

    $projectPath = Join-Path $testsDir $Project
    $plugin = Join-Path $buildDir "$Name-plugin.dll"
    $importLibrary = Join-Path $buildDir "lib$Name-plugin.a"
    $program = Join-Path $buildDir "$Name.exe"

    Write-Host "Building and running project: $Name"
    Invoke-Compiler (
        $includeArgs + $CompilerFlags + @(
            "-shared",
            (Join-Path $projectPath "plugin.cpp"),
            "-Wl,--out-implib,$importLibrary",
            "-o", $plugin
        )
    )
    Invoke-Compiler (
        $includeArgs + $CompilerFlags + @(
            (Join-Path $projectPath "main.cpp"),
            $importLibrary,
            "-o", $program
        )
    )
    Invoke-TestProgram $program
}

try {
    $macrosFlags = @("-std=c++20")
    Build-And-RunProject basic-macros basic $macrosFlags
    Build-And-RunProject overload-macros overload $macrosFlags
    Build-And-RunProject upcast-macros upcast $macrosFlags
    Build-And-RunProject query-macros query $macrosFlags
    Build-And-RunProject dispatch-macros dispatch $macrosFlags
    Build-And-RunProject memory-macros memory $macrosFlags
    Build-And-RunProject manual-macros manual $macrosFlags
    Build-And-RunSharedProject abi-macros abi $macrosFlags
    Build-And-RunSharedProject evolution-macros evolution $macrosFlags

    $reflectionFlags = @("-std=c++26", "-freflection", "-DFACET_EXAMPLE_REFLECTION")
    Build-And-RunProject basic-reflection basic $reflectionFlags
    Build-And-RunProject overload-reflection overload $reflectionFlags
    Build-And-RunProject upcast-reflection upcast $reflectionFlags
    Build-And-RunProject query-reflection query $reflectionFlags
    Build-And-RunProject dispatch-reflection dispatch $reflectionFlags
    Build-And-RunProject memory-reflection memory $reflectionFlags
    Build-And-RunProject manual-reflection manual $reflectionFlags
    Build-And-RunSharedProject abi-reflection abi $reflectionFlags
    Build-And-RunSharedProject evolution-reflection evolution $reflectionFlags

    Write-Host "All tests passed."
}
finally {
    Remove-Item -LiteralPath $buildDir -Recurse -Force
}
