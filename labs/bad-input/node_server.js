// 깨진 JSON 한 건에 프로세스 전체가 내려가는 Node 서버 (24번 문서 실습용)
//
//   node node_server.js
//   curl -d '{"name":"ok"}' localhost:3000     # hello ok
//   curl -d '{"name":' localhost:3000          # 서버가 죽는다
//   curl -d '{"name":"again"}' localhost:3000  # 연결 거부
//
// 고칠 것: JSON.parse를 try로 감싸 400을 주고, 본문 크기 상한을 둔다.
const http = require('http');

http.createServer((req, res) => {
  let body = '';
  req.on('data', (chunk) => { body += chunk; });
  req.on('end', () => {
    const data = JSON.parse(body); // 콜백 안에서 던진 예외는 아무도 받아 주지 않는다
    res.end(`hello ${data.name}\n`);
  });
}).listen(3000, () => console.log('http://localhost:3000'));
