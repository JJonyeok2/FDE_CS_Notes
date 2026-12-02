/*
 * 소켓으로 직접 만든 아주 작은 HTTP 서버 (참고 구현)
 *
 * 먼저 docs/20-c-http-server.md 의 단계를 따라 직접 만들어 보고,
 * 막혔을 때만 이 파일을 연다.
 *
 *   gcc -Wall -O2 -o server server.c
 *   ./server            # 8080 포트, ./www 폴더를 서빙
 *   ./server 9000       # 포트 바꾸기
 *
 * 하는 일
 *   GET  /경로    www 폴더 안의 파일을 돌려준다 (없으면 404)
 *   POST /echo   받은 본문을 그대로 돌려준다 (폼 버튼이 무엇을 보내는지 보기용)
 *
 * 일부러 하지 않은 것
 *   동시 처리(한 번에 한 연결만 처리), keep-alive, chunked 전송, HTTPS
 */
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#define HEADER_MAX 8192        /* 요청 줄 + 헤더를 합쳐 이보다 크면 거절 */
#define BODY_MAX (64 * 1024)   /* POST 본문 최대 크기 */
#define RECV_TIMEOUT_SEC 5     /* 아무것도 안 보내는 클라이언트를 기다리는 한계 */
#define WWW_ROOT "www"

/* send()는 한 번에 다 보낸다는 보장이 없다. 다 보낼 때까지 반복한다. */
static int send_all(int fd, const char *buf, size_t len) {
    while (len > 0) {
        ssize_t n = send(fd, buf, len, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1; /* 클라이언트가 먼저 끊었다 (EPIPE, ECONNRESET) */
        }
        buf += n;
        len -= (size_t)n;
    }
    return 0;
}

static void send_response(int fd, int status, const char *reason,
                          const char *content_type, const char *body,
                          size_t body_len) {
    char header[512];
    int n = snprintf(header, sizeof(header),
                     "HTTP/1.1 %d %s\r\n"
                     "Content-Type: %s\r\n"
                     "Content-Length: %zu\r\n"
                     "Connection: close\r\n"
                     "\r\n",
                     status, reason, content_type, body_len);
    if (send_all(fd, header, (size_t)n) < 0) return;
    if (body_len > 0) send_all(fd, body, body_len);
}

static void send_error(int fd, int status, const char *reason) {
    char body[128];
    int n = snprintf(body, sizeof(body), "%d %s\n", status, reason);
    send_response(fd, status, reason, "text/plain; charset=utf-8", body, (size_t)n);
}

