#!/usr/bin/env bash
# C soket programlama ortamını Docker'da başlatmaktadır (macOS ve Linux).
#
#   ./baslat.sh     ilk çalıştırma: konteyneri açar
#   ./baslat.sh     konteyner zaten açıksa: ona yeni bir terminal açar (istemci, strace, ss için;
#                   her çalıştırışta bir terminal daha: 2., 3., ...)
#
# Bu klasör konteynerde /kod olarak görünmektedir; dosyalar kendi editörünüzle
# düzenlenebilmektedir. 5001–5004 numaralı portlar bilgisayarınıza açılmaktadır; böylece başka
# bir bilgisayardaki istemci, bu bilgisayarın IP adresiyle sunucuya bağlanabilmektedir.
set -euo pipefail

IMAGE=${SYSPROG_C_IMAGE:-ghcr.io/omu-ceng-research/sysprog-c:latest}
AD=sysprog-c
cd "$(dirname "$0")"

if ! command -v docker >/dev/null; then
    echo "Docker kurulu değil. README.md'deki kurulum adımlarına bakınız." >&2
    exit 1
fi
if ! docker info >/dev/null 2>&1; then
    echo "Docker çalışmıyor. Docker Desktop'ı (ya da OrbStack/Colima'yı) başlatınız." >&2
    exit 1
fi

# Konteyner açıksa yeni bir terminal (2., 3., ...). Root olarak açılmaktadır ki strace -p ve tcpdump
# kullanılabilsin.
if [[ -n "$(docker ps -q -f "name=^${AD}$")" ]]; then
    exec docker exec -it -u 0 -w /kod "$AD" bash
fi

if ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
    echo "İmaj indiriliyor: $IMAGE"
    if ! docker pull "$IMAGE"; then
        echo "İndirilemedi, yerelde derleniyor (birkaç dakika sürebilir)..."
        docker build -f docker/Dockerfile -t "$IMAGE" .
    fi
fi

args=(run -it --rm --name "$AD" --hostname sysprog-c
      --cap-add SYS_PTRACE --cap-add NET_RAW --cap-add NET_ADMIN
      -p 5001:5001 -p 5002:5002/udp -p 5003:5003 -p 5004:5004
      -v "$PWD":/kod)

# Linux'ta oluşturulan dosyalar (derlenen programlar) root'a değil size ait olsun.
if [[ "$(uname -s)" == Linux ]]; then
    args+=(--user "$(id -u):$(id -g)")
fi

exec docker "${args[@]}" "$IMAGE"
