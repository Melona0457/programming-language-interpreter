import sys

# --- 전역 변수 및 상태 ---
tokens = []
current_token_idx = 0
num_tokens = 0
error_flag = False

# 심볼 테이블 (변수 저장용)
# 각 변수는 {'name': str, 'value': int, 'declared': bool} 형태의 딕셔너리
variables = []

# print 결과 저장
print_results = []

# 상수 정의 (C의 #define 대체)
MAX_TOKEN_LEN = 32 # 파이썬에서는 문자열 길이에 직접적인 제한은 없지만, 유효성 검사용으로 남겨둘 수 있음
MAX_VARS = 100     # 최대 변수 개수

# --- 변수 클래스 (C의 Var 구조체 대체) ---
class Var:
    def __init__(self, name, value=0, declared=False):
        self.name = name
        self.value = value
        self.declared = declared

    def __repr__(self):
        return f"Var(name='{self.name}', value={self.value}, declared={self.declared})"

# --- 공백 검사 함수 ---
def check_spaces(line):
    i = 0
    line_len = len(line)
    while i < line_len:
        # ==, !=와 같은 두 글자 연산자
        if i + 1 < line_len and line[i:i+2] in ("==", "!="):
            # 앞 공백 검사
            if i == 0 or not line[i-1].isspace():
                return False
            # 뒤 공백 검사
            if i + 2 >= line_len or not line[i+2].isspace():
                return False
            i += 1 # 다음 문자 건너뛰기 (이미 2글자짜리 연산자의 일부로 확인됨)
        # 한 글자 연산자/구분자 확인
        elif line[i] in "()+-*/{};<>=":
            # 앞 공백 검사
            if i == 0 or not line[i-1].isspace():
                return False
            # 뒤 공백 검사 (문자열 끝이 아니고, 다음 문자가 공백이어야 함)
            if i + 1 >= line_len or not line[i+1].isspace():
                return False
        i += 1
    return True

# --- 토크나이저 ---
def tokenize(line):
    global tokens, num_tokens
    tokens = []
    i = 0
    line_len = len(line)
    while i < line_len:
        char = line[i]
        if char.isspace():
            i += 1
            continue

        # 2글자 연산자: ==, !=
        if i + 1 < line_len and line[i:i+2] in ("==", "!="):
            tokens.append(line[i:i+2])
            i += 2
            continue

        # 1글자 연산자/구분자
        if char in "()+-*/{};<>=":
            tokens.append(char)
            i += 1
            continue

        # 숫자
        if char.isdigit():
            num_str = ""
            while i < line_len and line[i].isdigit():
                num_str += line[i]
                i += 1
            if len(num_str) > 10: # 숫자 길이 제한
                global error_flag
                error_flag = True 
                # 토큰화 중단 또는 오류 토큰 추가 등의 처리가 필요할 수 있으나,
                # C 코드에서는 이 단계에서 명시적 오류 처리가 없었으므로 일단 값만 추가
            tokens.append(num_str)
            continue
            
        # 식별자 (변수명, 키워드)
        if char.isalpha():
            ident_str = ""
            while i < line_len and (line[i].isalnum() or line[i] == '_'): # C의 isalnum + '_'
                ident_str += line[i]
                i += 1
            if len(ident_str) > 10: # 식별자 길이 제한
                # error_flag = True # 길이 초과 시 오류 처리 (명세에 따름)
                # C 코드에서는 이 부분에서 길이 초과에 대한 명시적 오류 처리가 토크나이저에 없음. isValidVar에서 처리.
                pass # isValidVar에서 길이 체크
            tokens.append(ident_str)
            continue
        
        # 알 수 없는 문자 (오류 처리 가능)
        # error_flag = True
        # print(f"Syntax Error: Unknown character '{char}'")
        # return # 또는 오류 토큰을 추가하고 계속 진행할 수 있음
        # C 코드는 알수없는 문자도 일단 토큰화함
        tokens.append(char)
        i += 1


    num_tokens = len(tokens)


# --- 토큰 접근 헬퍼 ---
def get_token():
    if current_token_idx < num_tokens:
        return tokens[current_token_idx]
    return None

def advance():
    global current_token_idx
    if current_token_idx < num_tokens:
        current_token_idx += 1

def expect(s):
    global error_flag
    if error_flag:
        return
    token = get_token()
    if token != s:
        error_flag = True
    else:
        advance()

# --- 심볼 테이블 관리 함수 ---
def find_var(name):
    for i, var_obj in enumerate(variables):
        if var_obj.name == name:
            return i
    return -1

