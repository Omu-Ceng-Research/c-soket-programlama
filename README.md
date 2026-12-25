# C ile Soket Programlama — Uygulama Notları ve Kod Yazma Etkinliği

Sistem Programlama · 2026-27

Bu klasörde C dilinde soket programlamanın bir başlangıç örneği (00), dört temel örneği (01–04)
ve bir eşzamanlı sunucu örneği (01b) verilmektedir. Her örnekte bir
sunucu ve bir istemci bulunmakta, sunucu ile istemcinin **hangi sistem çağrılarını hangi sırayla**
yaptığı oklu bir şemayla gösterilmektedir. Şemalardaki çağrılar ve dönüş değerleri `strace` ile
ölçülmüştür (2026-12-19, `sysprog-c` imajı: Debian 13, Linux 7.0, glibc 2.41, gcc 14.2,
strace 6.13). Kaynak kodların her satırı ayrıntılı yorumlarla açıklanmaktadır.

| Klasör | Konu | Port |
|---|---|---|
| [00-en-sade](00-en-sade/) | Başlangıç: en sade TCP ve UDP istemci–sunucu (hata denetimi yok, yalnızca çağrı sırası) | 6000, 6001 |
| [01-tcp-buyuk-harf](01-tcp-buyuk-harf/) | TCP istemci–sunucu: gelen metni büyük harfe çevirip geri gönderen sunucu | 5001 |
| [01b-tcp-eszamanli](01b-tcp-eszamanli/) | 01'in eşzamanlı hâli: her istemciye `fork` ile bir süreç (birden çok istemci aynı anda) | 5001 |
| [02-udp-buyuk-harf](02-udp-buyuk-harf/) | Aynı iş UDP ile | 5002 |
| [03-nesne-ham](03-nesne-ham/) | Nesne gönderimi: `struct`'ın baytları olduğu gibi (ham, raw) | 5003 |
| [04-nesne-protobuf](04-nesne-protobuf/) | Nesne gönderimi: Protocol Buffers ile | 5004 |

## İçindekiler

