# Ember Language Spec (v1)

## Truthiness
Only `false` and `nil` are falsy. Everything else (including 0 and "") is truthy.

## Output formatting
- Integral doubles print without a decimal: `print(1)` -> `1`
- Non-integral doubles use shortest round-trip: `print(3.5)` -> `3.5`
- `true` / `false` / `nil` print lowercase

## Precedence (low -> high)
or < and < equality(== !=) < comparison(< <= > >=) < term(+ -) < factor(* / %) < unary(- not) < call

## Grammar (informal)
program   := stmt*
stmt      := "let" IDENT "=" expr | "return" expr? | ifStmt | whileStmt
           | "print" "(" expr ")" | IDENT "=" expr | expr
ifStmt    := "if" expr block ("else" block)?
whileStmt := "while" expr block
block     := "{" stmt* "}"
expr      := (Pratt: prefix nud, infix led per precedence table)
