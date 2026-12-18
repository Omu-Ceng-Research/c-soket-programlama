// 02-udp-buyuk-harf/istemci.c
//
// UDP büyük harf istemcisi: Standart girdiden okunan her satır tek bir datagram olarak
// sunucuya gönderilmekte, cevap datagramı beklenmektedir. UDP paket kaybını düzeltmediği için
// cevap için bir zaman aşımı (2 sn) konmaktadır; süre dolarsa paket kayıp sayılmaktadır.
//
// Sistem çağrılarının sırası:
//
//   socket → setsockopt(SO_RCVTIMEO) → [ sendto → recvfrom ] → close
//
// Derleme ve çalıştırma:
//
//   make
//   ./istemci                       # 127.0.0.1:5002'ye gönderir
//   printf 'merhaba\ndunya\n' | ./istemci
//
// Sunucu çalışmıyorken de sendto başarılı dönmektedir (UDP'de karşı tarafın varlığı
// denetlenmez); fark ancak cevap gelmeyince (2 sn zaman aşımı) anlaşılmaktadır. Bunu deneyiniz.

#include <arpa/inet.h>  // htons, inet_pton, ntohs
#include <errno.h>      // errno, EAGAIN, EWOULDBLOCK, EINTR
#include <netinet/in.h> // struct sockaddr_in
#include <stdio.h>      // printf, fgets, perror
#include <stdlib.h>     // exit
#include <string.h>     // memset, strlen
#include <sys/socket.h> // socket, setsockopt, sendto, recvfrom
#include <sys/time.h>   // struct timeval
#include <unistd.h>     // close

#define PORT 5002
#define SATIR 1024

static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

int main(int argc, char *argv[]) {
    const char *sunucu_ip = argc > 1 ? argv[1] : "127.0.0.1";

    // 1) socket: UDP soketi. connect çağrılmamaktadır; hedef her sendto'da ayrıca verilmektedir.
    //    (İstenirse UDP soketinde de connect çağrılabilir: el sıkışma yapılmaz, yalnızca
    //    varsayılan hedef ayarlanır ve başka adreslerden gelen paketler süzülür.)
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
        hata("socket");

    // 2) setsockopt(SO_RCVTIMEO): recvfrom'un en fazla 2 sn bloklanması sağlanmaktadır. Süre
    //    dolarsa recvfrom -1 dönmekte ve errno EAGAIN (ya da EWOULDBLOCK) olmaktadır.
    //    Bu olmadan, kaybolan bir paketin cevabı sonsuza kadar beklenirdi.
    struct timeval sure = {.tv_sec = 2, .tv_usec = 0};
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &sure, sizeof sure) < 0)
        hata("setsockopt");

    struct sockaddr_in sunucu;
    memset(&sunucu, 0, sizeof sunucu);
    sunucu.sin_family = AF_INET;
    sunucu.sin_port = htons(PORT);
    if (inet_pton(AF_INET, sunucu_ip, &sunucu.sin_addr) != 1) {
        fprintf(stderr, "geçersiz IPv4 adresi: %s\n", sunucu_ip);
        return 1;
    }

    char satir[SATIR], cevap[SATIR];
    while (fgets(satir, sizeof satir, stdin) != NULL) {
        size_t n = strlen(satir);

        // 3) sendto: Satır TEK bir datagram olarak gönderilmektedir. Soket ilk kez sendto ile
        //    kullanıldığında çekirdek ona geçici bir yerel port atamaktadır (örtük bind).
        //    Sunucu çalışmıyor olsa da bu çağrı başarılı döner.
        if (sendto(fd, satir, n, 0, (struct sockaddr *)&sunucu, sizeof sunucu) < 0)
            hata("sendto");

        // 4) recvfrom: Cevap datagramı beklenmektedir. Gönderen adresi kimden'e yazılmaktadır;
        //    gerçek bir uygulamada bu adresin sunucunun adresiyle aynı olduğu denetlenmelidir,
        //    çünkü UDP soketine herhangi bir makine paket gönderebilir.
        struct sockaddr_in kimden;
        socklen_t uzunluk = sizeof kimden;
        ssize_t gelen = recvfrom(fd, cevap, sizeof cevap, 0, (struct sockaddr *)&kimden, &uzunluk);
        if (gelen < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Zaman aşımı: istek ya da cevap kaybolmuş, ya da sunucu çalışmıyor.
                // Güvenilir teslim gerekiyorsa yeniden gönderme uygulamanın işidir.
                printf("istemci: 2 sn içinde cevap gelmedi (paket kaybolmuş olabilir)\n");
                continue;
            }
            // Not: Hedef portta kimse yoksa karşı makine ICMP "port unreachable" göndermektedir.
            // Bu soket connect edilmediği için çekirdek bu hatayı bildirmemekte, recvfrom
            // yalnızca zaman aşımına uğramaktadır (EAGAIN). Soket connect edilip send/recv
            // kullanılsaydı recv ECONNREFUSED dönerdi (bkz. README, etkinlik 2.3).
            hata("recvfrom");
        }
        // Datagram sınırları korunduğu için TCP'deki gibi tam_oku döngüsüne gerek yoktur:
        // tek recvfrom tek bir cevabın tamamını getirmektedir.
        printf("istemci: %.*s", (int)gelen, cevap);
    }

    // 5) close: UDP'de karşı tarafa hiçbir şey gönderilmez (FIN yoktur); sunucu istemcinin
    //    gittiğini bilmemektedir.
    close(fd);
    return 0;
}
