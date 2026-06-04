/*
Написать 2 программы, первая сервер, вторая клиент. Сервер создает
очередь сообщений для реализации чата с общей комнатой (если
необходимо, то можно и больше очередей создать) и его задача
уведомлять клиентов о появлении новых участников, о новых
сообщениях. Клиент подключается к очереди, созданной сервером,
сообщает ему свое имя и получает в ответ все сообщения в комнате.

Далее может отправлять сообщения в общий чат. Получение служебных
сообщений от сервера (имена новых клиентов, сообщения от других
пользователей) и отправка сообщений в чат лучше реализовать в разных
потоках. Интерфейс клиента реализуем с помощью библиотеки ncurses.
*/



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>


#include <sys/msg.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>


#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"

typedef struct {
    long mtype;
    char sender[32];
    char text[256];
    int client_id;
} Message;

typedef struct {
    int id;
    char name[32];
    int msqid;
    int active;
} Client;

Client clients[50];
int server_msqid;
int running = 1;

void send_to_client(int client_msqid, Message *msg) {
    msgsnd(client_msqid, msg, sizeof(Message) - sizeof(long), IPC_NOWAIT);
}

void broadcast_to_all(Message *msg, int exclude_msqid) {
    for (int i = 0; i < 50; i++) {
        if (clients[i].active && clients[i].msqid != exclude_msqid) {
            send_to_client(clients[i].msqid, msg);
        }
    }
}

void send_user_list() {
    Message msg;
    msg.mtype = 4;
    memset(msg.text, 0, 256);
    
    char user_list[256] = "";
    int first = 1;
    for (int i = 0; i < 50; i++) {
        if (clients[i].active) {
            if (!first) strcat(user_list, ",");
            strcat(user_list, clients[i].name);
            first = 0;
        }
    }
    strncpy(msg.text, user_list, 256 - 1);

    for (int i = 0; i < 50; i++) {
        if (clients[i].active) {
            send_to_client(clients[i].msqid, &msg);
        }
    }
}

void handle_messages() {
    Message msg;
    while (running) {
        if (msgrcv(server_msqid, &msg, sizeof(Message) - sizeof(long), 0, 0) == -1) {
            if (errno == EINTR) continue;
            break;
        }

        switch (msg.mtype) {
            case 1: {
                for (int i = 0; i < 50; i++) {
                    if (!clients[i].active) {
                        clients[i].id = i;
                        strncpy(clients[i].name, msg.sender, 32 - 1);
                        clients[i].msqid = msg.client_id;
                        clients[i].active = 1;
                        
                        
                        printf("\n" GREEN BOLD "[+]" RESET " " CYAN "%s" RESET " присоединился к чату (ID: %d)\n", msg.sender, i);
                        
                        Message notify;
                        notify.mtype = 2;
                        strcpy(notify.sender, "System");
                        snprintf(notify.text, 256, "%s присоединился к чату", msg.sender);
                        broadcast_to_all(&notify, -1);
                        
                        send_user_list();
                        break;
                    }
                }
                break;
            }
            case 2: {
                
                printf("\n" MAGENTA "[%s]" RESET ": %s\n", msg.sender, msg.text);
                broadcast_to_all(&msg, msg.client_id);
                break;
            }
            case 3: {
                for (int i = 0; i < 50; i++) {
                    if (clients[i].active && clients[i].msqid == msg.client_id) {
                        char name[32];
                        strncpy(name, clients[i].name, 32 - 1);
                        clients[i].active = 0;
                        
                        printf("\n" RED BOLD "[-]" RESET " " YELLOW "%s" RESET " покинул чат\n", name);
                        
                        Message notify;
                        notify.mtype = 2;
                        strcpy(notify.sender, "System");
                        snprintf(notify.text, 256, "%s покинул чат", name);
                        broadcast_to_all(&notify, -1);
                        
                        send_user_list();
                        break;
                    }
                }
                break;
            }
        }
    }
}

void signal_handler(int sig) {
    if (sig == SIGINT) {
        printf("\n" RED BOLD "Остановка сервера..." RESET "\n");
        running = 0;
        if (server_msqid != -1) msgctl(server_msqid, IPC_RMID, NULL);
        exit(0);
    }
}

int main() {
    server_msqid = msgget(12345, IPC_CREAT | 0666);
    if (server_msqid == -1) { perror("msgget"); exit(1); }

    signal(SIGINT, signal_handler);

    printf("\n");
    printf(BLUE "" RESET "  " GREEN BOLD "ЧАТ СЕРВЕР ЗАПУЩЕН" RESET "" BLUE "\n" RESET);
    printf("\n");

    handle_messages();
    return 0;
}