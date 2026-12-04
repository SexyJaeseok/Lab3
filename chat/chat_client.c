/* 채팅 클라이언트: select로 키보드 입력과 서버 메시지를 함께 기다린다.
 * 사용법: ./chat_client 이름 [서버 IP] [포트] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

int main(int argc, char *argv[])
{
    const char *ip = argc > 2 ? argv[2] : "127.0.0.1";
    int port = argc > 3 ? atoi(argv[3]) : 9100;
    struct sockaddr_in addr;
    char buf[512];
    fd_set rset;
    ssize_t n;
    int fd;

    if (argc < 2) {
        fprintf(stderr, "사용법: %s 이름 [서버 IP] [포트]\n", argv[0]);
        return 1;
    }
    fd = socket(AF_INET, SOCK_STREAM, 0);
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &addr.sin_addr);
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        return 1;
    }
    snprintf(buf, sizeof(buf), "%s\n", argv[1]);    /* 처음에 이름을 보낸다 */
    write(fd, buf, strlen(buf));
    printf("%s 이름으로 접속했습니다. 종료는 Ctrl+D\n", argv[1]);

    while (1) {
        FD_ZERO(&rset);
        FD_SET(0, &rset);
        FD_SET(fd, &rset);
        if (select(fd + 1, &rset, NULL, NULL, NULL) == -1) {
            perror("select");
            break;
        }
        if (FD_ISSET(0, &rset)) {                   /* 키보드 입력 */
            if (fgets(buf, sizeof(buf), stdin) == NULL)
                break;
            write(fd, buf, strlen(buf));
        }
        if (FD_ISSET(fd, &rset)) {                  /* 서버에서 온 메시지 */
            n = read(fd, buf, sizeof(buf) - 1);
            if (n <= 0) {
                printf("서버와 연결이 끊어졌습니다\n");
                break;
            }
            buf[n] = '\0';
            printf("%s", buf);
            fflush(stdout);
        }
    }
    close(fd);
    return 0;
}
