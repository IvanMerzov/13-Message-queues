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
#include <fcntl.h>


#include <sys/stat.h>
#include <mqueue.h>
#include <unistd.h>
#include <errno.h>


int main() {
    mqd_t mq_to_client, mq_from_client;
    char buffer[256];
    
    printf("Клиент: подключаюсь к очередям...\n");
    
    int attempts = 0;
    while (attempts < 10) {
        mq_to_client = mq_open("/to_client", O_RDWR);
        if (mq_to_client != (mqd_t)-1) {
            break;
        }
        printf("Клиент: очередь to_client не найдена, жду... (попытка %d)\n", attempts + 1);
        sleep(1);
        attempts++;
    }
    
    if (mq_to_client == (mqd_t)-1) {
        perror("mq_open to_client");
        exit(1);
    }
    
    attempts = 0;
    while (attempts < 10) {
        mq_from_client = mq_open("/from_client", O_RDWR);
        if (mq_from_client != (mqd_t)-1) {
            break;
        }
        printf("Клиент: очередь from_client не найдена, жду... (попытка %d)\n", attempts + 1);
        sleep(1);
        attempts++;
    }
    
    if (mq_from_client == (mqd_t)-1) {
        perror("mq_open from_client");
        exit(1);
    }
    
    printf("Клиент: подключен к очередям\n");
    
    printf("Клиент: жду сообщение от сервера...\n");
    ssize_t bytes = mq_receive(mq_to_client, buffer, 256, NULL);
    if (bytes == -1) {
        perror("mq_receive");
        exit(1);
    }
    buffer[bytes] = '\0';
    printf("Клиент: получил '%s'\n", buffer);
    
    strcpy(buffer, "Hello!");
    printf("Клиент: отправляю '%s' серверу\n", buffer);
    if (mq_send(mq_from_client, buffer, strlen(buffer) + 1, 0) == -1) {
        perror("mq_send");
        exit(1);
    }
    printf("Клиент: ответ отправлен\n");
    
    mq_close(mq_to_client);
    mq_close(mq_from_client);
    printf("Клиент: завершил работу\n");
    
    return 0;
}