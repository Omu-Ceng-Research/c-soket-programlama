// 00-en-sade/udp_sunucu.c — En sade UDP sunucusu: tek bir datagram alınıp gönderene geri
// gönderilmektedir. Hata denetimi bilerek konmamıştır; amaç çağrıların sırasını göstermektir.
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main(void) {
    int s = socket(AF_INET, SOCK_DGRAM, 0);           // 1) UDP soketi açılır

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(6001);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    bind(s, (struct sockaddr *)&a, sizeof a);         // 2) soket porta bağlanır (listen/accept yok)

    char buf[100];
    struct sockaddr_in kimden;
    socklen_t len = sizeof kimden;
    int n = recvfrom(s, buf, sizeof buf, 0,           // 3) datagram alınır; gönderenin adresi
                     (struct sockaddr *)&kimden, &len); //    kimden'e yazılır
    sendto(s, buf, n, 0,                              // 4) aynı baytlar o adrese geri gönderilir
           (struct sockaddr *)&kimden, len);

    close(s);                                         // 5) soket kapatılır
}
