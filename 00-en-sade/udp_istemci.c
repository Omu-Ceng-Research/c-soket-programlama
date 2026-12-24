// 00-en-sade/udp_istemci.c — En sade UDP istemcisi: sunucuya "merhaba" datagramı gönderilip
// cevabı basılmaktadır. Hata denetimi bilerek konmamıştır; amaç çağrıların sırasını göstermektir.
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main(void) {
    int s = socket(AF_INET, SOCK_DGRAM, 0);           // 1) UDP soketi açılır (connect yok)

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(6001);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);

    sendto(s, "merhaba", 7, 0,                        // 2) datagram gönderilir; hedef her
           (struct sockaddr *)&a, sizeof a);          //    sendto'da ayrıca verilir
    char buf[100];
    int n = recvfrom(s, buf, sizeof buf, 0, NULL, NULL); // 3) cevap datagramı alınır
    printf("cevap: %.*s\n", n, buf);

    close(s);                                         // 4) soket kapatılır
}
