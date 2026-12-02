"""정규식 하나가 CPU를 붙잡는 모습을 잰다 (24번 문서 실습용).

    python3 redos.py

(a+)+ 처럼 반복 안에 반복이 있는 패턴은, 끝에서 맞지 않는 입력을 받으면
가능한 모든 나눔을 다 시도한다. 입력이 한 글자 늘 때마다 시간이 약 두 배가 된다.
"""

import re
import time

dangerous = re.compile(r"^(a+)+$")
safe = re.compile(r"^a+$")  # 같은 뜻, 반복이 한 겹

for n in (16, 18, 20, 22, 24):
    text = "a" * n + "!"
    start = time.perf_counter()
    dangerous.match(text)
    print(f"위험한 패턴, 길이 {n + 1:2d}: {(time.perf_counter() - start) * 1000:8.1f} ms")

text = "a" * 100_000 + "!"
start = time.perf_counter()
safe.match(text)
print(f"안전한 패턴, 길이 {len(text)}: {(time.perf_counter() - start) * 1000:8.2f} ms")
