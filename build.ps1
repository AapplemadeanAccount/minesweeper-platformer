# build.ps1 -- build Minesweeper (Windows XP SP1 source) with MinGW-w64
#
# Usage:
#   .\build.ps1
#   .\build.ps1 -MingwBin "C:\path\to\mingw64\bin"
#
# Produces winmine.exe in this folder.

param(
    [string]$MingwBin = 'C:\Temp\mingw64\bin'
)

$ErrorActionPreference = 'Stop'

$gcc     = Join-Path $MingwBin 'gcc.exe'
$windres = Join-Path $MingwBin 'windres.exe'

if (-not (Test-Path $gcc)) {
    throw "gcc.exe not found at '$gcc'. Pass -MingwBin <path-to-mingw64\bin>."
}
if (-not (Test-Path $windres)) {
    throw "windres.exe not found at '$windres'. Pass -MingwBin <path-to-mingw64\bin>."
}

function Invoke-Tool {
    param([string]$Exe, [string[]]$Arguments)
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$([IO.Path]::GetFileName($Exe)) failed with exit code $LASTEXITCODE"
    }
}

Push-Location $PSScriptRoot
try {
    $cflags = @('-c', '-std=gnu89', '-fcommon', '-D_WIN32', '-DWIN32', '-I.')
    $sources = @('winmine.c', 'miner.c', 'grafix.c', 'pref.c',
                 'rtns.c', 'sound.c', 'util.c')

    $objects = @()
    foreach ($source in $sources) {
        $object = [IO.Path]::ChangeExtension($source, '.o')
        Invoke-Tool $gcc ($cflags + @($source, '-o', $object))
        $objects += $object
    }

    Invoke-Tool $windres @('-I.', 'winmine_build.rc', '-O', 'coff',
                           '-o', 'winmine_res.o')

    Invoke-Tool $gcc (@('-mwindows', '-o', 'winmine.exe') + $objects +
                      @('winmine_res.o',
                        '-lwinmm', '-lshell32', '-lcomctl32',
                        '-lhtmlhelp', '-ladvapi32'))

    Write-Host ''
    Write-Host 'Build complete:'
    Get-Item 'winmine.exe' |
        Select-Object Name, Length, LastWriteTime |
        Format-Table -AutoSize
}
finally {
    Pop-Location
}
