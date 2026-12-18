// 01-tcp-buyuk-harf/istemci.c
//
// TCP büyük harf istemcisi: Standart girdiden okunan her satır sunucuya gönderilmekte,
// sunucunun büyük harfe çevirerek geri gönderdiği aynı uzunluktaki cevap ekrana basılmaktadır.
// Standart girdi bitince (Ctrl+D ya da pipe sonu) bağlantı kapatılmaktadır.
//
// Sistem çağrılarının sırası:
//
//   socket → connect → [ write → read ... ] → close
//
// Derleme ve çalıştırma:
//
//   make
//   ./istemci                      # 127.0.0.1:5001'e bağlanır, satırları klavyeden okur
//   ./istemci 192.168.1.20         # başka bir makinedeki sunucuya bağlanır
//   printf 'merhaba\ndunya\n' | ./istemci
//
// İstemci bind çağırmamaktadır: connect sırasında çekirdek sokete kendiliğinden bir yerel IP
// ve geçici (ephemeral) bir port atamaktadır (Linux'ta 32768–60999 aralığı:
// /proc/sys/net/ipv4/ip_local_port_range).

#include <arpa/inet.h>  // htons, inet_pton
#include <errno.h>      // errno, EINTR
#include <netinet/in.h> // struct sockaddr_in
#include <stdio.h>      // printf, fgets, perror, fprintf
#include <stdlib.h>     // exit
#include <string.h>     // memset, strlen
#include <sys/socket.h> // socket, connect
#include <unistd.h>     // read, write, close

#define PORT 5001
#define SATIR 1024

static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

// Kısmi yazmaya karşı döngü (ayrıntı: sunucu.c).
static int tam_yaz(int fd, const char *p, size_t n) {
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

// read de istenen kadar bayt dönmek zorunda değildir: TCP'de veri parça parça gelebilir.
// Sunucu her baytı aynen (büyük harfe çevrilmiş olarak) geri gönderdiği için cevabın boyu
// bilinmektedir; o kadar bayt gelene kadar okunmaktadır.
// Dönüş: okunan bayt sayısı (karşı taraf erken kapattıysa n'den az), hatada -1.
static ssize_t tam_oku(int fd, char *p, size_t n) {
    size_t toplam = 0;
    while (toplam < n) {
        ssize_t okunan = read(fd, p + toplam, n - toplam);
        if (okunan < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (okunan == 0) // dosya sonu: sunucu bağlantıyı kapatmış
            break;
        toplam += (size_t)okunan;
    }
    return (ssize_t)toplam;
}

int main(int argc, char *argv[]) {
    const char *sunucu_ip = argc > 1 ? argv[1] : "127.0.0.1";

    // 1) socket: Sunucudakiyle aynı tür bir TCP soketi oluşturulmaktadır.
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        hata("socket");

    // Sunucunun adresi hazırlanmaktadır. inet_pton: "127.0.0.1" metnini ağ bayt sıralı
    // 32 bitlik adrese çevirmektedir (presentation → network). Geçersiz metinde 0 döner.
    struct sockaddr_in sunucu;
    memset(&sunucu, 0, sizeof sunucu);
    sunucu.sin_family = AF_INET;
    sunucu.sin_port = htons(PORT);
    if (inet_pton(AF_INET, sunucu_ip, &sunucu.sin_addr) != 1) {
        fprintf(stderr, "geçersiz IPv4 adresi: %s\n", sunucu_ip);
        return 1;
    }

    // 2) connect: Sunucuya üçlü el sıkışma (SYN → SYN-ACK → ACK) başlatılmakta ve tamamlanana
    //    kadar beklenmektedir. Olası hatalar:
    //      ECONNREFUSED: o portu dinleyen yok (sunucu çalışmıyor)
    //      ETIMEDOUT   : karşı makineden hiç cevap gelmedi (güvenlik duvarı, yanlış IP)
    //      ENETUNREACH : hedef ağa yol yok
    if (connect(fd, (struct sockaddr *)&sunucu, sizeof sunucu) < 0)
        hata("connect");
    printf("istemci: %s:%d adresine bağlanıldı\n", sunucu_ip, PORT);

    // 3) write → read döngüsü: Her satır gönderilip cevabı beklenmektedir (istek–cevap).
    char satir[SATIR], cevap[SATIR];
    while (fgets(satir, sizeof satir, stdin) != NULL) {
        size_t n = strlen(satir); // satır sonundaki '\n' de gönderilmektedir
        if (tam_yaz(fd, satir, n) < 0)
            hata("write");
        ssize_t gelen = tam_oku(fd, cevap, n);
        if (gelen < 0)
            hata("read");
        if ((size_t)gelen < n) {
            fprintf(stderr, "istemci: sunucu bağlantıyı erken kapattı\n");
            break;
        }
        // cevap '\0' ile bitmediği için uzunluk belirtilerek basılmaktadır.
        printf("istemci: %.*s", (int)gelen, cevap);
    }

    // 4) close: Bağlantı kapatılmakta, sunucuya FIN gönderilmektedir. Sunucudaki read bunu
    //    0 (dosya sonu) olarak görmekte ve döngüsünden çıkmaktadır.
    close(fd);
    return 0;
}
