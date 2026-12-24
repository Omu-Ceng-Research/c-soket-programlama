// 00-en-sade/tcp_istemci.c — En sade TCP istemcisi: sunucuya "merhaba" gönderilip cevabı
// basılmaktadır. Hata denetimi bilerek konmamıştır; amaç çağrıların sırasını göstermektir.
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0);          // 1) TCP soketi açılır

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(6000);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);     //    sunucunun adresi metinden çevrilir
    connect(s, (struct sockaddr *)&a, sizeof a);      // 2) sunucuya bağlanılır (el sıkışma)

    write(s, "merhaba", 7);                           // 3) mesaj gönderilir
    char buf[100];
    int n = read(s, buf, sizeof buf);                 // 4) cevap okunur
    printf("cevap: %.*s\n", n, buf);

    close(s);                                         // 5) soket kapatılır (sunucuya FIN gider)
}
