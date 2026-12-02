<?php
require __DIR__ . '/db.php';

$posts = db()->query('SELECT id, author, title, created_at FROM posts ORDER BY id DESC LIMIT 20')->fetchAll();
$total = (int)db()->query('SELECT COUNT(*) FROM posts')->fetchColumn();
?>
<!doctype html>
<html lang="ko">
<head>
  <meta charset="utf-8">
  <title>게시판</title>
  <link rel="stylesheet" href="/style.css">
</head>
<body>
  <h1>게시판 <small>(<?= $total ?>개)</small></h1>
  <p><a href="/write.php">글쓰기</a> | <a href="/fetch.html">fetch로 글쓰기</a></p>

  <table>
    <tr><th>번호</th><th>제목</th><th>글쓴이</th><th>시각</th></tr>
    <?php foreach ($posts as $p): ?>
      <tr>
        <td><?= $p['id'] ?></td>
        <td><a href="/view.php?id=<?= $p['id'] ?>"><?= h($p['title']) ?></a></td>
        <td><?= h($p['author']) ?></td>
        <td><?= h($p['created_at']) ?></td>
      </tr>
    <?php endforeach; ?>
  </table>
</body>
</html>
