CC     = gcc
CFLAGS = -Wall -Wextra -O2
LIBS   = -lssl -lcrypto -lws2_32

tls_server.exe: tls_server.c
	$(CC) $(CFLAGS) -o $@ $< $(LIBS)

clean:
	rm -f tls_server.exe

.PHONY: clean
