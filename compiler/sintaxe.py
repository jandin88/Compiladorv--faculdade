"""Validações sintáticas básicas para sketches ArduinoJson."""
from __future__ import annotations

from typing import List, Sequence

try:  # Permite execução fora do contexto de pacote
    from .lexica import Token
except ImportError:  # pragma: no cover
    from lexica import Token


def parse_checks(tokens: Sequence[Token]) -> List[str]:
    """Realiza verificações simples de balanceamento de delimitadores."""

    issues: List[str] = []
    stack: List[Token] = []
    matching = {'}': '{', ']': '[', ')': '('}
    for tok in tokens:
        if tok.kind != "OP":
            continue
        if tok.value in "({[":
            stack.append(tok)
        elif tok.value in ")}]":
            if not stack or stack[-1].value != matching[tok.value]:
                issues.append(
                    f"Delimitador '{tok.value}' sem par correspondente na linha {tok.line}, coluna {tok.column}."
                )
            else:
                stack.pop()
    for leftover in stack:
        issues.append(
            f"Delimitador '{leftover.value}' aberto na linha {leftover.line}, coluna {leftover.column} não foi fechado."
        )
    return issues


__all__ = ["parse_checks"]
