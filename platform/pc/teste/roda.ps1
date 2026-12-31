# Abre o jogo de verdade no Windows, segue o roteiro (quarto, celular, mapa, partida, resultado, salvamento) e fotografa a tela.
param([string]$pasta, [int]$segundos = 200, [string]$driver = 'llvmpipe')
$ErrorActionPreference = 'Continue'; Add-Type -AssemblyName System.Drawing, System.Windows.Forms; New-Item -ItemType Directory -Force prova | Out-Null
$env:VDC_TESTE = (Resolve-Path "$PSScriptRoot/roteiro.js").Path; $env:VDC_TESTE_SEG = "$segundos"; $env:VDC_DADOS = "$pwd\prova\dados"; New-Item -ItemType Directory -Force $env:VDC_DADOS | Out-Null
$env:SDL_AUDIODRIVER = 'dummy'; $env:ALSOFT_DRIVERS = 'null'; $env:MESA_GL_VERSION_OVERRIDE = '3.3COMPAT'; $env:GALLIUM_DRIVER = $driver
$p = Start-Process -FilePath "$pasta\Vida de Craque.exe" -PassThru; $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
for ($i = 8; $i -lt $segundos + 6; $i += 8) { Start-Sleep 8; $f = New-Object System.Drawing.Bitmap $b.Width, $b.Height; $g = [System.Drawing.Graphics]::FromImage($f); $g.CopyFromScreen($b.X, $b.Y, 0, 0, $f.Size); $f.Save("$pwd\prova\t$('{0:d3}' -f $i).png"); $g.Dispose(); $f.Dispose(); if ($p.HasExited -or (Select-String -Quiet -Path "$env:VDC_DADOS\registro.txt" -Pattern 'cidade fechou')) { break } }
if (-not $p.HasExited) { Stop-Process $p -Force -ErrorAction SilentlyContinue; Get-Process motor, 'Vida de Craque' -ErrorAction SilentlyContinue | Stop-Process -Force }
Get-Process motor, 'Vida de Craque' -ErrorAction SilentlyContinue | Format-Table Name, Id, CPU; Get-Content "$env:VDC_DADOS\registro.txt" -Encoding utf8
$q = @(Select-String -Path "$env:VDC_DADOS\registro.txt" -Pattern 'QUEDA motor.exe (0x[0-9a-f]+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
if ($q.Count -and (Test-Path motor-simbolos.exe)) { & C:\mingw64\bin\addr2line.exe -f -C -i -e motor-simbolos.exe $q | Tee-Object prova\queda.txt }
$t = Get-Content "$env:VDC_DADOS\registro.txt" -Raw -Encoding utf8; if ($t -notmatch 'campo pronto' -or $t -notmatch 'ROTEIRO salvo true') { Write-Output 'FALHA: o roteiro nao chegou ao fim'; exit 1 }

exit 0
