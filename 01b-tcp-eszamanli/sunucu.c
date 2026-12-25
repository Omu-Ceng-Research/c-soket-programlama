// 01b-tcp-eszamanli/sunucu.c
//
// EŞZAMANLI (concurrent) TCP büyük harf sunucusu. 01'deki sunucuyla aynı işi yapmaktadır; fark,
// her istemci için fork ile bir ÇOCUK SÜREÇ açılmasıdır. İstemciye çocuk hizmet vermekte, ebeveyn
// hemen accept'e dönüp sıradaki istemciyi kabul etmektedir. Böylece birden çok istemci aynı anda
// cevap almaktadır.
//
// 01 neden yetmiyor? 01 iteratiftir: Bir istemcinin read/write döngüsündeyken accept çağırmaz.
// İkinci istemcinin connect'i yine başarılı döner (el sıkışmayı çekirdek yapar, bağlantı listen
// kuyruğunda bekler), gönderdiği baytlar sunucunun alma tamponunda okunmadan durur. Cevap ancak
// birinci istemci ayrılınca gelir (bkz. README, bölüm 1).
//
// Sistem çağrılarının sırası:
//
//   ebeveyn: socket → setsockopt → bind → listen → [ accept → fork → close(bağlantı) ] → accept ...
//   çocuk  :                                          close(dinleyen) → read ⇄ write → close → exit
//   SIGCHLD geldiğinde ebeveyn: waitpid (biten çocukların zombi kalmaması için)
//
// Derleme ve çalıştırma:
//
//   make
//   ./sunucu                                  # 01 ile aynı port: 5001
//   strace -f -e trace=%network,%process,read,write,close ./sunucu   # -f: çocukları da izler
//
// İstemci 01'deki istemcinin aynısıdır (Makefile ../01-tcp-buyuk-harf/istemci.c'yi derler).
// socket, setsockopt, bind, listen, tam_yaz ve büyük harf döngüsünün ayrıntılı açıklaması
// 01-tcp-buyuk-harf/sunucu.c'dedir. Ayrıntı için: man 2 fork, man 2 waitpid, man 7 signal.

#include <arpa/inet.h>  // htons, htonl, ntohs, inet_ntop
#include <ctype.h>      // toupper
#include <errno.h>      // errno, EINTR
#include <signal.h>     // sigaction, SIGCHLD, SIGPIPE, SIG_IGN
#include <netinet/in.h> // struct sockaddr_in, INADDR_ANY
#include <stdio.h>      // printf, perror, setvbuf
#include <stdlib.h>     // exit, _exit
#include <string.h>     // memset
#include <sys/socket.h> // socket, setsockopt, bind, listen, accept
#include <sys/wait.h>   // waitpid, WNOHANG
#include <unistd.h>     // fork, read, write, close, getpid

#define PORT 5001
#define KUYRUK 8
#define TAMPON 1024

static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

// Kısmi yazmaya karşı döngü (açıklaması 01'dedir).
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

// SIGCHLD işleyicisi: Biten çocuk süreçler toplanmaktadır.
//
// Bir çocuk bittiğinde çekirdek onun çıkış durumunu ebeveyn okuyana kadar saklamaktadır; bu
// arada çocuk ZOMBİ'dir (ps'te "Z" ya da <defunct>). Ebeveyn hiç beklemezse zombiler birikir ve
// süreç tablosunu doldurur. waitpid bu durumu okuyup zombiyi kaldırmaktadır.
//
// - WNOHANG: Biten çocuk yoksa beklemeden 0 dönülür (işleyici bloklanmamalıdır).
// - Döngü: Aynı anda birden çok çocuk biterse çekirdek tek bir SIGCHLD iletebilir (bekleyen
//   sinyaller sayılmaz, birleşir). Bu yüzden bitmiş çocuk kalmayana kadar waitpid çağrılmaktadır.
// - errno saklanmaktadır: İşleyici ana programın ortasında çalışır; waitpid errno'yu
//   değiştirirse ana programın az önce baktığı errno bozulur.
static void cocuk_bitti(int sinyal) {
    (void)sinyal;
    int eski_errno = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0)
        ;
    errno = eski_errno;
}

