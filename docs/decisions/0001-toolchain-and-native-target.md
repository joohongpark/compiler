# 결정 0001: C 도구 체인과 네이티브 대상

- 상태: 채택
- 확인일: 2026-08-29

## 결정

- 구현 언어는 C11을 사용한다.
- 기본 컴파일러는 Apple Clang을 사용한다.
- 개발 빌드에서는 경고를 오류로 취급한다.
- 메모리 검증에는 AddressSanitizer와 UndefinedBehaviorSanitizer를 사용한다.
- 첫 네이티브 백엔드는 AArch64를 대상으로 한다.
- 객체 파일을 직접 생성하기 전까지는 텍스트 어셈블리를 출력하고 시스템 assembler와 linker를 이용한다.

## 확인된 환경

```text
OS: Darwin 25.3.0 arm64
Compiler: Apple clang 21.0.0
Build tool: GNU Make 3.81
```

## 이유

현재 호스트가 Apple Silicon이므로 생성된 코드를 별도 에뮬레이터 없이 실행하고 디버깅할 수 있다. 텍스트 어셈블리부터 시작하면 object format과 relocation을 한꺼번에 다루지 않고도 명령 선택, ABI, 스택 프레임을 학습할 수 있다.

`-Werror`는 실습 과정에서 의도하지 않은 정수 변환, 선언 누락, shadowing을 조기에 발견하는 데 사용한다. 외부 라이브러리를 도입할 때는 라이브러리 헤더의 경고와 프로젝트 경고를 분리할 수 있다.

## 재검토 조건

- 다른 운영체제에서도 실행해야 할 때
- WebAssembly 또는 LLVM 백엔드를 선택 과제로 시작할 때
- C23 기능이 학습 목표에 직접 필요해질 때

