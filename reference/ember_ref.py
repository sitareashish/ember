#!/usr/bin/env python3
"""Ember reference interpreter. Slow, obviously correct. This is the spec.
Supports: numbers, bool, nil, strings, + - * / %, comparisons, and/or/not,
let, assignment, if/else, while, fn, return, closures, print.
"""
import sys

# ---------- Lexer ----------
KEYWORDS = {"let","fn","return","if","else","while","true","false","nil","and","or","not","print"}

class Tok:
    def __init__(self, kind, val, line):
        self.kind, self.val, self.line = kind, val, line
    def __repr__(self): return f"{self.kind}:{self.val}"

def lex(src):
    toks, i, line, n = [], 0, 1, len(src)
    while i < n:
        c = src[i]
        if c in " \t\r": i += 1; continue
        if c == "\n": line += 1; i += 1; continue
        if c == "/" and i+1 < n and src[i+1] == "/":
            while i < n and src[i] != "\n": i += 1
            continue
        if c.isdigit():
            j = i
            while j < n and (src[j].isdigit() or src[j] == "."): j += 1
            toks.append(Tok("NUM", float(src[i:j]), line)); i = j; continue
        if c == '"':
            j = i+1; buf = ""
            while j < n and src[j] != '"':
                buf += src[j]; j += 1
            toks.append(Tok("STR", buf, line)); i = j+1; continue
        if c.isalpha() or c == "_":
            j = i
            while j < n and (src[j].isalnum() or src[j] == "_"): j += 1
            word = src[i:j]
            toks.append(Tok(word if word in KEYWORDS else "IDENT", word, line)); i = j; continue
        two = src[i:i+2]
        if two in ("==","!=","<=",">="):
            toks.append(Tok(two, two, line)); i += 2; continue
        if c in "+-*/%(){}<>=,":
            toks.append(Tok(c, c, line)); i += 1; continue
        raise SyntaxError(f"line {line}: unexpected char {c!r}")
    toks.append(Tok("EOF", None, line))
    return toks

# ---------- Pratt parser ----------
# (left binding power) for infix operators
LBP = {"or":1,"and":2,"==":3,"!=":3,"<":4,"<=":4,">":4,">=":4,
       "+":5,"-":5,"*":6,"/":6,"%":6,"(":8}

class P:
    def __init__(self, toks): self.toks, self.i = toks, 0
    def peek(self): return self.toks[self.i]
    def next(self): t = self.toks[self.i]; self.i += 1; return t
    def expect(self, k):
        t = self.next()
        if t.kind != k: raise SyntaxError(f"line {t.line}: expected {k}, got {t.kind}")
        return t

    def program(self):
        stmts = []
        while self.peek().kind != "EOF": stmts.append(self.stmt())
        return ("block", stmts)

    def block(self):
        self.expect("{"); stmts = []
        while self.peek().kind != "}": stmts.append(self.stmt())
        self.expect("}"); return ("block", stmts)

    def stmt(self):
        k = self.peek().kind
        if k == "let":
            self.next(); name = self.expect("IDENT").val; self.expect("=")
            return ("let", name, self.expr())
        if k == "return":
            self.next()
            if self.peek().kind in ("}","EOF"): return ("return", ("nil",))
            return ("return", self.expr())
        if k == "if":
            self.next(); cond = self.expr(); then = self.block(); els = None
            if self.peek().kind == "else": self.next(); els = self.block()
            return ("if", cond, then, els)
        if k == "while":
            self.next(); cond = self.expr(); body = self.block()
            return ("while", cond, body)
        if k == "print":
            self.next(); self.expect("("); e = self.expr(); self.expect(")")
            return ("print", e)
        # expression / assignment statement
        e = self.expr()
        if e[0] == "var" and self.peek().kind == "=":
            self.next(); return ("assign", e[1], self.expr())
        return ("expr", e)

    def expr(self, rbp=0):
        left = self.nud(self.next())
        while LBP.get(self.peek().kind, 0) > rbp:
            left = self.led(self.next(), left)
        return left

    def nud(self, t):
        if t.kind == "NUM": return ("num", t.val)
        if t.kind == "STR": return ("str", t.val)
        if t.kind == "true": return ("bool", True)
        if t.kind == "false": return ("bool", False)
        if t.kind == "nil": return ("nil",)
        if t.kind == "IDENT": return ("var", t.val)
        if t.kind == "not": return ("not", self.expr(7))
        if t.kind == "-": return ("neg", self.expr(7))
        if t.kind == "(":
            e = self.expr(); self.expect(")"); return e
        if t.kind == "fn":
            self.expect("("); params = []
            if self.peek().kind != ")":
                params.append(self.expect("IDENT").val)
                while self.peek().kind == ",": self.next(); params.append(self.expect("IDENT").val)
            self.expect(")"); body = self.block()
            return ("fn", params, body)
        raise SyntaxError(f"line {t.line}: unexpected {t.kind}")

    def led(self, t, left):
        if t.kind == "(":  # call
            args = []
            if self.peek().kind != ")":
                args.append(self.expr())
                while self.peek().kind == ",": self.next(); args.append(self.expr())
            self.expect(")"); return ("call", left, args)
        rbp = LBP[t.kind]
        return ("bin", t.kind, left, self.expr(rbp))

