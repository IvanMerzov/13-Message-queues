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


#define _XOPEN_SOURCE_EXTENDED
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <ncurses.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <pthread.h>


#define MSG_TYPE_REGISTER 1
#define MSG_TYPE_CHAT 2
#define MSG_TYPE_LEAVE 3
#define MSG_TYPE_USER_LIST 4
#define COLOR_PAIR_SYSTEM 1
#define COLOR_PAIR_ME 2
#define COLOR_PAIR_OTHER 3
#define COLOR_PAIR_BORDER 4
#define COLOR_PAIR_INPUT 5
#define COLOR_PAIR_HEADER 6
#define COLOR_PAIR_USER 7

typedef struct {
    long mtype;
    char sender[32];
    char text[256];
    int client_id;
} Message;

int server_msqid;
int client_msqid;
char u_name[32];
int running = 1;

WINDOW *chat_con, *users_con, *input_con;
int max_y, max_x;
int chat_width;
char* users_list[50];
int users_count = 0;
char input_buf[256] = {0};
int input_pos = 0;

pthread_mutex_t users_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t chat_mutex = PTHREAD_MUTEX_INITIALIZER;

void init_colors() {
    start_color();
    use_default_colors();
    
    
    init_pair(COLOR_PAIR_SYSTEM, COLOR_YELLOW, -1);    
    init_pair(COLOR_PAIR_ME, COLOR_GREEN, -1);         
    init_pair(COLOR_PAIR_OTHER, COLOR_CYAN, -1);       
    init_pair(COLOR_PAIR_BORDER, COLOR_BLUE, -1);      
    init_pair(COLOR_PAIR_INPUT, COLOR_WHITE, -1);      
    init_pair(COLOR_PAIR_HEADER, COLOR_MAGENTA, -1);   
    init_pair(COLOR_PAIR_USER, COLOR_GREEN, -1);       
}

void init_ncurses() {
    initscr();
    init_colors();  
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(1);
    getmaxyx(stdscr, max_y, max_x);
    
    chat_width = max_x * 0.75;    
    chat_con = newwin(max_y - 3, chat_width, 0, 0);
    scrollok(chat_con, TRUE);
    wattron(chat_con, COLOR_PAIR(COLOR_PAIR_BORDER));
    box(chat_con, 0, 0);
    wattroff(chat_con, COLOR_PAIR(COLOR_PAIR_BORDER));
    wattron(chat_con, COLOR_PAIR(COLOR_PAIR_HEADER) | A_BOLD);
    mvwprintw(chat_con, 0, 2, " CHAT ");
    wattroff(chat_con, COLOR_PAIR(COLOR_PAIR_HEADER) | A_BOLD);
    wrefresh(chat_con);

    
    int users_width = max_x - chat_width;
    users_con = newwin(max_y - 3, users_width, 0, chat_width);
    scrollok(users_con, TRUE);
    wattron(users_con, COLOR_PAIR(COLOR_PAIR_BORDER));
    box(users_con, 0, 0);
    wattroff(users_con, COLOR_PAIR(COLOR_PAIR_BORDER));
    wattron(users_con, COLOR_PAIR(COLOR_PAIR_HEADER) | A_BOLD);
    mvwprintw(users_con, 0, 2, " ONLINE ");
    wattroff(users_con, COLOR_PAIR(COLOR_PAIR_HEADER) | A_BOLD);
    wrefresh(users_con);

    
    input_con = newwin(3, max_x, max_y - 3, 0);
    wattron(input_con, COLOR_PAIR(COLOR_PAIR_BORDER));
    box(input_con, 0, 0);
    wattroff(input_con, COLOR_PAIR(COLOR_PAIR_BORDER));
    wattron(input_con, COLOR_PAIR(COLOR_PAIR_HEADER) | A_BOLD);
    mvwprintw(input_con, 0, 2, " INPUT ");
    wattroff(input_con, COLOR_PAIR(COLOR_PAIR_HEADER) | A_BOLD);
    wrefresh(input_con);

    timeout(200);
}

