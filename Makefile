CC = gcc
CFLAGS = -Wall -pthread
LIBS_POSIX = -lrt
LIBS_SYSV = 
LIBS_CHAT = -lncurses -pthread

all: posix_server posix_client sysv_server sysv_client chat_server chat_client

posix_server: posix_server.c
	$(CC) $(CFLAGS) -o posix_server posix_server.c $(LIBS_POSIX)

posix_client: posix_client.c
	$(CC) $(CFLAGS) -o posix_client posix_client.c $(LIBS_POSIX)

sysv_server: sysv_server.c
	$(CC) $(CFLAGS) -o sysv_server sysv_server.c $(LIBS_SYSV)

sysv_client: sysv_client.c
	$(CC) $(CFLAGS) -o sysv_client sysv_client.c $(LIBS_SYSV)

chat_server: chat_server.c
	$(CC) $(CFLAGS) -o chat_server chat_server.c $(LIBS_SYSV)

chat_client: chat_client.c
	$(CC) $(CFLAGS) -o chat_client chat_client.c $(LIBS_CHAT)

clean:
	rm -f posix_server posix_client sysv_server sysv_client chat_server chat_client