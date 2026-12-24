// 04-nesne-protobuf/sunucu.c
//
// Protobuf nesne sunucusu: 03 ile aynı işi yapmaktadır (ortalama ve harf notu hesaplanıp
// nesne geri gönderilmektedir). Fark, nesnenin ağdaki biçimidir:
//
//   03: struct'ın 48 baytı olduğu gibi; bayt sırası, dolgu ve alan boyları elle yönetilir.
//   04: protobuf kodlaması; bu ayrıntılar protobuf kütüphanesinin işidir. Her mesajın önüne
//       4 baytlık uzunluk yazılmaktadır (bkz. cerceve.h).
//
// Sistem çağrılarının sırası:
//
//   socket → setsockopt → bind → listen → [ accept → (read 4 → read n → write)* → close ]
//
// Derleme ve çalıştırma (protobuf-c gerekir, bkz. README):
//
//   make
//   ./sunucu

#include <signal.h>     // signal, SIGPIPE, SIG_IGN
#include <netinet/in.h> // struct sockaddr_in, INADDR_ANY
#include <sys/socket.h> // socket, setsockopt, bind, listen, accept

#include "cerceve.h"      // PORT, mesaj_al, mesaj_gonder
#include "ogrenci.pb-c.h" // protoc --c_out'un ürettiği Okul__Ogrenci türü ve fonksiyonları

static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

static const char *harf_notu(uint32_t ortalama_x100) {
    if (ortalama_x100 >= 9000) return "AA";
    if (ortalama_x100 >= 8500) return "BA";
    if (ortalama_x100 >= 8000) return "BB";
    if (ortalama_x100 >= 7500) return "CB";
    if (ortalama_x100 >= 7000) return "CC";
    if (ortalama_x100 >= 6500) return "DC";
    if (ortalama_x100 >= 6000) return "DD";
    if (ortalama_x100 >= 5000) return "FD";
    return "FF";
}

static void istemciye_hizmet(int baglanti) {
    uint8_t *govde;
    uint32_t uzunluk;
    int durum;
    while ((durum = mesaj_al(baglanti, &govde, &uzunluk)) == 1) {
        // unpack (çözme): Baytlar bir Okul__Ogrenci nesnesine çözülmektedir. Kütüphane bellek
        // ayırır (ilk argüman NULL → varsayılan malloc). Bozuk baytlarda NULL döner; ağdan
        // gelen veri bu yüzden ayrıca denetlenmektedir. Metin alanları (ad) '\0' ile biten
        // C dizgileri olarak verilmektedir; 03'teki gibi elle '\0' koymak gerekmemektedir.
        Okul__Ogrenci *gelen = okul__ogrenci__unpack(NULL, uzunluk, govde);
        free(govde);
        if (gelen == NULL) {
            fprintf(stderr, "sunucu: çözülemeyen mesaj (%u bayt), bağlantı kapatılıyor\n", uzunluk);
            return;
        }
        // Cevap AYRI bir nesnede kurulmaktadır. Çözülen nesnenin alanlarına (ör. harf) kendi
        // dizgimizi yazmak hatalı olurdu: free_unpacked o dizgiyi de free etmeye çalışır.
        // OKUL__OGRENCI__INIT bütün alanları varsayılan değerleriyle (0, boş dizgi) doldurur.
        Okul__Ogrenci cevap = OKUL__OGRENCI__INIT;
        cevap.no = gelen->no;
        cevap.ad = gelen->ad; // yalnızca işaretçi kopyalanır; gelen serbest bırakılana kadar geçerli
        cevap.vize = gelen->vize;
        cevap.final = gelen->final;
        if (gelen->vize > 100 || gelen->final > 100) {
            // Geçersiz nesne de CEVAPSIZ bırakılmamaktadır. İstemci her mesaj için bir cevap
            // beklemekte ve cevapları gönderme sırasına göre eşleştirmektedir. Cevap verilmeseydi
            // istemci hiç gelmeyecek bir cevabı sonsuza kadar beklerdi. Bu yüzden ortalama 0
            // (proto3'te ağa hiç gitmez) ve harf GECERSIZ_HARF ("--") olarak gönderilmektedir.
            fprintf(stderr, "sunucu: geçersiz not (no=%u), \"%s\" olarak geri gönderiliyor\n",
                    gelen->no, GECERSIZ_HARF);
            cevap.harf = (char *)GECERSIZ_HARF;
        } else {
            cevap.ortalama_x100 = gelen->vize * 40 + gelen->final * 60;
            cevap.harf = (char *)harf_notu(cevap.ortalama_x100);
            printf("sunucu: %u %-12s vize=%3u final=%3u → %u,%02u %s (%u bayt geldi)\n", cevap.no,
                   cevap.ad, cevap.vize, cevap.final, cevap.ortalama_x100 / 100,
                   cevap.ortalama_x100 % 100, cevap.harf, uzunluk);
        }

        // pack (kodlama): Önce gerekecek boy hesaplanmakta, o kadar bellek ayrılıp nesne
        // baytlara kodlanmaktadır. Kodlama bayt sırasından ve dolgudan bağımsızdır.
        size_t boy = okul__ogrenci__get_packed_size(&cevap);
        uint8_t *tampon = malloc(boy > 0 ? boy : 1);
        if (tampon == NULL)
            hata("malloc");
        okul__ogrenci__pack(&cevap, tampon);
        int sonuc = mesaj_gonder(baglanti, tampon, (uint32_t)boy);
        free(tampon);
        // cevap.ad gelen'in belleğini gösterdiği için gelen ancak paketlemeden SONRA
        // serbest bırakılmaktadır.
        okul__ogrenci__free_unpacked(gelen, NULL);
        if (sonuc < 0) {
            perror("write");
            return;
        }
    }
    if (durum < 0)
        perror("sunucu: mesaj alınamadı");
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    // Karşı tarafın kapattığı bir sokete write yapılırsa çekirdek sürece SIGPIPE göndermektedir
    // ve bu sinyalin varsayılan davranışı süreci SONLANDIRMAKTIR. Tek bir istemcinin erken
    // kapanması bütün sunucuyu düşürmesin diye sinyal yok sayılmaktadır; bu durumda write
    // -1 dönüp errno'yu EPIPE yapmaktadır. (Alternatif: send(..., MSG_NOSIGNAL).)
    signal(SIGPIPE, SIG_IGN);

    // socket / setsockopt / bind / listen: 01-tcp-buyuk-harf/sunucu.c'deki açıklamalarla aynıdır.
    int dinleyen = socket(AF_INET, SOCK_STREAM, 0);
    if (dinleyen < 0)
        hata("socket");
    int evet = 1;
    if (setsockopt(dinleyen, SOL_SOCKET, SO_REUSEADDR, &evet, sizeof evet) < 0)
        hata("setsockopt");
    struct sockaddr_in adres;
    memset(&adres, 0, sizeof adres);
    adres.sin_family = AF_INET;
    adres.sin_addr.s_addr = htonl(INADDR_ANY);
    adres.sin_port = htons(PORT);
    if (bind(dinleyen, (struct sockaddr *)&adres, sizeof adres) < 0)
        hata("bind");
    if (listen(dinleyen, 8) < 0)
        hata("listen");
    printf("sunucu: %d numaralı port dinleniyor (protobuf)\n", PORT);

    for (;;) {
        int baglanti = accept(dinleyen, NULL, NULL);
        if (baglanti < 0) {
            if (errno == EINTR)
                continue;
            hata("accept");
        }
        istemciye_hizmet(baglanti);
        close(baglanti);
    }
}
