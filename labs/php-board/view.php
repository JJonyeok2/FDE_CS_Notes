<?php
require __DIR__ . '/db.php';

$id = filter_input(INPUT_GET, 'id', FILTER_VALIDATE_INT);
$post = null;
if ($id) {
    $stmt = db()->prepare('SELECT * FROM posts WHERE id = ?');
    $stmt->execute([$id]);
    $post = $stmt->fetch();
}
if (!$post) {
    http_response_code(404);
    echo '없는 글입니다. <a href="/index.php">목록</a>';
    exit;
}
?>
<!doctype html>
<html lang="ko">
<head>
  <meta charset="utf-8">
  <title><?= h($post['title']) ?></title>
  <link rel="stylesheet" href="/style.css">
</head>
<body>
  <h1><?= h($post['title']) ?></h1>
  <p><small><?= h($post['author']) ?> | <?= h($post['created_at']) ?></small></p>
  <!-- nl2br는 줄바꿈을 <br>로 바꾼다. h()를 먼저 해야 사용자가 쓴 태그가 살아나지 않는다 -->
  <div><?= nl2br(h($post['body'])) ?></div>
  <p><a href="/index.php">목록</a></p>
</body>
</html>
