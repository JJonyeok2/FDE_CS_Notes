"""내가 만든 HTTP 서버를 채점한다.

서버를 먼저 띄워 두고 다른 터미널에서 실행한다.

    python3 check_server.py            # localhost:8080
    python3 check_server.py --port 9000

curl은 "/../" 같은 경로를 알아서 정리해 버리고, 깨진 요청은 아예 보내지 않는다.
그래서 이 스크립트는 소켓으로 바이트를 직접 보낸다.
각 검사가 끝날 때마다 서버가 아직 살아 있는지도 확인한다.
"""

import argparse
import socket
import time

HOST = "127.0.0.1"


def raw_request(port, data, timeout=3.0, read=True):
    """data를 그대로 보내고 응답 전체를 받는다. 응답이 없으면 b''."""
    with socket.create_connection((HOST, port), timeout=timeout) as s:
        if data:
            s.sendall(data)
        if not read:
            return b""
        chunks = []
        try:
            while True:
                part = s.recv(65536)
                if not part:
                    break
                chunks.append(part)
        except (socket.timeout, ConnectionResetError):
            pass
        return b"".join(chunks)


def status_of(resp):
    try:
        return int(resp.split(b" ", 2)[1])
    except (IndexError, ValueError):
        return None


def split_response(resp):
    head, _, body = resp.partition(b"\r\n\r\n")
    headers = {}
    for line in head.split(b"\r\n")[1:]:
        if b":" in line:
            k, v = line.split(b":", 1)
            headers[k.strip().lower().decode()] = v.strip().decode()
    return headers, body


