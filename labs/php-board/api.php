<?php
// fetch.html과 부하 테스트(23번 문서)가 쓰는 JSON API.
//   GET  /api.php   최근 글 20개
//   POST /api.php   {"author": "...", "title": "...", "body": "..."} 로 글쓰기
require __DIR__ . '/db.php';

header('Content-Type: application/json; charset=utf-8');

function respond(int $status, array $data): void
{
    http_response_code($status);
    echo json_encode($data, JSON_UNESCAPED_UNICODE);
    exit;
}

$method = $_SERVER['REQUEST_METHOD'];

if ($method === 'GET') {
    $rows = db()->query('SELECT id, author, title, created_at FROM posts ORDER BY id DESC LIMIT 20')->fetchAll();
    respond(200, ['posts' => $rows]);
}

if ($method === 'POST') {
    // JSON 본문은 $_POST에 들어오지 않는다. $_POST는 폼 형식 본문만 풀어 준다.
    // 그래서 본문을 날것으로 읽어 직접 파싱한다.
    $raw = file_get_contents('php://input');
    $input = json_decode($raw, true, 8);
    if (!is_array($input)) {
        respond(400, ['error' => 'JSON 객체가 아닙니다']);
    }
    $errors = validate_post($input);
    if ($errors) {
        respond(400, ['errors' => $errors]);
    }
    $id = insert_post($input);
    respond(201, ['id' => $id]);
}

header('Allow: GET, POST');
respond(405, ['error' => 'GET, POST만 됩니다']);