def is_valid_var(s):
    if not s: return False
    if not (1 <= len(s) <= 10):
        return False
    # EBNF는 alphabet { alphabet } 이므로, 모두 소문자 알파벳이어야 함
    # C 코드에서는 islower()만 검사. (숫자나 '_'는 허용 안 함)
    if not s.islower() or not s.isalpha(): # C코드의 isValidVar는 islower만 검사
        # 더 정확히는 EBNF: <alphabet> { <alphabet> } 이므로, isalpha() and islower() 가 더 적합
        is_all_alpha = all('a' <= char <= 'z' for char in s)
        if not is_all_alpha:
            return False
    return True


def declare_var(name):
    global error_flag, variables
    if error_flag: return

    if find_var(name) != -1:
        # C 코드는 중복 선언 무시. 명세에 따라 오류 처리 가능.
        # error_flag = True # Syntax Error! if re-declaration is an error
        return
    
    if len(variables) >= MAX_VARS:
        error_flag = True # Too many variables
        return
    
    variables.append(Var(name=name, value=0, declared=True))

def get_var_value(name):
    global error_flag
    if error_flag: return 0
    
    idx = find_var(name)
    if idx == -1 or not variables[idx].declared:
        error_flag = True
        return 0 # Return dummy value
    return variables[idx].value

def set_var_value(name, value):
    global error_flag
    if error_flag: return

    idx = find_var(name)
    if idx == -1 or not variables[idx].declared:
        error_flag = True
        return
    variables[idx].value = value

# --- 파서 함수들 ---

def parse_factor():
    global error_flag, current_token_idx
    if error_flag: return 0
    
    sign = 1
    token = get_token()

    if token == "-":
        sign = -1
        advance()
        token = get_token()

    if token is None:
        error_flag = True
        return 0

    val = 0
    if token.isdigit() or (token.startswith('-') and token[1:].isdigit()): # 음수 숫자도 고려
        if len(token.lstrip('-')) > 10 : # 숫자 길이 제한 (부호 제외)
             error_flag = True; return 0
        try:
            val = int(token)
        except ValueError:
            error_flag = True; return 0
        advance()
    elif is_valid_var(token):
        val = get_var_value(token) # undeclared check inside
        if error_flag: return 0
        advance()
    elif token == "(":
        advance()
        val = parse_aexpr()
        if error_flag: return 0
        expect(")")
    else:
        error_flag = True
    
    return sign * val

def parse_term():
    if error_flag: return 0
    val = parse_factor()
    if error_flag: return 0
    
    while not error_flag and get_token() == "*":
        advance()
        factor_val = parse_factor()
        if error_flag: return 0
        val *= factor_val
    return val

def parse_aexpr():
    if error_flag: return 0
    val = parse_term()
    if error_flag: return 0

    while not error_flag:
        op = get_token()
        if op == "+":
            advance()
            term_val = parse_term()
            if error_flag: return 0
            val += term_val
        elif op == "-":
            advance()
            term_val = parse_term()
            if error_flag: return 0
            val -= term_val
        else:
            break
    return val

def parse_bexpr():
    global error_flag
    if error_flag: return 0

    left_token = get_token()
    if not left_token or not is_valid_var(left_token):
        error_flag = True; return False
    
    left_val = get_var_value(left_token) # undeclared check
    if error_flag: return False
    advance()

    op = get_token()
    if not op or op not in ("==", "!=", "<", ">"):
        error_flag = True; return False
    advance()

    right_token = get_token()
    if not right_token or not is_valid_var(right_token):
        error_flag = True; return False

    right_val = get_var_value(right_token) # undeclared check
    if error_flag: return False
    advance()

    if op == "==": return left_val == right_val
    if op == "!=": return left_val != right_val
    if op == "<":  return left_val < right_val
    if op == ">":  return left_val > right_val
    
    error_flag = True # Should not happen
    return False

def parse_declaration():
    global error_flag
    if error_flag: return
    expect("integer")
    if error_flag: return

    var_name_token = get_token()
    if not var_name_token or not is_valid_var(var_name_token):
        error_flag = True; return
    
    advance()
    expect(";")
    if not error_flag:
        declare_var(var_name_token)


