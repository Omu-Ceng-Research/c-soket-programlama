# -Wall -Wextra: olası hatalar için uyarılar; -g: gdb ve hata ayıklama için sembol bilgisi.
CFLAGS = -Wall -Wextra -O2 -g

all: sunucu istemci

sunucu: sunucu.c $(wildcard *.h)
	$(CC) $(CFLAGS) -o $@ sunucu.c

istemci: istemci.c $(wildcard *.h)
	$(CC) $(CFLAGS) -o $@ istemci.c

clean:
	rm -f sunucu istemci

.PHONY: all clean
