# -Wall -Wextra: olası hatalar için uyarılar; -g: gdb ve hata ayıklama için sembol bilgisi.
# İstemci 01'deki istemcinin aynısıdır; kaynağı oradan derlenmektedir.
CFLAGS = -Wall -Wextra -O2 -g
ISTEMCI_KAYNAK = ../01-tcp-buyuk-harf/istemci.c

all: sunucu istemci

sunucu: sunucu.c
	$(CC) $(CFLAGS) -o $@ sunucu.c

istemci: $(ISTEMCI_KAYNAK)
	$(CC) $(CFLAGS) -o $@ $(ISTEMCI_KAYNAK)

clean:
	rm -f sunucu istemci

.PHONY: all clean
