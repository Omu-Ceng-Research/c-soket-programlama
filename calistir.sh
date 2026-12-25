#!/usr/bin/env bash
# Örnekleri sysprog-c imajında derleyip çalıştırmakta ve her biri için sunucu ile
# istemcinin yaptığı soket çağrılarını strace ile göstermektedir.
#
#   bash calistir.sh            hepsi
#   bash calistir.sh 01         yalnızca bir örnek (00, 01, 01b, 02, 03, 04)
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

calis00() { # en sade örnekler: sunucu tek istemciye cevap verip kendiliğinden kapanır
  echo; echo "################ 00-en-sade"
  make -s -C 00-en-sade
  cd 00-en-sade
  for p in tcp udp; do
    strace -qq -e "$IZ" -o ${p}_sunucu.iz ./${p}_sunucu > /dev/null & local spid=$!
    sleep 0.5
    strace -qq -e "$IZ" -o ${p}_istemci.iz ./${p}_istemci
    wait $spid
    echo "--- ${p}_sunucu strace";  suz ${p}_sunucu.iz
    echo "--- ${p}_istemci strace"; suz ${p}_istemci.iz
  done
  cd ..
}

calis01b() { # eşzamanlı sunucu: iki istemci aynı anda bağlanır, strace -f çocuk süreçleri izler
  echo; echo "################ 01b-tcp-eszamanli"
  make -s -C 01b-tcp-eszamanli
  cd 01b-tcp-eszamanli
  strace -f -qq -e trace=accept,clone,clone3,wait4,read,write,close -o sunucu.iz ./sunucu > sunucu.out & local spid=$!
  sleep 0.5
  { echo bir; sleep 2; } | ./istemci > istemci1.out &     # 1. istemci 2 sn bağlı kalır
  sleep 0.3
  { echo iki; sleep 0.5; } | ./istemci > istemci2.out     # 2. istemci bu sırada cevap almalıdır
  wait %2 2>/dev/null || true
  sleep 0.3; pkill -x sunucu; wait $spid 2>/dev/null || true
  echo "--- 1. istemci"; cat istemci1.out
  echo "--- 2. istemci (1. istemci hâlâ bağlıyken)"; cat istemci2.out
  echo "--- sunucu çıktısı"; cat sunucu.out
  echo "--- sunucu strace -f (ilk sütun PID)"
  grep -v -E 'close\((0|1|2)\)|write\(1,|ERESTARTSYS|\+\+\+|---' sunucu.iz | awk '/accept\(/{p=1} p' || true
  cd ..
}

[ -z "$SEC" ] || [ "$SEC" = 00 ] && calis00
[ -z "$SEC" ] || [ "$SEC" = 01 ] && calis 01-tcp-buyuk-harf 'merhaba dunya\nsistem programlama\n'
[ -z "$SEC" ] || [ "$SEC" = 01b ] && calis01b
[ -z "$SEC" ] || [ "$SEC" = 02 ] && calis 02-udp-buyuk-harf 'merhaba dunya\nsistem programlama\n'
[ -z "$SEC" ] || [ "$SEC" = 03 ] && calis 03-nesne-ham ''
[ -z "$SEC" ] || [ "$SEC" = 04 ] && calis 04-nesne-protobuf ''
true
KONTEYNER
