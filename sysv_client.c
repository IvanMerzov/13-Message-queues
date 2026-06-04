/*
Реализовать 2 программы, первая сервер, вторая клиент. Сервер создает
очередь сообщений и записывает сообщение виде строки “Hi!”, ждет
ответа от клиента и выводит на экран, удаляет очередь. Клиент
подключается к очереди считывает сообщение от сервера, выводит на
экран, отвечает серверу сообщением виде строки “Hello!”. Сделать это
как для POSIX, так и для SYSTEM V стандартов.
*/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>


#include <sys/msg.h>
#include <unistd.h>
#include <errno.h>


struct msgbuf {
    long mtype;
    char mtext[256];
};

int main() {
    key_t server_key, client_key;
    int server_msqid, client_msqid;
    struct msgbuf message;
    
    
    server_key = ftok("/tmp", 'S');
    client_key = ftok("/tmp", 'C');
    
    if (server_key == -1 || client_key == -1) {
        perror("ftok");
        exit(1);
    }
    
    
    server_msqid = msgget(server_key, 0666);
    if (server_msqid == -1) {
        perror("msgget server. Убедитесь, что сервер запущен");
        exit(1);
    }
    
    client_msqid = msgget(client_key, 0666);
    if (client_msqid == -1) {
        perror("msgget client. Убедитесь, что сервер запущен");
        exit(1);
    }
    
    printf("Клиент запущен");
    
    
    if (msgrcv(client_msqid, &message, 256, 1, 0) == -1) {
        perror("msgrcv");
    } else {
        printf("Клиент получил: %s\n", message.mtext);
    }
    
    
    message.mtype = 1;
    strcpy(message.mtext, "Hello!");

    if (msgsnd(server_msqid, &message, strlen(message.mtext) + 1, 0) == -1) {
        perror("msgsnd");
    
    } else {
        printf("Клиент отправил: %s\n", message.mtext);
    }
    
    printf("Клиент завершил работу\n");
    
    return 0;
}