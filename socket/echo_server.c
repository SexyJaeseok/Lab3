/* TCP 에코 서버: socket, bind, listen, accept, read, write
 * 사용법: ./echo_server [포트] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 9000;
    int sfd, cfd, opt = 1;
    struct sockaddr_in addr, caddr;
    socklen_t clen;
    char buf[256];
    ssize_t n;

    sfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd == -1) {
        perror("socket");
        exit(1);
    }
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (bind(sfd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        exit(1);
    }
    listen(sfd, 5);
    printf("에코 서버 시작 (포트 %d)\n", port);

    clen = sizeof(caddr);
    cfd = accept(sfd, (struct sockaddr *)&caddr, &clen);
    printf("접속: %s:%d\n", inet_ntoa(caddr.sin_addr), ntohs(caddr.sin_port));

    while ((n = read(cfd, buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';
        printf("받음: %s", buf);
        write(cfd, buf, n);               /* 받은 그대로 돌려준다 */
    }
    printf("클라이언트 종료\n");
    close(cfd);
    close(sfd);
    return 0;
}
