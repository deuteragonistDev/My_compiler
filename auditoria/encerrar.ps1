param([Parameter(Mandatory=$true)][string]$Container)
$ErrorActionPreference = 'Stop'
if ($Container -notmatch '^compiler-audit-[0-9a-f]{12}$') { throw 'Nome de container invalido.' }
$raw = & docker inspect $Container
if ($LASTEXITCODE -ne 0) { throw 'Container nao encontrado.' }
$info = $raw | Out-String | ConvertFrom-Json
if ($info[0].Config.Labels.purpose -ne 'compiler-audit') { throw 'Container nao identificado como auditoria.' }
& docker rm -f $Container
if ($LASTEXITCODE -ne 0) { throw 'Falha ao remover container.' }
