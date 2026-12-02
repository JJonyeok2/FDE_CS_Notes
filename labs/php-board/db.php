<?php
// DB 연결과 공용 함수. 모든 페이지가 맨 위에서 require 한다.

function db(): PDO
{
    static $pdo = null;
    if ($pdo === null) {
        $dir = __DIR__ . '/data';
        if (!is_dir($dir)) {
            mkdir($dir, 0777, true);
        }
        // SQLite는 파일 하나가 DB 전체다. 서버 프로그램을 따로 띄울 필요가 없다.
        $pdo = new PDO('sqlite:' . $dir . '/board.sqlite');
        $pdo->setAttribute(PDO::ATTR_ERRMODE, PDO::ERRMODE_EXCEPTION);
        $pdo->setAttribute(PDO::ATTR_DEFAULT_FETCH_MODE, PDO::FETCH_ASSOC);
        $pdo->exec("CREATE TABLE IF NOT EXISTS posts (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            author     TEXT NOT NULL,
            title      TEXT NOT NULL,
            body       TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
        )");
    }
    return $pdo;
}

// 사용자가 쓴 글자를 HTML에 넣을 때는 반드시 이 함수를 거친다.
// <b>, <script> 같은 글자가 태그로 해석되지 않고 글자 그대로 보이게 바꾼다.
function h(string $s): string
{
    return htmlspecialchars($s, ENT_QUOTES, 'UTF-8');
}

// 입력값 검사. 문제가 없으면 빈 배열을 돌려준다.
function validate_post(array $in): array
{
    $errors = [];
    $rules = ['author' => 30, 'title' => 100, 'body' => 5000];
    foreach ($rules as $field => $max) {
        $value = trim((string)($in[$field] ?? ''));
        if ($value === '') {
            $errors[$field] = '비어 있으면 안 됩니다';
        } elseif (mb_strlen($value) > $max) {
            $errors[$field] = "{$max}자 이하로 써 주세요";
        }
    }
    return $errors;
}

function insert_post(array $in): int
{
    // 사용자 입력을 SQL 문자열에 이어 붙이지 않는다. 자리(?)를 두고 값은 따로 넘긴다.
    $stmt = db()->prepare('INSERT INTO posts (author, title, body) VALUES (?, ?, ?)');
    $stmt->execute([trim($in['author']), trim($in['title']), trim($in['body'])]);
    return (int)db()->lastInsertId();
}