void redraw_input() {



    wmove(input_con, 1, 2);
    wclrtoeol(input_con);
    
    
    wattron(input_con, COLOR_PAIR(COLOR_PAIR_ME) | A_BOLD);
    mvwprintw(input_con, 1, 2, "You: ");
    wattroff(input_con, COLOR_PAIR(COLOR_PAIR_ME) | A_BOLD);

    
    wattron(input_con, COLOR_PAIR(COLOR_PAIR_INPUT));
    mvwprintw(input_con, 1, 7, "%s", input_buf);
    wattroff(input_con, COLOR_PAIR(COLOR_PAIR_INPUT));

    wmove(input_con, 1, 7 + input_pos);
    wrefresh(input_con);
}

void update_users_list(const char* users_str) {
    pthread_mutex_lock(&users_mutex);
    
    for (int i = 0; i < users_count; i++) free(users_list[i]);
    users_count = 0;

    if (strlen(users_str) > 0) {
        char temp[256];
        strncpy(temp, users_str, 256 - 1);
        char *token = strtok(temp, ",");
        while (token != NULL && users_count < 50) {
            users_list[users_count++] = strdup(token);
            token = strtok(NULL, ",");
        }
    }
    
    pthread_mutex_unlock(&users_mutex);

    
    werase(users_con);
    wattron(users_con, COLOR_PAIR(COLOR_PAIR_BORDER));
    box(users_con, 0, 0);
    wattroff(users_con, COLOR_PAIR(COLOR_PAIR_BORDER));
    
    char header[64];
    snprintf(header, 64, " ONLINE (%d) ", users_count);
    wattron(users_con, COLOR_PAIR(COLOR_PAIR_HEADER) | A_BOLD);
    mvwprintw(users_con, 0, 2, "%s", header);
    wattroff(users_con, COLOR_PAIR(COLOR_PAIR_HEADER) | A_BOLD);

    
    pthread_mutex_lock(&users_mutex);
    wattron(users_con, COLOR_PAIR(COLOR_PAIR_USER));
    for (int i = 0; i < users_count; i++) {
        mvwprintw(users_con, i + 2, 2, "• %s", users_list[i]);
    }
    wattroff(users_con, COLOR_PAIR(COLOR_PAIR_USER));
    pthread_mutex_unlock(&users_mutex);
    
    wrefresh(users_con);
}

void add_message(const char* sender, const char* text) {
    pthread_mutex_lock(&chat_mutex);
    
    if (strcmp(sender, u_name) == 0) {
        
        wattron(chat_con, COLOR_PAIR(COLOR_PAIR_ME) | A_BOLD);
        wprintw(chat_con, "\n  [Me]: ");
        wattroff(chat_con, COLOR_PAIR(COLOR_PAIR_ME) | A_BOLD);
        wattron(chat_con, COLOR_PAIR(COLOR_PAIR_ME));
        wprintw(chat_con, "%s", text);
        wattroff(chat_con, COLOR_PAIR(COLOR_PAIR_ME));
    } else if (strcmp(sender, "System") == 0) {
        
        wattron(chat_con, COLOR_PAIR(COLOR_PAIR_SYSTEM) | A_BOLD);
        wprintw(chat_con, "\n*** %s ***", text);
        wattroff(chat_con, COLOR_PAIR(COLOR_PAIR_SYSTEM) | A_BOLD);
    } else {
        
        wattron(chat_con, COLOR_PAIR(COLOR_PAIR_OTHER) | A_BOLD);
        wprintw(chat_con, "\n[%s]: ", sender);
        wattroff(chat_con, COLOR_PAIR(COLOR_PAIR_OTHER) | A_BOLD);
        
        wattron(chat_con, COLOR_PAIR(COLOR_PAIR_OTHER));
        wprintw(chat_con, "%s", text);
        wattroff(chat_con, COLOR_PAIR(COLOR_PAIR_OTHER));
    }
    
    wrefresh(chat_con);
    pthread_mutex_unlock(&chat_mutex);
}

void cleanup() {
    if (chat_con) {
        delwin(chat_con);
        }

    if (users_con) {
        delwin(users_con);
    } 
    
    if (input_con) {
        delwin(input_con);
    }



    endwin();


}

void signal_handler(int sig) {
    if (sig == SIGINT) {
        running = 0;
        Message leave_msg;
        leave_msg.mtype = MSG_TYPE_LEAVE;
        leave_msg.client_id = client_msqid;
        msgsnd(server_msqid, &leave_msg, sizeof(Message) - sizeof(long), IPC_NOWAIT);
        if (client_msqid != -1) msgctl(client_msqid, IPC_RMID, NULL);
        cleanup();
        exit(0);
    }
}

