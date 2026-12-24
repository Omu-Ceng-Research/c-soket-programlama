// 03-nesne-ham/sunucu.c
//
// Ham nesne sunucusu: TCP üzerinden 48 baytlık "struct ogrenci" nesneleri alınmakta,
// ortalama (vize %40 + final %60) ve harf notu hesaplanıp nesne geri gönderilmektedir.
// Bir bağlantıda istenen sayıda nesne gönderilebilir; istemci bağlantıyı kapatınca sunucu
// sıradaki istemciyi beklemektedir.
//
// Sistem çağrılarının sırası 01 ile aynıdır; fark, okunan baytların yorumlanmasındadır:
//
//   socket → setsockopt → bind → listen → [ accept → (read ×k → write)* → close ]
//
// Çerçeveleme (framing): TCP mesaj sınırı tutmadığından alıcının "bir nesne nerede bitiyor?"
// sorusunu cevaplayabilmesi gerekir. Burada cevap kolaydır: Her nesne tam olarak
// sizeof(struct ogrenci) = 48 bayttır (sabit boylu kayıt). Değişken boylu mesajlarda
// (bkz. 04) her mesajın önüne boyu yazılmaktadır.
//
// Derleme ve çalıştırma:
//
//   make
//   ./sunucu

#include <signal.h>     // signal, SIGPIPE, SIG_IGN
#include <netinet/in.h> // struct sockaddr_in, INADDR_ANY
#include <stdlib.h>     // exit
#include <string.h>     // memset, strcpy
#include <sys/socket.h> // socket, setsockopt, bind, listen, accept

#include "ogrenci.h" // struct ogrenci, ag_sirasina, makine_sirasina, tam_oku, tam_yaz

static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

// Ortalamaya göre harf notu. Eşikler × 100 ile karşılaştırılmaktadır (7240 = 72,40).
static const char *harf_notu(uint16_t ortalama_x100) {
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

// Bir bağlantıdaki bütün nesneler işlenmektedir.
static void istemciye_hizmet(int baglanti) {
    struct ogrenci o;
    int durum;
    // tam_oku 48 bayt gelene kadar gerekirse birden çok read yapmaktadır.
    while ((durum = tam_oku(baglanti, &o, sizeof o)) == 1) {
        // Ağdan gelen tamsayılar big-endian'dır; hesaplamadan önce makinenin sırasına çevrilir.
        makine_sirasina(&o);

        // Ağdan gelen veriye güvenilmemelidir: Ad '\0' ile bitmiyorsa printf dizinin sonunu
        // aşıp belleği okumaya devam eder. Son bayt her durumda '\0' yapılmaktadır.
        o.ad[sizeof o.ad - 1] = '\0';
        if (o.vize > 100 || o.final > 100) {
            // Geçersiz nesne de CEVAPSIZ bırakılmamaktadır. İstemci her nesne için bir cevap
            // beklemekte ve cevapları gönderme sırasına göre eşleştirmektedir. Cevap verilmeseydi
            // istemci hiç gelmeyecek bir cevabı sonsuza kadar beklerdi. Bu yüzden nesne
            // ortalama 0 ve harf GECERSIZ_HARF ("--") ile işaretlenip geri gönderilmektedir.
            fprintf(stderr, "sunucu: geçersiz not (no=%u), \"%s\" olarak geri gönderiliyor\n",
                    o.no, GECERSIZ_HARF);
            o.ortalama_x100 = 0;
            strcpy(o.harf, GECERSIZ_HARF);
        } else {
            // vize × 0,4 + final × 0,6, sonucu × 100 → vize × 40 + final × 60 (tamsayı
            // aritmetiği; kayan nokta sayılarının ağda gönderilmesi ayrı bir konudur, bkz. README).
            o.ortalama_x100 = (uint16_t)(o.vize * 40 + o.final * 60);
            strcpy(o.harf, harf_notu(o.ortalama_x100));
            printf("sunucu: %u %-12s vize=%3u final=%3u → %u,%02u %s\n", o.no, o.ad, o.vize,
                   o.final, o.ortalama_x100 / 100, o.ortalama_x100 % 100, o.harf);
        }

        // Göndermeden önce yeniden ağ bayt sırasına çevrilmekte ve 48 bayt tek write ile
        // (gerekirse döngüyle) yazılmaktadır. Dolgu baytları istemcinin sıfırladığı hâliyle
        // geri gitmektedir; sunucu struct'ı kendisi oluştursaydı memset ile sıfırlamalıydı.
        ag_sirasina(&o);
        if (tam_yaz(baglanti, &o, sizeof o) < 0) {
            perror("write");
            return;
        }
    }
    if (durum < 0)
        fprintf(stderr, "sunucu: okuma hatası ya da yarım nesne\n");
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
    printf("sunucu: %d numaralı port dinleniyor (nesne boyu %zu bayt)\n", PORT,
           sizeof(struct ogrenci));

    for (;;) {
        // İstemcinin adresi gerekmediği için accept'in son iki argümanı NULL verilmektedir.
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
