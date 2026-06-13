#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// --- DEBUG MACROS ---
#define DEBUG 0 // 디버그 출력을 켜려면 1, 끄려면 0으로 설정

#if DEBUG
#define DPRINTF(fmt, ...) \
    do { \
        fprintf(stderr, "D:%s:%d:%s(): " fmt, __FILE__, \
                __LINE__, __func__, ##__VA_ARGS__); \
        fprintf(stderr, "\n"); \
        fflush(stderr); \
    } while (0)

#define DPRINTF_TOKEN(msg_prefix) \
    do { \
        if (currentToken < numTokens && tokens[currentToken] != NULL) { \
            DPRINTF("%s - currentToken: %d, token: '%s', errorFlag: %d", msg_prefix, currentToken, tokens[currentToken], errorFlag); \
        } else { \
            DPRINTF("%s - currentToken: %d, token: (NULL or OOB), errorFlag: %d", msg_prefix, currentToken, errorFlag); \
        } \
    } while(0)
#else
#define DPRINTF(fmt, ...) ((void)0)
#define DPRINTF_TOKEN(msg_prefix) ((void)0)
#endif
// --- END DEBUG MACROS ---


#define MAX_TOKENS    512
#define MAX_TOKEN_LEN 32
#define MAX_VARS      100
#define MAX_LINE_LEN  1024

typedef struct {
    char name[11];
    int  value;
    int  declared;
} Var;

Var vars[MAX_VARS];
int varCount;

char *tokens[MAX_TOKENS];
int   numTokens;
int   currentToken;
int   errorFlag;

int printResults[MAX_TOKENS];
int printCount;

void parse_program_analysis();
void parse_statement_analysis();
void parse_program_execution();
void parse_statement_execution();
int  parse_aexpr();
int  parse_term();
int  parse_factor();
int  parse_bexpr();
void parse_declaration();

int check_spaces(const char *line) {
    DPRINTF("Entering");
    for (int i = 0; line[i]; i++) {
        if ((line[i]=='=' && line[i+1]=='=') ||
            (line[i]=='!' && line[i+1]=='=')) {
            if (i==0 || !isspace((unsigned char)line[i-1]) ||
                (line[i+2] == '\0' || !isspace((unsigned char)line[i+2]))) {
                DPRINTF("Space error around '==' or '!=' at index %d", i);
                DPRINTF("Exiting with error");
                return 0;
            }
            i++;
        }
        else if (strchr("()+-*/{};<>=", line[i])) {
            if (i==0 || !isspace((unsigned char)line[i-1]) ||
                (line[i+1] == '\0' || !isspace((unsigned char)line[i+1]))) {
                 DPRINTF("Space error around '%c' at index %d", line[i], i);
                 DPRINTF("Exiting with error");
                return 0;
            }
        }
    }
    DPRINTF("Exiting with success");
    return 1;
}

void tokenize(const char *line) {
    DPRINTF("Entering with line: \"%.*s...\"", 20, line); // Print first 20 chars
    numTokens = 0;
    const char *p = line;
    while (*p && numTokens < MAX_TOKENS) {
        if (isspace((unsigned char)*p)) {
            p++;
        }
        else if ((p[0]=='=' && p[1]=='=') || (p[0]=='!' && p[1]=='=')) {
            char buf[3] = {p[0], p[1], '\0'};
            tokens[numTokens++] = strdup(buf);
            DPRINTF("Tokenized: '%s'", buf);
            p += 2;
        }
        else if (strchr("()+-*/{};<>=", *p)) {
            char buf[2] = {*p, '\0'};
            tokens[numTokens++] = strdup(buf);
            DPRINTF("Tokenized: '%s'", buf);
            p++;
        }
        else if (isalpha((unsigned char)*p)) {
            char buf[MAX_TOKEN_LEN];
            int  i = 0;
            const char *start_p = p;
            while ((isalnum((unsigned char)*p) || *p=='_') && i < MAX_TOKEN_LEN-1) {
                buf[i++] = *p++;
            }
            buf[i] = '\0';
            tokens[numTokens++] = strdup(buf);
            DPRINTF("Tokenized identifier: '%s'", buf);
        }
        else if (isdigit((unsigned char)*p)) {
            char buf[MAX_TOKEN_LEN];
            int  i = 0;
             const char *start_p = p;
            while (isdigit((unsigned char)*p) && i < MAX_TOKEN_LEN-1) {
                buf[i++] = *p++;
            }
            buf[i] = '\0';
            tokens[numTokens++] = strdup(buf);
            DPRINTF("Tokenized number: '%s'", buf);
        }
        else {
            char buf[2] = {*p, '\0'};
            tokens[numTokens++] = strdup(buf);
            DPRINTF("Tokenized other: '%s'", buf);
            p++;
        }
    }
    if (numTokens >= MAX_TOKENS) {
        DPRINTF("WARNING: Max tokens reached.");
    }
    DPRINTF("Exiting, numTokens = %d", numTokens);
}

char *getToken() {
    // DPRINTF_TOKEN("getToken called"); // Too verbose for here, usually called by expect or DPRINTF_TOKEN
    if (currentToken < numTokens) {
        return tokens[currentToken];
    }
    DPRINTF("getToken: currentToken %d OOB (numTokens %d)", currentToken, numTokens);
    return NULL;
}

void advance() {
    if (errorFlag) { DPRINTF("advance: skipped due to errorFlag"); return; }
    if (currentToken < numTokens) {
        DPRINTF("Advancing from token %d ('%s')", currentToken, tokens[currentToken]);
        currentToken++;
        DPRINTF_TOKEN("advance: new state");
    } else {
        DPRINTF("advance: currentToken %d OOB (numTokens %d), not advancing", currentToken, numTokens);
    }
}

void expect(const char *s) {
    if (errorFlag) { DPRINTF("expect('%s'): skipped due to errorFlag", s); return; }
    DPRINTF_TOKEN("expect() called");
    char *t = getToken();
    if (!t || strcmp(t, s) != 0) {
        DPRINTF("ERROR FLAG SET: Expected '%s', got '%s'", s, t ? t : "NULL_TOKEN");
        errorFlag = 1;
    } else {
        DPRINTF("Expected '%s', got '%s' - OK.", s, t);
        advance();
    }
}

int findVar(const char *name) {
    // DPRINTF("findVar: Looking for '%s'", name); // Can be verbose
    for (int i = 0; i < varCount; i++)
        if (strcmp(vars[i].name, name) == 0) {
            // DPRINTF("findVar: Found '%s' at index %d, declared: %d", name, i, vars[i].declared);
            return i;
        }
    // DPRINTF("findVar: Did not find '%s'", name);
    return -1;
}

int isValidVar(const char *s) {
    if (!s) { DPRINTF("isValidVar: NULL string"); return 0; }
    int L = strlen(s);
    if (L < 1 || L > 10) { DPRINTF("isValidVar '%s': Length %d out of range [1,10]", s, L); return 0; }
    for (int i = 0; i < L; i++)
        if (!islower((unsigned char)s[i])) {
            DPRINTF("isValidVar '%s': Non-lowercase char '%c' at index %d", s, s[i], i);
            return 0;
        }
    // DPRINTF("isValidVar '%s': OK", s);
    return 1;
}

void declareVar(const char *name) {
    DPRINTF_TOKEN("declareVar entry");
    DPRINTF("declareVar: Attempting to declare '%s'", name);
    if (errorFlag) { DPRINTF("declareVar: skipped due to errorFlag"); return; }
    if (findVar(name) >= 0) {
        DPRINTF("declareVar: Variable '%s' already declared. Ignoring.", name);
        // errorFlag = 1; DPRINTF("ERROR FLAG SET: Variable '%s' re-declared.", name); // If re-declaration is an error
        return;
    }
    if (varCount >= MAX_VARS) {
        DPRINTF("ERROR FLAG SET: Max variables (%d) reached. Cannot declare '%s'.", MAX_VARS, name);
        errorFlag = 1;
        return;
    }
    strncpy(vars[varCount].name, name, 10);
    vars[varCount].name[10] = '\0';
    vars[varCount].value    = 0;
    vars[varCount].declared = 1;
    DPRINTF("declareVar: Declared '%s' as var %d, value %d, declared %d", vars[varCount].name, varCount, vars[varCount].value, vars[varCount].declared);
    varCount++;
    DPRINTF("declareVar: Exiting, varCount = %d", varCount);
}

int getVarValue(const char *name) {
    DPRINTF("getVarValue: Attempting to get value of '%s'", name);
    if (errorFlag) { DPRINTF("getVarValue: skipped due to errorFlag"); return 0; }
    int idx = findVar(name);
    if (idx < 0 || !vars[idx].declared) {
        DPRINTF("ERROR FLAG SET: Variable '%s' not found or not declared for getVarValue.", name);
        errorFlag = 1;
        return 0;
    }
    DPRINTF("getVarValue: Value of '%s' is %d", name, vars[idx].value);
    return vars[idx].value;
}

void setVarValue(const char *name, int v) {
    DPRINTF_TOKEN("setVarValue entry");
    DPRINTF("setVarValue: Attempting to set '%s' to %d", name, v);
    if (errorFlag) { DPRINTF("setVarValue: skipped due to errorFlag"); return; }
    int idx = findVar(name);
    if (idx < 0 || !vars[idx].declared) {
        DPRINTF("ERROR FLAG SET: Variable '%s' not found or not declared for setVarValue.", name);
        errorFlag = 1;
        return;
    }
    vars[idx].value = v;
    DPRINTF("setVarValue: Set '%s' to %d. var idx %d", name, v, idx);
}

void parse_declaration() {
    DPRINTF_TOKEN("Entering");
    if (errorFlag) { DPRINTF("Exiting early due to errorFlag"); return; }
    expect("integer");
    if (errorFlag) { DPRINTF("Exiting after expect 'integer' failed"); return; }
    
    char *t = getToken();
    if (!t) { DPRINTF("ERROR FLAG SET: getToken() returned NULL when expecting variable name."); errorFlag = 1; DPRINTF("Exiting"); return;}
    if (!isValidVar(t)) {
        DPRINTF("ERROR FLAG SET: Invalid variable name '%s'", t);
        errorFlag = 1; DPRINTF("Exiting"); return;
    }
    char name_buf[11];
    strncpy(name_buf, t, 10); name_buf[10] = '\0';
    DPRINTF("Variable name to declare: '%s'", name_buf);
    advance();
    expect(";");
    if (errorFlag) { DPRINTF("Exiting after expect ';' failed"); return; }
    
    if (!errorFlag) { // Check errorFlag again before calling declareVar
        declareVar(name_buf);
    }
    DPRINTF_TOKEN("Exiting");
}

int parse_factor() {
    DPRINTF_TOKEN("Entering");
    if (errorFlag) { DPRINTF("Exiting early due to errorFlag"); return 0; }
    int sign = 1;
    char *t = getToken();

    if (t && strcmp(t, "-") == 0) {
        DPRINTF("Unary minus found");
        sign = -1; 
        advance();
        t = getToken(); 
    }
    
    if (!t) { DPRINTF("ERROR FLAG SET: getToken() returned NULL after potential unary minus."); errorFlag = 1; DPRINTF("Exiting"); return 0; }

    int v = 0;
    DPRINTF("Current token for factor: '%s'", t);
    if (isdigit((unsigned char)t[0])) {
        if (strlen(t) > 10) { DPRINTF("ERROR FLAG SET: Number '%s' too long.", t); errorFlag = 1; DPRINTF("Exiting"); return 0;}
        v = atoi(t); 
        DPRINTF("Parsed number: %d", v);
        advance();
    }
    else if (isValidVar(t)) {
        DPRINTF("Variable found: '%s'", t);
        v = getVarValue(t); 
        if (errorFlag) { DPRINTF("Exiting after getVarValue failed for '%s'", t); return 0; }
        advance();
    }
    else if (strcmp(t, "(") == 0) {
        DPRINTF("Opening parenthesis found");
        advance();
        v = parse_aexpr();
        if (errorFlag) { DPRINTF("Exiting after parse_aexpr in factor failed"); return 0; }
        expect(")");
        if (errorFlag) { DPRINTF("Exiting after expect ')' in factor failed"); return 0; }
    }
    else {
        DPRINTF("ERROR FLAG SET: Unexpected token '%s' in factor.", t);
        errorFlag = 1;
    }
    DPRINTF("Exiting, value: %d, sign: %d, result: %d", v, sign, sign * v);
    return sign * v;
}

int parse_term() {
    DPRINTF_TOKEN("Entering");
    if (errorFlag) { DPRINTF("Exiting early due to errorFlag"); return 0; }
    int v = parse_factor();
    if (errorFlag) { DPRINTF("Exiting after parse_factor in term failed"); return 0; }

    char *nextToken = getToken();
    while (!errorFlag && nextToken && strcmp(nextToken, "*") == 0) {
        DPRINTF("Multiplication found");
        advance();
        int factor_val = parse_factor();
        if (errorFlag) { DPRINTF("Exiting after parse_factor in term (multiplication) failed"); return 0; }
        v *= factor_val;
        DPRINTF("After multiplication, term value: %d", v);
        nextToken = getToken();
    }
    DPRINTF("Exiting, value: %d", v);
    return v;
}

int parse_aexpr() {
    DPRINTF_TOKEN("Entering");
    if (errorFlag) { DPRINTF("Exiting early due to errorFlag"); return 0; }
    int v = parse_term();
    if (errorFlag) { DPRINTF("Exiting after parse_term in aexpr failed"); return 0; }

    char *nextToken = getToken();
    while (!errorFlag && nextToken && (strcmp(nextToken, "+") == 0 || strcmp(nextToken, "-") == 0)) {
        char op_char = nextToken[0];
        DPRINTF("'%c' operation found", op_char);
        advance();
        int term_val = parse_term();
        if (errorFlag) { DPRINTF("Exiting after parse_term in aexpr (add/sub) failed"); return 0; }
        if (op_char == '+') v += term_val;
        else v -= term_val;
        DPRINTF("After '%c', aexpr value: %d", op_char, v);
        nextToken = getToken();
    }
    DPRINTF("Exiting, value: %d", v);
    return v;
}

int parse_bexpr() {
    DPRINTF_TOKEN("Entering");
    if (errorFlag) { DPRINTF("Exiting early due to errorFlag"); return 0; }

    char *l_token = getToken();
    if (!l_token) { DPRINTF("ERROR FLAG SET: getToken() returned NULL for LHS of bexpr."); errorFlag = 1; DPRINTF("Exiting"); return 0;}
    if (!isValidVar(l_token)) {
        DPRINTF("ERROR FLAG SET: Invalid LHS variable '%s' in bexpr.", l_token);
        errorFlag = 1; DPRINTF("Exiting"); return 0;
    }
    int left_val = getVarValue(l_token);
    if (errorFlag) { DPRINTF("Exiting after getVarValue for LHS ('%s') in bexpr failed", l_token); return 0; }
    DPRINTF("LHS of bexpr: '%s' = %d", l_token, left_val);
    advance();

    char *op_token = getToken();
    if (!op_token ||
        (strcmp(op_token, "==") != 0 && strcmp(op_token, "!=") != 0 &&
         strcmp(op_token, "<")  != 0 && strcmp(op_token, ">")  != 0)) {
        DPRINTF("ERROR FLAG SET: Invalid relational operator '%s' in bexpr.", op_token ? op_token : "NULL_TOKEN");
        errorFlag = 1; DPRINTF("Exiting"); return 0;
    }
    DPRINTF("Relational operator: '%s'", op_token);
    char op_str_buf[3]; strncpy(op_str_buf, op_token, 2); op_str_buf[2] = '\0'; // For printing
    advance();

    char *r_token = getToken();
    if (!r_token) { DPRINTF("ERROR FLAG SET: getToken() returned NULL for RHS of bexpr."); errorFlag = 1; DPRINTF("Exiting"); return 0;}
    if (!isValidVar(r_token)) {
        DPRINTF("ERROR FLAG SET: Invalid RHS variable '%s' in bexpr.", r_token);
        errorFlag = 1; DPRINTF("Exiting"); return 0;
    }
    int right_val = getVarValue(r_token);
    if (errorFlag) { DPRINTF("Exiting after getVarValue for RHS ('%s') in bexpr failed", r_token); return 0; }
    DPRINTF("RHS of bexpr: '%s' = %d", r_token, right_val);
    advance();

    int result = 0;
    if (strcmp(op_str_buf, "==") == 0) result = (left_val == right_val);
    else if (strcmp(op_str_buf, "!=") == 0) result = (left_val != right_val);
    else if (strcmp(op_str_buf, "<" ) == 0) result = (left_val <  right_val);
    else if (strcmp(op_str_buf, ">" ) == 0) result = (left_val >  right_val);
    
    DPRINTF("Exiting, bexpr result: %d (%d %s %d)", result, left_val, op_str_buf, right_val);
    return result;
}

void parse_statement_analysis() {
    DPRINTF_TOKEN("Entering");
    if (errorFlag) { DPRINTF("Exiting early due to errorFlag"); return; }
    char *t = getToken();
    if (!t) { DPRINTF("ERROR FLAG SET: No token for statement."); errorFlag = 1; DPRINTF("Exiting"); return; }
    DPRINTF("Analyzing statement starting with: '%s'", t);

    if (strcmp(t, "print") == 0) {
        DPRINTF("Analysis: print statement");
        advance();
        parse_aexpr();
        expect(";");
    }
    else if (strcmp(t, "while") == 0) {
        DPRINTF("Analysis: while statement");
        advance(); expect("(");
        if (errorFlag) {DPRINTF("Exiting while analysis due to error in condition open"); return;}
        parse_bexpr();
        if (errorFlag) {DPRINTF("Exiting while analysis due to error in bexpr"); return;}
        expect(")"); expect("do"); expect("{");
        if (errorFlag) {DPRINTF("Exiting while analysis due to error in structure"); return;}
        
        DPRINTF("Analysis: entering while block");
        while (!errorFlag && getToken() && strcmp(getToken(), "}") != 0) {
            DPRINTF_TOKEN("Analysis: next statement in while block");
            parse_statement_analysis();
            if (errorFlag) { DPRINTF("Error in while block statement, breaking analysis of block."); break; }
        }
        DPRINTF("Analysis: exited while block loop");
        expect("}"); expect(";");
    }
    else if (strcmp(t, "if") == 0) {
        DPRINTF("Analysis: if statement");
        advance(); expect("(");
        if (errorFlag) {DPRINTF("Exiting if analysis due to error in condition open"); return;}
        parse_bexpr();
        if (errorFlag) {DPRINTF("Exiting if analysis due to error in bexpr"); return;}
        expect(")"); expect("{");
        if (errorFlag) {DPRINTF("Exiting if analysis due to error in then block open"); return;}

        DPRINTF("Analysis: entering then block");
        while (!errorFlag && getToken() && strcmp(getToken(), "}") != 0) {
            DPRINTF_TOKEN("Analysis: next statement in then block");
            parse_statement_analysis();
            if (errorFlag) { DPRINTF("Error in then block statement, breaking analysis of block."); break; }
        }
        DPRINTF("Analysis: exited then block loop");
        expect("}"); 
        if (errorFlag) {DPRINTF("Exiting if analysis due to error in then block close"); return;}
        expect("else"); expect("{");
        if (errorFlag) {DPRINTF("Exiting if analysis due to error in else block open"); return;}
        
        DPRINTF("Analysis: entering else block");
        while (!errorFlag && getToken() && strcmp(getToken(), "}") != 0) {
            DPRINTF_TOKEN("Analysis: next statement in else block");
            parse_statement_analysis();
            if (errorFlag) { DPRINTF("Error in else block statement, breaking analysis of block."); break; }
        }
        DPRINTF("Analysis: exited else block loop");
        expect("}"); expect(";");
    }
    else if (isValidVar(t)) {
        DPRINTF("Analysis: assignment statement for var '%s'", t);
        char name_buf[11];
        strncpy(name_buf, t, 10); name_buf[10] = '\0';
        advance(); 
        expect("=");
        if (errorFlag) {DPRINTF("Exiting assignment analysis due to error before RHS"); return;}
        parse_aexpr(); 
        if (errorFlag) {DPRINTF("Exiting assignment analysis due to error in RHS aexpr"); return;}
        expect(";");
        if (!errorFlag) { 
            int idx = findVar(name_buf);
            if (idx < 0 || !vars[idx].declared) {
                DPRINTF("ERROR FLAG SET: LHS variable '%s' not declared in assignment (analysis).", name_buf);
                errorFlag = 1;
            } else {
                DPRINTF("Analysis: LHS var '%s' confirmed declared.", name_buf);
            }
        }
    }
    else {
        DPRINTF("ERROR FLAG SET: Unknown statement type starting with '%s'", t);
        errorFlag = 1;
    }
    DPRINTF_TOKEN("Exiting");
}

void parse_program_analysis() {
    DPRINTF_TOKEN("Entering");
    while (!errorFlag && getToken() && strcmp(getToken(), "integer") == 0) {
        DPRINTF_TOKEN("Next is integer declaration (analysis)");
        parse_declaration();
    }
    if(errorFlag) {DPRINTF("Exiting after declarations due to error"); return;}

    while (!errorFlag && getToken() && currentToken < numTokens) {
        DPRINTF_TOKEN("Next is statement (analysis)");
        parse_statement_analysis();
    }
    if(errorFlag) {DPRINTF("Exiting after statements due to error"); return;}
    
    if (!errorFlag && currentToken != numTokens) {
         DPRINTF("ERROR FLAG SET: Not all tokens consumed in analysis. currentToken=%d, numTokens=%d", currentToken, numTokens);
         errorFlag = 1;
    }
    DPRINTF("Exiting, errorFlag=%d", errorFlag);
}


int find_block_closing_brace_index(int contentStartIdx) {
    DPRINTF("find_block_closing_brace_index: Starting scan from index %d ('%s')", contentStartIdx, tokens[contentStartIdx] ? tokens[contentStartIdx] : "OOB");
    int p = contentStartIdx;
    int depth = 1; 
    while (p < numTokens) {
        if (tokens[p] == NULL) { 
            DPRINTF("ERROR FLAG SET: NULL token encountered in find_block_closing_brace_index at p=%d", p);
            errorFlag = 1; return -1; 
        }
        DPRINTF("Scanning token '%s' at index %d, depth %d", tokens[p], p, depth);
        if (strcmp(tokens[p], "{") == 0) {
            depth++;
            DPRINTF("Found '{', new depth %d", depth);
        } else if (strcmp(tokens[p], "}") == 0) {
            depth--;
            DPRINTF("Found '}', new depth %d", depth);
            if (depth == 0) {
                DPRINTF("Matching '}' found at index %d", p);
                return p; 
            }
        }
        p++;
    }
    DPRINTF("ERROR FLAG SET: No matching '}' found. Scan ended at p=%d, depth=%d", p, depth);
    errorFlag = 1; 
    return -1; 
}

void parse_statement_execution() {
    DPRINTF_TOKEN("Entering");
    if (errorFlag) { DPRINTF("Exiting early due to errorFlag"); return; }
    char *t = getToken();
    if (!t) { DPRINTF("ERROR FLAG SET: No token for statement."); errorFlag = 1; DPRINTF("Exiting"); return; }
    DPRINTF("Executing statement starting with: '%s'", t);

    if (strcmp(t, "print") == 0) {
        DPRINTF("Execution: print statement");
        advance();
        int v = parse_aexpr();
        expect(";");
        if (!errorFlag && printCount < MAX_TOKENS) {
            printResults[printCount++] = v;
            DPRINTF("Stored %d for printing. printCount = %d", v, printCount);
        } else if (!errorFlag) { 
            DPRINTF("ERROR FLAG SET: Too many prints or other error.");
            errorFlag = 1; 
        }
    }
    else if (strcmp(t, "while") == 0) {
        DPRINTF("Execution: while statement");
        advance(); expect("(");
        if(errorFlag) { DPRINTF("Exiting while exec: error in 'while ('"); return; }
        int condPos = currentToken; 

        int p_scan = condPos;
        int depth_scan = 1;
        while(p_scan < numTokens && depth_scan > 0){
            if (tokens[p_scan]==NULL) {DPRINTF("ERROR FLAG SET: NULL token in while cond scan"); errorFlag=1; return;}
            if(strcmp(tokens[p_scan], "(") == 0) depth_scan++;
            else if(strcmp(tokens[p_scan], ")") == 0) depth_scan--;
            if(depth_scan == 0) break;
            p_scan++;
        }
        if(depth_scan != 0 || p_scan >= numTokens){ DPRINTF("ERROR FLAG SET: Mismatched '()' in while condition"); errorFlag = 1; return; }
        int condEndParenPos = p_scan; 
        DPRINTF("While condition ends at token index %d ('%s')", condEndParenPos, tokens[condEndParenPos]);

        int doPos = condEndParenPos + 1;
        if(doPos >= numTokens || strcmp(tokens[doPos], "do") != 0) { DPRINTF("ERROR FLAG SET: Expected 'do', got '%s'", tokens[doPos]?tokens[doPos]:"NULL"); errorFlag = 1; return; }
        DPRINTF("'do' found at index %d", doPos);

        int bodyOpenBracePos = doPos + 1;
        if(bodyOpenBracePos >= numTokens || strcmp(tokens[bodyOpenBracePos], "{") != 0) { DPRINTF("ERROR FLAG SET: Expected '{' for while body, got '%s'", tokens[bodyOpenBracePos]?tokens[bodyOpenBracePos]:"NULL"); errorFlag = 1; return; }
        DPRINTF("While body open '{' at index %d", bodyOpenBracePos);
        
        int bodyContentStartPos = bodyOpenBracePos + 1;
        int bodyCloseBracePos = find_block_closing_brace_index(bodyContentStartPos);
        if(bodyCloseBracePos == -1 || errorFlag){ DPRINTF("ERROR FLAG SET: Mismatched '{}' in while body or error from find_block_closing_brace_index"); if(!errorFlag) errorFlag=1; return; }
        DPRINTF("While body close '}' at index %d", bodyCloseBracePos);

        int finalSemicolonPos = bodyCloseBracePos + 1;
        if(finalSemicolonPos >= numTokens || strcmp(tokens[finalSemicolonPos], ";") != 0) { DPRINTF("ERROR FLAG SET: Expected ';' after while body, got '%s'", tokens[finalSemicolonPos]?tokens[finalSemicolonPos]:"NULL"); errorFlag = 1; return; }
        DPRINTF("While final ';' at index %d", finalSemicolonPos);

        int iteration_count = 0;
        while(!errorFlag){
            DPRINTF("While loop iteration %d", ++iteration_count);
            currentToken = condPos; 
            DPRINTF_TOKEN("While: Evaluating condition at");
            int c = parse_bexpr(); 
            DPRINTF("While condition evaluated to %d. currentToken after bexpr: %d ('%s')", c, currentToken, getToken()?getToken():"NULL");
            
            if(errorFlag) { DPRINTF("Error during while condition evaluation."); break;}
            if(!c) { DPRINTF("While condition false. Exiting loop."); break; }

            DPRINTF("While condition true. Executing body.");
            currentToken = bodyContentStartPos; 
            DPRINTF_TOKEN("While: Start of body execution at");
            while(!errorFlag && currentToken < bodyCloseBracePos){
                DPRINTF_TOKEN("While: Next statement in body at");
                parse_statement_execution();
            }
            if(errorFlag) { DPRINTF("Error during while body execution."); break; } 
            DPRINTF("While body iteration finished. currentToken: %d ('%s')", currentToken, getToken()?getToken():"NULL");
        }
        if (errorFlag && iteration_count > 0) { DPRINTF("Exiting while execution due to error within loop or condition."); return; }
        
        DPRINTF("While loop finished. Setting currentToken to after ';'");
        currentToken = finalSemicolonPos + 1; 
        DPRINTF_TOKEN("While: Exiting at");
    }
    else if (strcmp(t, "if") == 0) {
        DPRINTF("Execution: if statement");
        advance(); 
        expect("("); if(errorFlag) { DPRINTF("Exiting if exec: error in 'if ('"); return; }
        
        DPRINTF_TOKEN("If: Evaluating condition at");
        int cond = parse_bexpr(); 
        DPRINTF("If condition evaluated to %d. currentToken after bexpr: %d ('%s')", cond, currentToken, getToken()?getToken():"NULL");
        if(errorFlag) { DPRINTF("Exiting if exec: error in bexpr"); return; }
        
        expect(")"); 
        if(errorFlag) { DPRINTF("Exiting if exec: error after ')' of condition"); return; }

        expect("{"); // Consumes '{' of then-block
        if(errorFlag) { DPRINTF("Exiting if exec: error expecting '{' for then block"); return; }
        int then_content_start_idx = currentToken;
        DPRINTF_TOKEN("If: then_content_start_idx at");
        int then_closing_brace_idx = find_block_closing_brace_index(then_content_start_idx);
        if (then_closing_brace_idx == -1 || errorFlag) { DPRINTF("ERROR FLAG SET: Mismatched '{}' in then block or error from find_block_closing_brace_index"); if(!errorFlag) errorFlag=1; return; }
        DPRINTF("If: then_closing_brace_idx at %d ('%s')", then_closing_brace_idx, tokens[then_closing_brace_idx]);

        if (!errorFlag && cond) { 
            DPRINTF("If condition true. Executing then-block.");
            currentToken = then_content_start_idx;
            DPRINTF_TOKEN("If: Start of then-block execution at");
            while (!errorFlag && currentToken < then_closing_brace_idx) {
                DPRINTF_TOKEN("If: Next statement in then-block at");
                parse_statement_execution(); 
            }
             if (errorFlag) { DPRINTF("Error during then-block execution."); return; }
        } else if (!errorFlag) {
             DPRINTF("If condition false. Skipping then-block.");
        }

        if (errorFlag) return; 
        currentToken = then_closing_brace_idx; 
        DPRINTF_TOKEN("If: Positioned at then-block '}' at");
        expect("}"); 
        if(errorFlag) { DPRINTF("Exiting if exec: error expecting '}' for then block"); return; }

        expect("else");
        if(errorFlag) { DPRINTF("Exiting if exec: error expecting 'else'"); return; }
        expect("{"); 
        if(errorFlag) { DPRINTF("Exiting if exec: error expecting '{' for else block"); return; }
        int else_content_start_idx = currentToken;
        DPRINTF_TOKEN("If: else_content_start_idx at");
        int else_closing_brace_idx = find_block_closing_brace_index(else_content_start_idx);
        if (else_closing_brace_idx == -1 || errorFlag) { DPRINTF("ERROR FLAG SET: Mismatched '{}' in else block or error from find_block_closing_brace_index"); if(!errorFlag) errorFlag=1; return; }
        DPRINTF("If: else_closing_brace_idx at %d ('%s')", else_closing_brace_idx, tokens[else_closing_brace_idx]);
        
        if (!errorFlag && !cond) { 
            DPRINTF("If condition was false. Executing else-block.");
            currentToken = else_content_start_idx;
            DPRINTF_TOKEN("If: Start of else-block execution at");
            while (!errorFlag && currentToken < else_closing_brace_idx) {
                DPRINTF_TOKEN("If: Next statement in else-block at");
                parse_statement_execution();
            }
            if (errorFlag) { DPRINTF("Error during else-block execution."); return; }
        } else if (!errorFlag) {
            DPRINTF("If condition was true. Skipping else-block.");
        }
        
        if (errorFlag) return;
        currentToken = else_closing_brace_idx; 
        DPRINTF_TOKEN("If: Positioned at else-block '}' at");
        expect("}"); 
        if(errorFlag) { DPRINTF("Exiting if exec: error expecting '}' for else block"); return; }
        
        expect(";");
        DPRINTF_TOKEN("If: Exiting at");
    }
    else if (isValidVar(t)) { 
        DPRINTF("Execution: assignment statement for var '%s'", t);
        char name_buf[11];
        strncpy(name_buf, t, 10); name_buf[10] = '\0';
        advance();
        expect("=");
        if(errorFlag) { DPRINTF("Exiting assignment exec: error before RHS"); return; }
        int v = parse_aexpr();
        if(errorFlag) { DPRINTF("Exiting assignment exec: error in RHS aexpr"); return; }
        expect(";");
        if (!errorFlag)
            setVarValue(name_buf, v);
    }
    else {
        DPRINTF("ERROR FLAG SET: Unknown statement type starting with '%s'", t);
        errorFlag = 1;
    }
    DPRINTF_TOKEN("Exiting");
}

void parse_program_execution() {
    DPRINTF_TOKEN("Entering");
    while (!errorFlag && getToken() && strcmp(getToken(), "integer") == 0) {
        DPRINTF_TOKEN("Next is integer declaration (execution)");
        parse_declaration();
    }
     if(errorFlag) {DPRINTF("Exiting after declarations due to error"); return;}

    while (!errorFlag && getToken() && currentToken < numTokens ) {
        DPRINTF_TOKEN("Next is statement (execution)");
        parse_statement_execution();
    }
    if(errorFlag) {DPRINTF("Exiting after statements due to error"); return;}

    if (!errorFlag && currentToken != numTokens) {
         DPRINTF("ERROR FLAG SET: Not all tokens consumed in execution. currentToken=%d, numTokens=%d", currentToken, numTokens);
         errorFlag = 1;
    }
    DPRINTF("Exiting, errorFlag=%d", errorFlag);
}

int main() {
    DPRINTF("Interpreter started.");
    char line[MAX_LINE_LEN];
    while (1) {
        printf(">> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) { DPRINTF("fgets returned NULL (EOF or error). Exiting."); break;}

        char *p = line;
        while (*p && isspace((unsigned char)*p)) p++; 
        if (*p == '\0' || *p == '\n') { 
            DPRINTF("Empty line input. Terminating program.");
            break; 
        }
        DPRINTF("Read line: \"%.*s...\"", (int)strcspn(line, "\n"), line);


        if (!check_spaces(line)) {
            printf("Syntax Error!\n");
            DPRINTF("Syntax Error reported due to check_spaces failure.");
            // No tokens to free yet for this line as tokenize wasn't called.
            continue;
        }
        
        // Free old tokens before new tokenization for the current line
        for (int i = 0; i < numTokens; i++) {
            if (tokens[i]) free(tokens[i]);
            tokens[i] = NULL;
        }
        numTokens = 0;
        tokenize(line);
        DPRINTF("Tokenization complete. numTokens = %d", numTokens);
        
        if (numTokens == 0 && strlen(p) > 0) { // p points to first non-space char
             DPRINTF("Line not empty but tokenization resulted in 0 tokens. This might be an issue.");
             // This case usually means only spaces were in the line, which should have been caught by empty line check.
             // Or an issue in tokenizer not creating tokens for valid input.
             // For robustness, can treat as syntax error or continue.
             // printf("Syntax Error!\n"); 
             // continue;
        }
        if (numTokens == 0) { // If truly no tokens (e.g. line of only spaces that wasn't caught as "empty to terminate")
            DPRINTF("No tokens produced, skipping parsing for this line.");
            continue;
        }

        DPRINTF("--- Starting Analysis Pass ---");
        currentToken = 0;
        errorFlag = 0;
        varCount = 0; 
        parse_program_analysis();
        DPRINTF("--- Analysis Pass Finished. errorFlag = %d ---", errorFlag);
        
        int analysis_error = errorFlag;

        if (analysis_error) {
            printf("Syntax Error!\n");
            DPRINTF("Syntax Error reported after Analysis Pass.");
        } else {
            DPRINTF("--- Starting Execution Pass ---");
            currentToken = 0;
            errorFlag = 0;
            varCount = 0;   
            printCount = 0; 

            parse_program_execution();
            DPRINTF("--- Execution Pass Finished. errorFlag = %d, printCount = %d ---", errorFlag, printCount);

            if (errorFlag) {
                printf("Syntax Error!\n");
                DPRINTF("Syntax Error reported after Execution Pass.");
            } else if (printCount > 0) {
                DPRINTF("Printing %d results.", printCount);
                for (int i = 0; i < printCount; i++) {
                    printf("%d", printResults[i]);
                    if (i + 1 < printCount) printf(" ");
                }
                printf("\n");
            } else {
                DPRINTF("No output to print.");
            }
        }

        DPRINTF("Freeing tokens for the current line.");
        for (int i = 0; i < numTokens; i++) {
            if (tokens[i]) free(tokens[i]);
            tokens[i] = NULL;
        }
        numTokens = 0; 
        DPRINTF("--- End of processing for current input line ---");
    }
    DPRINTF("Interpreter terminated.");
    // Final cleanup if loop broke with tokens allocated (e.g. via Ctrl+D with pending tokens)
    for (int i = 0; i < numTokens; i++) {
        if (tokens[i]) free(tokens[i]);
        tokens[i] = NULL;
    }
    return 0;
}

