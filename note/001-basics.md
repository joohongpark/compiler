## Lexer
 - 언어 원문을 조각내는 (어휘 분석을 해서 어휘 단위로 자르는) 프로그램.
 - `lex-`는 그리스어 lexis(단어, 말)이 어원.
   - lex-가 붙은 단어를 보면 일단 "단어"와 관련된 것이구나 라고 추측할 수 있음.
   - lexicon — 사전, 어휘 목록
   - lexical - 단어 차원의
   - lexeme - lex + -eme ("~의 최소 단위")
 - lexeme: token 하나로 분류된 원문 글자 구간 (의미의 최소 단위가 아니라, 토큰 단위로 잘린 원문 조각을 의미)

만약 아래와 같은 줄을 lexer가 처리하면, 아래 lexeme이 생김.

> `int age = 42;` -> `int`, `age`, `=`, `42`, `;`

## Parser
 -  위 lexeme 나열(토큰)들을 읽고, 규칙에 따라 분석하여 구조화를 진행해 Tree 구조로 만드는 프로그램.
   -  위 토큰들의 나열 (`int`, `age`, `=`, `42`, `;`) 엔 아무 의미가 없지만, Parser는 이를 읽어들여 integer 타입의 age라는 변수에 42를 대입한다고 판단한다.

### Parse tree / AST
 - Parser가 아래 규칙을 가지고 있고, (`40`, `+`, `2`) 토큰 나열을 분석한다 하자.
   - `Expression → Expression "+" Term | Term`
   - `Term       → INTEGER_LITERAL`
 - Parser는 위 규칙에 따라 아래와 같은 형태로 Parse tree를 만든다.
```
Expression
├── Expression
│   └── Term
│       └── INTEGER_LITERAL("40")
├── "+"
└── Term
    └── INTEGER_LITERAL("2")
```
 - Parse tree는 문법의 세부 요소들을 포함하고 있다, 예를 들면 좌변의 표현식이 40이고, 우변에는 2가 있고, "+" 라는 문자열이 중간에 있고...
 - AST (Abstract Syntax Tree) 는 불필요한 요소를 제외하고 분석과 실행에 필요한 관계를 중심으로 남긴다.
```
BinaryAdd
├── Integer(40)
└── Integer(2)
```