# --- 분석 패스 함수 ---
def parse_statement_analysis():
    global error_flag
    if error_flag: return
    
    token = get_token()
    if token is None: error_flag = True; return

    if token == "print":
        advance()
        parse_aexpr() # 분석 (내부에서 변수 사용 시 get_var_value가 선언 여부 체크)
        expect(";")
    elif token == "while":
        advance(); expect("(")
        if error_flag: return
        parse_bexpr() # 조건 분석
        if error_flag: return
        expect(")"); expect("do"); expect("{")
        if error_flag: return
        while not error_flag and get_token() != "}":
            parse_statement_analysis() # 본문 모든 문장 분석
            if error_flag: break
        expect("}"); expect(";")
    elif token == "if":
        advance(); expect("(")
        if error_flag: return
        parse_bexpr() # 조건 분석
        if error_flag: return
        expect(")"); expect("{")
        if error_flag: return
        while not error_flag and get_token() != "}":
            parse_statement_analysis() # then 블록 모든 문장 분석
            if error_flag: break
        expect("}")
        if error_flag: return
        expect("else"); expect("{")
        if error_flag: return
        while not error_flag and get_token() != "}":
            parse_statement_analysis() # else 블록 모든 문장 분석
            if error_flag: break
        expect("}"); expect(";")
    elif is_valid_var(token): # Assignment
        var_name = token
        advance()
        expect("=")
        if error_flag: return
        parse_aexpr() # RHS 분석
        if error_flag: return
        expect(";")
        if not error_flag: # LHS 변수 선언 여부 확인 (분석 패스)
            idx = find_var(var_name)
            if idx == -1 or not variables[idx].declared:
                error_flag = True
    else:
        error_flag = True

def parse_program_analysis():
    global error_flag, current_token_idx
    current_token_idx = 0 # Ensure analysis starts from the beginning of tokens for this pass
    # error_flag should be reset before calling this by the main loop

    while not error_flag and get_token() == "integer":
        parse_declaration() # declare_var is called here, populating 'variables'
    
    if error_flag: return

    while not error_flag and get_token() is not None and current_token_idx < num_tokens:
        parse_statement_analysis()
    
    if not error_flag and current_token_idx != num_tokens:
        error_flag = True # Not all tokens consumed

# --- 실행 패스 함수 ---
def find_block_closing_brace_index(content_start_idx):
    global error_flag
    p = content_start_idx
    depth = 1
    while p < num_tokens:
        if tokens[p] is None: # Should not happen in a well-formed token list
            error_flag = True; return -1
        
        if tokens[p] == "{":
            depth += 1
        elif tokens[p] == "}":
            depth -= 1
            if depth == 0:
                return p # Index of the matching '}'
        p += 1
    error_flag = True # No matching '}' found
    return -1


