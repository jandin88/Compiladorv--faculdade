"""Interface gráfica baseada em Tkinter para o analisador."""
from __future__ import annotations

import os
import tkinter as tk
from tkinter import filedialog
from typing import Callable, List, Optional, Sequence, Tuple

AnalyzeCallback = Callable[[str, str], dict]

_text_output: Optional[tk.Text] = None
_analyze_callback: Optional[AnalyzeCallback] = None
_project_root: Optional[str] = None


def _format_result(res: dict) -> str:
    lines: List[str] = []

    path = res.get("path")
    if path:
        lines.append(f"Arquivo: {path}")

    tokens_count = res.get("tokens_count")
    if tokens_count is not None:
        lines.append(f"Tokens encontrados: {tokens_count}")

    funcs = res.get("arduino_funcs_found") or []
    lines.append("Funções ArduinoJson detectadas:")
    if funcs:
        for func in funcs:
            lines.append(f" - {func}")
    else:
        lines.append(" - Nenhuma")

    includes = res.get("includes") or []
    if includes:
        lines.append("Includes identificados:")
        for inc in includes:
            lines.append(f" - {inc}")

    compile_res = res.get("compile_run") or {}
    if compile_res:
        lines.append("")
        lines.append("Resultado da compilação:")
        status = compile_res.get("status")
        if status:
            ok_flag = "sucesso" if compile_res.get("ok") else "falha"
            lines.append(f" - Status: {status} ({ok_flag})")
        if compile_res.get("returncode") is not None:
            lines.append(f" - Código de retorno: {compile_res['returncode']}")
        stderr = (compile_res.get("stderr") or "").strip()
        if stderr:
            lines.append(" - Erros:")
            lines.extend(f"   {line}" for line in stderr.splitlines())
        err_msg = compile_res.get("error")
        if err_msg:
            lines.append(f" - Exceção: {err_msg}")

    lex_error = res.get("lex_error")
    if lex_error:
        lines.append("")
        lines.append("Problemas léxicos:")
        lines.append(f" * {lex_error}")

    parse_issues = res.get("parse_issues") or []
    if parse_issues:
        lines.append("")
        lines.append("Problemas sintáticos:")
        for issue in parse_issues:
            lines.append(f" * {issue}")

    semantic_issues = res.get("semantic_issues") or []
    if semantic_issues:
        lines.append("")
        lines.append("Problemas semânticos:")
        for issue in semantic_issues:
            lines.append(f" * {issue}")

    json_output = res.get("json_output")
    if json_output is not None:
        suffix = " (gerado pelo fallback)" if res.get("json_from_fallback") else ""
        lines.append("")
        lines.append("Saída (JSON):")
        lines.append(json_output + suffix)

    lines.append("")
    return "\n".join(lines)


def _select_file() -> None:
    if _analyze_callback is None:
        raise RuntimeError("Callback de análise não configurado.")

    p = filedialog.askopenfilename(filetypes=[("C++ files", "*.cpp;*.h;*.hpp")])
    if not p:
        return
    project_root = _project_root or os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    res = _analyze_callback(p, project_root)

    if _text_output is None:
        raise RuntimeError("Saída de texto da interface não inicializada.")
    _text_output.delete(1.0, tk.END)
    _text_output.insert(tk.END, _format_result(res))


def launch_gui(analyze_callback: AnalyzeCallback, project_root: Optional[str] = None) -> None:
    """Inicializa a interface Tkinter utilizando o callback fornecido."""

    global _text_output, _analyze_callback, _project_root
    _analyze_callback = analyze_callback
    _project_root = project_root

    root = tk.Tk()
    root.title("ArduinoJson Analyzer")
    frame = tk.Frame(root)
    frame.pack(padx=10, pady=10)
    btn = tk.Button(frame, text="Selecionar arquivo .cpp", command=_select_file)
    btn.pack()
    _text_output = tk.Text(root, width=100, height=30)
    _text_output.pack(padx=10, pady=10)
    root.mainloop()


__all__ = ["launch_gui"]
