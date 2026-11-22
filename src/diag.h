#ifndef DIAG_H
#define DIAG_H

#include <stddef.h>

/* 소스 안의 한 위치. offset은 0부터, line과 column은 1부터 센다(LANGUAGE.md 2절). */
typedef struct {
    size_t offset;
    size_t line;
    size_t column;
} SourcePos;

/* 오류를 보고한 단계. 진단 출력의 error[...] 안에 이름으로 찍힌다. */
typedef enum {
    STAGE_LEX,
    STAGE_PARSE,
    STAGE_TYPE,
} Stage;

typedef struct {
    const char *path;      /* 진단에 찍을 입력 파일 경로 */
    size_t error_count;
} Diag;

void diag_init(Diag *d, const char *path);

/* 표준 오류에 다음 형식으로 한 줄을 출력하고 error_count를 늘린다.
     <path>:<line>:<column>: error[<stage>]: <message>
   골든 테스트 하네스가 이 형식의 위치와 단계 부분을 검사한다. */
void diag_error(Diag *d, Stage stage, SourcePos pos, const char *fmt, ...);

#endif
