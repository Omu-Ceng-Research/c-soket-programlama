// 04-nesne-protobuf/cerceve.h
//
// Uzunluk önekli çerçeveleme (length-prefixed framing).
//
// Protobuf ile kodlanmış bir mesajın boyu sabit değildir ("Ali" ile "Abdurrahman" farklı
// boyda kodlanır) ve protobuf mesajı kendi sonunu belirtmemektedir. TCP de mesaj sınırı
// tutmadığından, alıcının bir mesajın nerede bittiğini bilmesi için her mesajın önüne
// 4 baytlık, ağ bayt sıralı bir uzunluk yazılmaktadır:
//
//   ┌───────────────┬──────────────────────────────┐┌───────────────┬──────────────── ─ ─
//   │ uzunluk (4 B) │ protobuf baytları (uzunluk B)││ uzunluk (4 B) │ sonraki mesaj
//   └───────────────┴──────────────────────────────┘└───────────────┴──────────────── ─ ─
//
// Alıcı önce 4 bayt okumakta, sonra tam o kadar bayt daha okumaktadır. gRPC, Kafka ve
// PostgreSQL protokolleri de aynı fikri kullanmaktadır.

#ifndef CERCEVE_H
#define CERCEVE_H

#include <arpa/inet.h> // htonl, ntohl
#include <errno.h>     // errno, EINTR, EMSGSIZE
#include <stdint.h>    // uint8_t, uint32_t
#include <stdio.h>     // printf
#include <stdlib.h>    // malloc, free
#include <string.h>    // memcpy
#include <unistd.h>    // read, write

#define PORT 5004
// Sunucu, notları geçersiz (100'den büyük) bir nesneyi bu harfle işaretleyip geri göndermektedir.
#define GECERSIZ_HARF "--"
// Kabul edilecek en büyük mesaj. Uzunluk alanı ağdan geldiği için güvenilmezdir: Bu sınır
// olmasaydı 4 baytlık bozuk ya da kötü niyetli bir önek (ör. ff ff ff ff) sunucuya 4 GB
// bellek ayırtmaya çalışırdı.
#define EN_BUYUK_MESAJ (64 * 1024)

// Kısmi yazmaya karşı döngü (ayrıntı: 03-nesne-ham/ogrenci.h).
static inline int tam_yaz(int fd, const void *tampon, size_t n) {
    const char *p = tampon;
    while (n > 0) {
        ssize_t yazilan = write(fd, p, n);
        if (yazilan < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        p += yazilan;
        n -= (size_t)yazilan;
    }
    return 0;
}

// Tam n bayt okunana kadar döner. 1: tamam, 0: hiç bayt gelmeden dosya sonu, -1: hata/yarım.
static inline int tam_oku(int fd, void *tampon, size_t n) {
    char *p = tampon;
    size_t toplam = 0;
    while (toplam < n) {
        ssize_t okunan = read(fd, p + toplam, n - toplam);
        if (okunan < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (okunan == 0)
            return toplam == 0 ? 0 : -1;
        toplam += (size_t)okunan;
    }
    return 1;
}

// Bir mesajı uzunluk önekiyle gönderir. Önek ve gövde önce TEK bir tampona kopyalanmakta,
// sonra TEK bir write ile gönderilmektedir. İki ayrı write (önce 4 bayt, sonra gövde) de
// doğru çalışırdı; ancak küçük iki yazmanın ardından cevap beklenen istek–cevap
// trafiğinde Nagle algoritması ile karşı tarafın gecikmeli ACK'si (delayed ACK) birleşerek
// her istekte ~40 ms beklemeye yol açabilmektedir. (Alternatifler: writev ya da TCP_NODELAY.)
static inline int mesaj_gonder(int fd, const uint8_t *govde, uint32_t uzunluk) {
    uint8_t *tampon = malloc(4 + (size_t)uzunluk);
    if (tampon == NULL)
        return -1;
    uint32_t onek = htonl(uzunluk); // uzunluk da ağ bayt sırasıyla gider
    memcpy(tampon, &onek, 4);
    memcpy(tampon + 4, govde, uzunluk);
    int sonuc = tam_yaz(fd, tampon, 4 + (size_t)uzunluk);
    free(tampon);
    return sonuc;
}

// Bir mesaj alır. Başarıda 1 döner, *govde malloc ile ayrılmış tamponu (çağıran free etmelidir),
// *uzunluk boyunu gösterir. Mesajlar arasında düzgün kapanışta 0, hatada -1 dönülmektedir.
static inline int mesaj_al(int fd, uint8_t **govde, uint32_t *uzunluk) {
    uint32_t onek;
    int durum = tam_oku(fd, &onek, 4); // 1) önce 4 baytlık uzunluk
    if (durum <= 0)
        return durum;
    *uzunluk = ntohl(onek);
    if (*uzunluk > EN_BUYUK_MESAJ) {
        errno = EMSGSIZE;
        return -1;
    }
    *govde = malloc(*uzunluk > 0 ? *uzunluk : 1); // boş mesaj (0 bayt) da geçerli bir protobuf'tur
    if (*govde == NULL)
        return -1;
    if (tam_oku(fd, *govde, *uzunluk) != 1) { // 2) sonra tam o kadar bayt (0 ise hemen 1 döner)
        free(*govde);
        return -1;
    }
    return 1;
}

// Baytları onaltılık basar (kodlanmış mesajın incelenmesi için).
static inline void baytlari_bas(const char *baslik, const void *tampon, size_t n) {
    const unsigned char *p = tampon;
    printf("%s (%zu bayt):\n", baslik, n);
    for (size_t i = 0; i < n; i++)
        printf("%02x%s", p[i], (i % 16 == 15 || i == n - 1) ? "\n" : " ");
}

#endif