def parse_statement_execution():
    global error_flag, current_token_idx, print_results
    if error_flag: return
    
    token = get_token()
    if token is None: error_flag = True; return

    if token == "print":
        advance()
        value = parse_aexpr()
        expect(";")
        if not error_flag:
            print_results.append(value)
    elif token == "while":
        advance(); expect("(")
        if error_flag: return
        
        cond_pos_start = current_token_idx # Save start of condition

        # Pre-scan to find structure (needed for loop control and skipping)
        p_scan = current_token_idx
        depth_scan = 1
        while p_scan < num_tokens and depth_scan > 0:
            if tokens[p_scan] == "(": depth_scan +=1
            elif tokens[p_scan] == ")": depth_scan -=1
            if depth_scan == 0: break
            p_scan += 1
            if p_scan >= num_tokens and depth_scan > 0: error_flag=True; return
        if depth_scan != 0: error_flag=True; return
        cond_pos_end = p_scan # Index of ')'

        do_pos = cond_pos_end + 1
        if do_pos >= num_tokens or tokens[do_pos] != "do": error_flag=True; return
        
        body_open_brace_pos = do_pos + 1
        if body_open_brace_pos >= num_tokens or tokens[body_open_brace_pos] != "{": error_flag=True; return

        body_content_start_pos = body_open_brace_pos + 1
        body_closing_brace_idx = find_block_closing_brace_index(body_content_start_pos)
        if body_closing_brace_idx == -1: error_flag=True; return # find_block... sets error_flag

        final_semicolon_idx = body_closing_brace_idx + 1
        if final_semicolon_idx >= num_tokens or tokens[final_semicolon_idx] != ";": error_flag=True; return
        
        # Execution loop
        while not error_flag:
            current_token_idx = cond_pos_start # Reset for condition evaluation
            condition_result = parse_bexpr() # Advances current_token_idx past condition
            if error_flag: break
            if not condition_result: break # Condition false

            current_token_idx = body_content_start_pos # Jump to block content
            while not error_flag and current_token_idx < body_closing_brace_idx:
                parse_statement_execution()
            if error_flag: break 
            # Loop continues, current_token_idx will be reset to cond_pos_start
        
        if error_flag and not (current_token_idx == final_semicolon_idx + 1): # if error in loop, don't jump past
            return

        current_token_idx = final_semicolon_idx + 1 # Move past the entire while statement

    elif token == "if":
        advance(); expect("(")
        if error_flag: return
        
        condition_result = parse_bexpr() # Advances current_token_idx past condition
        if error_flag: return
        expect(")")
        if error_flag: return
        
        expect("{") # Consumes '{' of then-block
        if error_flag: return
        then_content_start_idx = current_token_idx
        then_closing_brace_idx = find_block_closing_brace_index(then_content_start_idx)
        if then_closing_brace_idx == -1: error_flag=True; return # find_block... sets error_flag

        if not error_flag and condition_result: # Execute then-block
            current_token_idx = then_content_start_idx
            while not error_flag and current_token_idx < then_closing_brace_idx:
                parse_statement_execution()
            if error_flag: return
        
        if error_flag and not (current_token_idx == then_closing_brace_idx) : return
        current_token_idx = then_closing_brace_idx
        expect("}")
        if error_flag: return

        expect("else")
        if error_flag: return
        expect("{") # Consumes '{' of else-block
        if error_flag: return
        else_content_start_idx = current_token_idx
        else_closing_brace_idx = find_block_closing_brace_index(else_content_start_idx)
        if else_closing_brace_idx == -1: error_flag=True; return # find_block... sets error_flag

        if not error_flag and not condition_result: # Execute else-block
            current_token_idx = else_content_start_idx
            while not error_flag and current_token_idx < else_closing_brace_idx:
                parse_statement_execution()
            if error_flag: return
            
        if error_flag and not (current_token_idx == else_closing_brace_idx): return
        current_token_idx = else_closing_brace_idx
        expect("}")
        if error_flag: return
        
        expect(";")

    elif is_valid_var(token): # Assignment
        var_name = token
        advance()
        expect("=")
        if error_flag: return
        value = parse_aexpr()
        if error_flag: return
        expect(";")
        if not error_flag:
            set_var_value(var_name, value) # undeclared check inside
    else:
        error_flag = True


def parse_program_execution():
    global error_flag, current_token_idx, variables, print_results
    # Reset state for execution pass specifically for vars and prints
    # current_token_idx is reset by main_loop before calling this.
    # error_flag is reset by main_loop before calling this.

    while not error_flag and get_token() == "integer":
        parse_declaration() # declare_var re-initializes/declares for this execution pass
    
    if error_flag: return

    while not error_flag and get_token() is not None and current_token_idx < num_tokens:
        parse_statement_execution()
    
    if not error_flag and current_token_idx != num_tokens:
        error_flag = True # Not all tokens consumed

# --- Main REPL Loop ---
def main_loop():
    global tokens, current_token_idx, num_tokens, error_flag
    global variables, print_results # These need to be managed per line execution

    while True:
        try:
            line = input(">> ")
            if not line.strip(): # Empty line or only whitespace to terminate
                print("Exiting program.")
                break
        except EOFError:
            print("\nExiting program (EOF).")
            break
        
        # Reset for new line processing
        tokens = []
        num_tokens = 0
        current_token_idx = 0
        # error_flag will be reset before analysis and before execution
        
        # Preserve original check_spaces behavior from C (though Python tokenize handles spaces implicitly)
        # Python's string methods would make this check simpler, but for direct translation:
        # if not check_spaces(line): # This was for C's fixed token separation rule
        #     print("Syntax Error!") # Python tokenizer is more flexible, so this might not be needed
        #     continue

        tokenize(line)
        if not tokens: # Tokenizer produced no tokens (e.g. line of only spaces not caught as empty)
            continue


        # --- Analysis Pass ---
        error_flag = False
        variables = [] # Reset symbol table for analysis pass (declarations will repopulate)
        current_token_idx = 0 
        
        parse_program_analysis()
        analysis_had_error = error_flag

        if analysis_had_error:
            print("Syntax Error!")
        else:
            # --- Execution Pass ---
            error_flag = False
            variables = [] # Reset symbol table for execution pass (declarations will repopulate)
            print_results = [] # Reset print results for this line
            current_token_idx = 0
            
            parse_program_execution()

            if error_flag:
                print("Syntax Error!")
            elif print_results:
                print(*(str(r) for r in print_results)) # Pythonic way to print space-separated
            # If no error and no prints, do nothing (as per spec)

if __name__ == "__main__":
    main_loop()