/*
 * 일부러 약하게 만든 HTTP 서버 (24번 문서 실습용)
 *
 * 처음 소켓 서버를 만들 때 흔히 나오는 모양 그대로다. 정상 요청에는 멀쩡히 동작한다.
 * 이 서버를 죽이거나 이상하게 동작하게 만드는 요청을 찾고, 하나씩 고친다.
 * 절대 인터넷에 열지 않는다. 내 PC 안에서만 돌린다.
 *
 *   cd labs/c-http-server                     # www 폴더를 같이 쓴다
 *   gcc -O2 -o weak ../bad-input/weak_server.c
 *   ./weak                                    # 8081 포트
 *   echo $?                                   # 죽은 뒤 종료 코드 확인
 */
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv) {
    int port = argc > 1 ? atoi(argv[1]) : 8081;
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    bind(server_fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(server_fd, 16);
    printf("listening %d\n", port);
    fflush(stdout);

    for (;;) {
        int fd = accept(server_fd, NULL, NULL);
        char buf[2048];
        int n = recv(fd, buf, sizeof(buf) - 1, 0);
        buf[n] = '\0';

        char method[16], path[256];
        sscanf(buf, "%s %s", method, path);
        printf("%s %s\n", method, path);
        fflush(stdout);

        if (strcmp(method, "POST") == 0) {
            char *cl = strstr(buf, "Content-Length: ") + 16;
            int len = atoi(cl);
            char *body = malloc(len + 1);
            char *start = strstr(buf, "\r\n\r\n") + 4;
            memcpy(body, start, len);
            body[len] = '\0';
            char head[256];
            int h = sprintf(head, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n", len);
            send(fd, head, h, 0);
            send(fd, body, len, 0);
            free(body);
        } else {
            char file[300] = "www";
            strcat(file, strcmp(path, "/") == 0 ? "/index.html" : path);
            FILE *f = fopen(file, "rb");
            if (!f) {
                char *nf = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n";
                send(fd, nf, strlen(nf), 0);
            } else {
                fseek(f, 0, SEEK_END);
                long size = ftell(f);
                fseek(f, 0, SEEK_SET);
                char head[256];
                int h = sprintf(head, "HTTP/1.1 200 OK\r\nContent-Length: %ld\r\n\r\n", size);
                send(fd, head, h, 0);
                char chunk[4096];
                size_t r;
                while ((r = fread(chunk, 1, sizeof(chunk), f)) > 0) {
                    send(fd, chunk, r, 0);
                }
                fclose(f);
            }
        }
        close(fd);
    }
}
