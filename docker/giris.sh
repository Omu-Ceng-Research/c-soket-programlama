#!/usr/bin/env bash
# Konteyner giriş betiği: Etkileşimli açılışta kısa bir karşılama iletisi basmaktadır.
set -e

if [[ -t 1 && "${1:-}" == "bash" ]]; then
    cat <<MESAJ

  C ile Soket Programlama ($(gcc -dumpfullversion | sed 's/^/gcc /'), $(uname -m))

    cd 01-tcp-buyuk-harf && make     örneği derle
    ./sunucu                          sunucuyu başlat
    ./istemci                         (ikinci terminalde) istemciyi çalıştır
    strace -e trace=%network ./sunucu sistem çağrılarını izle
    ss -tlnp / ss -ulnp               dinleyen TCP / UDP soketleri
    man 2 socket, man 7 tcp           belgeler

  İkinci terminal: başlatma betiğini (baslat.sh / baslat.cmd) tekrar çalıştırınız.

MESAJ
fi

exec "$@"