# ---------- Evaluator ----------
class Return(Exception):
    def __init__(self, v): self.v = v

class Closure:
    def __init__(self, params, body, env): self.params, self.body, self.env = params, body, env

class Env:
    def __init__(self, parent=None): self.vars, self.parent = {}, parent
    def get(self, k):
        e = self
        while e is not None:
            if k in e.vars: return e.vars[k]
            e = e.parent
        raise NameError(f"undefined variable {k}")
    def set(self, k, v):
        e = self
        while e is not None:
            if k in e.vars: e.vars[k] = v; return
            e = e.parent
        raise NameError(f"undefined variable {k}")
    def define(self, k, v): self.vars[k] = v

def truthy(v): return not (v is False or v is None)

def fmt(v):
    if v is True: return "true"
    if v is False: return "false"
    if v is None: return "nil"
    if isinstance(v, float):
        return str(int(v)) if v.is_integer() else repr(v)
    if isinstance(v, Closure): return "<fn>"
    return str(v)

def ev(node, env):
    t = node[0]
    if t == "num": return node[1]
    if t == "str": return node[1]
    if t == "bool": return node[1]
    if t == "nil": return None
    if t == "var": return env.get(node[1])
    if t == "neg": return -ev(node[1], env)
    if t == "not": return not truthy(ev(node[1], env))
    if t == "fn": return Closure(node[1], node[2], env)
    if t == "bin": return ev_bin(node[1], node[2], node[3], env)
    if t == "call":
        fn = ev(node[1], env); args = [ev(a, env) for a in node[2]]
        callenv = Env(fn.env)
        for p, a in zip(fn.params, args): callenv.define(p, a)
        try: ev(fn.body, callenv)
        except Return as r: return r.v
        return None
    if t == "block":
        block_env = Env(env)
        for s in node[1]: ev(s, block_env)
        return None
    if t == "let": env.define(node[1], ev(node[2], env)); return None
    if t == "assign": env.set(node[1], ev(node[2], env)); return None
    if t == "print": print(fmt(ev(node[1], env))); return None
    if t == "expr": ev(node[1], env); return None
    if t == "if":
        if truthy(ev(node[1], env)): ev(node[2], env)
        elif node[3] is not None: ev(node[3], env)
        return None
    if t == "while":
        while truthy(ev(node[1], env)): ev(node[2], env)
        return None
    if t == "return": raise Return(ev(node[1], env))
    raise RuntimeError(f"unknown node {t}")

def ev_bin(op, a, b, env):
    if op == "and":
        l = ev(a, env); return ev(b, env) if truthy(l) else l
    if op == "or":
        l = ev(a, env); return l if truthy(l) else ev(b, env)
    x, y = ev(a, env), ev(b, env)
    if op == "+":
        if isinstance(x, str) or isinstance(y, str): return fmt(x) + fmt(y) if not (isinstance(x,str) and isinstance(y,str)) else x + y
        return x + y
    if op == "-": return x - y
    if op == "*": return x * y
    if op == "/":
        if y == 0: raise ZeroDivisionError("division by zero")
        return x / y
    if op == "%": return float(int(x) % int(y))
    if op == "==": return x == y
    if op == "!=": return x != y
    if op == "<": return x < y
    if op == "<=": return x <= y
    if op == ">": return x > y
    if op == ">=": return x >= y
    raise RuntimeError(f"bad op {op}")

def main():
    src = open(sys.argv[1]).read()
    ast = P(lex(src)).program()
    ev(ast, Env())

if __name__ == "__main__":
    main()
