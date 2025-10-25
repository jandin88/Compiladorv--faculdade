"""Regras semânticas específicas para o uso de ArduinoJson."""
from __future__ import annotations

from typing import List, Sequence, Tuple

try:  # Permite import quando executado fora do pacote
    from .lexica import Token
except ImportError:  # pragma: no cover
    from lexica import Token


ARDUINO_FUNCS: Tuple[str, ...] = (
    "deserializeJson",
    "DynamicJsonDocument",
    "JsonArray",
    "JsonDocument",
    "JsonObject",
    "JsonVariant",
    "serializeJson",
    "serializeJsonPretty",
    "StaticJsonDocument",
)


def semantic_checks(tokens: Sequence[Token], includes: Sequence[str]) -> Tuple[List[str], List[str]]:
    """Executa verificações semânticas voltadas ao ArduinoJson."""

    issues: List[str] = []
    arduino_headers = [inc for inc in includes if "ArduinoJson" in inc]
    if not arduino_headers:
        issues.append(
            "Nenhum cabeçalho da biblioteca ArduinoJson foi incluído. Inclua <ArduinoJson.h> ou equivalente."
        )
    used_funcs = sorted({tok.value for tok in tokens if tok.kind == "IDENT" and tok.value in ARDUINO_FUNCS})
    if not used_funcs:
        issues.append("Nenhuma função/estrutura ArduinoJson detectada no arquivo.")

    issues.extend(_check_document_capacity(tokens))
    return issues, used_funcs


def _check_document_capacity(tokens: Sequence[Token]) -> List[str]:
    issues: List[str] = []
    token_values = [tok.value for tok in tokens]
    for idx, tok in enumerate(tokens):
        if tok.kind == "IDENT" and tok.value == "DynamicJsonDocument":
            window = token_values[idx : idx + 6]
            if "(" not in window:
                issues.append(
                    (
                        f"DynamicJsonDocument sem capacidade aparente (linha {tok.line}). "
                        "Informe o tamanho do buffer, ex.: DynamicJsonDocument doc(1024);"
                    )
                )
        if tok.kind == "IDENT" and tok.value == "StaticJsonDocument":
            if idx + 1 >= len(tokens) or tokens[idx + 1].value != "<":
                issues.append(
                    f"StaticJsonDocument deve especificar o tamanho entre <> (linha {tok.line})."
                )
    return issues


__all__ = ["ARDUINO_FUNCS", "semantic_checks"]
