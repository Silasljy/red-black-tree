$ErrorActionPreference = 'Stop'

$executable = Join-Path $PSScriptRoot 'internal_demo.exe'

& g++ -std=c++17 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 `
    (Join-Path $PSScriptRoot 'internal_demo.cpp') `
    -o $executable

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Output "Built $executable"