- [Çalıştırma](#çalıştırma)
  - [Terminaller ve izleme](#terminaller-ve-izleme)
- [Başlangıç: en sade TCP ve UDP programları](#başlangıç-en-sade-tcp-ve-udp-programları)
  - [Başlık dosyaları: `#include` neyi getiriyor?](#başlık-dosyaları-include-neyi-getiriyor)
  - [Kendiniz yazmak için: hangi doküman?](#kendiniz-yazmak-için-hangi-doküman)
  - [`struct sockaddr_in`: alanlar nerede tanımlı?](#struct-sockaddr_in-alanlar-nerede-tanımlı)
  - [Neden `SO_REUSEADDR`? (ölçülmüş bir tuzak)](#neden-so_reuseaddr-ölçülmüş-bir-tuzak)
- [Hatırlatma: big-endian ve little-endian](#hatırlatma-big-endian-ve-little-endian)
- [0. Temel kavramlar](#0-temel-kavramlar)
- [1. TCP: büyük harf sunucusu](#1-tcp-büyük-harf-sunucusu)
  - [Birden çok istemci: neden sıra bekleniyor?](#birden-çok-istemci-neden-sıra-bekleniyor)
- [1b. TCP: eşzamanlı sunucu (`fork`)](#1b-tcp-eşzamanlı-sunucu-fork)
- [2. UDP: büyük harf sunucusu](#2-udp-büyük-harf-sunucusu)
- [3. Nesne gönderimi: ham (raw)](#3-nesne-gönderimi-ham-raw)
- [4. Nesne gönderimi: protobuf](#4-nesne-gönderimi-protobuf)
- [Sık yapılan hatalar](#sık-yapılan-hatalar)
- [Kod yazma etkinlikleri](#kod-yazma-etkinlikleri)

---

## Çalıştırma

### Ortam: `sysprog-c` Docker imajı

Örnekler Windows, macOS ve Linux'ta aynı Linux ortamında çalışsın diye bir Docker imajı
hazırlanmıştır: `ghcr.io/omu-ceng-research/sysprog-c`. İmajda şunlar bulunmaktadır:

- Derleme ve hata ayıklama: gcc, make, gdb
- İzleme: strace, ltrace
- Ağ araçları: ss, nc, tcpdump, ping
- 04 için protobuf-c
- `man 2` ve `man 7` sayfaları

Docker Desktop (ya da Linux'ta Docker Engine) kurulduktan sonra repo klasöründe ortam şöyle
başlatılmaktadır:

```bash
./baslat.sh          # macOS / Linux
baslat.cmd           # Windows (çift tıklanabilir)
```

- **Klasör paylaşımı:** Repo klasörü konteynerde `/kod` olarak görünmektedir. Dosyalar
  bilgisayarınızdaki editörle düzenlenebilmektedir.
- **Yeni terminal:** Sunucu ve istemci için en az iki terminal gerekmektedir. Başlatma betiği her
  tekrar çalıştırıldığında aynı konteynere yeni bir terminal (2., 3., ...) açılmaktadır (bkz.
  [Terminaller ve izleme](#terminaller-ve-izleme)).
- **Portlar:** 5001–5004 numaralı portlar bilgisayarınıza açılmaktadır. Böylece başka bir
  bilgisayardaki istemci, bu bilgisayarın IP adresiyle sunucuya bağlanabilmektedir (etkinlik 1.4).

### Bir örneğin derlenip çalıştırılması

Her klasörde `make` ile iki program derlenmektedir: `sunucu` ve `istemci`.

```bash
cd 01-tcp-buyuk-harf
make
./sunucu                                   # 1. terminal
printf 'merhaba dunya\n' | ./istemci       # 2. terminal
```

Sistem çağrılarını izlemek için programlar `strace` altında çalıştırılmalıdır:

```bash
strace -e trace=%network,read,write,close ./sunucu
strace -e trace=%network,read,write,close ./istemci
```

Örneklerin hepsi `calistir.sh` ile imajda tek komutla derlenip çalıştırılmakta, her birinin
`strace` çıktısı basılmaktadır:

```bash
bash calistir.sh          # hepsi (00, 01, 01b, 02, 03, 04)
bash calistir.sh 03       # yalnızca 03
```

Docker kullanılmadan, Debian/Ubuntu'da doğrudan çalışmak için gereken paketler şunlardır:

```bash
sudo apt install build-essential strace protobuf-compiler protobuf-c-compiler libprotobuf-c-dev
```

### Terminaller ve izleme

Başlatma betiği (`./baslat.sh`, Windows'ta `baslat.cmd`) her çalıştırıldığında aynı konteynere
**yeni bir terminal** açmaktadır; terminal sayısında sınır yoktur. Derste kullanılan düzen:

```text
1. terminal   ./baslat.sh   →  cd 01-tcp-buyuk-harf && make && ./sunucu
2. terminal   ./baslat.sh   →  cd 01-tcp-buyuk-harf && ./istemci
3. terminal   ./baslat.sh   →  strace -p, ss, tcpdump (çalışan programları izlemek için)
```

Betik olmadan da yeni bir terminal açılabilmektedir (konteyner açıkken, bilgisayarınızın
terminalinde):

```bash
docker exec -it -u 0 -w /kod sysprog-c bash
```

**Hangi kullanıcı?** Linux'ta 1. terminal sizin kullanıcı numaranızla açılmaktadır (derlenen
dosyalar size ait olsun diye; `id -un` "cannot find name for user ID 1000" diyebilir, sorun
değildir). 2. ve sonraki terminaller **root** olarak açılmaktadır. macOS ve Windows'ta bütün
terminaller root'tur. `strace -p` ve `tcpdump` root gerektirdiğinden 2. ya da sonraki bir
terminalde kullanılmalıdır.

**İzleme komutları:**

```bash
# Programı strace altında başlatmak (en baştan, socket çağrısından itibaren)
strace -e trace=%network,read,write,close ./sunucu

# Çalışan sunucuya sonradan bağlanmak (yeni terminalde, root); Ctrl+C ile ayrılınır,
# sunucu çalışmaya devam eder
strace -p $(pgrep -x sunucu) -e trace=accept,read,write,close

# fork ile açılan çocuk süreçleri de izlemek (01b)
strace -f -e trace=%network,%process ./sunucu

# Dinleyen ve kurulmuş soketler
ss -tlnp            # dinleyen TCP soketleri
ss -ulnp            # UDP soketleri
ss -tnp             # kurulmuş TCP bağlantıları

# Ağdaki paketler (konteyner içi trafik lo arayüzündedir)
tcpdump -i lo -nn tcp port 5001
```

**Ölçülen çıktı** (`sysprog-c` imajı, 2026-12-24; 1. terminalde 01 sunucusu çalışırken
3. terminalde `strace -p` ve `tcpdump` başlatılmış, ardından 2. terminalde istemci
`printf 'ders\n' | ./istemci` ile çalıştırılmıştır):

```text
# 3. terminal: ss -tlnp
LISTEN 0      8            0.0.0.0:5001      0.0.0.0:*    users:(("sunucu",pid=25,fd=3))

# 3. terminal: strace -p $(pgrep -x sunucu) -e trace=accept,read,write,close
strace: Process 25 attached
accept(3, {sa_family=AF_INET, sin_port=htons(46796), sin_addr=inet_addr("127.0.0.1")}, [16]) = 4
read(4, "ders\n", 1024)                 = 5
write(4, "DERS\n", 5)                   = 5
read(4, "", 1024)                       = 0
close(4)                                = 0
accept(3,  <detached ...>

# 3. terminal: tcpdump -i lo -nn tcp port 5001   (zaman ve seçenek alanları kısaltılmıştır)
IP 127.0.0.1.46796 > 127.0.0.1.5001: Flags [S],  seq 4196718543, length 0      ← SYN
IP 127.0.0.1.5001 > 127.0.0.1.46796: Flags [S.], ack 4196718544, length 0      ← SYN-ACK
IP 127.0.0.1.46796 > 127.0.0.1.5001: Flags [.],  ack 1, length 0               ← ACK
IP 127.0.0.1.46796 > 127.0.0.1.5001: Flags [P.], seq 1:6, length 5             ← "ders\n"
IP 127.0.0.1.5001 > 127.0.0.1.46796: Flags [.],  ack 6, length 0
IP 127.0.0.1.5001 > 127.0.0.1.46796: Flags [P.], seq 1:6, length 5             ← "DERS\n"
IP 127.0.0.1.46796 > 127.0.0.1.5001: Flags [.],  ack 6, length 0
IP 127.0.0.1.46796 > 127.0.0.1.5001: Flags [F.], seq 6, length 0               ← istemci kapattı (FIN)
```

`strace -p` sunucu `accept`'te beklerken bağlanmıştır; son satırdaki `accept(3,  <detached ...>`
izlemenin, sunucu bir sonraki istemciyi beklerken bırakıldığını göstermektedir. `tcpdump`
çıktısında ilk üç satır üçlü el sıkışmadır: `connect` bunlar tamamlanınca dönmektedir.

---

## Başlangıç: en sade TCP ve UDP programları

[00-en-sade](00-en-sade/) klasöründeki dört program, istemci–sunucu işleyişini görmek için
yazılabilecek en kısa hâlleriyle verilmektedir. Hata denetimi **bilerek** konmamıştır; amaç
yalnızca çağrıların sırasının görülmesidir. Her çağrının yanındaki numaralı yorum, aşağıdaki
şemadaki adımla aynıdır. Ayrıntılı ve hata denetimli hâller 01 ve 02'dedir.

### Çağrı sırası

⏸ işaretli çağrılar süreci **bekletmektedir** (bloklayan çağrı). Sunucu `accept`'te ya da
`recvfrom`'da beklerken istemcinin gelmesi gerektiğinden **önce sunucu başlatılmalıdır**.

```text
TCP     sunucu (tcp_sunucu)                           istemci (tcp_istemci)
        1  socket                                     1  socket
        2  setsockopt
        3  bind(6000)
        4  listen
        5  accept   ⏸     ◄──── üçlü el sıkışma ────  2  connect
        6  read     ⏸     ◄─────── "merhaba" ───────  3  write
        7  write          ─────── "merhaba" ───────►  4  read     ⏸
        8  close(c)                                   5  close
        9  close(s)

UDP     sunucu (udp_sunucu)                           istemci (udp_istemci)
        1  socket                                     1  socket
        2  bind(6001)
        3  recvfrom ⏸     ◄─────── "merhaba" ───────  2  sendto
        4  sendto         ─────── "merhaba" ───────►  3  recvfrom ⏸
        5  close                                      4  close
```

**TCP ile UDP arasındaki temel fark:**

- **TCP:** Sunucu `listen` ve `accept` çağırmaktadır. `accept`, o istemciye özel **yeni** bir soket
  (`c`) dönmekte, veri bu soketten okunup yazılmaktadır. İstemci önce `connect` ile bağlanmakta,
  sonra `write` ve `read` kullanmaktadır.
- **UDP:** Bağlantı yoktur; `listen`, `accept` ve `connect` çağrılmamaktadır. Tek soket vardır ve
  hedef adres her `sendto` çağrısında verilmektedir. Sunucu cevabı nereye göndereceğini
  `recvfrom`'un doldurduğu `kimden` adresinden öğrenmektedir.

### Kodlar

Dosyalar burada olduğu gibi verilmektedir ([00-en-sade](00-en-sade/)).

```c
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
```

```c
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
```

```c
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
```

```c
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
```

### Çalıştırma

```bash
cd 00-en-sade
make                     # dört program derlenir
./tcp_sunucu             # 1. terminal
./tcp_istemci            # 2. terminal  →  cevap: merhaba
```

UDP için aynı adımlar `udp_sunucu` ve `udp_istemci` ile yapılmaktadır. Sunucular tek istemciye
cevap verip kapanmaktadır; her denemede yeniden başlatılmalıdır.

**Portlar:** 6000 ve 6001 numaralı portlar konteyner dışına açılmamaktadır (`baslat.sh` yalnızca
5001–5004'ü açmaktadır). Bu yüzden iki program **aynı konteynerde** (ikinci terminal)
çalıştırılmalıdır. Başka bir bilgisayardan bağlanmak için 01–04 kullanılmalıdır.

### Ölçülen `strace` çıktısı

`sysprog-c` imajında (2026-12-24) ölçülmüştür; ekrana yazma satırları ayıklanmıştır.

```text
--- tcp_sunucu
socket(AF_INET, SOCK_STREAM, IPPROTO_IP) = 3
setsockopt(3, SOL_SOCKET, SO_REUSEADDR, [1], 4) = 0
bind(3, {sa_family=AF_INET, sin_port=htons(6000), sin_addr=inet_addr("0.0.0.0")}, 16) = 0
listen(3, 5)                            = 0
accept(3, NULL, NULL)                   = 4
read(4, "merhaba", 100)                 = 7
write(4, "merhaba", 7)                  = 7
close(4)                                = 0
close(3)                                = 0
--- tcp_istemci
socket(AF_INET, SOCK_STREAM, IPPROTO_IP) = 3
connect(3, {sa_family=AF_INET, sin_port=htons(6000), sin_addr=inet_addr("127.0.0.1")}, 16) = 0
write(3, "merhaba", 7)                  = 7
read(3, "merhaba", 100)                 = 7
close(3)                                = 0
--- udp_sunucu
socket(AF_INET, SOCK_DGRAM, IPPROTO_IP) = 3
bind(3, {sa_family=AF_INET, sin_port=htons(6001), sin_addr=inet_addr("0.0.0.0")}, 16) = 0
recvfrom(3, "merhaba", 100, 0, {sa_family=AF_INET, sin_port=htons(55803), sin_addr=inet_addr("127.0.0.1")}, [16]) = 7
sendto(3, "merhaba", 7, 0, {sa_family=AF_INET, sin_port=htons(55803), sin_addr=inet_addr("127.0.0.1")}, 16) = 7
close(3)                                = 0
--- udp_istemci
socket(AF_INET, SOCK_DGRAM, IPPROTO_IP) = 3
sendto(3, "merhaba", 7, 0, {sa_family=AF_INET, sin_port=htons(6001), sin_addr=inet_addr("127.0.0.1")}, 16) = 7
recvfrom(3, "merhaba", 100, 0, NULL, NULL) = 7
close(3)                                = 0
```

- **TCP sunucusunda iki soket vardır:** Dinleyen soket 3 numaralıdır; `accept` veri alışverişi
  için **4** numaralı yeni bir soket dönmektedir. `read` ve `write` 4 üzerinden yapılmaktadır.
- **UDP istemcisi `bind` çağırmamaktadır:** İlk `sendto`'da çekirdek sokete kendiliğinden bir
  geçici port atamaktadır (ölçümde 55803). Sunucu bu portu `recvfrom`'dan öğrenip cevabı oraya
  göndermektedir.

### Başlık dosyaları: `#include` neyi getiriyor?

`#include <arpa/inet.h>` satırı, derleyicinin bir **metin dosyasını** olduğu gibi programın içine
kopyalaması demektir. Bu dosyalar düz metindir ve okunabilmektedir. Örnekler `sysprog-c`
imajında (gcc 14.2, 2026-12-24) ölçülmüştür; aynı komutlar Ubuntu'da da çalışmaktadır.

**Başlık dosyaları nerede aranıyor?**

```bash
echo | gcc -E -Wp,-v -
```

```text
#include <...> search starts here:
 /usr/lib/gcc/x86_64-linux-gnu/14/include
 /usr/local/include
 /usr/include/x86_64-linux-gnu        ← mimariye özgü dosyalar (sys/socket.h burada)
 /usr/include
```

Dosya bulunduktan sonra okunabilmektedir: `less /usr/include/arpa/inet.h`,
`less /usr/include/x86_64-linux-gnu/sys/socket.h`. Yeri bilinmiyorsa:
`find /usr/include -name socket.h`. Hangi paketten geldiği `dpkg -S` ile öğrenilmektedir
(`dpkg -S /usr/include/arpa/inet.h` → `libc6-dev`).

**Bir program hangi başlık dosyalarını açıyor? (`gcc -H`)**

```bash
gcc -H -fsyntax-only tcp_sunucu.c
```

Program derlenmeden, açılan her dosya tam yoluyla listelenmektedir; satır başındaki nokta sayısı
iç içe geçme derinliğidir:

```text
. /usr/include/stdio.h                                     ← programın kendi #include'u
.. /usr/include/x86_64-linux-gnu/bits/libc-header-start.h  ← stdio.h'nin içerdiği
... /usr/include/features.h
.... /usr/include/features-time64.h
...
. /usr/include/unistd.h
. /usr/include/x86_64-linux-gnu/sys/socket.h
. /usr/include/arpa/inet.h
```

`tcp_sunucu.c` 4 dosya içermektedir (tek noktalı satırlar); bu dosyaların içerdikleriyle birlikte
toplam **91** dosya açılmaktadır.

**Önişlemciden sonra program neye dönüşüyor? (`gcc -E`)**

```bash
gcc -E -P tcp_sunucu.c | less      # -P: satır işaretleri (# 9 "tcp_sunucu.c") basılmaz
```

`#include`'lar açılmış ve makrolar yerine konmuş hâldir; 29 satırlık `tcp_sunucu.c` 1396 satıra
çıkmaktadır. Sonundaki `main`:

```c
int main(void) {
    int s = socket(2, SOCK_STREAM, 0);                    // AF_INET → 2
    int evet = 1;
    setsockopt(s, 1, 2, &evet, sizeof evet);              // SOL_SOCKET → 1, SO_REUSEADDR → 2
    struct sockaddr_in a = {0};
    a.sin_family = 2;
    a.sin_port = htons(6000);
    a.sin_addr.s_addr = htonl(((in_addr_t) 0x00000000));  // INADDR_ANY
    bind(s, (struct sockaddr *)&a, sizeof a);
    listen(s, 5);
    int c = accept(s, ((void *)0), ((void *)0));          // NULL
    ...
```

(Yorumlar sonradan eklenmiştir; `gcc -E` yorumları siler.) `SOCK_STREAM` değişmeden kalmıştır,
çünkü glibc'de bir makro değil, `enum` değeridir (`SOCK_STREAM = 1`). Makroların tanımları
`-dM` ile listelenmektedir:

```bash
gcc -E -dM tcp_sunucu.c | grep -E '^#define (AF_INET|PF_INET|SOL_SOCKET|SO_REUSEADDR|INADDR_ANY) '
```

```text
#define SO_REUSEADDR 2
#define SOL_SOCKET 1
#define INADDR_ANY ((in_addr_t) 0x00000000)
#define AF_INET PF_INET
#define PF_INET 2
```

Başlık dosyaları yalnızca **bildirimleri** içermektedir (ör. `extern int socket (int __domain, int
__type, int __protocol)`); fonksiyonun ne yaptığı orada yazmaz. Açıklama için `man` sayfaları
kullanılmalıdır: `man 2 socket`, `man 3 inet_pton`, `man 7 ip`.

### Kendiniz yazmak için: hangi doküman?

Bu programları sıfırdan yazmak için gereken her şey makinede kurulu `man` sayfalarındadır
(`sysprog-c` imajında da vardır). Önerilen okuma sırası:

| Sıra | Komut | Ne anlatıyor |
|---|---|---|
| 1 | `man 7 ip` | `AF_INET`, `struct sockaddr_in`, `INADDR_ANY`; adresin nasıl doldurulduğu |
| 2 | `man 2 socket`, `man 2 bind` | Soketin açılması ve porta bağlanması |
| 3 | `man 3 byteorder` | `htons`, `htonl`, `ntohs`, `ntohl` |
| 4 | `man 2 listen`, `man 2 accept`, `man 2 connect` | TCP bağlantısının kurulması |
| 5 | `man 2 read`, `man 2 write`, `man 2 close` | Veri alışverişi ve kapatma |
| 6 | `man 2 recvfrom`, `man 2 sendto` | UDP'de gönderip alma |
| 7 | `man 7 socket` | `setsockopt` seçenekleri: `SO_REUSEADDR`, `SO_RCVTIMEO` … |
| — | `man 7 tcp`, `man 7 udp` | İki protokolün ayrıntıları (`TIME_WAIT`, paket sınırları) |

Her sayfanın başındaki **SYNOPSIS** bölümü gereken `#include` satırını, sonundaki
**RETURN VALUE** ve **ERRORS** bölümleri dönüş değerlerini ve `EADDRINUSE` gibi hataları
vermektedir:

```text
$ man 2 bind
SYNOPSIS
       #include <sys/socket.h>
       int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
```

| İsim | Başlık dosyası |
|---|---|
| `socket`, `bind`, `listen`, `accept`, `connect`, `setsockopt`, `SOCK_STREAM`, `SOL_SOCKET` | `<sys/socket.h>` |
| `struct sockaddr_in`, `INADDR_ANY`, `AF_INET` | `<netinet/in.h>` |
| `htons`, `htonl`, `inet_pton` | `<arpa/inet.h>` (`<netinet/in.h>`'yi de içermektedir) |
| `read`, `write`, `close` | `<unistd.h>` |

Hazır örnek kod içeren sayfalar: `man 3 getaddrinfo` (EXAMPLES: tam bir UDP sunucusu ve
istemcisi), `man 2 bind` (EXAMPLES; `AF_UNIX` ile). Dışarıdan bir giriş kaynağı olarak
*Beej's Guide to Network Programming* (beej.us/guide/bgnet) önerilmektedir; aynı çağrıları
`getaddrinfo` ile anlatmaktadır.

### `struct sockaddr_in`: alanlar nerede tanımlı?

Kısa tanım `man 7 ip` sayfasındadır:

```c
struct sockaddr_in {
    sa_family_t    sin_family; /* address family: AF_INET */
    in_port_t      sin_port;   /* port in network byte order */
    struct in_addr sin_addr;   /* internet address */
};
struct in_addr {
    uint32_t       s_addr;     /* address in network byte order */
};
```

Gerçek tanım `/usr/include/netinet/in.h` dosyasındadır (`grep -n -A12 'sockaddr_in$'
/usr/include/netinet/in.h`). Orada man sayfasında görünmeyen bir dolgu alanı da vardır:

```c
/* Structure describing an Internet socket address.  */
struct __attribute_struct_may_alias__ sockaddr_in
  {
    __SOCKADDR_COMMON (sin_);           /* makro: sa_family_t sin_family; */
    in_port_t sin_port;                 /* Port number.  */
    struct in_addr sin_addr;            /* Internet address.  */

    /* Pad to size of `struct sockaddr'.  */
    unsigned char sin_zero[sizeof (struct sockaddr)
                           - __SOCKADDR_COMMON_SIZE
                           - sizeof (in_port_t)
                           - sizeof (struct in_addr)];
  };
```

Tipler: `sa_family_t` = `unsigned short` (`bits/sockaddr.h`), `in_port_t` = `uint16_t`,
`in_addr_t` = `uint32_t` (`netinet/in.h`). Makroların açılmış hâli `gcc -E -P` ile
görülebilmektedir (bkz. [Başlık dosyaları](#başlık-dosyaları-include-neyi-getiriyor)).

Ölçülen düzen (`sysprog-c` imajı, x86-64; `offsetof`/`sizeof` ile; alanlar
`sin_family = AF_INET`, `sin_port = htons(6000)`, `sin_addr.s_addr = htonl(INADDR_LOOPBACK)`):

```text
alan         konum  boyut  bellekteki baytlar
sin_family     0      2    02 00                     AF_INET = 2 (makine sırası, little-endian)
sin_port       2      2    17 70                     6000 = 0x1770 (ağ sırası)
sin_addr       4      4    7f 00 00 01               127.0.0.1 (ağ sırası)
sin_zero       8      8    00 00 00 00 00 00 00 00   dolgu
toplam 16 bayt  =  sizeof(struct sockaddr)
```

(Makine sırası ve ağ sırası için bkz. [Hatırlatma: big-endian ve
little-endian](#hatırlatma-big-endian-ve-little-endian).) `sin_family` makine sırasıyla,
`sin_port` ve `sin_addr` ağ sırasıyla yazılmaktadır; bu yüzden
yalnızca ikisi `htons`/`htonl`'dan geçmektedir. `sin_zero`'nun sıfır olması için yapı
`= {0}` ile başlatılmaktadır. `bind`/`connect` genel `struct sockaddr *` beklediğinden adres
`(struct sockaddr *)&a` biçiminde dönüştürülmektedir; iki yapının da 16 bayt olması bu yüzdendir.

### Neden `SO_REUSEADDR`? (ölçülmüş bir tuzak)

Bağlantıyı önce kapatan taraf (burada sunucu) portu yaklaşık 60 sn **TIME_WAIT** durumunda
tutmaktadır. `SO_REUSEADDR` olmadan sunucu bu süre içinde yeniden başlatıldığında şu olmaktadır
(ölçüldü):

```text
bind(3, {... sin_port=htons(6000) ...}, 16) = -1 EADDRINUSE (Address already in use)
listen(3, 5)                            = 0      ← bağlanmamış soket RASTGELE bir portu dinler
accept(3, NULL, NULL                             ← hiç gelmeyecek istemciyi bekler
```

İstemcinin `connect`'i reddedilmekte, ardından bağlanmamış sokete yapılan `write` SIGPIPE ile
istemciyi sonlandırmaktadır (çıkış kodu 141). Hata denetimi olmadığı için ekranda hiçbir uyarı
görünmez. Bu, en sade programlarda bile `SO_REUSEADDR`'ın, gerçek programlarda ise **her** çağrının
dönüş değerinin denetlenmesinin nedenidir (bkz. 01).

---

## Hatırlatma: big-endian ve little-endian

Bellek bayt bayt adreslenmektedir; ama `uint16_t` 2, `uint32_t` 4 bayt yer kaplamaktadır. Çok
baytlı bir sayının baytlarının bellekte **hangi sırayla** durduğuna **bayt sırası** (endianness)
denmektedir. İki sıra vardır:

- **Big-endian:** En anlamlı bayt (sayının "büyük ucu") en küçük adrestedir. Sayı, kâğıda
  yazıldığı sırayla durmaktadır.
- **Little-endian:** En anlamsız bayt ("küçük ucu") en küçük adrestedir. Baytlar ters sırada
  durmaktadır.

`uint32_t x = 0x12345678;` için:

```text
adres:            a     a+1   a+2   a+3
                ┌─────┬─────┬─────┬─────┐
big-endian      │ 12  │ 34  │ 56  │ 78  │   en anlamlı bayt (12) başta
                └─────┴─────┴─────┴─────┘
                ┌─────┬─────┬─────┬─────┐
little-endian   │ 78  │ 56  │ 34  │ 12  │   en anlamsız bayt (78) başta
                └─────┴─────┴─────┴─────┘
```

**Hangi sistem hangi sırayı kullanır?**

| Sıra | Nerede |
|---|---|
| Little-endian | x86 / x86-64 (Intel, AMD), günümüzdeki ARM ve RISC-V işlemciler (telefonlar, Apple M serisi, Raspberry Pi) |
| Big-endian | **Ağ protokolleri** (IP, TCP, UDP başlıkları: "ağ bayt sırası"), IBM Z (s390x), eski SPARC ve PowerPC |

**Neden önemlidir?** Bir makine kendi belleğini her zaman doğru okur; sorun, baytlar **makineden
çıktığında** başlamaktadır. Little-endian bir makinenin `write` ile gönderdiği 4 bayt, big-endian
bir makinede (ya da big-endian bekleyen bir protokolde) başka bir sayı olarak okunur. Bu yüzden
ağa çok baytlı bir tamsayı yazılmadan önce ağ bayt sırasına (big-endian) çevrilmekte, okunduktan
sonra makinenin sırasına geri çevrilmektedir:

```text
 gönderen (little-endian)                                     alan (herhangi bir makine)
 ┌──────────────┐  htonl   ┌──────────────┐   write → ağ → read   ┌──────────────┐  ntohl   ┌──────────────┐
 │ 39 30 00 00  │ ───────► │ 00 00 30 39  │ ─────────────────────►│ 00 00 30 39  │ ───────► │ 39 30 00 00  │
 │  12345       │          │ ağ sırası    │                       │ ağ sırası    │          │  12345       │
 └──────────────┘          └──────────────┘                       └──────────────┘          └──────────────┘
```

`h` host (makine), `n` network (ağ), `s` short (16 bit), `l` long (32 bit) demektir: `htons`,
`htonl`, `ntohs`, `ntohl`. Makine zaten big-endian ise bu fonksiyonlar hiçbir şey yapmamaktadır;
bu sayede aynı kod her iki tür makinede de doğru çalışmaktadır.

**Ölçülen değerler** (`sysprog-c` imajı, x86-64; değişkenin baytları bellekteki sırayla
basılmıştır):

```text
x = 0x12345678        78 56 34 12      makine little-endian
htonl(x)              12 34 56 78      ağ sırası (big-endian)
p = 5001              89 13
htons(p)              13 89            sayı olarak okununca 35091
12345                 39 30 00 00
htonl(12345)          00 00 30 39      03'teki "no" alanı ağda böyle görünmektedir
00 00 30 39'u ntohl'siz okumak  →  959447040
```

Son satır, alıcı `ntohl` çağırmayı unuttuğunda olanı göstermektedir: 12345 yerine 959447040
okunmaktadır. `sin_port = 5001` yazılıp `htons` unutulduğunda da sunucu 5001 yerine 35091
numaralı portu dinlemektedir (bkz. [Sık yapılan hatalar](#sık-yapılan-hatalar)).

**Neye dönüşüm gerekmez?**

- **Tek baytlık veriler:** `char`, `uint8_t`. Tek baytın sırası olmaz.
- **Metinler:** `char ad[32]` gibi diziler bayt bayt yazılıp okunduğundan sıraları değişmez.
  03'teki `ad` ve `harf` alanları bu yüzden çevrilmemektedir.
- **Protobuf mesajları:** Kodlamanın kendi kuralı vardır (varint), bayt sırası kütüphanenin
  işidir (bölüm 4).

Makinenin bayt sırası şu kısa denetimle öğrenilebilir: `uint32_t bir = 1;` değişkeninin ilk
baytı `*(uint8_t *)&bir` 1 ise makine little-endian, 0 ise big-endian'dır. Linux'ta
`lscpu | grep 'Byte Order'` komutu da aynı bilgiyi vermektedir.

---

## 0. Temel kavramlar

**Soket bir dosya tanımlayıcısıdır.** `socket` çağrısı çekirdekte bir soket nesnesi oluşturmakta
ve ona bağlı bir dosya tanımlayıcısı (fd) dönmektedir. Bundan sonra soket `read`, `write` ve
`close` ile, diğer dosyalar gibi kullanılmaktadır. Soketlere özgü işler (adres atama, bağlanma,
bağlantı kabul etme) için ayrı çağrılar vardır: `bind`, `listen`, `accept`, `connect`, `sendto`,
`recvfrom`.

**Adres yapısı.** IPv4 adresi `struct sockaddr_in` ile verilmektedir: adres ailesi (`AF_INET`),
port ve IP. Soket çağrıları genel `struct sockaddr *` türünü beklediği için yapı bu türe
dönüştürülerek verilmekte, gerçek tür `sin_family` alanından anlaşılmaktadır.

**Ağ bayt sırası.** Port ve IP adresi ağda **big-endian** sırayla taşınmaktadır. x86 ve çoğu ARM
işlemci little-endian olduğundan değerler dönüştürülmelidir:

| Fonksiyon | Anlamı | Kullanım |
|---|---|---|
| `htons` / `ntohs` | host ↔ network, 16 bit | port |
| `htonl` / `ntohl` | host ↔ network, 32 bit | IPv4 adresi, 32 bitlik tamsayı alanlar |
| `inet_pton` / `inet_ntop` | `"127.0.0.1"` metni ↔ 32 bitlik adres | IP adresi |

`strace` adres yapılarını çözerek `sin_port=htons(5001)` biçiminde göstermektedir; bellekte duran
değer, 5001'in bayt sırası çevrilmiş hâlidir.

**TCP ile UDP arasındaki farklar:**

| | TCP (`SOCK_STREAM`) | UDP (`SOCK_DGRAM`) |
|---|---|---|
| Bağlantı | Var: `connect` ↔ `listen`/`accept`, üçlü el sıkışma | Yok |
| Veri birimi | **Bayt akışı**: mesaj sınırı yoktur, bir `write` karşıda birden çok `read`'e bölünebilir ya da başka yazmalarla birleşebilir | **Datagram**: bir `sendto` karşıda tam olarak bir `recvfrom`'a karşılık gelir |
| Güvenilirlik | Kayıp, sıra ve tekrar çekirdek tarafından düzeltilir | Paket kaybolabilir, sırası değişebilir; düzeltme uygulamanın işidir |
| Sunucudaki soket sayısı | Dinleyen soket + her istemci için `accept`'in döndüğü ayrı bir soket | Tek soket bütün istemcilere hizmet eder |
| Kapanış | `close` karşıya FIN gönderir, karşıdaki `read` 0 döner | `close` karşıya bir şey göndermez |

---

## 1. TCP: büyük harf sunucusu

Kod: [01-tcp-buyuk-harf/sunucu.c](01-tcp-buyuk-harf/sunucu.c),
[01-tcp-buyuk-harf/istemci.c](01-tcp-buyuk-harf/istemci.c)

Sunucu bir istemcinin gönderdiği baytları büyük harfe çevirip geri göndermektedir. İstemci
standart girdiden okuduğu her satırı gönderip cevabını basmaktadır. Sunucu iteratiftir: Aynı anda
tek bir istemciye hizmet vermekte, o istemci ayrılınca sıradakini `accept` etmektedir (bkz.
[Birden çok istemci](#birden-çok-istemci-neden-sıra-bekleniyor); eşzamanlı hâli
[01b](#1b-tcp-eşzamanlı-sunucu-fork)'dedir).

### Sistem çağrılarının sırası

```text
 SUNUCU                                                        İSTEMCİ
 ──────                                                        ───────
 socket(AF_INET, SOCK_STREAM) = 3
 setsockopt(3, SO_REUSEADDR) = 0
 bind(3, 0.0.0.0:5001) = 0
 listen(3, 8) = 0
 accept(3, ...)   [bekler]
                                                               socket(AF_INET, SOCK_STREAM) = 3
                                   ◄───────── SYN ───────────  connect(3, 127.0.0.1:5001)
   (el sıkışmayı çekirdek          ──────── SYN-ACK ────────►
    yapmaktadır)                   ◄───────── ACK ───────────    = 0
   = 4  (yeni fd: bağlantı)
 read(4, ...)     [bekler]         ◄── "merhaba dunya\n" ────  write(3, "merhaba dunya\n") = 14
   = 14                                                        read(3, ..., 14)  [bekler]
 write(4, "MERHABA DUNYA\n") = 14  ─── "MERHABA DUNYA\n" ───►    = 14
 read(4, ...)     [bekler]                                       ... (her satır için tekrar)
                                   ◄───────── FIN ───────────  close(3) = 0
   = 0   (dosya sonu)
 close(4) = 0                      ────────── FIN ──────────►
 accept(3, ...)   [sıradaki]
```

- **Sunucu dört adımda hazırlanmaktadır:** `socket` → `setsockopt` → `bind` → `listen`. Bu
  adımlardan sonra sunucu `accept`'te bloklanıp istemci beklemektedir.
- **El sıkışmayı çekirdek yapmaktadır.** SYN, SYN-ACK ve ACK paketleri iki tarafın çekirdeği
  arasında gidip gelmektedir. Bağlantı, sunucu `accept`'i çağırmadan önce de kurulup `listen`
  kuyruğuna konabilir; istemcinin `connect`'i bu durumda da başarıyla döner.
- **`accept` YENİ bir tanımlayıcı dönmektedir** (burada 4). Veri alışverişi bu tanımlayıcıyla
  yapılmakta, dinleyen soket (3) yalnızca yeni bağlantıları kabul etmek için kullanılmaktadır.
- **İstemci `bind` çağırmamaktadır.** Çekirdek `connect` sırasında istemci soketine geçici bir port
  atamaktadır. Ölçümde bu port 58710 olmuştur; Linux'ta aralık
  `/proc/sys/net/ipv4/ip_local_port_range` dosyasında yazılıdır.
- **Kapanış:** İstemcinin `close`'u karşıya FIN göndermekte, sunucunun `read`'i **0** dönmektedir.
  TCP'de 0 bayt okuma "dosya sonu" anlamına gelmektedir.

### Ölçülen `strace` çıktısı

```text
SUNUCU
socket(AF_INET, SOCK_STREAM, IPPROTO_IP) = 3
setsockopt(3, SOL_SOCKET, SO_REUSEADDR, [1], 4) = 0
bind(3, {sa_family=AF_INET, sin_port=htons(5001), sin_addr=inet_addr("0.0.0.0")}, 16) = 0
listen(3, 8)                            = 0
accept(3, {sa_family=AF_INET, sin_port=htons(58710), sin_addr=inet_addr("127.0.0.1")}, [16]) = 4
read(4, "merhaba dunya\n", 1024)        = 14
write(4, "MERHABA DUNYA\n", 14)         = 14
read(4, "sistem programlama\n", 1024)   = 19
write(4, "SISTEM PROGRAMLAMA\n", 19)    = 19
read(4, "", 1024)                       = 0
close(4)                                = 0

İSTEMCİ
socket(AF_INET, SOCK_STREAM, IPPROTO_IP) = 3
connect(3, {sa_family=AF_INET, sin_port=htons(5001), sin_addr=inet_addr("127.0.0.1")}, 16) = 0
write(3, "merhaba dunya\n", 14)         = 14
read(3, "MERHABA DUNYA\n", 14)          = 14
write(3, "sistem programlama\n", 19)    = 19
read(3, "SISTEM PROGRAMLAMA\n", 19)     = 19
close(3)                                = 0
```

Burada her `write` karşı tarafta tek bir `read` ile gelmiştir; ancak bu **garanti değildir**. Veri
büyüdükçe ya da ağ yavaşladıkça bir yazma birden çok okumaya bölünebilir. İstemcinin
`tam_oku` fonksiyonu bu yüzden beklenen bayt sayısı gelene kadar `read`'i tekrarlamaktadır.

Sunucu çalışmıyorken istemci başlatılırsa `connect` hemen hata dönmektedir:

```text
connect(3, {sa_family=AF_INET, sin_port=htons(5001), sin_addr=inet_addr("127.0.0.1")}, 16) = -1 ECONNREFUSED (Connection refused)
```

Sunucu ikinci kez başlatılırsa (port kullanımdayken) `bind` hata vermektedir:
`bind: Address already in use` (`EADDRINUSE`).

### Birden çok istemci: neden sıra bekleniyor?

Aynı anda iki istemci çalıştırıldığında ikinci istemci bağlanmakta, ama cevabını ancak birinci
istemci ayrılınca almaktadır. Ölçülen zamanlama (`sysprog-c` imajı, 2026-12-25; A 4 sn, B 1 sn
bağlı kalmıştır):

```text
 0.3 sn  A  istemci: 127.0.0.1:5001 adresine bağlanıldı
 0.3 sn  A  istemci: BIR                                  ← A hemen cevap aldı
 0.3 sn  S  sunucu: 127.0.0.1:55094 bağlandı
 0.8 sn  B  istemci: 127.0.0.1:5001 adresine bağlanıldı   ← connect başarılı döndü
 1.8 sn     ss -tn: 127.0.0.1:55102 Recv-Q=4              ← B'nin "iki\n"si okunmadan bekliyor
 4.3 sn  S  sunucu: 127.0.0.1:55094 ayrıldı
 4.3 sn  S  sunucu: 127.0.0.1:55102 bağlandı              ← B ancak şimdi accept edildi
 4.3 sn  B  istemci: IKI
```

Nedeni sunucunun döngüsüdür:

```text
for (;;) {
    accept   ← yalnızca burada yeni istemci alınır
    while (read > 0) write      ← A bağlı kaldıkça sunucu burada döner, accept'e gelmez
    close
}
```

- **B'nin `connect`'i neden başarılı?** El sıkışmayı çekirdek yapmaktadır; bağlantı kurulup
  `listen` kuyruğuna konmaktadır. Sunucu programının `accept` çağırması gerekmez.
- **B'nin verisi nerede?** Çekirdeğin bu bağlantı için tuttuğu alma tamponunda. `ss -tn`
  çıktısındaki `Recv-Q=4`, "gelmiş ama program tarafından henüz okunmamış 4 bayt" demektir.
- **Kuyruk dolarsa?** `listen(dinleyen, 8)`'deki 8, bekleyen bağlantı kuyruğunun uzunluğudur.
  Kuyruk dolduğunda Linux yeni istemcilerin bağlantı isteklerini yanıtlamamakta, istemci
  isteği tekrarlamaktadır; `connect` kuyrukta yer açılana kadar gecikebilir (`man 2 listen`).

Bu davranış bir hata değil, **iteratif** sunucunun doğasıdır. Aynı anda birden çok istemciye
hizmet vermenin yolları: her istemci için bir süreç (`fork`, [01b](#1b-tcp-eşzamanlı-sunucu-fork)),
her istemci için bir iş parçacığı (`pthread_create`) ya da tek süreçte bütün soketleri birlikte
bekleyen `poll`/`select`/`epoll` (etkinlik 1.1).

---

## 1b. TCP: eşzamanlı sunucu (`fork`)

Kod: [01b-tcp-eszamanli/sunucu.c](01b-tcp-eszamanli/sunucu.c). İstemci 01'deki istemcinin
aynısıdır (Makefile onu `../01-tcp-buyuk-harf/istemci.c`'den derlemektedir); port da aynıdır
(5001), bu yüzden 01 ve 01b sunucuları aynı anda çalıştırılamaz.

```bash
cd 01b-tcp-eszamanli
make
./sunucu                                        # 1. terminal
./istemci                                       # 2. terminal: satır yazınız, açık bırakınız
./istemci                                       # 3. terminal: bu da hemen cevap almaktadır
```

### Sistem çağrılarının sırası

```text
 EBEVEYN (PID 99)                         ÇOCUK 1 (PID 104)             ÇOCUK 2 (PID 108)
 ────────────────                         ─────────────────             ─────────────────
 sigaction(SIGCHLD, cocuk_bitti, SA_RESTART)
 socket → setsockopt → bind → listen = 3
 accept(3) = 4            ◄── A bağlanır
 fork ─────────────────────────────────► (fd 3 ve 4'ün kopyaları)
 close(4)                                 close(3)
 accept(3)  [bekler]                      read(4) ⇄ write(4)  [A ile]
            ◄── B bağlanır
   = 4
 fork ───────────────────────────────────────────────────────────────►  close(3)
 close(4)                                                                read(4) ⇄ write(4) [B]
 accept(3)  [bekler]                                                     read = 0 (B kapattı)
                                                                         close(4), _exit(0)
   ◄──────────────────────── SIGCHLD ──────────────────────────────────
 [işleyici] waitpid(-1, WNOHANG) = 108  (zombi kaldırıldı)
            waitpid(-1, WNOHANG) = 0    (bitmiş başka çocuk yok)
 accept(3)  [SA_RESTART ile yeniden başlatıldı]
```

**Tanımlayıcılar: kim neyi kapatıyor?** `fork`'tan sonra iki süreçte de hem dinleyen soket (3)
hem bağlantı (4) açıktır ve aynı çekirdek soketlerini göstermektedir:

| Süreç | Kapatır | Neden |
|---|---|---|
| Ebeveyn | `close(baglanti)` | Bağlantıyla çocuk ilgilenmektedir. Kapatılmazsa: (1) çekirdek soketi ancak son tanımlayıcı kapanınca kapattığından istemciye FIN gitmez; (2) her istemcide bir tanımlayıcı birikir, `ulimit -n` sınırında `accept` `EMFILE` verir |
| Çocuk | `close(dinleyen)` | Çocuk yeni bağlantı kabul etmeyecektir; gereksiz tanımlayıcı açık kalmasın |
| Çocuk | `close(baglanti)`, `_exit(0)` | İş bitti; son tanımlayıcı kapandığı için FIN gönderilir |

Ebeveynin `close(baglanti)` satırı kaldırılınca ölçülen sonuç (istemci ayrıldıktan 1 sn sonra
`ss -tan`): Sunucu tarafı `CLOSE-WAIT`'te, istemci tarafı `FIN-WAIT-2`'de kalmaktadır; yani
istemcinin FIN'i gelmiş, ama sunucunun FIN'i hiç gönderilmemiştir.

```text
FIN-WAIT-2 0      0          127.0.0.1:39266    127.0.0.1:5001
CLOSE-WAIT 0      0          127.0.0.1:5001     127.0.0.1:39266
```

**Zombiler ve `SIGCHLD`.** Biten çocuğun çıkış durumu ebeveyn okuyana kadar saklanmakta, çocuk bu
arada **zombi** olmaktadır (`ps`'te `Z`, `<defunct>`). `cocuk_bitti` işleyicisi `SIGCHLD`
geldiğinde `waitpid(-1, NULL, WNOHANG)`'ı, bitmiş çocuk kalmayana kadar çağırmaktadır. Döngü
gereklidir, çünkü aynı anda biten çocuklar için çekirdek tek bir `SIGCHLD` iletebilir. Ölçümde iki
istemci bittikten sonra `ps -C sunucu` yalnızca ebeveyni göstermiştir; zombi kalmamıştır.

**`SA_RESTART`.** Ebeveyn `accept`'te beklerken `SIGCHLD` gelirse çağrı yarıda kesilmektedir.
`SA_RESTART` bayrağıyla çekirdek `accept`'i işleyiciden sonra kendisi yeniden başlatmaktadır.
Bayrak kaldırılınca `accept`'in -1 dönüp `errno`'yu `EINTR` yaptığı ölçülmüştür; koddaki
`if (errno == EINTR) continue;` satırı bu yüzden yine de bırakılmıştır. (`strace` iki durumda da
çekirdeğin iç kodunu, `ERESTARTSYS`'i göstermektedir; programın gördüğü sonuç farklıdır.)

### Ölçülen `strace -f` çıktısı

`bash calistir.sh 01b` (2026-12-25): A 2 sn bağlı kalırken B bağlanıp cevabını almıştır. İlk
sütun PID'dir: 99 ebeveyn, 104 A'nın çocuğu, 108 B'nin çocuğu. `<unfinished ...>` ve
`<... resumed>`, iki sürecin çağrılarının araya girdiği yerlerdir.

```text
99    accept(3, {... sin_port=htons(60838) ...}, [16]) = 4
99    clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, ...) = 104
99    close(4)                          = 0
99    accept(3,  <unfinished ...>
104   close(3)                          = 0
104   read(4, "bir\n", 1024)            = 4
104   write(4, "BIR\n", 4)              = 4
104   read(4,  <unfinished ...>                        ← A bağlı, çocuk 104 bekliyor
99    <... accept resumed>{... sin_port=htons(60848) ...}, [16]) = 4
99    clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, ...) = 108
99    close(4)                          = 0
99    accept(3,  <unfinished ...>
108   close(3)                          = 0
108   read(4, "iki\n", 1024)            = 4
108   write(4, "IKI\n", 4)              = 4         ← A hâlâ bağlıyken B cevap aldı
108   read(4, "", 1024)                 = 0
108   close(4)                          = 0
99    wait4(-1, NULL, WNOHANG, NULL)    = 108       ← SIGCHLD işleyicisi
99    wait4(-1, NULL, WNOHANG, NULL)    = 0
99    accept(3,  <unfinished ...>
104   <... read resumed>"", 1024)       = 0         ← A ayrıldı
104   close(4)                          = 0
99    wait4(-1, NULL, WNOHANG, NULL)    = 104
99    wait4(-1, NULL, WNOHANG, NULL)    = -1 ECHILD (No child processes)
```

- **`fork` → `clone`:** glibc `fork`'u `clone(... SIGCHLD)` sistem çağrısıyla yapmaktadır. Sondaki
  `SIGCHLD`, çocuk bitince ebeveyne gönderilecek sinyaldir.
- **`waitpid` → `wait4`:** glibc `waitpid`'i `wait4` sistem çağrısıyla yapmaktadır. Son çağrının
  `ECHILD` dönmesi, hiç çocuk kalmadığı anlamına gelmektedir.

---

## 2. UDP: büyük harf sunucusu

Kod: [02-udp-buyuk-harf/sunucu.c](02-udp-buyuk-harf/sunucu.c),
[02-udp-buyuk-harf/istemci.c](02-udp-buyuk-harf/istemci.c)

Aynı iş UDP ile yapılmaktadır. Her satır tek bir datagram olarak gönderilmekte, sunucu cevabı
paketin geldiği adrese geri göndermektedir.

### Sistem çağrılarının sırası

```text
 SUNUCU                                                        İSTEMCİ
 ──────                                                        ───────
 socket(AF_INET, SOCK_DGRAM) = 3
 bind(3, 0.0.0.0:5002) = 0
 recvfrom(3, ...)   [bekler]                                   socket(AF_INET, SOCK_DGRAM) = 3
                                                               setsockopt(3, SO_RCVTIMEO, 2 sn)
                                   ◄─────── datagram ────────  sendto(3, "merhaba dunya\n",
   = 14, kimden=127.0.0.1:50187                                       127.0.0.1:5002) = 14
 sendto(3, "MERHABA DUNYA\n",      ──────── datagram ───────►  recvfrom(3, ...)  [en çok 2 sn]
        127.0.0.1:50187) = 14                                    = 14, kimden=127.0.0.1:5002
 recvfrom(3, ...)   [bekler]                                     ... (her satır için tekrar)
                                                               close(3) = 0   (karşıya bir şey gitmez)
```

- **`listen`, `accept` ve `connect` yoktur.** UDP'de bağlantı kavramı bulunmamaktadır; ilk paket
  hiçbir el sıkışma olmadan doğrudan gitmektedir.
- **Sunucu tek soketle çalışmaktadır.** Her paketin kimden geldiği `recvfrom`'un doldurduğu
  adresten öğrenilmekte, cevap `sendto` ile o adrese gönderilmektedir.
- **İstemci zaman aşımı koymaktadır.** `setsockopt(SO_RCVTIMEO)` ile `recvfrom` en çok 2 sn
  beklemektedir. Kaybolan bir paketin cevabı başka türlü sonsuza kadar beklenirdi.
- **`close` karşıya bir şey göndermemektedir;** sunucu istemcinin gittiğini bilmemektedir.

### Ölçülen `strace` çıktısı

```text
SUNUCU
socket(AF_INET, SOCK_DGRAM, IPPROTO_IP) = 3
bind(3, {sa_family=AF_INET, sin_port=htons(5002), sin_addr=inet_addr("0.0.0.0")}, 16) = 0
recvfrom(3, "merhaba dunya\n", 1024, 0, {sa_family=AF_INET, sin_port=htons(50187), sin_addr=inet_addr("127.0.0.1")}, [16]) = 14
sendto(3, "MERHABA DUNYA\n", 14, 0, {sa_family=AF_INET, sin_port=htons(50187), sin_addr=inet_addr("127.0.0.1")}, 16) = 14
recvfrom(3, "sistem programlama\n", 1024, 0, {sa_family=AF_INET, sin_port=htons(50187), sin_addr=inet_addr("127.0.0.1")}, [16]) = 19
sendto(3, "SISTEM PROGRAMLAMA\n", 19, 0, {sa_family=AF_INET, sin_port=htons(50187), sin_addr=inet_addr("127.0.0.1")}, 16) = 19

İSTEMCİ
socket(AF_INET, SOCK_DGRAM, IPPROTO_IP) = 3
setsockopt(3, SOL_SOCKET, SO_RCVTIMEO_OLD, "\2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", 16) = 0
sendto(3, "merhaba dunya\n", 14, 0, {sa_family=AF_INET, sin_port=htons(5002), sin_addr=inet_addr("127.0.0.1")}, 16) = 14
recvfrom(3, "MERHABA DUNYA\n", 1024, 0, {sa_family=AF_INET, sin_port=htons(5002), sin_addr=inet_addr("127.0.0.1")}, [16]) = 14
sendto(3, "sistem programlama\n", 19, 0, {sa_family=AF_INET, sin_port=htons(5002), sin_addr=inet_addr("127.0.0.1")}, 16) = 19
recvfrom(3, "SISTEM PROGRAMLAMA\n", 1024, 0, {sa_family=AF_INET, sin_port=htons(5002), sin_addr=inet_addr("127.0.0.1")}, [16]) = 19
close(3)                                = 0
```

`strace` seçeneği `SO_RCVTIMEO_OLD` olarak göstermektedir. Kodda yazılan `SO_RCVTIMEO`, 64 bitlik
sistemlerde `struct timeval` alan bu eski numaraya karşılık gelmektedir; ikisi aynı seçenektir.
İkinci argümandaki `"\2\0..."` baytları `{tv_sec = 2, tv_usec = 0}` yapısıdır.

**Sunucu çalışmıyorken** `sendto` yine başarılı dönmekte, hata ancak cevap gelmeyince
anlaşılmaktadır:

```text
sendto(3, "a\n", 2, 0, {sa_family=AF_INET, sin_port=htons(5002), sin_addr=inet_addr("127.0.0.1")}, 16) = 2
recvfrom(3, 0x7ffd84b91060, 1024, 0, 0x7ffd84b90c50, [16]) = -1 EAGAIN (Resource temporarily unavailable)
istemci: 2 sn içinde cevap gelmedi (paket kaybolmuş olabilir)
```

Kapalı porta giden pakete karşı çekirdek ICMP "port unreachable" almaktadır. Ancak soket
`connect` edilmemiş olduğu için bu hata uygulamaya bildirilmemektedir. Aynı deneme `connect`
edilmiş bir UDP soketinde `send`/`recv` ile yapıldığında `recv` **`ECONNREFUSED`** dönmektedir
(ölçülmüştür; bkz. etkinlik 2.3).

---

## 3. Nesne gönderimi: ham (raw)

Kod: [03-nesne-ham/ogrenci.h](03-nesne-ham/ogrenci.h),
[03-nesne-ham/sunucu.c](03-nesne-ham/sunucu.c), [03-nesne-ham/istemci.c](03-nesne-ham/istemci.c)

İstemci üç öğrencinin numarasını, adını, vize ve final notunu bir `struct` içinde göndermektedir.
Sunucu ortalamayı (vize %40 + final %60) ve harf notunu hesaplayıp nesneyi geri göndermektedir.
Nesne **ham** olarak gönderilmektedir: `write(fd, &o, sizeof o)` ile struct'ın bellekteki 48 baytı
olduğu gibi sokete yazılmaktadır.

### Nesnenin bellekteki ve ağdaki düzeni

```c
struct ogrenci {
    uint32_t no;            // öğrenci numarası
    char     ad[32];        // '\0' ile biten ad (işaretçi değil, dizi)
    uint16_t vize;
    uint16_t final;
    uint16_t ortalama_x100; // sunucu doldurur
    char     harf[3];       // sunucu doldurur
};                          // sizeof = 48 (45 bayt alan + 3 bayt dolgu)
```

İstemcinin ağa gönderdiği ilk nesne (ölçülmüştür, `12345 / "Ayşe Yılmaz" / 70 / 85`):

```text
konum  baytlar                                           alan
 0     00 00 30 39                                       no     = 12345   (0x3039, big-endian)
 4     41 79 c5 9f 65 20 59 c4 b1 6c 6d 61 7a 00 ...     ad     = "Ayşe Yılmaz" + '\0' dolgusu (32 B)
         A  y  ş─┘  e     Y  ı─┘  l  m  a  z                    ş ve ı UTF-8'de ikişer bayttır
36     00 46                                             vize   = 70      (big-endian)
38     00 55                                             final  = 85
40     00 00                                             ortalama_x100 (boş, sunucu doldurur)
42     00 00 00                                          harf          (boş, sunucu doldurur)
45     00 00 00                                          DOLGU (padding): struct boyu 4'ün katı olsun diye
```

### Sistem çağrılarının sırası

```text
 SUNUCU                                                        İSTEMCİ
 ──────                                                        ───────
 socket, setsockopt, bind, listen
 accept(3, NULL, NULL)  [bekler]                               socket(AF_INET, SOCK_STREAM) = 3
                                   ◄─ SYN / SYN-ACK / ACK ───  connect(3, 127.0.0.1:5003) = 0
   = 4                                                         memset + alanları doldur + hton*
                                   ◄───────── 48 B ──────────  write(3, &o1, 48) = 48
                                   ◄───────── 48 B ──────────  write(3, &o2, 48) = 48
                                   ◄───────── 48 B ──────────  write(3, &o3, 48) = 48
 read(4, &o, 48) = 48                                          read(3, &o, 48)  [bekler]
 ntoh* → hesapla → hton*
 write(4, &o, 48) = 48             ────────── 48 B ─────────►    = 48 → ntoh* → bas
   ... (3 nesne)                                                 ... (3 nesne)
 read(4, &o, 48) = 0               ◄───────── FIN ───────────  close(3) = 0
 close(4) = 0
```

- **Çerçeveleme:** TCP mesaj sınırı tutmadığından alıcının bir nesnenin nerede bittiğini bilmesi
  gerekmektedir. Burada her nesne **tam 48 bayttır** (sabit boylu kayıt); alıcı 48 bayt dolana
  kadar `read`'i tekrarlamaktadır (`tam_oku`).
- **Pipelining:** İstemci üç nesneyi cevap beklemeden art arda göndermekte, cevapları sonra
  okumaktadır. Cevaplar aynı sırayla döndüğü için eşleştirme sıraya göre yapılmaktadır.

### Ham gönderimin tuzakları

Ham gönderimin çalışması için iki tarafın struct'ı **bayt bayt aynı** yorumlaması gerekmektedir.
Bu varsayımı bozan dört durum vardır; kodda her biri için alınan önlem şöyledir:

| Tuzak | Sorun | Bu örnekteki önlem |
|---|---|---|
| Tür boyları | `int`, `long` mimariye göre farklı boydadır (`long`: Linux x86-64'te 8, Windows'ta 4 bayt) | `uint32_t`, `uint16_t` gibi sabit boylu türler |
| Bayt sırası | x86 little-endian'dır; 12345 bellekte `39 30 00 00` durur | Göndermeden önce `htonl`/`htons`, aldıktan sonra `ntohl`/`ntohs` (`ag_sirasina`, `makine_sirasina`) |
| Dolgu (padding) | Derleyici alanları hizalamak için araya ve sona boş bayt koyar; miktarı derleyiciye bağlıdır | `static_assert(sizeof == 48)` ve `offsetof` denetimleri; dolgu baytları `memset` ile sıfırlanır (aksi hâlde yığındaki eski veri ağa sızar) |
| İşaretçiler | `char *ad` gönderilirse karşıya adın kendisi değil, gönderen sürecin bellek adresi gider | Ad, struct'ın içinde sabit boylu dizi (`char ad[32]`) olarak tutulur |

Kayan nokta sayıları (`float`, `double`) için standart bir `htonf` yoktur. Bu örnekte ortalama
bu yüzden 100 ile çarpılmış bir tamsayı olarak (`7900` = 79,00) taşınmaktadır.

### Ölçülen çıktı

```text
istemci: 12345 Ayşe Yılmaz → ortalama 79,00, harf CB
istemci: 12346 Mehmet Kaya → ortalama 54,00, harf FD
istemci: 12347 Zeynep Ak → ortalama 93,20, harf AA
```

---

## 4. Nesne gönderimi: protobuf

Kod: [04-nesne-protobuf/ogrenci.proto](04-nesne-protobuf/ogrenci.proto),
[04-nesne-protobuf/cerceve.h](04-nesne-protobuf/cerceve.h),
[04-nesne-protobuf/sunucu.c](04-nesne-protobuf/sunucu.c),
[04-nesne-protobuf/istemci.c](04-nesne-protobuf/istemci.c)

03 ile aynı iş yapılmaktadır. Nesne bu kez **Protocol Buffers** (protobuf) ile kodlanmaktadır.
Nesnenin biçimi `.proto` dosyasında tanımlanmakta, C kodu bu dosyadan üretilmektedir:

```proto
message Ogrenci {
  uint32 no = 1;
  string ad = 2;
  uint32 vize = 3;
  uint32 final = 4;
  uint32 ortalama_x100 = 5;
  string harf = 6;
}
```

```bash
protoc --c_out=. ogrenci.proto      # → ogrenci.pb-c.h, ogrenci.pb-c.c (Makefile kendisi yapar)
```

Üretilen kodda iki temel fonksiyon vardır:
- `okul__ogrenci__pack`: nesneyi baytlara kodlamaktadır.
- `okul__ogrenci__unpack`: baytlardan nesneyi çözmektedir.

Bayt sırası, dolgu ve tür boyları bu kodlamanın kurallarıyla belirlendiği için 03'teki önlemlere
gerek kalmamaktadır.

### Kodlanmış mesaj

İstemcinin gönderdiği ilk mesaj **22 bayttır** (03'te 48). Ölçülen baytlar ve anlamları:

```text
08 b9 60                         alan 1 (no),    varint: 0x39 + 0x60·128 = 12345   (2 bayt)
12 0d 41 79 c5 9f 65 20 59 c4    alan 2 (ad),    uzunluk 13, ardından 13 bayt UTF-8
      b1 6c 6d 61 7a                                   "Ayşe Yılmaz"
18 46                            alan 3 (vize),  70
20 55                            alan 4 (final), 85
                                 alan 5 ve 6 boş olduğu için hiç gönderilmemiştir
```

- **Her alanın başındaki bayt bir etikettir:** `(alan_numarası << 3) | tel_türü`. Tel türü 0
  varint, 2 uzunluk önekli veridir. Örnekler: `08` = alan 1, varint; `12` = alan 2, uzunluk önekli.
- **Ağa alan adları değil numaraları gitmektedir.** Bu yüzden `.proto` dosyasında bir alanın
  numarası sonradan değiştirilmemelidir.
- **Varint kodlamasında küçük sayılar az bayt tutmaktadır.** 70 tek bayta sığmaktadır; 12345 ise
  iki bayt tutmaktadır.
- **proto3'te değeri 0 ya da boş olan alanlar gönderilmemektedir.**

Sunucunun cevabına iki alan eklenmektedir: `28 dc 3d` (alan 5 = 7900) ve `32 02 43 42` (alan 6 =
"CB"). Bu yüzden cevap 29 bayttır.

### Çerçeveleme: uzunluk öneki

Protobuf mesajı kendi sonunu belirtmemektedir ve boyu sabit değildir (22, 20, 18 bayt). Bu
yüzden her mesajın önüne 4 baytlık, ağ bayt sıralı bir **uzunluk** yazılmaktadır
([cerceve.h](04-nesne-protobuf/cerceve.h)):

```text
┌──────────────┬───────────────────────────┐┌──────────────┬──────────── ─ ─
│ 00 00 00 16  │ 22 baytlık protobuf mesajı ││ 00 00 00 14  │ 20 bayt ...
└──────────────┴───────────────────────────┘└──────────────┴──────────── ─ ─
   uzunluk = 22                                 uzunluk = 20
```

### Sistem çağrılarının sırası

```text
 SUNUCU                                                        İSTEMCİ
 ──────                                                        ───────
 socket, setsockopt, bind, listen
 accept(3, NULL, NULL)  [bekler]                               socket(AF_INET, SOCK_STREAM) = 3
                                   ◄─ SYN / SYN-ACK / ACK ───  connect(3, 127.0.0.1:5004) = 0
   = 4                                                         pack → [uzunluk | gövde]
                                   ◄─────── 4 + 22 B ────────  write(3, ..., 26) = 26
                                   ◄─────── 4 + 20 B ────────  write(3, ..., 24) = 24
                                   ◄─────── 4 + 18 B ────────  write(3, ..., 22) = 22
 read(4, önek, 4) = 4  → 22                                    read(3, önek, 4)  [bekler]
 read(4, gövde, 22) = 22
 unpack → hesapla → pack
 write(4, ..., 33) = 33            ──────── 4 + 29 B ───────►    = 4  → 29
                                                               read(3, gövde, 29) = 29 → unpack
   ... (3 nesne)                                                 ... (3 nesne)
 read(4, önek, 4) = 0              ◄───────── FIN ───────────  close(3) = 0
 close(4) = 0
```

- **Alıcı her mesajda iki okuma yapmaktadır:** önce 4 baytlık önek, sonra tam önekte yazan
  kadar bayt.
- **Gönderici önek ile gövdeyi tek bir `write` ile göndermektedir** (26 = 4 + 22). İki ayrı küçük
  `write` de doğru çalışırdı. Ancak istek–cevap trafiğinde Nagle algoritması ile karşı tarafın
  gecikmeli ACK'si birleşince her istekte ~40 ms beklemeye yol açabilmektedir.
- **Uzunluk alanı ağdan geldiği için güvenilmezdir.** `mesaj_al` 64 KiB'tan büyük öneki
  reddetmektedir. Aksi hâlde bozuk bir önek (`ff ff ff ff`) sunucuya 4 GiB bellek ayırtmaya
  çalışırdı.

### Ölçülen `strace` çıktısı (istemci)

```text
socket(AF_INET, SOCK_STREAM, IPPROTO_IP) = 3
connect(3, {sa_family=AF_INET, sin_port=htons(5004), sin_addr=inet_addr("127.0.0.1")}, 16) = 0
write(3, "\0\0\0\26\10\271`\22\rAy\305\237e Y\304\261lmaz\30F U", 26) = 26
write(3, "\0\0\0\24\10\272`\22\vMehmet Kaya\30- <", 24) = 24
write(3, "\0\0\0\22\10\273`\22\tZeynep Ak\30_ \\", 22) = 22
read(3, "\0\0\0\35", 4)                 = 4
read(3, "\10\271`\22\rAy\305\237e Y\304\261lmaz\30F U(\334=2\2CB", 29) = 29
read(3, "\0\0\0\33", 4)                 = 4
read(3, "\10\272`\22\vMehmet Kaya\30- <(\230*2\2FD", 27) = 27
read(3, "\0\0\0\31", 4)                 = 4
read(3, "\10\273`\22\tZeynep Ak\30_ \\(\350H2\2AA", 25) = 25
close(3)                                = 0
```

`strace` baytları sekizlik (octal) kaçış dizileriyle göstermektedir: `\0\0\0\26` = `00 00 00 16`
= 22, `\10` = `08`, `\271` = `b9`.

### Ham ve protobuf karşılaştırması

| | 03: ham | 04: protobuf |
|---|---|---|
| "Ayşe Yılmaz" nesnesinin ağdaki boyu | 48 bayt (sabit) | 4 + 22 bayt |
| "Zeynep Ak" nesnesinin ağdaki boyu | 48 bayt | 4 + 18 bayt |
| Bayt sırası ve dolgu | Elle yönetilir (`hton*`, `static_assert`, `memset`) | Kodlama kurallarıyla belirlenir |
| Ad uzunluğu | En çok 31 bayt (dizi boyu sabit) | Sınırsız (pratikte çerçeve sınırı: 64 KiB) |
| Alan ekleme | İki taraf aynı anda güncellenmelidir; eski program yeni nesneyi okuyamaz | Eski program bilmediği alanı atlar (geriye uyumluluk) |
| Başka dille konuşma | Karşı tarafın aynı düzeni elle kurması gerekir | `.proto` dosyasından Go, Python, Java vb. kodu üretilir |
| Ek bağımlılık | Yok | `libprotobuf-c` ve kod üretimi |

---

## Sık yapılan hatalar

| Hata | Belirti | Doğrusu |
|---|---|---|
| `htons` unutulması: `sin_port = 5001` | Sunucu başka bir portu dinler (5001'in baytları ters: 35091) | `sin_port = htons(5001)` |
| `read`'in istenen kadar bayt döndüğünün varsayılması | Ağ yavaşken ya da veri büyükken nesneler bozulur; yerelde fark edilmez | `tam_oku` döngüsü |
| `accept`'in döndüğü tanımlayıcı yerine dinleyen sokete yazılması | `write` → `EPIPE`; `SIGPIPE` yok sayılmamışsa süreç ölür (ölçüldü: çıkış kodu 141) | Veri alışverişi `accept`'in döndüğü fd ile yapılır |
| `SO_REUSEADDR` konmaması | Sunucu yeniden başlatılınca `bind: Address already in use` | `setsockopt(..., SO_REUSEADDR, ...)` |
| `SIGPIPE`'ın yakalanmaması | Kapanmış bir sokete `write` yapan sunucu **sessizce ölür** | `signal(SIGPIPE, SIG_IGN)` ya da `send(..., MSG_NOSIGNAL)` |
| UDP'de zaman aşımı konmaması | Kaybolan paketin cevabı sonsuza kadar beklenir | `SO_RCVTIMEO` ya da `poll` |
| Ham struct gönderiminde `memset` yapılmaması | Dolgu baytlarıyla yığındaki eski veri ağa gider | Struct doldurulmadan önce sıfırlanır |
| Ağdan gelen metnin `'\0'` ile bittiğinin varsayılması | `printf("%s")` dizinin sonunu aşar | Son bayt `'\0'` yapılır ya da uzunluk kullanılır |
| Ağdan gelen uzunluğa güvenilmesi | Bozuk bir önek dev bir `malloc`'a yol açar | Üst sınır denetimi |
| Hatalı bir isteğin cevapsız bırakılması | Cevapları sıraya göre bekleyen istemci, hiç gelmeyecek cevabı sonsuza kadar bekler | Her isteğe, hata olsa da bir cevap verilir (03 ve 04'te harf `"--"`) |

---

## Kod yazma etkinlikleri

Her etkinlikte değişiklik yaptıktan sonra programları `strace` altında çalıştırınız ve
beklediğiniz sistem çağrılarının görüldüğünü doğrulayınız.

### Etkinlik 1 — TCP

1. **Eşzamanlı sunucu: süreç yerine iş parçacığı ve `poll`.** 01b aynı anda birden çok istemciye
   her istemci için bir süreç (`fork`) açarak hizmet vermektedir. Aynı eşzamanlılığı iki farklı
   yolla sağlayınız ve iki istemciyi aynı anda bağlayıp ikisinin de cevap aldığını gösteriniz:
   - **(a) `pthread`:** Her `accept`'ten sonra `pthread_create` ile bir iş parçacığı açınız
     (`-pthread` ile derleyiniz). Bağlantı tanımlayıcısı iş parçacığına nasıl aktarılmalıdır
     (yerel değişkenin adresini vermek neden hatalıdır)? 01b'deki `close(dinleyen)` ve ebeveynin
     `close(baglanti)` satırlarının karşılığı burada var mı? Neden? `strace -f` çıktısındaki
     `clone` bayraklarını 01b'dekiyle karşılaştırınız.
   - **(b) `poll`:** Tek süreç ve tek iş parçacığıyla, dinleyen soketi ve bütün bağlantıları bir
     `struct pollfd` dizisinde birlikte bekleyiniz. Dinleyen sokette olay varsa `accept`, bir
     bağlantıda olay varsa `read`/`write` yapınız. `strace` çıktısında `poll` çağrısının hangi
     fd'lerde döndüğünü gösteriniz.

   Üç yaklaşımı (süreç, iş parçacığı, `poll`) bir istemcinin çökmesi, bellek paylaşımı ve
   1000 istemcide kaynak kullanımı açısından karşılaştırınız.
2. **Bayt akışını görmek.** Sunucudaki `TAMPON` değerini 4 yapınız. İstemcinin çıktısı değişiyor
   mu? Sunucunun `strace` çıktısında `read` sayısı nasıl değişti? Sonucu TCP'nin "bayt akışı"
   olmasıyla açıklayınız.
3. **Türkçe karakterler.** İstemciden `"çağrı şöyle"` gönderiniz. Hangi harfler büyüdü, hangileri
   büyümedi? Nedenini UTF-8 kodlamasıyla açıklayınız. Sunucuyu Türkçe harfleri de büyütecek
   biçimde değiştiriniz (ipucu: `setlocale`, `mbrtowc`, `towupper`, `wcrtomb`; ya da yalnızca
   ç, ğ, ı, ö, ş, ü için bir tablo).
4. **İki makine.** Sunucuyu bir bilgisayarda, istemciyi başka bir bilgisayarda çalıştırınız
   (`./istemci <sunucu_ip>`). Sunucuda `ss -tlnp` ile dinleyen soketi, bağlantı sırasında
   `ss -tnp` ile kurulmuş bağlantıyı gösteriniz.

### Etkinlik 2 — UDP

1. **Kayıp ve yeniden gönderme.** Sunucuya, gelen paketlerin %30'unu cevaplamadan atan bir
   seçenek ekleyiniz (`rand() % 100 < 30`). İstemciye, cevap gelmezse aynı satırı en çok 3 kez
   yeniden gönderen bir döngü ekleyiniz. Bir cevabın iki kez gelmesi mümkün müdür? Mümkünse
   istemci bunu nasıl ayırt etmelidir? (İpucu: her isteğe bir sıra numarası.)
2. **Kesilen datagram.** İstemciden 2000 baytlık bir satır gönderiniz. Sunucunun 1024 baytlık
   tamponuyla ne oldu? `recvfrom`'a `MSG_TRUNC` bayrağını vererek kesilmeyi tespit ediniz ve
   uyarı basınız.
3. **Bağlı UDP soketi.** İstemciyi `connect` + `send` + `recv` kullanacak biçimde değiştiriniz.
   Sunucu kapalıyken iki sürümün `strace` çıktılarını karşılaştırınız. Bağlı sokette `recv`
   `ECONNREFUSED`, bağlı olmayan sokette `recvfrom` `EAGAIN` dönmektedir; nedenini açıklayınız.

### Etkinlik 3 — Ham nesne

1. **Bayt sırası.** `ag_sirasina` ve `makine_sirasina` çağrılarını iki taraftan da kaldırınız.
   Program aynı makinede yine doğru çalışıyor mu? Neden? İstemci big-endian bir makinede
   (ör. bazı MIPS ya da PowerPC işlemcileri), sunucu x86'da olsaydı 12345 numarası sunucuda kaç
   olarak okunurdu? Hesaplayınız.
2. **Yeni alan.** Struct'a `uint64_t kayit_zamani` alanını `no`'dan hemen sonra ekleyiniz. Derleme
   hangi `static_assert` ile durdu? Yeni boyu ve dolgunun yerini `offsetof` ile bulunuz. Alanı
   `htobe64` / `be64toh` (`<endian.h>`) ile gönderiniz. Eski istemci yeni sunucuyla konuşabilir mi?
3. **Kayan nokta.** Ortalamayı `float` olarak göndermek için `float` değeri `memcpy` ile bir
   `uint32_t`'ye kopyalayıp `htonl` uygulayan, alıcıda tersini yapan iki fonksiyon yazınız.
4. **Dolgusuz serileştirme.** Struct'ı doğrudan göndermek yerine alanları tek tek bir bayt
   dizisine yazan `serilestir(const struct ogrenci *, uint8_t *)` ve tersini yapan
   `coz(const uint8_t *, struct ogrenci *)` fonksiyonlarını yazınız. Ağa giden nesne kaç bayt
   oldu? Dolgu baytları gitti mi?

### Etkinlik 4 — Protobuf

1. **Geriye uyumluluk.** `.proto` dosyasına `repeated uint32 odevler = 7;` alanını ekleyiniz.
   Sunucu ödevlerin ortalamasını da hesaba katsın. Yalnızca sunucuyu yeniden derleyip **eski
   istemciyle** çalıştırınız. Ne oldu? Sonra yalnızca istemciyi yeniden derleyip eski sunucuyla
   deneyiniz. 03'te aynı deney mümkün müydü?
2. **Alan numarasının önemi.** İstemcide `vize = 3` ile `final = 4` numaralarını yer
   değiştirip yalnızca istemciyi yeniden derleyiniz. Sunucu hangi notları gördü? Hata verildi mi?
3. **Boyut karşılaştırması.** Adı 1 karakter ve 31 karakter olan iki öğrenci için 03 ve 04'te ağa
   giden bayt sayısını ölçünüz (`strace` çıktısındaki `write` dönüş değerleri). Bir tablo
   hazırlayınız. Protobuf hangi durumda hamdan büyük olabilir?
4. **`writev` ile çerçeve.** `mesaj_gonder`'i önek ve gövdeyi ayrı bir tampona kopyalamadan,
   iki elemanlı bir `struct iovec` dizisiyle tek `writev` çağrısında gönderecek biçimde yazınız.
   `strace` çıktısında `writev`'i gösteriniz.
5. **Bozuk önek.** Sunucuya `00 00 00 05` öneki ve ardından 5 rastgele bayt gönderen küçük bir
   istemci yazınız (ya da `printf '\0\0\0\5abcde' | nc 127.0.0.1 5004`). Sunucu ne yaptı?
   `ff ff ff ff` öneki gönderildiğinde ne olmaktadır? Sunucunun bu iki durumda çökmemesini
   sağlayan satırları kodda gösteriniz.
