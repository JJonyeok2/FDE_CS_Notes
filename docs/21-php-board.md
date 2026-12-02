# 21. PHP 게시판과 버튼 한 번의 여정

> 한 줄 요약: "글쓰기 버튼을 누르면 무슨 일이 일어나나요?"는 웹 개발 과제와 면접에 단골로 나온다. 게시판을 직접 만들고, 버튼 한 번이 브라우저, 네트워크, 웹 서버, PHP, DB를 거쳐 다시 화면이 되기까지를 단계마다 눈으로 확인한다.

참고 구현은 [`labs/php-board`](https://github.com/JJonyeok2/FDE_CS_Notes/tree/main/labs/php-board)에 있다. 파일 다섯 개, 프레임워크 없이 PHP와 SQLite만 쓴다.

## 개념 요약

### 왜 PHP로 해 보나

- PHP는 **요청 하나에 스크립트를 한 번 실행하고 끝나면 전부 버린다**. 라우터, 미들웨어, ORM 없이도 요청이 들어와서 응답이 나가는 구조가 파일 하나에 그대로 드러난다.
- 새 서비스에는 덜 쓰지만 WordPress, 국내 커뮤니티와 쇼핑몰에서 많이 쓰는 그누보드처럼 PHP로 된 시스템이 여전히 많다. 고객사 레거시를 만지게 되는 FDE에게는 읽을 줄 아는 것만으로도 쓸모가 있다.

### 웹 서버와 PHP의 관계

PHP 파일은 혼자서 HTTP를 받지 못한다. 누군가 HTTP를 받아서 PHP에게 넘겨줘야 한다.

| 구성 | 누가 HTTP를 받나 | 누가 PHP를 실행하나 | 언제 쓰나 |
| --- | --- | --- | --- |
| `php -S` | PHP 내장 서버 | 같은 프로세스 | 개발용. 운영에 쓰지 않는다 |
| Apache + mod_php | Apache | Apache 프로세스 안의 PHP | 오래된 호스팅, 레거시 |
| Nginx + PHP-FPM | Nginx | 별도의 FPM 워커 풀 (FastCGI로 연결) | 요즘 운영 환경의 기본 |

Nginx + PHP-FPM 구성에서 FPM이 죽어 있으면 Nginx는 **502**, PHP가 너무 오래 걸리면 **504**를 낸다. [1번 문서](./01-network-http#http-기본)의 502와 504 구분이 여기서 그대로 나온다.

### 폼 submit과 fetch

같은 "등록" 버튼이라도 보내는 방식에 따라 요청의 모양이 다르다.

| | 폼 submit | fetch (JavaScript) |
| --- | --- | --- |
| 본문 형식 | `application/x-www-form-urlencoded` | 보통 `application/json` |
| PHP에서 읽기 | `$_POST['title']` | `json_decode(file_get_contents('php://input'))` |
| 서버 응답 | HTML이나 303 리다이렉트 | JSON |
| 화면 | 페이지 전체가 새로 열린다 | JS가 필요한 부분만 바꾼다 |
| 새로고침 | PRG를 안 하면 같은 글이 또 저장된다 | 해당 없음 |

`$_POST` 는 폼 형식 본문만 풀어 준다. JSON을 보내면 `$_POST` 는 빈 배열이다. Django의 `request.POST` 도 같고, Express는 `express.json()` 을 붙여야 `req.body` 가 채워진다.

### PRG (Post, Redirect, Get)

POST 처리가 끝나면 HTML을 바로 보여 주지 않고 `303 See Other` 와 `Location: /index.php` 만 응답한다. 브라우저는 그 주소로 GET을 새로 보낸다. 사용자가 새로고침을 눌러도 마지막 요청은 GET이라 글이 두 번 저장되지 않는다.

### 게시판의 기본 방어 세 가지

| 위협 | 무엇이 일어나나 | 막는 법 |
| --- | --- | --- |
| SQL 인젝션 | 입력값이 SQL 문법으로 해석된다 | 입력을 문자열에 이어 붙이지 않고 `prepare` 와 `?` 자리에 값을 따로 넘긴다 |
| XSS | 입력값이 HTML이나 스크립트로 해석된다 | 화면에 넣을 때마다 `htmlspecialchars` 로 바꾼다 |
| CSRF | 다른 사이트가 내 브라우저를 시켜 글쓰기 요청을 보낸다 | 폼마다 세션에 묶인 토큰을 넣고 서버에서 확인한다, SameSite 쿠키 |

자세한 내용은 [보안과 권한](./07-security)에서 다룬다.

## 실습: 게시판 만들기

### 준비

```bash
sudo apt install php-cli php-sqlite3 php-mbstring   # WSL Ubuntu 기준
cd labs/php-board
php -S 0.0.0.0:8000                                  # http://localhost:8000
```

`php -S` 는 실행한 폴더를 웹 루트로 삼는다. 터미널에 요청 한 건마다 `[303]: POST /write.php` 같은 줄이 찍힌다. 이 로그를 계속 띄워 두고 실습한다.

### 단계 1: 목록과 글쓰기

**요구 사항**

- 글은 번호, 글쓴이, 제목, 내용, 작성 시각을 가진다
- `index.php`: 최근 글 20개를 번호 역순으로 보여 준다. 전체 글 수도 보여 준다
- `write.php`: GET이면 빈 폼, POST면 검사 후 저장하고 목록으로 보낸다
- 빈 칸이나 너무 긴 입력은 저장하지 않고, 입력한 내용을 유지한 채 폼을 다시 보여 준다 (상태 코드 400)

::: details 힌트: 테이블과 연결
```php
$pdo = new PDO('sqlite:' . __DIR__ . '/data/board.sqlite');
$pdo->setAttribute(PDO::ATTR_ERRMODE, PDO::ERRMODE_EXCEPTION);
$pdo->exec("CREATE TABLE IF NOT EXISTS posts (
    id         INTEGER PRIMARY KEY AUTOINCREMENT,
    author     TEXT NOT NULL,
    title      TEXT NOT NULL,
    body       TEXT NOT NULL,
    created_at TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
)");
```
SQLite는 파일 하나가 DB 전체라서 MySQL처럼 서버를 따로 띄울 필요가 없다. `sqlite3 data/board.sqlite` 로 열어서 `SELECT * FROM posts;` 를 쳐 보면 방금 쓴 글이 보인다.
:::

::: details 힌트: 저장하고 목록으로 보내기
```php
$stmt = $pdo->prepare('INSERT INTO posts (author, title, body) VALUES (?, ?, ?)');
$stmt->execute([$_POST['author'], $_POST['title'], $_POST['body']]);
header('Location: /index.php', true, 303);
exit;   // exit가 없으면 아래 HTML까지 같이 나간다
```
:::

### 단계 2: 글 보기

- `view.php?id=3` 으로 글 하나를 보여 준다
- `id` 가 숫자가 아니거나 없는 글이면 404
- 내용의 줄바꿈을 화면에서도 줄바꿈으로 보이게 한다 (`nl2br`)

### 단계 3: 일부러 망가뜨려 보기

다 만들었으면 방어 코드를 하나씩 빼고 무엇이 깨지는지 직접 본다. 확인한 뒤에는 원래대로 돌려놓는다.

1. **prepare를 빼고 문자열로 이어 붙이기**: `"INSERT ... VALUES ('$author', '$title', '$body')"` 로 바꾸고 제목에 `It's 첫 글` 을 넣는다. 작은따옴표가 SQL 문자열을 닫아 버려서 `SQLSTATE[HY000]: General error: 1 near "s": syntax error` 가 난다. 우연히 문법 오류가 났을 뿐, 따옴표 뒤에 SQL을 이어 쓰면 그 SQL이 실행된다는 뜻이다.
2. **h()를 빼고 그대로 출력하기**: 내용에 `<b>굵게</b>` 를 쓴다. 글자가 아니라 굵은 글씨로 보인다. 태그가 살아난다는 것은 `<script>` 도 살아난다는 뜻이다.
3. **PRG를 빼기**: 저장 후 리다이렉트 대신 그 자리에서 "저장했습니다" HTML을 보여 준다. 그 화면에서 새로고침을 누르면 브라우저가 양식을 다시 제출할지 묻고, 확인을 누르면 같은 글이 하나 더 생긴다.

### 단계 4: 같은 일을 fetch로

`fetch.html` 과 `api.php` 를 본다. 같은 글쓰기를 JSON으로 보내고, 페이지를 새로 열지 않고 목록만 다시 그린다.

- 개발자 도구 Network 탭에서 `write.php` 방식과 `fetch.html` 방식을 나란히 비교한다. 요청 수, Content-Type, 응답 형식이 어떻게 다른가
- `curl -H 'Content-Type: application/json' -d '{"author":"a","title":"b","body":"c"}' localhost:8000/write.php` 를 보내 본다. 값을 다 채웠는데도 400이 온다. `$_POST` 가 비어 있기 때문이다

### 도전 과제

- 글 수정과 삭제. 글마다 비밀번호를 받아 `password_hash` 로 저장하고 `password_verify` 로 확인한다
- 페이지 나누기 (`LIMIT 20 OFFSET 40`). 글이 10만 개일 때 OFFSET이 느려지는 이유를 [데이터베이스와 SQL](./03-database-sql)에서 찾아본다
- CSRF 토큰. 세션에 무작위 토큰을 저장하고 폼의 숨은 칸에 넣어 비교한다
- 첨부 파일 업로드. 확장자, 크기, 저장 경로를 어떻게 제한해야 하는지 정리한다

## 버튼 한 번의 여정

`write.php` 에서 글쓴이 `홍길동`, 제목 `It's 첫 글`, 내용 `안녕하세요` 를 쓰고 등록을 눌렀을 때 일어나는 일이다. 오른쪽 칸은 그 단계를 직접 볼 수 있는 곳이다.

| 순서 | 일어나는 일 | 어디서 보나 |
| --- | --- | --- |
| 1 | 브라우저가 `<form method="POST" action="/write.php">` 를 읽고 입력값을 `author=%ED%99%8D...&title=It%27s+...` 로 인코딩한다 | Network 탭 > 요청 > Payload |
| 2 | `localhost` 를 IP로 바꾼다. 실제 도메인이면 DNS 조회 | Timing 탭의 DNS Lookup |
| 3 | 서버와 TCP 연결을 맺는다. 이미 열린 연결이 있으면 다시 쓴다. HTTPS면 TLS 핸드셰이크가 더해진다 | Timing 탭의 Initial connection, SSL |
| 4 | 요청 줄, 헤더, 빈 줄, 본문을 보낸다 | Headers 탭, `curl -v` 의 `>` 줄, `tcpdump` |
| 5 | 웹 서버가 받아 경로를 보고 `write.php` 를 실행할 PHP에 넘긴다 | `php -S` 터미널 로그, Nginx access log |
| 6 | PHP가 본문을 풀어 `$_POST` 배열을 채운다 | `var_dump($_POST);` |
| 7 | 코드가 입력을 검사하고 `INSERT` 를 실행한다. SQLite가 파일에 기록한다 | `sqlite3 data/board.sqlite` |
| 8 | `303 See Other`, `Location: /index.php` 를 응답한다. 본문은 없다 | Network 탭의 `write.php` 줄, 상태 303 |
| 9 | 브라우저가 Location을 보고 `GET /index.php` 를 **새 요청으로** 보낸다 | Network 탭의 두 번째 줄 |
| 10 | `index.php` 가 `SELECT` 결과를 HTML로 만들어 200으로 응답한다 | Response 탭 |
| 11 | 브라우저가 HTML을 파싱하다 `<link>` 를 만나 CSS를 따로 요청하고, 화면을 그린다 | Network 탭의 `style.css` 줄, Performance 탭 |

4번 단계에서 나가는 요청의 뼈대는 이렇다. 브라우저는 여기에 `Origin`, `Referer`, `Cookie`, `User-Agent` 같은 헤더를 더 붙인다. 한글 10글자와 `'` 하나가 `%XX` 로 바뀌면서 본문은 118바이트가 된다.

```http
POST /write.php HTTP/1.1
Host: localhost:8000
Content-Type: application/x-www-form-urlencoded
Content-Length: 118

author=%ED%99%8D%EA%B8%B8%EB%8F%99&title=It%27s+%EC%B2%AB+%EA%B8%80&body=%EC%95%88%EB%85%95%ED%95%98%EC%84%B8%EC%9A%94
```

같은 요청을 curl로 보내 보면 응답까지 확인할 수 있다.

```bash
curl -v --data-urlencode 'author=홍길동' --data-urlencode "title=It's 첫 글" \
     --data-urlencode 'body=안녕하세요' http://localhost:8000/write.php
```

응답은 이것뿐이다.

```http
HTTP/1.1 303 See Other
Location: /index.php
```

### 관찰할 때 알아 둘 것

- **Network 탭의 Preserve log(로그 보존)를 켠다.** 끄면 리다이렉트 뒤에 앞의 `POST` 줄이 사라져서 요청이 하나뿐인 것처럼 보인다.
- `php -S` 로그에는 `[303]: POST /write.php` 다음에 `[200]: GET /index.php` 가 찍힌다. 버튼 한 번에 요청이 최소 두 번이다.
- 패킷을 날것으로 보고 싶으면 `sudo tcpdump -i lo -A 'tcp port 8000'` 을 띄워 두고 버튼을 누른다. Windows라면 Wireshark에서 루프백 어댑터를 고른다.
- fetch 버전은 1번에서 브라우저 대신 JavaScript가 `event.preventDefault()` 로 기본 전송을 막고 본문을 JSON으로 만든다. 2번부터 4번까지는 같고, 5번부터 `api.php` 가 JSON을 읽어 `201` 과 `{"id": 3}` 을 돌려준다. 9번의 리다이렉트가 없고 10번, 11번 대신 JavaScript가 목록 부분만 바꾼다.

## 현장에서 만나는 상황

### 상황 1: "저장을 두 번 누르면 글이 두 개 생겨요"

- **확인 순서**: 같은 시각에 같은 내용이 두 줄 있는가, 서버 로그에 POST가 두 번 찍혔는가
- **해결**: 버튼을 누르면 바로 비활성화한다(화면), PRG를 적용한다(새로고침), 요청마다 고유 키를 받아 서버에서 중복을 거른다(네트워크 재시도까지 막으려면 이것이 필요하다). POST가 멱등하지 않다는 점은 [1번 문서](./01-network-http#http-기본)와 연결된다.

### 상황 2: "fetch로 보내면 서버에서 값이 비어 있어요"

- **확인 순서**: Network 탭에서 요청의 `Content-Type` 과 Payload를 본다. 서버 코드가 어떤 형식을 기대하는지 본다.
- **흔한 원인**: JSON을 보내면서 서버는 `$_POST`, `request.POST` 를 읽고 있다. 또는 `Content-Type` 헤더를 빠뜨려 서버가 본문을 해석하지 않았다.

### 상황 3: 고객사 PHP 시스템이 가끔 502, 504를 낸다

- **확인 순서**: Nginx error log에서 `connect() failed`(FPM이 없음, 502)인지 `upstream timed out`(FPM이 느림, 504)인지 본다. FPM 상태 페이지에서 바쁜 워커 수가 `pm.max_children` 에 닿았는지 본다.
- **흔한 원인**: 느린 쿼리 하나가 워커를 붙잡고 있는 동안 워커가 바닥남, 외부 API 호출에 타임아웃이 없음.
- **고객에게 설명하는 말**: "요청을 처리하는 직원 수가 정해져 있는데, 오래 걸리는 일 몇 건이 직원을 전부 붙잡고 있어서 새 손님을 못 받고 있습니다."

### 상황 4: 고객사 게시판에서 한글이 깨진다

- 국내 레거시 시스템은 EUC-KR(CP949)로 저장된 DB가 아직 있다. 페이지는 UTF-8, DB는 EUC-KR이면 저장하거나 꺼낼 때 깨진다.
- 응답의 `Content-Type` charset, HTML의 `<meta charset>`, DB 연결 문자셋, 테이블 문자셋을 차례로 확인한다. 데이터를 옮길 때는 [데이터 통합](./04-data-integration)에서 다룬 것처럼 인코딩 변환을 명시한다.

## 면접 예상 질문

### Q. 게시판에서 글쓰기 버튼을 누르면 무슨 일이 일어나나요?

브라우저가 폼의 입력값을 URL 인코딩해 POST 요청 본문에 담고, DNS 조회와 TCP 연결(HTTPS면 TLS까지)을 거쳐 서버로 보냅니다. 웹 서버는 경로를 보고 해당 스크립트를 실행하고, 스크립트는 입력을 검사한 뒤 prepared statement로 DB에 저장합니다. 저장이 끝나면 HTML 대신 303 리다이렉트를 응답하고, 브라우저는 목록 페이지를 GET으로 새로 요청해 화면을 그립니다. 직접 게시판을 만들어 개발자 도구에서 POST 한 번과 GET 한 번이 연달아 찍히는 것을 확인했습니다.

### Q. 폼 전송 후 리다이렉트하는 이유는 무엇인가요?

PRG 패턴으로, POST 결과 화면에서 새로고침했을 때 같은 요청이 다시 전송되어 중복 저장되는 것을 막기 위해서입니다. 303으로 GET 페이지로 보내면 브라우저의 마지막 요청이 GET이 되어 새로고침이 안전해집니다. 다만 버튼 연타나 네트워크 재시도로 생기는 중복은 PRG로 막을 수 없어서 서버 쪽 중복 검사가 따로 필요합니다.

### Q. SQL 인젝션과 XSS는 각각 어떻게 막나요?

SQL 인젝션은 입력값이 SQL 문법으로 해석되는 문제라서, 입력을 문자열로 이어 붙이지 않고 prepared statement의 자리 표시자로 값을 따로 넘겨 막습니다. XSS는 입력값이 HTML이나 스크립트로 해석되는 문제라서, 화면에 출력할 때마다 문맥에 맞게 이스케이프해 막습니다. 둘 다 입력을 받을 때 거르는 것보다 쓰는 시점에 처리하는 것이 원칙입니다.

### Q. JSON으로 보냈는데 서버에서 $_POST(request.POST)가 비어 있습니다. 왜 그런가요?

PHP의 `$_POST` 와 Django의 `request.POST` 는 폼 형식 본문만 자동으로 풀어 주기 때문입니다. JSON 본문은 원본을 직접 읽어 파싱해야 합니다. PHP는 `php://input`, Django는 `request.body` 를 읽고, Express는 `express.json()` 미들웨어를 붙입니다. 클라이언트가 `Content-Type` 헤더를 제대로 보내는지도 함께 확인합니다.

### Q. Nginx와 PHP-FPM은 각각 무슨 일을 하나요?

Nginx는 HTTP 연결을 받고 정적 파일을 직접 응답하며, PHP 파일 요청만 FastCGI로 PHP-FPM에 넘깁니다. PHP-FPM은 미리 띄워 둔 워커 프로세스 풀로 PHP 코드를 실행합니다. 역할이 나뉘어 있어서 FPM이 죽으면 502, 느리면 504가 나고, 워커 수 설정이 동시 처리량의 상한이 됩니다.

## 내 프로젝트와의 연결

> - 내 프로젝트에서 "저장" 버튼 하나를 골라 위 11단계 표를 내 기술 스택(React, Django, Lambda 등)으로 다시 써 본다
> - 중복 제출이나 새로고침 문제를 겪은 적이 있는가?
> - 프론트엔드와 백엔드가 기대한 본문 형식이 달라서 값이 비었던 적이 있는가?
>
> - **상황**:
> - **원인**:
> - **해결**:
> - **결과**:

## 더 볼 자료

- MDN: Sending form data, Using the Fetch API
- PHP 매뉴얼: PDO, `htmlspecialchars`, `password_hash`
- OWASP Cheat Sheet: SQL Injection Prevention, Cross Site Scripting Prevention, CSRF Prevention
- 참고 구현: [`labs/php-board`](https://github.com/JJonyeok2/FDE_CS_Notes/tree/main/labs/php-board)