// Çocuk sürecin işi: 01'deki read ⇄ write döngüsünün aynısı.
static void istemciye_hizmet(int baglanti, const char *ip, int port) {
    char tampon[TAMPON];
    ssize_t n;
    while ((n = read(baglanti, tampon, sizeof tampon)) > 0) {
        for (ssize_t i = 0; i < n; i++)
            tampon[i] = (char)toupper((unsigned char)tampon[i]);
        if (tam_yaz(baglanti, tampon, (size_t)n) < 0) {
            perror("write");
            break;
        }
    }
    if (n < 0)
        perror("read");
    printf("sunucu[%d]: %s:%d ayrıldı\n", getpid(), ip, port);
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN); // açıklaması 01'dedir

    // SIGCHLD işleyicisi sigaction ile kurulmaktadır.
    // SA_RESTART: Ebeveyn accept'te beklerken SIGCHLD gelirse çekirdek accept'i işleyiciden
    // sonra kendiliğinden yeniden başlatmaktadır. Bu bayrak olmadan accept -1 dönüp errno'yu
    // EINTR yapardı (aşağıdaki EINTR denetimi yine de güvenlik için bırakılmıştır).
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = cocuk_bitti;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGCHLD, &sa, NULL) < 0)
        hata("sigaction");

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
    if (listen(dinleyen, KUYRUK) < 0)
        hata("listen");
    printf("sunucu[%d]: %d numaralı port dinleniyor (eşzamanlı, her istemciye bir süreç)\n",
           getpid(), PORT);

    for (;;) {
        struct sockaddr_in istemci;
        socklen_t uzunluk = sizeof istemci;
        int baglanti = accept(dinleyen, (struct sockaddr *)&istemci, &uzunluk);
        if (baglanti < 0) {
            if (errno == EINTR)
                continue;
            hata("accept");
        }
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &istemci.sin_addr, ip, sizeof ip);
        int port = ntohs(istemci.sin_port);

        // fork: Sürecin bir kopyası oluşturulmaktadır. İki süreç de fork'tan döner:
        //   ebeveynde dönüş değeri çocuğun PID'idir (> 0), çocukta 0'dır, hatada -1'dir.
        // Çocuk, ebeveynin AÇIK TANIMLAYICILARININ KOPYALARINI almaktadır: fork'tan sonra hem
        // dinleyen hem de baglanti iki süreçte de açıktır ve aynı çekirdek soketlerini gösterir.
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            close(baglanti); // bu istemciye hizmet verilemiyor; sunucu çalışmaya devam eder
            continue;
        }

        if (pid == 0) {
            // ÇOCUK: Dinleyen soket kapatılmaktadır; çocuk yeni bağlantı kabul etmeyecektir.
            // (Kapatılmasa da çalışırdı, ama çocukta gereksiz bir tanımlayıcı açık kalırdı.)
            close(dinleyen);
            printf("sunucu[%d]: %s:%d bağlandı\n", getpid(), ip, port);
            istemciye_hizmet(baglanti, ip, port);
            close(baglanti);
            // _exit: exit'ten farkı, stdio tamponlarını boşaltıp atexit işlevlerini
            // çalıştırmamasıdır. Ebeveynden kopyalanmış, henüz yazılmamış bir tampon varsa iki
            // kez yazılması böylece önlenmektedir. (stdout burada satır tamponludur ve her printf
            // satır sonuyla bittiği için tampon zaten boştur.)
            _exit(0);
        }

        // EBEVEYN: Bağlantı tanımlayıcısı KAPATILMALIDIR. Bağlantıyla artık çocuk ilgilenmektedir.
        // Kapatılmazsa iki sorun çıkar:
        //   1) Çekirdek, bir soketi ancak ona açık son tanımlayıcı kapatılınca kapatmaktadır.
        //      Çocuk close yapsa bile ebeveyndeki kopya açık kaldığı için istemciye FIN gitmez.
        //   2) Her istemcide ebeveynde bir tanımlayıcı birikir; sınıra (ulimit -n) ulaşılınca
        //      accept EMFILE hatası verir.
        close(baglanti);
    }
}
