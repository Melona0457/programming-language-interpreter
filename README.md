# Programming Language Interpreter

> C와 Python으로 간단한 언어의 tokenizer, parser, evaluator를 구현한 프로그래밍언어 과제 저장소입니다.

## Portfolio Focus

이 저장소는 프로그래밍언어 수업에서 작성한 인터프리터 구현 과제를 공개용으로 정리한 것입니다. **문자열 입력을 token stream으로 바꾸고, 문법 규칙에 따라 해석하며, 변수 상태를 관리하는 흐름**을 C와 Python 두 방식으로 비교할 수 있습니다.

## Assignments

| Folder | Implementation | Scope |
| --- | --- | --- |
| `assignments/hw01-basic-interpreter` | C / Python | 기본 토큰화, 변수 관리, 산술식 처리 |
| `assignments/hw02-control-flow-interpreter` | C / Python | 조건문, 반복문 등 제어 흐름 처리 |

## Technical Highlights

- tokenizer, parser state, symbol table을 분리해 작은 언어 실행 흐름을 구성했습니다.
- C 구현에서는 배열, 포인터, 문자열 비교를 직접 관리했습니다.
- Python 구현에서는 list/dict 기반 자료구조로 동일한 해석 흐름을 더 간결하게 표현했습니다.
- 제어문 과제에서는 조건 평가 결과에 따라 block 실행 여부를 결정하는 구조를 구현했습니다.

## Repository Structure

```text
assignments/
  hw01-basic-interpreter/
    interpreter.c
    interpreter.py
  hw02-control-flow-interpreter/
    control_flow_interpreter.c
    control_flow_interpreter.py
```

## How to Run

```bash
cd assignments/hw01-basic-interpreter
gcc -Wall -Wextra -o interpreter interpreter.c
./interpreter

python3 interpreter.py
```

각 구현체는 과제 입력 형식에 맞춰 작성되어 있습니다. 실행 전 파일 내부의 입력 처리 방식을 확인하면 좋습니다.

## Public Release Notes

- 과제 명세 PDF와 제출 보고서는 제외했습니다.
- 제출자 정보가 들어간 원본 파일명은 공개용 이름으로 바꿨습니다.
- 공식 답안이 아니라 직접 제출한 구현 코드만 포함합니다.

## Retrospective

인터프리터 구현에서 가장 자주 문제가 된 부분은 token index 이동 시점이었습니다. 한 단계만 빨리 이동하거나 늦게 이동해도 이후 문법 분석이 모두 흔들렸고, 이 경험을 통해 parser는 기능 구현만큼 상태 관리가 중요하다는 것을 배웠습니다.
