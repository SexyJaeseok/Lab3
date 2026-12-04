/* epoll을 이용한 다중 클라이언트 채팅 서버
 * 클라이언트가 처음 보낸 줄을 이름으로 쓰고, 그 뒤의 줄은 다른 모든 클라이언트에게 보낸다.
 * 사용법: ./chat_server [포트] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/epoll.h>

#define MAX_CLIENT 32
#define MAX_EVENTS 16

struct client {
    int fd;                 /* -1이면 빈 자리 */
    char name[32];          /* 비어 있으면 아직 이름을 받지 않은 상태 */
};

struct client cl[MAX_CLIENT];

void broadcast(int from, const char *msg)
{
    int i;

    for (i = 0; i < MAX_CLIENT; i++)
        if (cl[i].fd != -1 && cl[i].fd != from && cl[i].name[0] != '\0')
            write(cl[i].fd, msg, strlen(msg));
}

int find_client(int fd)
{
    int i;

    for (i = 0; i < MAX_CLIENT; i++)
        if (cl[i].fd == fd)
            return i;
    return -1;
}

void remove_client(int ep, int idx)
{
    char msg[128];

    epoll_ctl(ep, EPOLL_CTL_DEL, cl[idx].fd, NULL);
    close(cl[idx].fd);
    if (cl[idx].name[0] != '\0') {
        snprintf(msg, sizeof(msg), "[알림] %s 님이 나갔습니다\n", cl[idx].name);
        printf("%s", msg);
        broadcast(-1, msg);
    }
    cl[idx].fd = -1;
    cl[idx].name[0] = '\0';
}

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 9100;
    struct sockaddr_in addr;
    struct epoll_event ev, events[MAX_EVENTS];
    int sfd, ep, n, i, idx, opt = 1;
    char buf[512], msg[600];
    ssize_t len;

    setvbuf(stdout, NULL, _IOLBF, 0);       /* 파일로 돌려도 줄마다 출력 */
    for (i = 0; i < MAX_CLIENT; i++)
        cl[i].fd = -1;

    sfd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (bind(sfd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        exit(1);
    }
    listen(sfd, 10);

    ep = epoll_create1(0);
    ev.events = EPOLLIN;
    ev.data.fd = sfd;
    epoll_ctl(ep, EPOLL_CTL_ADD, sfd, &ev);
    printf("채팅 서버 시작 (포트 %d)\n", port);

    while (1) {
        n = epoll_wait(ep, events, MAX_EVENTS, -1);
        for (i = 0; i < n; i++) {
            int fd = events[i].data.fd;

            if (fd == sfd) {                         /* 새 접속 */
                int cfd = accept(sfd, NULL, NULL);
                idx = find_client(-1);
                if (idx == -1) {
                    write(cfd, "인원이 가득 찼습니다\n", strlen("인원이 가득 찼습니다\n"));
                    close(cfd);
                    continue;
                }
                cl[idx].fd = cfd;
                printf("새 연결 (fd %d)\n", cfd);
                ev.events = EPOLLIN;
                ev.data.fd = cfd;
                epoll_ctl(ep, EPOLL_CTL_ADD, cfd, &ev);
                continue;
            }

            idx = find_client(fd);
            len = read(fd, buf, sizeof(buf) - 1);
            if (len <= 0) {                          /* 연결 끊김 */
                remove_client(ep, idx);
                continue;
            }
            buf[len] = '\0';
            buf[strcspn(buf, "\r\n")] = '\0';

            if (cl[idx].name[0] == '\0') {           /* 첫 줄은 이름 */
                snprintf(cl[idx].name, sizeof(cl[idx].name), "%.31s", buf);
                snprintf(msg, sizeof(msg), "[알림] %s 님이 들어왔습니다\n", cl[idx].name);
            } else {
                snprintf(msg, sizeof(msg), "[%s] %s\n", cl[idx].name, buf);
            }
            printf("%s", msg);
            broadcast(fd, msg);
        }
    }
    return 0;
}
