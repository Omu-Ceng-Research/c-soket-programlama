# protobuf-c gerekmektedir (Debian/Ubuntu): apt install protobuf-compiler protobuf-c-compiler libprotobuf-c-dev
#   protoc --c_out    : .proto dosyasından C kodu üretir (protoc-gen-c eklentisiyle;
#                       eski "protoc-c" komutu da çalışmakta, ancak kullanımdan kaldırılmıştır)
#   -lprotobuf-c      : üretilen kodun kullandığı çalışma zamanı kütüphanesi
CFLAGS = -Wall -Wextra -O2 -g
LDLIBS = -lprotobuf-c

all: sunucu istemci

# Üretilen dosyalar .proto değiştiğinde yeniden üretilmektedir.
ogrenci.pb-c.c ogrenci.pb-c.h: ogrenci.proto
	protoc --c_out=. ogrenci.proto

sunucu: sunucu.c ogrenci.pb-c.c ogrenci.pb-c.h cerceve.h
	$(CC) $(CFLAGS) -o $@ sunucu.c ogrenci.pb-c.c $(LDLIBS)

istemci: istemci.c ogrenci.pb-c.c ogrenci.pb-c.h cerceve.h
	$(CC) $(CFLAGS) -o $@ istemci.c ogrenci.pb-c.c $(LDLIBS)

clean:
	rm -f sunucu istemci ogrenci.pb-c.c ogrenci.pb-c.h

.PHONY: all clean