void send_current_message() {
    if (input_pos == 0) return;

    if (strcmp(input_buf, "/quit") == 0) {
        running = 0;
        return;


    }

    Message chat_msg;
    chat_msg.mtype = MSG_TYPE_CHAT;
    strncpy(chat_msg.sender, u_name, 32 - 1);
    strncpy(chat_msg.text, input_buf, 256 - 1);
    chat_msg.client_id = client_msqid;

    if (msgsnd(server_msqid, &chat_msg, sizeof(Message) - sizeof(long), 0) == -1) {
        add_message("System", "ошибка отправки сообщения");
    } else {
        add_message(u_name, input_buf);
    }

    input_pos = 0;
    memset(input_buf, 0, 256);
    redraw_input();
}

void* receive_messages(void* arg) {
    Message msg;
    
    while (running) {
        if (msgrcv(client_msqid, &msg, sizeof(Message) - sizeof(long), 0, 0) == -1) {
            if (errno == EINTR || !running) {
                break;
            }
            continue;
        }
        
        if (msg.mtype == MSG_TYPE_CHAT) {
            add_message(msg.sender, msg.text);
        } 
        else if (msg.mtype == MSG_TYPE_USER_LIST) {
            update_users_list(msg.text);
        }
    }
    
    return NULL;
}

int main() {
    setlocale(LC_ALL, "");

    printf("Введите ваше имя: ");
    fflush(stdout);
    fgets(u_name, 32, stdin);
    u_name[strcspn(u_name, "\n")] = 0;
    if (strlen(u_name) == 0) strcpy(u_name, "Anonymous");

    server_msqid = msgget(12345, 0666);
    if (server_msqid == -1) {
        printf("\n[ОШИБКА] Сервер не запущен! Запустите сначала ./chat_server\n");
        exit(1);
    }

    client_msqid = msgget(IPC_PRIVATE, IPC_CREAT | 0666);
    if (client_msqid == -1) { 
        perror("msgget client"); 
        exit(1); 
    }

    Message reg_msg;
    reg_msg.mtype = MSG_TYPE_REGISTER;
    strncpy(reg_msg.sender, u_name, 32 - 1);
    reg_msg.client_id = client_msqid;
    
    if (msgsnd(server_msqid, &reg_msg, sizeof(Message) - sizeof(long), 0) == -1) {
        perror("msgsnd register");
        exit(1);
    }

    signal(SIGINT, signal_handler);
    init_ncurses();

    add_message("System", "/quit для выхода.");

    
    pthread_t recv_thread;
    if (pthread_create(&recv_thread, NULL, receive_messages, NULL) != 0) {
        add_message("System", "шибка создания потока для приёма сообщений.");
        cleanup();
        exit(1);
    }

    
    while (running) {
        int ch = wgetch(input_con);
        
        if (ch == ERR) {
            usleep(10000);
            continue;
        }

        if (ch == '\n' || ch == KEY_ENTER) {
            send_current_message();
        } 
        else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (input_pos > 0) {
                input_pos--;
                input_buf[input_pos] = '\0';
                redraw_input();
            }
        } 
        else if (ch >= 32 && ch <= 126 && input_pos < 256 - 1) {
            input_buf[input_pos++] = ch;
            input_buf[input_pos] = '\0';
            redraw_input();
        }
        else if (ch == KEY_RESIZE) {

            endwin(); 
            refresh();
            getmaxyx(stdscr, max_y, max_x);
            
            if (chat_con) delwin(chat_con);
            if (users_con) delwin(users_con);
            if (input_con) delwin(input_con);
            
            init_ncurses();
            
            add_message("System", "окно изменено");
            
            Message dummy;
            dummy.mtype = MSG_TYPE_USER_LIST;
            strcpy(dummy.text, "");
            update_users_list("");
        }
    }

    
    running = 0;
    pthread_cancel(recv_thread);
    pthread_join(recv_thread, NULL);
    
    Message leave_msg;
    leave_msg.mtype = MSG_TYPE_LEAVE;
    leave_msg.client_id = client_msqid;
    msgsnd(server_msqid, &leave_msg, sizeof(Message) - sizeof(long), IPC_NOWAIT);
    
    if (client_msqid != -1){
         msgctl(client_msqid, IPC_RMID, NULL);


    }

    pthread_mutex_destroy(&users_mutex);
    pthread_mutex_destroy(&chat_mutex);
    
    cleanup();
    return 0;
}