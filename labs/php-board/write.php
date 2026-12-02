<?php
require __DIR__ . '/db.php';

$errors = [];
$input = ['author' => '', 'title' => '', 'body' => ''];

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    // 폼 버튼으로 온 본문(name=...&title=...)은 PHP가 미리 풀어서 $_POST에 넣어 둔다.
    $input = array_merge($input, $_POST);
    $errors = validate_post($input);

    if (!$errors) {
        insert_post($input);
        // PRG(Post/Redirect/Get): 저장이 끝나면 HTML 대신 "목록으로 가라"는 응답만 준다.
        // 이렇게 해야 새로고침을 눌러도 같은 글이 두 번 저장되지 않는다.
        header('Location: /index.php', true, 303);
        exit;
    }
    http_response_code(400);
}
?>
<!doctype html>
<html lang="ko">
<head>
  <meta charset="utf-8">
  <title>글쓰기</title>
  <link rel="stylesheet" href="/style.css">
</head>
<body>
  <h1>글쓰기</h1>
  <form method="POST" action="/write.php">
    <label>글쓴이 <input name="author" value="<?= h($input['author']) ?>"></label>
    <small><?= h($errors['author'] ?? '') ?></small>

    <label>제목 <input name="title" value="<?= h($input['title']) ?>"></label>
    <small><?= h($errors['title'] ?? '') ?></small>

    <label>내용 <textarea name="body" rows="6"><?= h($input['body']) ?></textarea></label>
    <small><?= h($errors['body'] ?? '') ?></small>

    <button type="submit">등록</button>
  </form>
  <p><a href="/index.php">목록</a></p>
</body>
</html>
