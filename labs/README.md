# 실습 파일

[20번부터 24번 문서](https://jjonyeok2.github.io/FDE_CS_Notes/20-c-http-server)의 실습에서 쓰는 코드다. 먼저 문서를 보고 혼자 만들어 본 뒤, 막혔을 때 참고한다. 모두 내 PC 안에서만 돌린다.

| 폴더 | 문서 | 들어 있는 것 |
| --- | --- | --- |
| `c-http-server` | 20. 소켓으로 HTTP 서버 만들기 | 참고 구현 `server.c`, 채점 스크립트 `check_server.py`, 정적 파일 `www/` |
| `php-board` | 21. PHP 게시판, 22. 포트포워딩 | PHP와 SQLite로 만든 게시판, JSON API, 느린 페이지 |
| `load-test` | 23. 부하 테스트 | Locust 시나리오 |
| `bad-input` | 24. 서버를 죽이는 입력 | 일부러 약하게 만든 C 서버, 깨진 JSON에 죽는 Node 서버, ReDoS 측정 |

Windows라면 WSL(Ubuntu)에서 실행한다.

```bash
# 20번
cd c-http-server && gcc -Wall -O2 -o server server.c && ./server
python3 check_server.py                 # 다른 터미널

# 21번
sudo apt install php-cli php-sqlite3 php-mbstring
cd php-board && php -S 0.0.0.0:8000

# 23번
pip install locust
cd load-test && locust -f locustfile.py --host http://127.0.0.1:8000
```
