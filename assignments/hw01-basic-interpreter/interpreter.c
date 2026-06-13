#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LEXEMES     256
#define MAX_LEXEME_LEN  32
#define MAX_SYMBOLS     100
#define MAX_INPUT_LEN   1024

static int parseExpression(void);

// --- 심볼 테이블 정의 ---
typedef struct {
    char id[11];   // 변수 이름
    int  val;      // 변수 값
} Symbol;

static Symbol symbolTable[MAX_SYMBOLS];
static int    symbolCount = 0;

// --- 렉심(토큰) 저장소 ---
static char *lexemes[MAX_LEXEMES];
static int   lexemeCount;
static int   lexPos;
static int   hasError;

// --- 출력 버퍼 ---
static int outputBuffer[MAX_LEXEMES];
static int outputCount;

// 심볼 찾기: 이름 일치하는 인덱스 반환, 없으면 -1
static int lookupSymbol(const char *name) {
    for (int i = 0; i < symbolCount; i++) {
        if (strcmp(symbolTable[i].id, name) == 0)
            return i;
    }
    return -1;
}

// 심볼 값 가져오기 (정의되지 않았으면 0 리턴)
static int getSymbolVal(const char *name) {
    int idx = lookupSymbol(name);
    return (idx < 0) ? 0 : symbolTable[idx].val;
}

// 심볼에 값 할당 (새로 등장하면 추가)
static void assignSymbol(const char *name, int value) {
    int idx = lookupSymbol(name);
    if (idx < 0) {
        if (symbolCount < MAX_SYMBOLS) {
            strncpy(symbolTable[symbolCount].id, name, 10);
            symbolTable[symbolCount].id[10] = '\0';
            symbolTable[symbolCount].val = value;
            symbolCount++;
        }
    } else {
        symbolTable[idx].val = value;
    }
}

// 현재 렉심 반환
static char *currentLexeme() {
    if (lexPos < lexemeCount)
        return lexemes[lexPos];
    return NULL;
}

// 기대 문자열이면 다음으로, 아니면 에러
static void consumeLexeme(const char *s) {
    char *lex = currentLexeme();
    if (!lex || strcmp(lex, s) != 0) {
        hasError = 1;
    } else {
        lexPos++;
    }
}

// 유효 변수명 검사 (소문자만, 길이 1~10, 예약어 “print” 제외)
static int isIdentifier(const char *s) {
    if (!s || strlen(s) == 0 || strlen(s) > 10) return 0;
    if (strcmp(s, "print") == 0)    return 0;
    for (int i = 0; s[i]; i++)
        if (!islower(s[i]))         return 0;
    return 1;
}

// 유효 숫자검사 (0~9만, 길이 1~10)
static int isNumber(const char *s) {
    if (!s || strlen(s) == 0 || strlen(s) > 10) return 0;
    for (int i = 0; s[i]; i++)
        if (!isdigit(s[i]))        return 0;
    return 1;
}

// <factor> → [ - ] ( <number> | <var> | '(' <expr> ')' )
static int parseFactor(void) {
    int sign = 1;
    char *lex = currentLexeme();
    if (lex && strcmp(lex, "-") == 0) {
        sign = -1;
        lexPos++;
    }
    lex = currentLexeme();
    if (!lex) { hasError = 1; return 0; }

    int val = 0;
    if (isNumber(lex)) {
        val = atoi(lex);
        lexPos++;
    }
    else if (isIdentifier(lex)) {
        val = getSymbolVal(lex);
        lexPos++;
    }
    else if (strcmp(lex, "(") == 0) {
        lexPos++;
        val = parseExpression();
        lex = currentLexeme();
        if (!lex || strcmp(lex, ")") != 0) {
            hasError = 1;
            return 0;
        }
        lexPos++;
    }
    else {
        hasError = 1;
        return 0;
    }
    return sign * val;
}

// <term> → <factor> { - <factor> }
static int parseTerm(void) {
    int acc = parseFactor();
    while (!hasError) {
        char *lex = currentLexeme();
        if (lex && strcmp(lex, "-") == 0) {
            lexPos++;
            int rhs = parseFactor();
            acc = acc - rhs;
        } else {
            break;
        }
    }
    return acc;
}

// <expr> → <term> { + <term> | * <term> }
static int parseExpression(void) {
    int acc = parseTerm();
    while (!hasError) {
        char *lex = currentLexeme();
        if (lex && (strcmp(lex, "+") == 0 || strcmp(lex, "*") == 0)) {
            char op = lex[0];
            lexPos++;
            int rhs = parseTerm();
            if (op == '+')    acc += rhs;
            else              acc *= rhs;
        } else {
            break;
        }
    }
    return acc;
}

// <statement> → <var> = <expr> ; | print <var> ;
static void parseStatement(void) {
    char *lex = currentLexeme();
    if (!lex) { hasError = 1; return; }

    if (strcmp(lex, "print") == 0) {
        lexPos++;
        lex = currentLexeme();
        if (!lex || !isIdentifier(lex)) {
            hasError = 1;
            return;
        }
        int v = getSymbolVal(lex);
        lexPos++;
        consumeLexeme(";");
        if (!hasError) {
            outputBuffer[outputCount++] = v;
        }
    }
    else if (isIdentifier(lex)) {
        char name[11];
        strncpy(name, lex, 10);
        name[10] = '\0';
        lexPos++;
        consumeLexeme("=");
        int v = parseExpression();
        consumeLexeme(";");
        if (!hasError) {
            assignSymbol(name, v);
        }
    }
    else {
        hasError = 1;
    }
}

// <program> → { <statement> }
static void parseProgram(void) {
    while (!hasError && lexPos < lexemeCount) {
        parseStatement();
    }
    if (lexPos != lexemeCount) {
        hasError = 1;
    }
}

// --- 메인 루프 ---
int main(void) {
    char line[MAX_INPUT_LEN];

    while (1) {
        printf(">> ");
        if (!fgets(line, sizeof(line), stdin))
            break;
        // 공백만 있으면 종료
        char *p = line;
        while (*p && isspace(*p)) p++;
        if (*p == '\0' || *p == '\n')
            break;

        // 초기화
        lexemeCount = lexPos = outputCount = symbolCount = hasError = 0;

        // 렉심 분리
        char *tok = strtok(line, " \t\n");
        while (tok && lexemeCount < MAX_LEXEMES) {
            lexemes[lexemeCount++] = tok;
            tok = strtok(NULL, " \t\n");
        }

        // 파싱·실행
        parseProgram();

        if (hasError) {
            printf("Syntax Error!\n");
        } else if (outputCount > 0) {
            for (int i = 0; i < outputCount; i++) {
                printf("%d", outputBuffer[i]);
                if (i + 1 < outputCount) printf(" ");
            }
            printf("\n");
        }
    }
    return 0;
}

