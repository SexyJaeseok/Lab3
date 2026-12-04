# lab3

오픈소스프로젝트 실습 3 (20223110 박재석) - 쓰레드, 소켓 및 GUI 프로그래밍

실행 환경: Windows 11 WSL2 (Ubuntu), gcc 15.2, GNU Make 4.4, GTK 3.24 (WSLg), curl

- thread         : 쓰레드 함수 - pthread_create, pthread_join, mutex (실습 순서 2)
- bounded_buffer : 생산자-소비자 제한 버퍼, 생산자와 소비자 여러 개 (3)
- hello_turn     : 부모와 자식 쓰레드가 1초마다 번갈아 hello 출력 (4)
- socket         : TCP 에코 서버와 클라이언트 (5)
- chat           : epoll 채팅 서버와 select 클라이언트 (6)
- webserver      : HTTP 웹서버 - GET, POST, CGI (7)
- gtk            : GTK 3 기본 위젯 (8), 파일 편집기 (9)

## 빌드

```
make            # 쓰레드, 소켓, 웹서버
make gui        # GTK 프로그램 (libgtk-3-dev, pkg-config 필요)
```

## 정리

### 2. 쓰레드 함수 (thread)
쓰레드 4개를 만들어 각자 전역 변수를 100000번씩 증가시키고 pthread_join 으로 기다리면서 반환값을 받는다.
뮤텍스로 보호한 변수는 400000 이 나오고, 뮤텍스 없이 증가시킨 변수는 그보다 작게 나온다.
counter++ 가 읽기, 더하기, 쓰기로 나뉘어 있어서 두 쓰레드가 같은 값을 읽으면 증가 한 번이 사라진다.

### 3. 제한 버퍼 (bounded_buffer)
크기 5 인 원형 큐를 뮤텍스 1개와 조건변수 2개(not_full, not_empty)로 보호한다.
`./bounded_buffer 생산자수 소비자수 생산자당개수` 로 실행한다. 생산이 끝나면 main 이 소비자 수만큼 -1 을 넣어서
소비자를 끝낸다. 대기 조건은 while 로 다시 검사한다. 깨어나는 사이에 다른 쓰레드가 버퍼를 바꿀 수 있기 때문이다.

### 4. hello parent / child (hello_turn)
이진 플래그 turn 이 출력할 차례를 나타낸다. 두 쓰레드가 같은 함수 say 를 부르고, 자기 차례가 될 때까지
조건변수에서 기다렸다가 출력하고 1초 뒤에 turn 을 넘긴다. `time ./hello_turn 3` 으로 6줄에 약 6초 걸리는 것을 확인했다.

### 5. 소켓 함수 (socket)
서버는 socket, bind, listen, accept 순서로 접속을 받아 받은 문자열을 그대로 돌려준다.
클라이언트는 connect 후 키보드 입력을 보내고 돌아온 문자열을 출력한다. Ctrl+D 로 끝내면 서버도 종료한다.

### 6. 다중 클라이언트 채팅 (chat)
서버는 대기 소켓과 클라이언트 소켓을 모두 epoll 에 등록하고, 받은 줄을 나머지 클라이언트에게 [이름] 을 붙여 보낸다.
클라이언트는 select 로 표준입력과 소켓을 같이 기다린다. 처음 보내는 줄이 이름이다.
read 한 번을 메시지 하나로 처리하기 때문에 메시지가 나뉘어 오는 경우는 처리하지 못한다.

### 7. 웹서버 (webserver)
HTTP/1.0 요청을 읽어서 /cgi-bin/ 이면 CGI 를 실행하고, 그 밖의 GET 은 www 의 파일을 보낸다.
POST 는 Content-Length 만큼 본문을 더 읽는다. CGI 에는 REQUEST_METHOD, QUERY_STRING, CONTENT_LENGTH 를 환경변수로 넘기고
POST 본문은 파이프로 표준입력에, 표준출력은 dup2 로 소켓에 연결한다. form.c 가 cgi-bin/form.cgi 로 빌드된다.
없는 파일은 404, 경로에 .. 이 있으면 403, GET/POST 가 아니면 501 로 응답한다.

```
cd webserver && ./web_server 8080
curl -i "http://localhost:8080/cgi-bin/form.cgi?name=jaeseok"
curl -i -d "name=jaeseok&memo=hello" http://localhost:8080/cgi-bin/form.cgi
```

### 8. GUI 함수 (gtk/gtk_basic)
GtkBox 에 입력칸, 버튼, 레이블을 넣고 버튼의 clicked 와 입력칸의 activate 에 같은 콜백을 연결했다.
WSL 에서 한글이 네모로 나와서 fonts-nanum 을 설치했다.

### 9. 파일 편집기 (gtk/gtk_editor)
GtkTextView 와 새로 만들기, 열기, 저장, 다른 이름으로 저장 버튼. 파일 선택은 GtkFileChooserDialog,
읽기와 쓰기는 g_file_get_contents, g_file_set_contents 를 사용했다. 수정하면 제목 앞에 * 가 붙고,
저장하지 않고 새 파일을 열거나 닫으면 확인 창을 띄운다. Ctrl+O, Ctrl+S 단축키를 연결했다.
