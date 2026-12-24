// 03-nesne-ham/istemci.c
//
// Ham nesne istemcisi: Üç öğrenci nesnesi struct'ın baytları olduğu gibi (ağ bayt sırasına
// çevrilmiş tamsayılarla) sunucuya gönderilmekte, sunucunun ortalama ve harf notunu
// doldurduğu nesneler geri okunmaktadır. İlk nesnenin ağa giden baytları onaltılık basılarak
// bayt sırası ve dolgu gözle incelenebilmektedir.
//
// Sistem çağrılarının sırası:
//
//   socket → connect → write ×3 → read ×3 (her biri gerekirse birden çok) → close
//
// Nesneler önce hepsi birden gönderilmekte, sonra cevaplar okunmaktadır (pipelining).
// Sunucu cevapları aynı sırayla döndüğü için eşleştirme sıraya göre yapılmaktadır.
//
// Derleme ve çalıştırma:
//
//   make
//   ./istemci [sunucu_ip]

#include <netinet/in.h> // struct sockaddr_in
#include <stdlib.h>     // exit
#include <string.h>     // memset, strncpy, strcmp
#include <sys/socket.h> // socket, connect

#include "ogrenci.h"

static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

int main(int argc, char *argv[]) {
    const char *sunucu_ip = argc > 1 ? argv[1] : "127.0.0.1";

    // Gönderilecek nesneler. Gerçek bir uygulamada bir dosyadan ya da kullanıcıdan gelirdi.
    struct {
        uint32_t no;
        const char *ad;
        uint16_t vize, final;
    } veriler[] = {
        {12345, "Ayşe Yılmaz", 70, 85},
        {12346, "Mehmet Kaya", 45, 60},
        {12347, "Zeynep Ak", 95, 92},
    };
    const int adet = sizeof veriler / sizeof veriler[0];

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        hata("socket");
    struct sockaddr_in sunucu;
    memset(&sunucu, 0, sizeof sunucu);
    sunucu.sin_family = AF_INET;
    sunucu.sin_port = htons(PORT);
    if (inet_pton(AF_INET, sunucu_ip, &sunucu.sin_addr) != 1) {
        fprintf(stderr, "geçersiz IPv4 adresi: %s\n", sunucu_ip);
        return 1;
    }
    if (connect(fd, (struct sockaddr *)&sunucu, sizeof sunucu) < 0)
        hata("connect");

    // --- Gönderme ---
    for (int i = 0; i < adet; i++) {
        struct ogrenci o;
        // memset ŞARTTIR: struct'ın sonundaki 3 dolgu baytı ve ad dizisinin kullanılmayan
        // kısmı aksi hâlde yığındaki rastgele (önceki fonksiyonlardan kalan) değerleri taşır ve
        // bu değerler ağa gider. Ayrıca harf ve ortalama alanları "boş" olarak gitmelidir.
        memset(&o, 0, sizeof o);
        o.no = veriler[i].no;
        // strncpy ad 31 bayttan uzunsa '\0' koymaz; memset sayesinde son bayt zaten 0'dır ve
        // sizeof - 1 ile o bayta dokunulmamaktadır. "Ayşe" UTF-8'de 5 bayttır (ş = 2 bayt).
        strncpy(o.ad, veriler[i].ad, sizeof o.ad - 1);
        o.vize = veriler[i].vize;
        o.final = veriler[i].final;

        ag_sirasina(&o);
        if (i == 0)
            baytlari_bas("istemci: ağa giden ilk nesne", &o, sizeof o);

        // Struct'ın adresi ve boyu doğrudan write'a verilmektedir: "ham" gönderimin özü budur.
        if (tam_yaz(fd, &o, sizeof o) < 0)
            hata("write");
    }

    // --- Alma ---
    for (int i = 0; i < adet; i++) {
        struct ogrenci o;
        int durum = tam_oku(fd, &o, sizeof o);
        if (durum != 1) {
            fprintf(stderr, "istemci: cevap eksik (sunucu kapattı ya da hata)\n");
            return 1;
        }
        makine_sirasina(&o);
        o.ad[sizeof o.ad - 1] = '\0'; // ağdan gelen metne güvenilmez
        o.harf[sizeof o.harf - 1] = '\0';
        if (strcmp(o.harf, GECERSIZ_HARF) == 0) { // sunucu notları reddetti (bkz. sunucu.c)
            printf("istemci: %u %s → geçersiz not, sunucu hesaplamadı\n", o.no, o.ad);
            continue;
        }
        printf("istemci: %u %s → ortalama %u,%02u, harf %s\n", o.no, o.ad, o.ortalama_x100 / 100,
               o.ortalama_x100 % 100, o.harf);
    }

    close(fd);
    return 0;
}
