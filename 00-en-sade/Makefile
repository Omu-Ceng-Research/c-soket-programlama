# En sade dört program; her biri tek bir .c dosyasından derlenmektedir.
CFLAGS = -Wall -Wextra -O2 -g
PROGRAMLAR = tcp_sunucu tcp_istemci udp_sunucu udp_istemci

all: $(PROGRAMLAR)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGRAMLAR)

.PHONY: all clean
