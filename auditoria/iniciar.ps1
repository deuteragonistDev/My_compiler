$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$container = 'compiler-audit-' + [guid]::NewGuid().ToString('N').Substring(0,12)
& docker info --format '{{.OSType}}' | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'Docker Engine indisponivel.' }
& docker image inspect compiler-audit | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'Imagem ausente. Execute docker build -t compiler-audit -f auditoria/Dockerfile auditoria' }
& docker run -d --name $container --label 'purpose=compiler-audit' --network none --cap-drop ALL --security-opt 'no-new-privileges=true' --pids-limit 128 --memory 1g --cpus 2 --mount "type=bind,source=$repo,target=/projeto,readonly" compiler-audit sleep infinity | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'Falha ao iniciar container.' }
try {
    & docker exec $container bash -o pipefail -c 'tr -d \\r < /projeto/.agents/skills/auditar-compilador/scripts/preparar.sh | bash'
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao preparar copia.' }
    Write-Output "CONTAINER=$container"
} catch {
    & docker rm -f $container | Out-Null
    throw
}
