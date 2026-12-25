// 01-tcp-buyuk-harf/sunucu.c
//
// TCP büyük harf sunucusu: Bağlanan istemciden gelen baytlar büyük harfe çevrilip aynı
// bağlantıdan geri gönderilmektedir. İstemci bağlantıyı kapatınca sunucu bir sonraki
// istemciyi beklemektedir (iteratif sunucu: aynı anda tek istemciye hizmet verilmektedir).
// İkinci bir istemci bu sırada bağlanabilir, ama cevabını ancak birinci istemci ayrılınca alır.
// Her istemciye fork ile ayrı bir süreç açan eşzamanlı hâli: 01b-tcp-eszamanli/sunucu.c.
//
// Sistem çağrılarının sırası:
//
//   socket → setsockopt → bind → listen → [ accept → read ⇄ write → close ] → (tekrar accept)
//
// Derleme ve çalıştırma:
//
//   make
//   ./sunucu                       # 5001 numaralı portu dinler
//   strace -f -e trace=%network,read,write,close ./sunucu   # çağrıları izlemek için
//
// Bu dosyada her sistem çağrısının üstünde ne yaptığı ve hangi hatayı dönebileceği
// açıklanmaktadır. Ayrıntı için: man 2 socket, man 2 bind, man 2 listen, man 2 accept, man 7 tcp.

#include <arpa/inet.h>  // htons, htonl, ntohs, inet_ntop: bayt sırası ve adres dönüşümleri
#include <ctype.h>      // toupper
#include <errno.h>      // errno, EINTR
#include <signal.h>     // signal, SIGPIPE, SIG_IGN
#include <netinet/in.h> // struct sockaddr_in, INADDR_ANY
#include <stdio.h>      // printf, perror, setvbuf
#include <stdlib.h>     // exit
#include <string.h>     // memset
#include <sys/socket.h> // socket, setsockopt, bind, listen, accept
#include <unistd.h>     // read, write, close

#define PORT 5001     // Dinlenecek port. 1024'ten küçük portlar root yetkisi gerektirmektedir.
#define KUYRUK 8      // listen'e verilen bekleme kuyruğu uzunluğu (backlog)
#define TAMPON 1024   // Bir read çağrısında okunacak en fazla bayt

// Hata iletisini errno'nun metniyle birlikte basıp programı sonlandırmaktadır.
// perror, son sistem çağrısının errno değerini "Address already in use" gibi bir metne çevirir.
static void hata(const char *mesaj) {
    perror(mesaj);
    exit(1);
}

// write, istenen baytların HEPSİNİ yazacağını garanti etmemektedir (kısmi yazma, short write).
// Soketlerde çekirdeğin gönderme tamponu doluysa write daha az bayt yazıp dönebilir. Bu yüzden
// bütün baytlar gidene kadar döngü kurulmaktadır. Başarıda 0, hatada -1 dönülmektedir.
static int tam_yaz(int fd, const char *p, size_t n) {
    while (n > 0) {
        ssize_t yazilan = write(fd, p, n);
        if (yazilan < 0) {
            if (errno == EINTR) // Bir sinyal çağrıyı yarıda kestiyse yeniden denenir.
                continue;
            return -1;
        }
        p += yazilan;
        n -= (size_t)yazilan;
    }
    return 0;
}

