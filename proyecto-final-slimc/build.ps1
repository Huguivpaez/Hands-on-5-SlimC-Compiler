param(
    [string]$CC = 'gcc',
    [string]$Bison = 'win_bison',
    [string]$Flex = 'win_flex',
    [switch]$Regenerate
)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if ($Regenerate) {
        & $Bison -Wall -Wcounterexamples -d -o parser.tab.c parser.y
        if ($LASTEXITCODE -ne 0) { throw 'Fallo Bison.' }
        & $Flex -o lex.yy.c lexer.l
        if ($LASTEXITCODE -ne 0) { throw 'Fallo Flex.' }
    }
    & $CC -std=c11 -Wall -Wextra -Wpedantic -O2 parser.tab.c lex.yy.c tabla_simbolos.c -o slimc.exe
    if ($LASTEXITCODE -ne 0) { throw 'Fallo GCC.' }
    Write-Host 'Compilacion correcta: slimc.exe'
} finally {
    Pop-Location
}
