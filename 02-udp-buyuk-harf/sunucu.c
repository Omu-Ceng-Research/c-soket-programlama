// 02-udp-buyuk-harf/sunucu.c
//
// UDP büyük harf sunucusu: Gelen her datagram büyük harfe çevrilip gönderen adrese geri
// gönderilmektedir. TCP'den farkları:
//
//   - Bağlantı yoktur: listen ve accept çağrılmaz, el sıkışma yapılmaz.
//   - Tek bir soket bütün istemcilere hizmet vermektedir; her paketin kimden geldiği
//     recvfrom'un doldurduğu adresten öğrenilmekte, cevap sendto ile o adrese gönderilmektedir.
//   - Mesaj sınırları korunmaktadır: Bir sendto karşı tarafta tam olarak bir recvfrom'a
//     karşılık gelmektedir (birleşme ya da bölünme olmaz). Buna karşılık paket kaybolabilir,
//     çoğalabilir ya da sırası değişebilir; UDP bunları düzeltmemektedir.
//
// Sistem çağrılarının sırası:
//
//   socket → bind → [ recvfrom → sendto ] → (tekrar recvfrom)
//
// Derleme ve çalıştırma:
//
//   make
//   ./sunucu                                  # 5002 numaralı UDP portunu dinler
//   strace -e trace=%network ./sunucu

#include <arpa/inet.h>  // htons, htonl, ntohs, inet_ntop
#include <ctype.h>      // toupper
#include <errno.h>      // errno, EINTR
#include <netinet/in.h> // struct sockaddr_in, INADDR_ANY
#include <stdio.h>      // printf, perror, setvbuf
#include <stdlib.h>     // exit
#include <string.h>     // memset
#include <sys/socket.h> // socket, bind, recvfrom, sendto

#define PORT 5002
// Bir UDP datagramı en fazla 65507 bayt veri taşıyabilmektedir (IPv4). Tampon datagramdan
// küçükse fazlası SESSİZCE atılmaktadır; bu örnekte satırlar kısa olduğundan 1024 yeterlidir.
// Kesilme olup olmadığı recvfrom'a MSG_TRUNC bayrağı verilerek anlaşılabilir.
#define TAMPON 1024

static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);

    // 1) socket: SOCK_DGRAM → datagram soketi → UDP.
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
        hata("socket");

    // 2) bind: Sunucunun bilinen bir porta bağlanması gerekmektedir; aksi hâlde istemciler
    //    paketleri nereye göndereceklerini bilemez. Adres yapısı TCP'dekiyle aynıdır.
    struct sockaddr_in adres;
    memset(&adres, 0, sizeof adres);
    adres.sin_family = AF_INET;
    adres.sin_addr.s_addr = htonl(INADDR_ANY);
    adres.sin_port = htons(PORT);
    if (bind(fd, (struct sockaddr *)&adres, sizeof adres) < 0)
        hata("bind");

    // listen ve accept YOKTUR: UDP'de "bağlantı" kavramı bulunmamaktadır.
    printf("sunucu: %d numaralı UDP portu dinleniyor\n", PORT);

    char tampon[TAMPON];
    for (;;) {
        // 3) recvfrom: Bir datagram gelene kadar bloklanmaktadır. Dönüş değeri datagramın
        //    boyudur (0 bayt da geçerli bir datagramdır; TCP'deki gibi "dosya sonu" anlamına
        //    gelmez). Gönderenin adresi kimden'e, adresin boyu uzunluk'a yazılmaktadır.
        struct sockaddr_in kimden;
        socklen_t uzunluk = sizeof kimden;
        ssize_t n = recvfrom(fd, tampon, sizeof tampon, 0, (struct sockaddr *)&kimden, &uzunluk);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            hata("recvfrom");
        }

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &kimden.sin_addr, ip, sizeof ip);
        printf("sunucu: %s:%d adresinden %zd bayt\n", ip, ntohs(kimden.sin_port), n);

        // ASCII harfler büyütülmektedir (Türkçe karakterler için bkz. 01/sunucu.c).
        for (ssize_t i = 0; i < n; i++)
            tampon[i] = (char)toupper((unsigned char)tampon[i]);

        // 4) sendto: Cevap, paketin geldiği adrese (kimden) gönderilmektedir. UDP'de bir
        //    datagram ya bütün olarak gönderilir ya da hiç gönderilmez; kısmi yazma yoktur.
        //    sendto'nun başarılı dönmesi paketin KARŞIYA ULAŞTIĞINI GÖSTERMEZ, yalnızca yerel
        //    ağ yığınına verildiğini gösterir.
        if (sendto(fd, tampon, (size_t)n, 0, (struct sockaddr *)&kimden, uzunluk) < 0)
            perror("sendto"); // tek bir istemcideki sorun sunucuyu durdurmamalıdır
    }
}
