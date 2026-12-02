# FDE CS 노트

FDE(Forward Deployed Engineer)는 고객사 현장에서, 내가 통제할 수 없는 환경과 데이터 위에 제품을 올리는 엔지니어입니다. 이 저장소는 그 일에 필요한 CS 지식을 전공 교과서 순서가 아니라 **현장에서 부딪히는 순서**로 정리한 문서 사이트입니다.

사이트: https://jjonyeok2.github.io/FDE_CS_Notes/

읽기만 해서는 안 남는 부분은 직접 만들어 확인했습니다. C로 HTTP 서버를 짜고, PHP 게시판에 부하를 주고, 일부러 약하게 만든 서버를 요청 한 건으로 죽여 봤습니다. 실습 문서의 숫자와 오류 메시지는 그때 실제로 나온 값입니다.

## 문서

각 주제는 고객사 현장에서 던지게 되는 질문 하나에서 시작합니다.

**CS 기초**

| | 주제 | 현장의 질문 |
| --- | --- | --- |
| 1 | [네트워크와 HTTP](https://jjonyeok2.github.io/FDE_CS_Notes/01-network-http) | 왜 연결이 안 되는가 |
| 2 | [API와 인증](https://jjonyeok2.github.io/FDE_CS_Notes/02-api-auth) | 어떻게 시스템끼리 안전하게 붙이는가 |
| 3 | [데이터베이스와 SQL](https://jjonyeok2.github.io/FDE_CS_Notes/03-database-sql) | 고객 데이터는 어디에 어떤 모양으로 있는가 |
| 4 | [데이터 통합](https://jjonyeok2.github.io/FDE_CS_Notes/04-data-integration) | 서로 다른 데이터를 어떻게 옮기고 맞추는가 |
| 5 | [OS, 리눅스, 컨테이너](https://jjonyeok2.github.io/FDE_CS_Notes/05-os-linux-container) | 고객 서버에서 무슨 일이 벌어지고 있는가 |
| 6 | [클라우드와 배포](https://jjonyeok2.github.io/FDE_CS_Notes/06-cloud-deploy) | 어디에 어떻게 올리는가 |
| 7 | [보안과 권한](https://jjonyeok2.github.io/FDE_CS_Notes/07-security) | 고객 보안팀을 어떻게 통과하는가 |
| 8 | [시스템 설계 기초](https://jjonyeok2.github.io/FDE_CS_Notes/08-system-design) | 사용량이 늘거나 장애가 나면 어떻게 되는가 |
| 9 | [LLM 응용](https://jjonyeok2.github.io/FDE_CS_Notes/09-llm-application) | AI 기능을 어떻게 믿을 만하게 만드는가 |
| 10 | [자료구조와 알고리즘](https://jjonyeok2.github.io/FDE_CS_Notes/10-ds-algo) | 코딩 테스트를 통과할 수 있는가 |

**웹 백엔드 실습** (직접 만들고 재 본 문서)

| | 주제 | 현장의 질문 |
| --- | --- | --- |
| 20 | [소켓으로 HTTP 서버 만들기](https://jjonyeok2.github.io/FDE_CS_Notes/20-c-http-server) | 프레임워크 아래에서는 실제로 무슨 바이트가 오가는가 |
| 21 | [PHP 게시판과 버튼 한 번의 여정](https://jjonyeok2.github.io/FDE_CS_Notes/21-php-board) | 버튼을 누르면 화면이 바뀌기까지 무슨 일이 일어나는가 |
| 22 | [포트포워딩과 터널](https://jjonyeok2.github.io/FDE_CS_Notes/22-port-forwarding) | 안쪽 서버를 밖에서, 밖에서 안쪽 DB를 어떻게 여는가 |
| 23 | [부하 테스트](https://jjonyeok2.github.io/FDE_CS_Notes/23-load-test) | 몇 명까지 버티고, 무엇이 먼저 막히는가 |
| 24 | [서버를 죽이는 입력](https://jjonyeok2.github.io/FDE_CS_Notes/24-bad-input) | 요청 한 건이 어떻게 서버 전체를 멈추는가 |

**FDE 실무**

| | 주제 | 현장의 질문 |
| --- | --- | --- |
| 11 | [트러블슈팅 방법론](https://jjonyeok2.github.io/FDE_CS_Notes/11-troubleshooting) | 처음 보는 문제를 어떤 순서로 푸는가 |
| 12 | [고객 요구사항과 PoC](https://jjonyeok2.github.io/FDE_CS_Notes/12-customer-poc) | 고객에게 진짜 필요한 것을 어떻게 찾고 증명하는가 |
| 13 | [테스트](https://jjonyeok2.github.io/FDE_CS_Notes/13-testing) | 고친 코드가 다른 곳을 깨지 않았다는 것을 어떻게 아는가 |

**AI 엔지니어링**

| | 주제 | 현장의 질문 |
| --- | --- | --- |
| 15 | [RAG와 벡터 DB 심화](https://jjonyeok2.github.io/FDE_CS_Notes/15-rag-vector-db) | 문서에 분명히 있는데 왜 못 찾는가 |
| 16 | [Agentic Workflow와 멀티 에이전트](https://jjonyeok2.github.io/FDE_CS_Notes/16-agentic-workflow) | 어디까지 AI에게 판단을 맡길 것인가 |
| 17 | [SDK와 AI 프레임워크](https://jjonyeok2.github.io/FDE_CS_Notes/17-sdk-frameworks) | 무엇을 가져다 쓰고 무엇을 직접 짤 것인가 |
| 18 | [데이터 파이프라인](https://jjonyeok2.github.io/FDE_CS_Notes/18-data-pipeline) | AI에게 들어가는 데이터를 매일 믿을 수 있게 공급하는가 |

**고객과 산업**

| | 주제 | 현장의 질문 |
| --- | --- | --- |
| 14 | [기업 업무 시스템: ERP, CRM, 그룹웨어](https://jjonyeok2.github.io/FDE_CS_Notes/14-enterprise-systems) | 고객의 데이터와 업무는 어느 시스템에 있는가 |
| 19 | [고객사와 산업 이해](https://jjonyeok2.github.io/FDE_CS_Notes/19-industries) | 이 산업은 왜 AI 도입이 빠르거나 느린가 |

처음이라면 [학습 로드맵](https://jjonyeok2.github.io/FDE_CS_Notes/roadmap), 면접 직전이라면 문서 24개의 질문 125개를 모은 [면접 질문 모음](https://jjonyeok2.github.io/FDE_CS_Notes/interview-questions)부터 봅니다.

## 문서 하나의 구성

| 칸 | 내용 |
| --- | --- |
| 개념 요약 | 꼭 알아야 하는 것만 짧게 |
| 실습 | 20~24번에만 있다. 단계별 과제, 힌트와 정답은 접어 둠 |
| 현장에서 만나는 상황 | 증상, 확인 순서, 흔한 원인, 고객에게 설명하는 말 |
| 면접 예상 질문 | 결론부터 쓴 답변 요지 |
| 내 프로젝트와의 연결 | 직접 겪은 사례로 채우는 칸. 상황, 원인, 해결, 결과 |

## 실습 코드

`labs/` 폴더에 20~24번 문서에서 쓰는 코드가 있습니다. 모두 내 PC 안에서만 돌립니다. 자세한 실행 방법은 [labs/README.md](labs/README.md)에 있습니다.

| 폴더 | 들어 있는 것 |
| --- | --- |
| [`c-http-server`](labs/c-http-server) | C로 만든 HTTP 서버 참고 구현, 깨진 요청까지 던지는 채점 스크립트 |
| [`php-board`](labs/php-board) | PHP와 SQLite 게시판, fetch용 JSON API, 느린 외부 API를 흉내 낸 페이지 |
| [`load-test`](labs/load-test) | Locust 시나리오: 보통 사용자, 느린 요청 섞기, 쓰기 폭주 |
| [`bad-input`](labs/bad-input) | 일부러 약하게 만든 C 서버, 깨진 JSON에 죽는 Node 서버, ReDoS 측정 |

## 관리

### 로컬에서 보기

```bash
npm install
npm run dev      # http://localhost:5173/FDE_CS_Notes/
```

### 배포

`main` 에 푸시하면 `.github/workflows/deploy.yml` 이 빌드해서 GitHub Pages에 올립니다. 저장소 이름을 바꾸면 `docs/.vitepress/config.mjs` 의 `REPO_NAME` 도 같이 바꿉니다.

### 새 문서 추가

1. `docs/template.md` 를 복사해 `번호-영문-주제.md` 로 만든다
2. `docs/.vitepress/config.mjs` 의 사이드바 배열에 한 줄 추가하고, `docs/index.md` 와 `docs/roadmap.md` 표에도 넣는다
3. 면접 질문 모음을 다시 만든다. 앵커를 빌드 결과에서 읽기 때문에 빌드를 앞뒤로 한 번씩 한다

```bash
npm run build
python3 scripts/gen_questions.py
npm run build
```

### 문서끼리 링크하기

`./01-network-http#요청-한-건의-여정` 처럼 제목을 소문자로, 띄어쓰기와 문장부호는 `-` 로 바꿔 적습니다. 숫자로 시작하는 제목은 앞에 `_` 가 붙습니다(`### 1. 문서 파싱` → `#_1-문서-파싱`). VitePress 기본값은 한글 제목을 자모로 쪼갠 id를 만들기 때문에, `config.mjs` 의 `slugify` 에서 NFC로 다시 합치게 바꿔 두었습니다.
