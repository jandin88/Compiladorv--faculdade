"""Wrapper script to execute the ArduinoJson analyzer package."""
from __future__ import annotations

import os
import sys
from typing import Optional, Sequence


def _ensure_repo_on_path() -> str:
    """Add the repository root to ``sys.path`` so absolute imports work."""
    repo_root = os.path.dirname(os.path.abspath(__file__))
    if repo_root not in sys.path:
        sys.path.insert(0, repo_root)
    return repo_root


def main(argv: Optional[Sequence[str]] = None) -> int:
    """Entrypoint compatible with ``python run.py`` invocations."""
    _ensure_repo_on_path()
    try:
        from compiler.main import main as analyzer_main
    except ImportError as exc:  # pragma: no cover - defensive guard
        raise SystemExit(f"Não foi possível carregar o analisador: {exc}") from exc
    return analyzer_main(argv)


if __name__ == "__main__":
    raise SystemExit(main())
