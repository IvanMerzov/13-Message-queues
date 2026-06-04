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
    mq_unlink("/to_client");

    mq_unlink("/from_client");
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = 256;
    attr.mq_curmsgs = 0;
    
    printf("Сервер: создаю очередь для отправки...\n");
    mq_to_client = mq_open("/to_client", O_CREAT | O_RDWR, 0666, &attr);
    
    if (mq_to_client == (mqd_t)-1) {
        perror("mq_open to_client");
        exit(1);
    }
    
    
    printf("Сервер: создаю очередь для получения ответа...\n");
    mq_from_client = mq_open("/from_client", O_CREAT | O_RDWR, 0666, &attr);
    
    if (mq_from_client == (mqd_t)-1) {
        perror("mq_open from_client");
        exit(1);
    }
    
    printf("Сервер: очереди созданы успешно\n");
    
    
    strcpy(buffer, "Hi!");
    printf("Сервер: отправляю '%s' клиенту\n", buffer);
    
    if (mq_send(mq_to_client, buffer, strlen(buffer) + 1, 0) == -1) {
        perror("mq_send");
        exit(1);
    }
    printf("Сервер: сообщение отправлено\n");
    
    
    printf("Сервер: жду ответ от клиента...\n");
    ssize_t bytes = mq_receive(mq_from_client, buffer, 256, NULL);
    
    if (bytes == -1) {
        perror("mq_receive");
        exit(1);
    }
    buffer[bytes] = '\0';
    
    printf("Сервер: получил ответ '%s'\n", buffer);
    
    
    mq_close(mq_to_client);
    mq_close(mq_from_client);
    
    mq_unlink("/to_client");
    mq_unlink("/from_client");
    
    printf("Сервер: очереди удалены\n");
    
    return 0;
}