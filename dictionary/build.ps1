$ErrorActionPreference = 'Stop'

$executable = Join-Path $PSScriptRoot 'dictionary.exe'

& g++ -std=c++17 -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 `
    (Join-Path $PSScriptRoot 'main.cpp') `
    (Join-Path $PSScriptRoot 'Dictionary.cpp') `
    -o $executable

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Output "Built $executable"
