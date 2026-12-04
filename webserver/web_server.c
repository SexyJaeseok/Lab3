/* 간단한 웹서버: GET(정적 파일, CGI), POST(CGI)
 * 사용법: ./web_server [포트]   (실행한 디렉토리의 www/, cgi-bin/ 을 사용한다) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>

#define BUFSZ 8192

void send_error(int fd, int code, const char *msg)
{
    char buf[512];
    int n;

    n = snprintf(buf, sizeof(buf),
                 "HTTP/1.0 %d %s\r\nContent-Type: text/html; charset=utf-8\r\n"
                 "Connection: close\r\n\r\n<h1>%d %s</h1>\n", code, msg, code, msg);
    write(fd, buf, n);
}

const char *mime_type(const char *path)
{
    const char *ext = strrchr(path, '.');

    if (ext == NULL) return "application/octet-stream";
    if (strcmp(ext, ".html") == 0) return "text/html; charset=utf-8";
    if (strcmp(ext, ".txt") == 0) return "text/plain; charset=utf-8";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".jpg") == 0) return "image/jpeg";
    return "application/octet-stream";
}

void send_file(int fd, const char *path)
{
    char head[256], buf[BUFSZ];
    struct stat st;
    int ffd, n;

    if (stat(path, &st) == -1 || !S_ISREG(st.st_mode)) {
        send_error(fd, 404, "Not Found");
        return;
    }
    ffd = open(path, O_RDONLY);
    n = snprintf(head, sizeof(head),
                 "HTTP/1.0 200 OK\r\nContent-Type: %s\r\nContent-Length: %ld\r\n"
                 "Connection: close\r\n\r\n", mime_type(path), (long)st.st_size);
    write(fd, head, n);
    while ((n = read(ffd, buf, sizeof(buf))) > 0)
        write(fd, buf, n);
    close(ffd);
}

/* CGI 실행: 요청 정보는 환경변수로, POST 본문은 표준입력으로 넘기고
 * CGI의 표준출력을 클라이언트 소켓으로 연결한다. */
void run_cgi(int fd, const char *method, const char *path, const char *query,
             const char *body, int body_len, const char *ctype)
{
    int in[2];
    char len[16];
    pid_t pid;

    if (access(path, X_OK) == -1) {
        send_error(fd, 404, "Not Found");
        return;
    }
    pipe(in);
    write(fd, "HTTP/1.0 200 OK\r\n", 17);   /* 나머지 헤더는 CGI가 출력한다 */

    pid = fork();
    if (pid == 0) {
        snprintf(len, sizeof(len), "%d", body_len);
        setenv("REQUEST_METHOD", method, 1);
        setenv("QUERY_STRING", query, 1);
        setenv("CONTENT_LENGTH", len, 1);
        setenv("CONTENT_TYPE", ctype, 1);
        setenv("SCRIPT_NAME", path, 1);
        dup2(in[0], 0);
        dup2(fd, 1);
        close(in[0]);
        close(in[1]);
        execl(path, path, (char *)NULL);
        perror("execl");
        exit(1);
    }
    close(in[0]);
    if (body_len > 0)
        write(in[1], body, body_len);
    close(in[1]);
    waitpid(pid, NULL, 0);
}

void handle(int fd)
{
    char req[BUFSZ + 1], method[16], url[1024], path[1100], ctype[128] = "";
    char *hend = NULL, *query, *p;
    int total = 0, n, clen = 0, body_len;

    /* 헤더 끝(빈 줄)이 올 때까지 읽는다 */
    while (total < BUFSZ) {
        n = read(fd, req + total, BUFSZ - total);
        if (n <= 0)
            return;
        total += n;
        req[total] = '\0';
        if ((hend = strstr(req, "\r\n\r\n")) != NULL)
            break;
    }
    if (hend == NULL || sscanf(req, "%15s %1023s", method, url) != 2) {
        send_error(fd, 400, "Bad Request");
        return;
    }
    printf("%s %s\n", method, url);

    if ((p = strcasestr(req, "\r\nContent-Length:")) != NULL && p < hend)
        clen = atoi(p + 17);
    if ((p = strcasestr(req, "\r\nContent-Type:")) != NULL && p < hend)
        sscanf(p + 15, " %127[^\r\n]", ctype);

    /* 본문: 헤더 뒤에 이미 읽은 부분 + 모자라면 더 읽는다 */
    hend += 4;
    body_len = total - (hend - req);
    if (clen > BUFSZ - (hend - req))
        clen = BUFSZ - (hend - req);
    while (body_len < clen) {
        n = read(fd, hend + body_len, clen - body_len);
        if (n <= 0)
            break;
        body_len += n;
    }
    hend[body_len] = '\0';

    query = strchr(url, '?');
    if (query != NULL)
        *query++ = '\0';
    else
        query = "";

    if (strstr(url, "..") != NULL) {
        send_error(fd, 403, "Forbidden");
        return;
    }

    if (strncmp(url, "/cgi-bin/", 9) == 0) {
        if (strcmp(method, "GET") != 0 && strcmp(method, "POST") != 0) {
            send_error(fd, 501, "Not Implemented");
            return;
        }
        snprintf(path, sizeof(path), ".%s", url);
        run_cgi(fd, method, path, query, hend, body_len, ctype);
    } else if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/") == 0)
            strcpy(url, "/index.html");
        snprintf(path, sizeof(path), "www%s", url);
        send_file(fd, path);
    } else {
        send_error(fd, 501, "Not Implemented");
    }
}

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 8080;
    struct sockaddr_in addr;
    int sfd, cfd, opt = 1;

    signal(SIGPIPE, SIG_IGN);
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
    printf("웹서버 시작: http://localhost:%d/\n", port);
    fflush(stdout);

    while (1) {
        cfd = accept(sfd, NULL, NULL);
        if (cfd == -1)
            continue;
        handle(cfd);
        close(cfd);
        fflush(stdout);
    }
    return 0;
}