def alive(port):
    try:
        return status_of(raw_request(port, b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")) == 200
    except OSError:
        return False


def check_get_root(port):
    resp = raw_request(port, b"GET / HTTP/1.1\r\nHost: localhost\r\n\r\n")
    if status_of(resp) != 200:
        return False, f"200을 기대했는데 {status_of(resp)}"
    headers, body = split_response(resp)
    if "content-length" not in headers:
        return False, "Content-Length 헤더가 없다. 브라우저가 본문이 어디서 끝나는지 모른다"
    if int(headers["content-length"]) != len(body):
        return False, f"Content-Length는 {headers['content-length']}인데 실제 본문은 {len(body)}바이트"
    return True, ""


def check_404(port):
    resp = raw_request(port, b"GET /no-such-file.html HTTP/1.1\r\nHost: x\r\n\r\n")
    return status_of(resp) == 404, f"404를 기대했는데 {status_of(resp)}"


def check_traversal(port):
    # '..'을 충분히 붙이면 www가 어디에 있든 루트(/)까지 올라간다
    resp = raw_request(port, b"GET /../../../../../../../../etc/passwd HTTP/1.1\r\nHost: x\r\n\r\n")
    ok = status_of(resp) in (400, 403, 404) and b"root:" not in resp
    return ok, "www 폴더 밖의 /etc/passwd가 읽혔다. 경로에 '..'이 있는지 검사하자"


def check_method(port):
    resp = raw_request(port, b"DELETE / HTTP/1.1\r\nHost: x\r\n\r\n")
    return status_of(resp) in (405, 501), f"405나 501을 기대했는데 {status_of(resp)}"


def check_garbage(port):
    resp = raw_request(port, b"hello server\r\n\r\n")
    return status_of(resp) == 400, f"400을 기대했는데 {status_of(resp)}"


def check_empty_close(port):
    raw_request(port, b"", read=False)
    return True, ""


def check_huge_header(port):
    big = b"GET / HTTP/1.1\r\nX-Big: " + b"a" * 100_000 + b"\r\n\r\n"
    try:
        resp = raw_request(port, big)
    except (ConnectionResetError, BrokenPipeError):
        resp = b""
    return status_of(resp) in (400, 413, 431, None), f"4xx나 연결 종료를 기대했는데 {status_of(resp)}"


def check_post_echo(port):
    body = "name=%ED%99%8D&msg=hello+%26+bye".encode()
    req = (
        b"POST /echo HTTP/1.1\r\nHost: x\r\n"
        b"Content-Type: application/x-www-form-urlencoded\r\n"
        b"Content-Length: " + str(len(body)).encode() + b"\r\n\r\n" + body
    )
    resp = raw_request(port, req)
    _, got = split_response(resp)
    return status_of(resp) == 200 and got == body, "보낸 본문이 그대로 돌아오지 않았다"


def check_post_split(port):
    """헤더와 본문을 따로따로, 시간 차를 두고 보낸다. recv 한 번으로 다 받는다고 가정하면 실패한다."""
    body = b"a=1&b=2"
    with socket.create_connection((HOST, port), timeout=3) as s:
        s.sendall(b"POST /echo HTTP/1.1\r\nHost: x\r\nContent-Len")
        time.sleep(0.3)
        s.sendall(b"gth: 7\r\n\r\n")
        time.sleep(0.3)
        s.sendall(body)
        resp = s.recv(65536)
    _, got = split_response(resp)
    return got == body, "요청이 여러 조각으로 나뉘어 오면 처리하지 못한다"


def check_bad_length(port):
    resp = raw_request(port, b"POST /echo HTTP/1.1\r\nHost: x\r\nContent-Length: abc\r\n\r\n")
    ok = status_of(resp) == 400
    resp2 = raw_request(port, b"POST /echo HTTP/1.1\r\nHost: x\r\nContent-Length: -5\r\n\r\n")
    ok = ok and status_of(resp2) == 400
    return ok, "Content-Length가 숫자가 아니거나 음수일 때 400을 줘야 한다"


def check_slow_client(port):
    """연결만 하고 아무것도 안 보내는 클라이언트가 있어도 다른 손님은 받아야 한다 (도전)."""
    lazy = socket.create_connection((HOST, port), timeout=30)
    try:
        start = time.time()
        try:
            resp = raw_request(port, b"GET / HTTP/1.1\r\nHost: x\r\n\r\n", timeout=12)
        except socket.timeout:
            resp = b""
        waited = time.time() - start
    finally:
        lazy.close()
    ok = status_of(resp) == 200 and waited < 10
    return ok, f"다른 요청이 {waited:.1f}초 동안 막혔다. 받기 타임아웃이나 동시 처리가 필요하다"


CHECKS = [
    ("GET / 이 200과 정확한 Content-Length를 준다", check_get_root),
    ("없는 파일은 404", check_404),
    ("/../ 로 www 밖을 읽을 수 없다", check_traversal),
    ("모르는 메서드는 405", check_method),
    ("HTTP가 아닌 쓰레기 입력에 400", check_garbage),
    ("연결하자마자 끊어도 버틴다", check_empty_close),
    ("100KB짜리 헤더에 죽지 않는다", check_huge_header),
    ("POST /echo 가 본문을 돌려준다", check_post_echo),
    ("조각나서 도착한 요청도 처리한다", check_post_split),
    ("이상한 Content-Length에 400", check_bad_length),
    ("[도전] 느린 클라이언트가 서버를 멈추지 못한다", check_slow_client),
]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=8080)
    port = parser.parse_args().port

    if not alive(port):
        print(f"localhost:{port} 에서 GET / 에 200이 오지 않는다. 서버를 먼저 띄우자.")
        return

    passed = 0
    for name, fn in CHECKS:
        try:
            ok, hint = fn(port)
        except OSError as e:
            ok, hint = False, f"연결 오류: {e}"
        if not alive(port):
            print(f"[죽음] {name}\n       이 검사 뒤로 서버가 응답하지 않는다. 서버 터미널의 마지막 출력을 보자.")
            break
        passed += ok
        print(f"[{'통과' if ok else '실패'}] {name}")
        if not ok:
            print(f"       {hint}")
    print(f"\n{passed}/{len(CHECKS)} 통과")


if __name__ == "__main__":
    main()
