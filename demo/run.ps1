$ErrorActionPreference = 'Stop'

$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$executable = Join-Path $env:TEMP 'red-black-tree-demo-server.exe'

& g++ -std=c++17 -Wall -Wextra -pedantic -pthread `
    (Join-Path $PSScriptRoot 'server.cpp') `
    -o $executable -lws2_32

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Push-Location $root
try {
    & $executable
    exit $LASTEXITCODE
}
finally {
    Pop-Location
    Remove-Item -LiteralPath $executable -ErrorAction SilentlyContinue
}
