// 03-nesne-ham/ogrenci.h
//
// İstemci ile sunucunun ortak kullandığı "öğrenci" nesnesi ve yardımcı fonksiyonlar.
//
// Bu örnekte nesne HAM (raw) olarak gönderilmektedir: struct'ın bellekteki baytları olduğu
// gibi write ile sokete yazılmakta, karşı tarafta read ile aynı struct'ın içine okunmaktadır.
// Bunun çalışabilmesi için iki tarafın struct'ı BAYT BAYT AYNI biçimde yorumlaması gerekir.
// Bu yöntemin üç tuzağı vardır ve bu dosyada her biri için alınan önlem gösterilmektedir:
//
//   1) Tür boyları: "int" ve "long" derleyiciye ve mimariye göre farklı boyda olabilir
//      (ör. long: Linux x86-64'te 8, Windows'ta 4 bayt). Önlem: <stdint.h>'deki sabit boylu
//      türler (uint32_t, uint16_t) kullanılmaktadır.
//
//   2) Bayt sırası (endianness): x86 ve çoğu ARM little-endian'dır; 0x00003039 sayısı bellekte
//      39 30 00 00 olarak durur. Ağ protokollerinde ortak sıra big-endian'dır (ağ bayt sırası).
//      Önlem: Gönderirken htonl/htons, alırken ntohl/ntohs uygulanmaktadır.
//
//   3) Dolgu (padding): Derleyici alanları hizalamak için araya ve sona boş baytlar
//      koyabilmektedir. Dolgu miktarı derleyiciye ve bayraklara bağlıdır. Önlem: Struct'ın boyu
//      ve alanların konumu static_assert ile derleme anında denetlenmekte, dolgu baytları
//      gönderilmeden önce memset ile sıfırlanmaktadır (aksi hâlde yığındaki eski veri,
//      örneğin bir parola, ağa sızabilir).
//
// Bir dördüncü kısıt da işaretçilerdir (pointer): "char *ad" gibi bir alan gönderilirse karşıya
// adın kendisi değil, gönderen sürecin bellek ADRESİ gider ve karşı tarafta anlamsızdır. Bu
// yüzden ad, sabit boylu bir dizi (char ad[32]) olarak struct'ın içinde tutulmaktadır.

#ifndef OGRENCI_H
#define OGRENCI_H

#include <arpa/inet.h> // htonl, htons, ntohl, ntohs
#include <assert.h>    // static_assert (C11)
#include <errno.h>     // errno, EINTR
#include <stddef.h>    // offsetof
#include <stdint.h>    // uint32_t, uint16_t
#include <stdio.h>     // printf
#include <unistd.h>    // read, write

#define PORT 5003
// Sunucu, notları geçersiz (100'den büyük) bir nesneyi bu harfle işaretleyip geri göndermektedir.
#define GECERSIZ_HARF "--"

// Bellek düzeni (x86-64, gcc), bayt konumlarıyla:
//
//   0      4                                    36     38     40     42        45   48
//   ┌──────┬────────────────────────────────────┬──────┬──────┬──────┬─────────┬────┐
//   │  no  │               ad[32]               │ vize │final │ort100│ harf[3] │dolgu│
//   └──────┴────────────────────────────────────┴──────┴──────┴──────┴─────────┴────┘
//
// Alanların toplamı 45 bayttır. Struct'ın hizalaması en büyük alanın (uint32_t) hizalaması
// olan 4'tür; boyu 4'ün katı olmak zorunda olduğundan sona 3 bayt dolgu eklenmekte ve boy
// 48 olmaktadır. (Dizilerde her elemanın no alanı 4'e hizalı kalsın diye.)
struct ogrenci {
    uint32_t no;            // öğrenci numarası
    char ad[32];            // '\0' ile biten ad; işaretçi değil, dizi
    uint16_t vize;          // 0–100
    uint16_t final;         // 0–100
    uint16_t ortalama_x100; // sunucu doldurur: ortalama × 100 (ör. 72,40 → 7240)
    char harf[3];           // sunucu doldurur: "AA", "BA", ... ve '\0'
};

// Derleme anında denetim: Bu varsayımlar tutmazsa program hiç derlenmez. Böylece farklı bir
// derleyici ya da bayrak (ör. -fpack-struct) düzeni değiştirdiğinde hata sessizce ağa taşınmaz.
static_assert(sizeof(struct ogrenci) == 48, "ogrenci struct'ının boyu 48 olmalıdır");
static_assert(offsetof(struct ogrenci, ad) == 4, "ad 4. baytta başlamalıdır");
static_assert(offsetof(struct ogrenci, vize) == 36, "vize 36. baytta başlamalıdır");
static_assert(offsetof(struct ogrenci, harf) == 42, "harf 42. baytta başlamalıdır");

// Çok baytlı tamsayı alanları ağ bayt sırasına çevrilmektedir (gönderilmeden hemen önce).
// char dizileri tek baytlık elemanlardan oluştuğundan bayt sırasından etkilenmemektedir.
static inline void ag_sirasina(struct ogrenci *o) {
    o->no = htonl(o->no);
    o->vize = htons(o->vize);
    o->final = htons(o->final);
    o->ortalama_x100 = htons(o->ortalama_x100);
}

// Alınan nesnenin tamsayı alanları makinenin bayt sırasına çevrilmektedir.
static inline void makine_sirasina(struct ogrenci *o) {
    o->no = ntohl(o->no);
    o->vize = ntohs(o->vize);
    o->final = ntohs(o->final);
    o->ortalama_x100 = ntohs(o->ortalama_x100);
}

// Kısmi yazmaya karşı döngü: n baytın hepsi yazılana kadar write çağrılmaktadır.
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

// TCP bir bayt akışıdır; 48 baytlık bir nesne iki ya da daha fazla read ile gelebilir.
// Bu fonksiyon TAM n bayt okunana kadar döner.
// Dönüş:  1 → n bayt okundu
//         0 → hiç bayt gelmeden dosya sonu (karşı taraf düzgünce kapattı)
//        -1 → hata ya da nesnenin ortasında dosya sonu (yarım nesne)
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

// Baytları onaltılık (hex) olarak basmaktadır; ağa giden baytların gözle incelenmesi içindir.
static inline void baytlari_bas(const char *baslik, const void *tampon, size_t n) {
    const unsigned char *p = tampon;
    printf("%s (%zu bayt):\n", baslik, n);
    for (size_t i = 0; i < n; i++)
        printf("%02x%s", p[i], (i % 16 == 15 || i == n - 1) ? "\n" : " ");
}

#endif