static const char *content_type_of(const char *path) {
    const char *dot = strrchr(path, '.');
    if (!dot) return "application/octet-stream";
    if (strcmp(dot, ".html") == 0) return "text/html; charset=utf-8";
    if (strcmp(dot, ".css") == 0) return "text/css; charset=utf-8";
    if (strcmp(dot, ".js") == 0) return "text/javascript; charset=utf-8";
    if (strcmp(dot, ".png") == 0) return "image/png";
    if (strcmp(dot, ".jpg") == 0 || strcmp(dot, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(dot, ".txt") == 0) return "text/plain; charset=utf-8";
    return "application/octet-stream";
}

/* 헤더 덩어리에서 이름이 name인 헤더 값을 찾는다. 이름은 대소문자를 구분하지 않는다. */
static const char *find_header(const char *headers, const char *name) {
    size_t name_len = strlen(name);
    const char *line = headers;
    while (line && *line) {
        if (strncasecmp(line, name, name_len) == 0 && line[name_len] == ':') {
            const char *v = line + name_len + 1;
            while (*v == ' ' || *v == '\t') v++;
            return v;
        }
        line = strstr(line, "\r\n");
        if (line) line += 2;
    }
    return NULL;
}

static void serve_file(int fd, const char *path, int head_only) {
    /* "/../server.c" 같은 요청으로 www 밖의 파일을 읽지 못하게 막는다 */
    if (path[0] != '/' || strstr(path, "..") != NULL) {
        send_error(fd, 403, "Forbidden");
        return;
    }
    char file_path[1100];
    snprintf(file_path, sizeof(file_path), "%s%s", WWW_ROOT,
             strcmp(path, "/") == 0 ? "/index.html" : path);

    int file = open(file_path, O_RDONLY);
    struct stat st;
    if (file < 0 || fstat(file, &st) < 0 || !S_ISREG(st.st_mode)) {
        if (file >= 0) close(file);
        send_error(fd, 404, "Not Found");
        return;
    }

    char header[512];
    int n = snprintf(header, sizeof(header),
                     "HTTP/1.1 200 OK\r\n"
                     "Content-Type: %s\r\n"
                     "Content-Length: %lld\r\n"
                     "Connection: close\r\n"
                     "\r\n",
                     content_type_of(file_path), (long long)st.st_size);
    if (send_all(fd, header, (size_t)n) == 0 && !head_only) {
        char chunk[16384];
        ssize_t r;
        while ((r = read(file, chunk, sizeof(chunk))) > 0) {
            if (send_all(fd, chunk, (size_t)r) < 0) break;
        }
    }
    close(file);
}

static void handle_client(int fd) {
    char buf[HEADER_MAX + 1];
    size_t used = 0;
    char *header_end = NULL;

    /* 1. 빈 줄(\r\n\r\n)이 나올 때까지 받는다. recv 한 번에 요청이 다 온다는 보장은 없다. */
    while (!header_end) {
        if (used == HEADER_MAX) {
            send_error(fd, 431, "Request Header Fields Too Large");
            return;
        }
        ssize_t n = recv(fd, buf + used, HEADER_MAX - used, 0);
        if (n == 0) return; /* 아무것도 안 보내고 끊었다 */
        if (n < 0) {
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) send_error(fd, 408, "Request Timeout");
            return;
        }
        used += (size_t)n;
        buf[used] = '\0';
        header_end = strstr(buf, "\r\n\r\n");
    }

    /* 2. 요청 줄: "GET /index.html HTTP/1.1" */
    char method[16], path[1024], version[16];
    if (sscanf(buf, "%15s %1023s %15s", method, path, version) != 3 ||
        strncmp(version, "HTTP/", 5) != 0) {
        send_error(fd, 400, "Bad Request");
        return;
    }
    char *query = strchr(path, '?');
    if (query) *query = '\0'; /* 쿼리 문자열은 이번 실습에서 쓰지 않는다 */

    printf("%s %s\n", method, path);
    fflush(stdout);

    if (strcmp(method, "GET") == 0 || strcmp(method, "HEAD") == 0) {
        serve_file(fd, path, strcmp(method, "HEAD") == 0);
        return;
    }

    if (strcmp(method, "POST") == 0 && strcmp(path, "/echo") == 0) {
        /* 3. 본문 길이는 Content-Length가 알려 준다. 믿기 전에 검사한다. */
        *header_end = '\0';
        const char *cl = find_header(strchr(buf, '\n') + 1, "Content-Length");
        if (!cl) {
            send_error(fd, 411, "Length Required");
            return;
        }
        char *end;
        errno = 0;
        long len = strtol(cl, &end, 10);
        if (errno != 0 || end == cl || (*end != '\r' && *end != '\0') || len < 0) {
            send_error(fd, 400, "Bad Request");
            return;
        }
        if (len > BODY_MAX) {
            send_error(fd, 413, "Content Too Large");
            return;
        }

        char *body = malloc((size_t)len + 1);
        if (!body) {
            send_error(fd, 500, "Internal Server Error");
            return;
        }
        /* 헤더와 함께 이미 받아 둔 본문 앞부분을 먼저 옮긴다 */
        char *body_start = header_end + 4;
        size_t have = used - (size_t)(body_start - buf);
        if (have > (size_t)len) have = (size_t)len;
        memcpy(body, body_start, have);
        while (have < (size_t)len) {
            ssize_t n = recv(fd, body + have, (size_t)len - have, 0);
            if (n <= 0) {
                if (n < 0 && errno == EINTR) continue;
                free(body);
                return;
            }
            have += (size_t)n;
        }
        body[len] = '\0';
        printf("  body: %s\n", body);
        fflush(stdout);
        send_response(fd, 200, "OK", "text/plain; charset=utf-8", body, (size_t)len);
        free(body);
        return;
    }

    if (strcmp(method, "POST") == 0) {
        send_error(fd, 404, "Not Found");
        return;
    }
    send_error(fd, 405, "Method Not Allowed");
}

int main(int argc, char **argv) {
    int port = argc > 1 ? atoi(argv[1]) : 8080;

    /* 클라이언트가 이미 끊은 연결에 send()를 계속하면 SIGPIPE 신호가 온다.
       이 신호의 기본 동작은 프로세스 종료다. send_all은 첫 오류에서 멈추지만,
       나중에 오류를 확인하지 않고 보내는 코드가 하나라도 생기면 서버가 통째로 죽으므로 무시해 둔다. */
    signal(SIGPIPE, SIG_IGN);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }

    /* 서버를 껐다 바로 켜면 "Address already in use"가 나는 것을 막는다 */
    int yes = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY); /* 0.0.0.0: 모든 네트워크 카드에서 받는다 */
    addr.sin_port = htons((uint16_t)port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
    if (listen(server_fd, 128) < 0) { perror("listen"); return 1; }
    printf("http://localhost:%d 에서 기다리는 중\n", port);
    fflush(stdout);

    for (;;) {
        struct sockaddr_in client;
        socklen_t client_len = sizeof(client);
        int fd = accept(server_fd, (struct sockaddr *)&client, &client_len);
        if (fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            continue;
        }
        /* 아무것도 안 보내고 연결만 붙잡고 있는 클라이언트가 서버 전체를 멈추지 못하게 한다 */
        struct timeval tv = {RECV_TIMEOUT_SEC, 0};
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

        handle_client(fd);
        close(fd);
    }
}
