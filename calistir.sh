#!/usr/bin/env bash
# Dört örneği sysprog-c imajında derleyip çalıştırmakta ve her biri için sunucu ile
# istemcinin yaptığı soket çağrılarını strace ile göstermektedir.
#
#   bash calistir.sh            hepsi
#   bash calistir.sh 01         yalnızca bir örnek (01, 02, 03, 04)
#
# Derleme, bilgisayarınızdaki klasörü kirletmemek için konteynerin içindeki bir kopyada yapılmaktadır.
# Kopya cp -a ile alınmaktadır: cp -r dosyaların değiştirilme zamanlarını korumadığından klasörde
# önceden derlenmiş bir program kaynaktan yeni görünebilmekte, make onu yeniden derlememektedir.
set -euo pipefail
cd "$(dirname "$0")"
IMAJ=${SYSPROG_C_IMAGE:-ghcr.io/omu-ceng-research/sysprog-c:latest}

docker run --rm -i --entrypoint bash -v "$PWD":/kaynak:ro -e SEC="${1:-}" "$IMAJ" <<'KONTEYNER'
set -e
cp -a /kaynak /tmp/s && cd /tmp/s

# strace süzgeci: soket çağrıları + read/write/close; -qq ekleme/çıkış iletilerini gizler.
# Program yüklenirken yapılan read/close çağrılarını göstermemek için çıktı ilk socket
# çağrısından itibaren basılmakta, ekrana yazma (write(1, ...)) ve klavyeden okuma
# (read(0, ...)) satırları ayıklanmaktadır.
IZ='trace=socket,setsockopt,bind,listen,accept,accept4,connect,read,write,sendto,recvfrom,close,shutdown'
# Sunucunun sonundaki, SIGTERM ile durdurulduğu satırlar (ERESTARTSYS, ---, +++) da atılmaktadır.
suz() { awk '/^socket\(/{p=1} p' "$1" | grep -v -E '^(write\(1,|read\(0,|---|\+\+\+)|ERESTARTSYS' || true; }

calis() { # $1 klasör, $2 istemciye verilecek girdi
  local d=$1
  echo; echo "################ $d"
  make -s -C "$d"
  cd "$d"
  strace -qq -e "$IZ" -o sunucu.iz ./sunucu > sunucu.out & local spid=$!
  sleep 0.5
  printf "$2" | strace -qq -e "$IZ" -o istemci.iz ./istemci > istemci.out
  sleep 0.3; pkill -x sunucu; wait $spid 2>/dev/null || true  # sunucu sonsuz döngüdedir
  echo "--- istemci çıktısı";  cat istemci.out
  echo "--- sunucu çıktısı";   cat sunucu.out
  echo "--- sunucu strace";    suz sunucu.iz
  echo "--- istemci strace";   suz istemci.iz
  cd ..
}

[ -z "$SEC" ] || [ "$SEC" = 01 ] && calis 01-tcp-buyuk-harf 'merhaba dunya\nsistem programlama\n'
[ -z "$SEC" ] || [ "$SEC" = 02 ] && calis 02-udp-buyuk-harf 'merhaba dunya\nsistem programlama\n'
[ -z "$SEC" ] || [ "$SEC" = 03 ] && calis 03-nesne-ham ''
[ -z "$SEC" ] || [ "$SEC" = 04 ] && calis 04-nesne-protobuf ''
true
KONTEYNER
