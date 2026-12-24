# C soket programlama ortamını Docker'da başlatmaktadır (Windows).
#
#   baslat.cmd dosyasına çift tıklayınız ya da PowerShell'de:
#   powershell -ExecutionPolicy Bypass -File .\baslat.ps1
#
# Konteyner zaten açıksa ona yeni bir terminal açılmaktadır (2., 3., ...; istemci, strace, ss için).

$Image = if ($env:SYSPROG_C_IMAGE) { $env:SYSPROG_C_IMAGE } else { "ghcr.io/omu-ceng-research/sysprog-c:latest" }
$Ad = "sysprog-c"
Set-Location $PSScriptRoot

if (-not (Get-Command docker -ErrorAction SilentlyContinue)) {
    Write-Host "Docker kurulu değil. README.md'deki kurulum adımlarına bakınız." -ForegroundColor Red
    exit 1
}

docker info *> $null
if ($LASTEXITCODE -ne 0) {
    Write-Host "Docker çalışmıyor. Docker Desktop'ı başlatıp tekrar deneyiniz." -ForegroundColor Red
    exit 1
}

$acik = docker ps -q -f "name=^$Ad$"
if ($acik) {
    docker exec -it -u 0 -w /kod $Ad bash
    exit $LASTEXITCODE
}

docker image inspect $Image *> $null
if ($LASTEXITCODE -ne 0) {
    Write-Host "İmaj indiriliyor: $Image"
    docker pull $Image
    if ($LASTEXITCODE -ne 0) {
        Write-Host "İndirilemedi, yerelde derleniyor (birkaç dakika sürebilir)..."
        docker build -f docker/Dockerfile -t $Image .
        if ($LASTEXITCODE -ne 0) { exit 1 }
    }
}

docker run -it --rm --name $Ad --hostname sysprog-c `
    --cap-add SYS_PTRACE --cap-add NET_RAW --cap-add NET_ADMIN `
    -p 5001:5001 -p 5002:5002/udp -p 5003:5003 -p 5004:5004 `
    -v "${PWD}:/kod" `
    $Image
