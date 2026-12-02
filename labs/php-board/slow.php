<?php
// 느린 외부 API를 부르는 페이지를 흉내 낸다. 23번 부하 테스트 실습용.
//   /slow.php          2초 기다린 뒤 응답
//   /slow.php?ms=500   0.5초 기다린 뒤 응답
$ms = filter_input(INPUT_GET, 'ms', FILTER_VALIDATE_INT, ['options' => ['min_range' => 0, 'max_range' => 10000]]);
usleep(($ms === null || $ms === false ? 2000 : $ms) * 1000);
header('Content-Type: text/plain; charset=utf-8');
echo "느린 응답 끝\n";