int main(void) {
    // Çıktı bir dosyaya ya da pipe'a yönlendirildiğinde de satır satır görünsün diye
    // stdout satır tamponlu yapılmaktadır (varsayılan: terminal değilse tam tamponlu).
    setvbuf(stdout, NULL, _IOLBF, 0);
    // Karşı tarafın kapattığı bir sokete write yapılırsa çekirdek sürece SIGPIPE göndermektedir
    // ve bu sinyalin varsayılan davranışı süreci SONLANDIRMAKTIR. Tek bir istemcinin erken
    // kapanması bütün sunucuyu düşürmesin diye sinyal yok sayılmaktadır; bu durumda write
    // -1 dönüp errno'yu EPIPE yapmaktadır. (Alternatif: send(..., MSG_NOSIGNAL).)
    signal(SIGPIPE, SIG_IGN);

    // 1) socket: Çekirdekte bir soket nesnesi oluşturulup ona bağlı bir dosya tanımlayıcısı
    //    (file descriptor) dönülmektedir. Soket bundan sonra bir dosya gibi read/write/close ile
    //    kullanılabilmektedir.
    //      AF_INET     : IPv4 adres ailesi (IPv6 için AF_INET6)
    //      SOCK_STREAM : Bağlantılı, sıralı, güvenilir bayt akışı → TCP
    //      0           : Protokol; AF_INET + SOCK_STREAM için tek seçenek TCP olduğundan 0 yeterlidir.
    int dinleyen = socket(AF_INET, SOCK_STREAM, 0);
    if (dinleyen < 0)
        hata("socket");

    // 2) setsockopt(SO_REUSEADDR): Sunucu kapatılıp hemen yeniden başlatıldığında eski
    //    bağlantılar TIME_WAIT durumunda bekliyor olabilir; bu seçenek olmadan bind
    //    "Address already in use" (EADDRINUSE) hatası vermektedir.
    int evet = 1;
    if (setsockopt(dinleyen, SOL_SOCKET, SO_REUSEADDR, &evet, sizeof evet) < 0)
        hata("setsockopt");

    // 3) bind: Sokete yerel bir adres (IP + port) atanmaktadır. İstemciler bu adrese bağlanır.
    //    Adres yapısındaki port ve IP AĞ BAYT SIRASIYLA (big-endian) yazılmalıdır:
    //      htons: host to network short (16 bit, port için)
    //      htonl: host to network long  (32 bit, IPv4 adresi için)
    //    x86 little-endian olduğundan htons(5001) bellekte baytları yer değiştirmektedir.
    //    INADDR_ANY (0.0.0.0): Makinenin bütün ağ arayüzlerinden gelen bağlantılar kabul edilir.
    struct sockaddr_in adres;
    memset(&adres, 0, sizeof adres); // sin_zero gibi kullanılmayan alanlar sıfırlanmalıdır
    adres.sin_family = AF_INET;
    adres.sin_addr.s_addr = htonl(INADDR_ANY);
    adres.sin_port = htons(PORT);
    // bind genel bir "struct sockaddr *" beklemektedir; IPv4 yapısı bu türe dönüştürülerek
    // verilmekte, gerçek tür sin_family alanından anlaşılmaktadır.
    if (bind(dinleyen, (struct sockaddr *)&adres, sizeof adres) < 0)
        hata("bind"); // EADDRINUSE: port kullanımda; EACCES: 1024 altı port ve yetki yok

    // 4) listen: Soket "pasif" yapılmaktadır; artık bağlantı başlatmak için değil, gelen
    //    bağlantıları kabul etmek için kullanılır. Çekirdek üçlü el sıkışmayı (SYN, SYN-ACK, ACK)
    //    kendisi tamamlamakta ve hazır bağlantıları KUYRUK uzunluğundaki kuyruğa koymaktadır.
    //    Yani istemcinin connect'i, sunucu accept çağırmadan önce de başarıyla dönebilmektedir.
    if (listen(dinleyen, KUYRUK) < 0)
        hata("listen");

    printf("sunucu: %d numaralı port dinleniyor\n", PORT);

    for (;;) {
        // 5) accept: Kuyruktaki ilk hazır bağlantı alınmakta ve bu bağlantı için YENİ bir dosya
        //    tanımlayıcısı dönülmektedir. Kuyruk boşsa çağrı bir bağlantı gelene kadar
        //    bloklanmaktadır. Dinleyen soket (dinleyen) yalnızca yeni bağlantı kabul etmek için
        //    kullanılmaya devam eder; veri alışverişi dönen tanımlayıcı (baglanti) ile yapılır.
        //    İstemcinin adresi ikinci ve üçüncü argümanlara yazılmaktadır.
        struct sockaddr_in istemci;
        socklen_t uzunluk = sizeof istemci; // girdi: yapının boyu, çıktı: yazılan boy
        int baglanti = accept(dinleyen, (struct sockaddr *)&istemci, &uzunluk);
        if (baglanti < 0) {
            if (errno == EINTR)
                continue;
            hata("accept");
        }

        // inet_ntop: 32 bitlik ağ sıralı adresi "127.0.0.1" biçiminde metne çevirmektedir.
        // ntohs: portu ağ bayt sırasından makinenin bayt sırasına çevirmektedir.
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &istemci.sin_addr, ip, sizeof ip);
        printf("sunucu: %s:%d bağlandı\n", ip, ntohs(istemci.sin_port));

        // 6) read ⇄ write döngüsü: TCP bir BAYT AKIŞIDIR; istemcinin bir write'ı sunucuda tek
        //    bir read ile gelmek zorunda değildir (birleşebilir ya da bölünebilir). Bu sunucu
        //    için sorun değildir, çünkü her bayt diğerlerinden bağımsız olarak dönüştürülmektedir.
        //    Mesaj sınırlarının önemli olduğu protokollerde (bkz. 03 ve 04) çerçeveleme gerekir.
        char tampon[TAMPON];
        ssize_t n;
        while ((n = read(baglanti, tampon, sizeof tampon)) > 0) {
            // toupper yalnızca ASCII harfleri (a-z) dönüştürmektedir. "ç, ğ, ı, ö, ş, ü" UTF-8'de
            // iki bayttır ve bu döngüde değişmeden geçer. (unsigned char) dönüşümü, 127'den büyük
            // baytların negatif char olarak toupper'a verilmesini (tanımsız davranış) önler.
            for (ssize_t i = 0; i < n; i++)
                tampon[i] = (char)toupper((unsigned char)tampon[i]);
            if (tam_yaz(baglanti, tampon, (size_t)n) < 0) {
                perror("write"); // EPIPE / ECONNRESET: istemci bağlantıyı kapatmış
                break;
            }
        }
        // read 0 döndüyse istemci bağlantının kendi yönünü kapatmıştır (FIN geldi, dosya sonu).
        // -1 döndüyse bir hata vardır (ör. ECONNRESET: istemci RST gönderdi).
        if (n < 0)
            perror("read");
        printf("sunucu: %s:%d ayrıldı\n", ip, ntohs(istemci.sin_port));

        // 7) close: Bağlantı tanımlayıcısı kapatılmakta, karşı tarafa FIN gönderilmektedir.
        //    Kapatılmayan tanımlayıcılar birikir ve süreç sınırına (ulimit -n) ulaşınca accept
        //    EMFILE hatası verir.
        close(baglanti);
    }
    // Buraya gelinmemektedir; sunucu Ctrl+C (SIGINT) ile sonlandırılmaktadır. Süreç bittiğinde
    // çekirdek açık bütün tanımlayıcıları, dinleyen soket dahil, kendisi kapatmaktadır.
}
