// 00-en-sade/tcp_sunucu.c — En sade TCP sunucusu: tek istemciden bir mesaj alınıp aynısı geri
// gönderilmektedir. Hata denetimi bilerek konmamıştır; amaç çağrıların sırasını göstermektir.
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0);          // 1) TCP soketi açılır

    int evet = 1;                                     // 2) port TIME_WAIT'teyken de bağlanabilsin
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &evet, sizeof evet); //    (sunucu hemen yeniden açılınca)

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(6000);                         //    port ağ bayt sırasıyla yazılır
    a.sin_addr.s_addr = htonl(INADDR_ANY);            //    bütün arayüzler (0.0.0.0)
    bind(s, (struct sockaddr *)&a, sizeof a);         // 3) soket 6000 numaralı porta bağlanır

    listen(s, 5);                                     // 4) soket dinlemeye alınır
    int c = accept(s, NULL, NULL);                    // 5) istemci beklenir; yeni soket döner

    char buf[100];
    int n = read(c, buf, sizeof buf);                 // 6) istemcinin mesajı okunur
    write(c, buf, n);                                 // 7) aynı baytlar geri yazılır

    close(c);                                         // 8) istemci soketi kapatılır
    close(s);                                         // 9) dinleyen soket kapatılır
}
