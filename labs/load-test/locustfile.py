"""21번 게시판에 부하를 준다.

    pip install locust
    cd labs/php-board && php -S 127.0.0.1:8000          # 다른 터미널
    locust -f locustfile.py --host http://127.0.0.1:8000  # 웹 화면: http://localhost:8089

화면 없이 정해진 시간만 돌리고 결과를 CSV로 남기려면

    locust -f locustfile.py --host http://127.0.0.1:8000 \
        --headless -u 20 -r 5 -t 30s --csv result

-u 는 동시 사용자 수, -r 은 초당 늘리는 사용자 수, -t 는 시간이다.
"""

import random

from locust import FastHttpUser, between, task


class BoardUser(FastHttpUser):
    # 사람은 페이지를 보고 잠깐 읽은 뒤 다음 행동을 한다.
    # 0으로 두면 쉬지 않고 요청을 퍼붓는 기계가 된다. 어느 쪽을 재는지 알고 고른다.
    wait_time = between(0.5, 1.5)

    @task(8)
    def list_posts(self):
        self.client.get("/index.php", name="목록")

    @task(3)
    def view_post(self):
        post_id = random.randint(1, 50)
        # 없는 글이면 404가 정상이므로 실패로 세지 않는다
        with self.client.get(f"/view.php?id={post_id}", name="글 보기", catch_response=True) as res:
            if res.status_code in (200, 404):
                res.success()

    @task(1)
    def write_post(self):
        n = random.randint(1, 1_000_000)
        self.client.post(
            "/api.php",
            json={"author": "부하", "title": f"부하 테스트 {n}", "body": "내용"},
            name="글쓰기(API)",
        )


class Reader(FastHttpUser):
    """목록만 보는 보통 사용자. SlowCaller와 같이 돌려서 목록 응답 시간이 어떻게 바뀌는지 본다.

    locust -f locustfile.py Reader SlowCaller --host ... -u 22
    """

    wait_time = between(0.05, 0.15)

    @task
    def list_posts(self):
        self.client.get("/index.php", name="목록")


class SlowCaller(FastHttpUser):
    """느린 외부 API를 부르는 페이지(slow.php)를 계속 연다. 항상 2명만 둔다."""

    fixed_count = 2
    wait_time = between(0.5, 1.0)

    @task
    def slow(self):
        self.client.get("/slow.php?ms=500", name="느린 페이지")


class Writer(FastHttpUser):
    """쉬지 않고 글을 쓴다. 워커 수를 늘려도 SQLite 쓰기가 한 번에 하나뿐이라는 것을 본다."""

    wait_time = between(0, 0)

    @task
    def write(self):
        self.client.post(
            "/api.php",
            json={"author": "w", "title": f"t{random.random()}", "body": "b"},
            name="글쓰기(API)",
        )


class Hammer(FastHttpUser):
    """쉬지 않고 첫 화면(/)만 두드린다. 서버의 최대 처리량을 볼 때 쓴다.

    게시판(php -S)에서는 index.php, 20번 C 서버에서는 www/index.html이 응답한다.
    locust -f locustfile.py Hammer --host ... 처럼 클래스 이름을 지정해서 쓴다.
    """

    wait_time = between(0, 0)

    @task
    def root(self):
        self.client.get("/", name="첫 화면")
