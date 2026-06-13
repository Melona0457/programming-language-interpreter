#!/usr/bin/env python3

IDENT_LIMIT = 10
MAX_SYMBOLS = 128

class ParseError(Exception):
    """파싱 에러를 나타내는 예외"""
    pass

class EvalEngine:
    def __init__(self, tokens):
        self.tokens = tokens          # 어휘(토큰) 리스트
        self.pos = 0                  # 현재 위치
        self.env = {}                 # 심볼 테이블 (이름→값)
        self.out_buf = []             # print 결과 버퍼

    def peek(self):
        """현재 토큰을 반환하거나 None"""
        return self.tokens[self.pos] if self.pos < len(self.tokens) else None

    def expect(self, expected):
        """현재 토큰이 expected면 다음으로, 아니면 에러"""
        if self.peek() != expected:
            raise ParseError
        self.pos += 1

    def is_name(self, s):
        """유효한 변수 이름인가? (소문자 1~IDENT_LIMIT, 'print' 제외)"""
        return (
            isinstance(s, str)
            and 1 <= len(s) <= IDENT_LIMIT
            and s.islower()
            and s != "print"
        )

    def is_num(self, s):
        """유효한 숫자인가? (1~IDENT_LIMIT 자리의 0-9)"""
        return (
            isinstance(s, str)
            and 1 <= len(s) <= IDENT_LIMIT
            and s.isdigit()
        )

    def get_val(self, name):
        """변수값 조회 (없으면 0)"""
        return self.env.get(name, 0)

    def set_val(self, name, value):
        """변수에 값 할당 (MAX_SYMBOLS 초과 시 무시)"""
        if len(self.env) < MAX_SYMBOLS:
            self.env[name] = value

    def parse_factor(self):
        """<factor> ::= ["-"] (숫자 | 변수 | "(" <expr> ")")"""
        sign = 1
        if self.peek() == "-":
            sign = -1
            self.pos += 1

        tok = self.peek()
        if tok is None:
            raise ParseError

        if self.is_num(tok):
            val = int(tok)
            self.pos += 1
            return sign * val

        if self.is_name(tok):
            val = self.get_val(tok)
            self.pos += 1
            return sign * val

        if tok == "(":
            self.pos += 1
            val = self.parse_expr()
            if self.peek() != ")":
                raise ParseError
            self.pos += 1
            return sign * val

        raise ParseError

    def parse_term(self):
        """<term> ::= <factor> { "-" <factor> }"""
        result = self.parse_factor()
        while self.peek() == "-":
            self.pos += 1
            result -= self.parse_factor()
        return result

    def parse_expr(self):
        """<expr> ::= <term> { ("+" | "*") <term> }"""
        result = self.parse_term()
        while self.peek() in ("+", "*"):
            op = self.peek()
            self.pos += 1
            rhs = self.parse_term()
            if op == "+":
                result += rhs
            else:
                result *= rhs
        return result

    def parse_stmt(self):
        """<statement> ::= 변수 "=" <expr> ";" | "print" 변수 ";" """
        tok = self.peek()
        if tok is None:
            raise ParseError

        if tok == "print":
            # print 문
            self.pos += 1
            var = self.peek()
            if var is None or not self.is_name(var):
                raise ParseError
            self.out_buf.append(self.get_val(var))
            self.pos += 1
            self.expect(";")
        elif self.is_name(tok):
            # 할당문
            var = tok
            self.pos += 1
            self.expect("=")
            val = self.parse_expr()
            self.expect(";")
            self.set_val(var, val)
        else:
            raise ParseError

    def parse_prog(self):
        """<program> ::= { <statement> }"""
        while self.pos < len(self.tokens):
            self.parse_stmt()
        if self.pos != len(self.tokens):
            raise ParseError

def main_loop():
    while True:
        try:
            line = input(">> ")
        except EOFError:
            break

        if not line.strip():
            break  # 빈 줄 또는 EOF면 종료

        # 공백 기준 토큰 분리
        toks = line.strip().split()
        engine = EvalEngine(toks)

        try:
            engine.parse_prog()
        except ParseError:
            print("Syntax Error!")
            continue

        if engine.out_buf:
            print(" ".join(map(str, engine.out_buf)))

if __name__ == "__main__":
    main_loop()
