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
    
    
    server_msqid = msgget(server_key, IPC_CREAT | 0666);
    if (server_msqid == -1) {
        perror("msgget server");
        exit(1);
    }
    
    client_msqid = msgget(client_key, IPC_CREAT | 0666);
    if (client_msqid == -1) {
        perror("msgget client");
        msgctl(server_msqid, IPC_RMID, NULL);
        exit(1);
    }
    
    printf("Сервер запущен. Server MSQID: %d, Client MSQID: %d\n", server_msqid, client_msqid);
    
    
    message.mtype = 1;
    
    strcpy(message.mtext, "Hi!");
    
    if (msgsnd(client_msqid, &message, strlen(message.mtext) + 1, 0) == -1) {
        perror("msgsnd");
    } else {
        printf("Сервер отправил: %s\n", message.mtext);
    }
    
    
    
    if (msgrcv(server_msqid, &message, 256, 1, 0) == -1) {
        perror("msgrcv");
    } else {
        printf("Сервер получил: %s\n", message.mtext);
    }
    
    
    msgctl(server_msqid, IPC_RMID, NULL);
    msgctl(client_msqid, IPC_RMID, NULL);
    
    printf("Сервер завершил работу\n");
    
    return 0;
}