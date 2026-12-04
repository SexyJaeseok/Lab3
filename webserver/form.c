/* CGI 프로그램: GET은 QUERY_STRING, POST는 표준입력에서 name=value&... 형식을 읽어
 * 디코딩한 뒤 HTML 표로 출력한다. (cgi-bin/form.cgi 로 빌드) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* %XX와 +를 원래 글자로 바꾼다 */
void url_decode(char *s)
{
    char *o = s;
    int v;

    for (; *s; s++, o++) {
        if (*s == '+') {
            *o = ' ';
        } else if (*s == '%' && isxdigit((unsigned char)s[1]) && isxdigit((unsigned char)s[2])) {
            sscanf(s + 1, "%2x", &v);
            *o = (char)v;
            s += 2;
        } else {
            *o = *s;
        }
    }
    *o = '\0';
}

/* HTML 특수문자를 바꿔서 출력한다 */
void put_html(const char *s)
{
    for (; *s; s++) {
        if (*s == '<') fputs("&lt;", stdout);
        else if (*s == '>') fputs("&gt;", stdout);
        else if (*s == '&') fputs("&amp;", stdout);
        else putchar(*s);
    }
}

int main(void)
{
    const char *method = getenv("REQUEST_METHOD");
    char data[4096] = "";
    char *pair, *eq, *save;
    int len, n;

    if (method == NULL)
        method = "GET";
    if (strcmp(method, "POST") == 0) {
        len = atoi(getenv("CONTENT_LENGTH") ? getenv("CONTENT_LENGTH") : "0");
        if (len > (int)sizeof(data) - 1)
            len = sizeof(data) - 1;
        n = fread(data, 1, len, stdin);
        data[n] = '\0';
    } else if (getenv("QUERY_STRING") != NULL) {
        snprintf(data, sizeof(data), "%s", getenv("QUERY_STRING"));
    }

    printf("Content-Type: text/html; charset=utf-8\r\n\r\n");
    printf("<html><head><title>CGI 결과</title></head><body>\n");
    printf("<h2>%s 요청</h2>\n<p>받은 데이터: ", method);
    put_html(data);
    printf("</p>\n<table border=\"1\">\n<tr><th>이름</th><th>값</th></tr>\n");

    for (pair = strtok_r(data, "&", &save); pair; pair = strtok_r(NULL, "&", &save)) {
        eq = strchr(pair, '=');
        if (eq == NULL)
            continue;
        *eq = '\0';
        url_decode(pair);
        url_decode(eq + 1);
        printf("<tr><td>");
        put_html(pair);
        printf("</td><td>");
        put_html(eq + 1);
        printf("</td></tr>\n");
    }
    printf("</table>\n<p><a href=\"/\">처음으로</a></p>\n</body></html>\n");
    return 0;
}
