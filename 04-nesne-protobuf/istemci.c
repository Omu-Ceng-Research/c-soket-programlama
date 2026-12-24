// 04-nesne-protobuf/istemci.c
//
// Protobuf nesne istemcisi: 03'teki üç öğrenci protobuf ile kodlanıp uzunluk önekiyle
// gönderilmekte, sunucunun doldurduğu cevaplar çözülüp basılmaktadır. İlk mesajın baytları
// onaltılık basılarak 03'teki 48 baytlık ham nesneyle karşılaştırılabilmektedir.
//
// Sistem çağrılarının sırası:
//
//   socket → connect → write ×3 (her biri önek + gövde) → (read 4 → read n) ×3 → close
//
// Derleme ve çalıştırma:
//
//   make
//   ./istemci [sunucu_ip]

#include <netinet/in.h> // struct sockaddr_in
#include <sys/socket.h> // socket, connect

#include "cerceve.h"
#include "ogrenci.pb-c.h"

static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

int main(int argc, char *argv[]) {
    const char *sunucu_ip = argc > 1 ? argv[1] : "127.0.0.1";

    struct {
        uint32_t no;
        const char *ad;
        uint32_t vize, final;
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
        // Nesne yığında oluşturulmaktadır. 03'teki memset'e gerek yoktur: Ağa struct'ın
        // baytları değil, protobuf kodlaması gitmektedir; dolgu ve kullanılmayan alanlar
        // kodlamaya hiç girmez.
        Okul__Ogrenci o = OKUL__OGRENCI__INIT;
        o.no = veriler[i].no;
        o.ad = (char *)veriler[i].ad; // protobuf-c const olmayan char* beklemektedir; değiştirilmez
        o.vize = veriler[i].vize;
        o.final = veriler[i].final;
        // ortalama_x100 ve harf boş bırakılmaktadır; proto3'te boş alanlar ağa gitmez.

        size_t boy = okul__ogrenci__get_packed_size(&o);
        uint8_t *tampon = malloc(boy);
        if (tampon == NULL)
            hata("malloc");
        okul__ogrenci__pack(&o, tampon);
        if (i == 0)
            baytlari_bas("istemci: ağa giden ilk mesajın gövdesi", tampon, boy);
        if (mesaj_gonder(fd, tampon, (uint32_t)boy) < 0)
            hata("write");
        free(tampon);
    }

    // --- Alma ---
    for (int i = 0; i < adet; i++) {
        uint8_t *govde;
        uint32_t uzunluk;
        if (mesaj_al(fd, &govde, &uzunluk) != 1) {
            fprintf(stderr, "istemci: cevap eksik (sunucu kapattı ya da hata)\n");
            return 1;
        }
        Okul__Ogrenci *c = okul__ogrenci__unpack(NULL, uzunluk, govde);
        free(govde);
        if (c == NULL) {
            fprintf(stderr, "istemci: cevap çözülemedi\n");
            return 1;
        }
        if (strcmp(c->harf, GECERSIZ_HARF) == 0) // sunucu notları reddetti (bkz. sunucu.c)
            printf("istemci: %u %s → geçersiz not, sunucu hesaplamadı (%u bayt)\n", c->no, c->ad,
                   uzunluk);
        else
            printf("istemci: %u %s → ortalama %u,%02u, harf %s (%u bayt)\n", c->no, c->ad,
                   c->ortalama_x100 / 100, c->ortalama_x100 % 100, c->harf, uzunluk);
        okul__ogrenci__free_unpacked(c, NULL);
    }

    close(fd);
    return 0;
}
