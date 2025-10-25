"""Rotinas de análise léxica para o analisador ArduinoJson."""
from __future__ import annotations

import re
from dataclasses import dataclass
from typing import List


@dataclass(frozen=True)
class Token:
    kind: str
    value: str
    line: int
    column: int


def lex(code: str) -> List[Token]:
    """Executa uma varredura léxica resiliente sobre o código C++ informado."""

    token_specification = (
        ("COMMENT", r"//[^\n]*"),
        ("MLCOMMENT", r"/\*[\s\S]*?\*/"),
        ("STRING", r'"([^"\\]|\\.)*"'),
        ("CHAR", r"'([^'\\]|\\.)*'"),
        ("PREPROCESSOR", r"\#[^\n]*"),
        (
            "NUMBER",
            r"0[xX][0-9A-Fa-f]+|\d+(?:\.\d+)?(?:[eE][+-]?\d+)?",
        ),
        ("IDENT", r"[A-Za-z_]\w*"),
        (
            "OP",
            r"==|!=|<=|>=|->|::|\+\+|--|\+=|-=|\*=|/=|&&|\|\||<<|>>|[{}()\[\];,<>+\-*/%&|^!~=?:.]",
        ),
        ("NEWLINE", r"\n"),
        ("SKIP", r"[ \t\r]+"),
        ("MISMATCH", r"."),
    )
    tok_regex = "|".join(f"(?P<{name}>{pattern})" for name, pattern in token_specification)
    regex = re.compile(tok_regex)
    line = 1
    line_start = 0
    tokens: List[Token] = []
    for match in regex.finditer(code):
        kind = match.lastgroup or "MISMATCH"
        value = match.group()
        if kind == "NEWLINE":
            line += 1
            line_start = match.end()
            continue
        if kind in {"SKIP", "COMMENT", "MLCOMMENT"}:
            newline_count = value.count("\n")
            if newline_count:
                line += newline_count
                if value.endswith("\n"):
                    line_start = match.end()
                else:
                    last_newline = value.rfind("\n")
                    line_start = match.end() - (len(value) - last_newline - 1)
            continue
        column = match.start() - line_start + 1
        if kind == "MISMATCH":
            raise SyntaxError(
                f"Tokenização falhou na linha {line}, coluna {column}: {value!r}"
            )
        tokens.append(Token(kind=kind, value=value, line=line, column=column))
        newline_count = value.count("\n")
        if newline_count:
            line += newline_count
            if value.endswith("\n"):
                line_start = match.end()
            else:
                last_newline = value.rfind("\n")
                line_start = match.end() - (len(value) - last_newline - 1)
    return tokens


def collect_includes(code: str) -> List[str]:
    """Extrai diretivas #include presentes no código-fonte."""

    includes: List[str] = []
    include_re = re.compile(r"^\s*#include\s*[<\"]([^>\"]+)[>\"]")
    for line in code.splitlines():
        match = include_re.match(line)
        if match:
            includes.append(match.group(1))
    return includes


__all__ = ["Token", "lex", "collect_includes"]
