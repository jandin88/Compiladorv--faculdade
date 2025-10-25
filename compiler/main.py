"""Ponto de entrada CLI para o analisador/compilador ArduinoJson."""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from typing import List, Optional, Sequence

try:  # Permite execução como script direto (python compiler/main.py)
    from .lexica import collect_includes, lex
    from .sintaxe import parse_checks
    from .semantica import semantic_checks
except ImportError:  # pragma: no cover - fallback para execução sem pacote
    from lexica import collect_includes, lex
    from sintaxe import parse_checks
    from semantica import semantic_checks


def try_compile_and_run(user_cpp_path: str, project_root: str) -> dict:
    build_dir = tempfile.mkdtemp(prefix="arduino_analyzer_")
    compile_cmd: Optional[List[str]] = None
    try:
        shutil.copytree(
            os.path.join(project_root, "ArduinoJson"),
            os.path.join(build_dir, "ArduinoJson"),
        )
        data_dir = os.path.join(project_root, "data")
        if os.path.isdir(data_dir):
            shutil.copytree(data_dir, os.path.join(build_dir, "data"))
        user_filename = os.path.basename(user_cpp_path)
        build_source = os.path.join(build_dir, user_filename)
        shutil.copy(user_cpp_path, build_source)
        with open(build_source, "r", encoding="utf-8", errors="ignore") as src_file:
            user_code = src_file.read()

        exe_path = os.path.join(build_dir, "program.exe")
        include_args = [
            "-I" + os.path.join(build_dir, "ArduinoJson"),
            "-I" + os.path.join(build_dir, "ArduinoJson", "src"),
            "-std=c++11",
            "-O0",
            "-o",
            exe_path,
        ]

        if re.search(r"\bmain\s*\(", user_code):
            compile_cmd = ["g++", build_source] + include_args
        else:
            runner_path = os.path.join(build_dir, "runner.cpp")
            main_cpp = f"""#include <iostream>
#include \"SerialMock.h\"
#include \"ArduinoJson.h\"
// include user file
#include \"{user_filename}\"

extern void setup() __attribute__((weak));
extern void loop() __attribute__((weak));

int main() {{
    if (setup) {{
        try {{
            setup();
        }} catch (...) {{}}
    }}
    if (loop) {{
        try {{
            loop();
        }} catch (...) {{}}
    }}
    return 0;
}}
"""
            with open(runner_path, "w", encoding="utf-8") as f:
                f.write(main_cpp)
            compile_cmd = ["g++", runner_path] + include_args

        proc = subprocess.Popen(
            compile_cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
        )
        try:
            out, err = proc.communicate(timeout=10)
        except subprocess.TimeoutExpired:
            proc.kill()
            out, err = proc.communicate()
            return {
                "ok": False,
                "status": "compile_timeout",
                "stdout": out,
                "stderr": err,
                "command": compile_cmd,
            }
        if proc.returncode != 0:
            return {
                "ok": False,
                "status": "compile_error",
                "stdout": out,
                "stderr": err,
                "command": compile_cmd,
                "returncode": proc.returncode,
            }

        run_proc = subprocess.Popen(
            [exe_path], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        try:
            rout, rerr = run_proc.communicate(timeout=10)
        except subprocess.TimeoutExpired:
            run_proc.kill()
            rout, rerr = run_proc.communicate()
            return {
                "ok": False,
                "status": "runtime_timeout",
                "stdout": rout,
                "stderr": rerr,
                "command": compile_cmd,
            }

        return {
            "ok": True,
            "status": "ok",
            "stdout": rout,
            "stderr": rerr,
            "command": compile_cmd,
        }
    except Exception as exc:
        return {
            "ok": False,
            "status": "exception",
            "error": str(exc),
            "command": compile_cmd,
        }
    finally:
        shutil.rmtree(build_dir, ignore_errors=True)


def fallback_build_json_from_code(code: str) -> str:
    """Extrai heurísticas de construção de JSON quando a compilação falha."""

    import json as _json

    # detect doc variable (JsonDocument, DynamicJsonDocument, StaticJsonDocument)
    m = re.search(r"\b(?:JsonDocument|DynamicJsonDocument|StaticJsonDocument)\s+([A-Za-z_]\w*)", code)
    doc_var = m.group(1) if m else "doc"

    obj = {}
    arrays_by_key = {}
    created_arrays = {}
    created_objs = {}

    for mm in re.finditer(rf"([A-Za-z_]\\w*)\\s*=\\s*{re.escape(doc_var)}\\.createNestedArray\\(\\s*\"([^\"]+)\"\\s*\)\\s*;", code):
        var, key = mm.group(1), mm.group(2)
        created_arrays[var] = key
        if key not in obj:
            obj[key] = []

    for mm in re.finditer(rf"([A-Za-z_]\\w*)\\s*=\\s*{re.escape(doc_var)}\\.createNestedObject\\(\\s*\"([^\"]+)\"\\s*\)\\s*;", code):
        var, key = mm.group(1), mm.group(2)
        created_objs[var] = key
        if key not in obj:
            obj[key] = {}

    for mm in re.finditer(r"([A-Za-z_]\w*)\.add\(\s*([0-9]+(?:\.[0-9]+)?)\s*\)\s*;", code):
        var, val = mm.group(1), mm.group(2)
        if var in created_arrays:
            key = created_arrays[var]
            obj.setdefault(key, []).append(float(val) if "." in val else int(val))
    for mm in re.finditer(r"([A-Za-z_]\w*)\.add\(\s*\"(.*?)\"\s*\)\s*;", code):
        var, val = mm.group(1), mm.group(2)
        if var in created_arrays:
            key = created_arrays[var]
            obj.setdefault(key, []).append(val)

    for mm in re.finditer(rf"{re.escape(doc_var)}\s*\[\s*\"([^\"]+)\"\s*\]\s*\.to\s*<\s*JsonArray\s*>\s*\(\s*\)\s*\.add\(\s*([0-9]+(?:\.[0-9]+)?)\s*\)\s*;", code):
        key, val = mm.group(1), mm.group(2)
        obj.setdefault(key, []).append(float(val) if "." in val else int(val))
    for mm in re.finditer(rf"{re.escape(doc_var)}\s*\[\s*\"([^\"]+)\"\s*\]\s*\.to\s*<\s*JsonArray\s*>\s*\(\s*\)\s*\.add\(\s*\"(.*?)\"\s*\)\s*;", code):
        key, val = mm.group(1), mm.group(2)
        obj.setdefault(key, []).append(val)

    for mm in re.finditer(rf"{re.escape(doc_var)}\s*\[\s*\"([^\"]+)\"\s*\]\s*=\s*\"(.*?)\"\s*;", code):
        key, val = mm.group(1), mm.group(2)
        obj[key] = val

    for mm in re.finditer(rf"{re.escape(doc_var)}\s*\[\s*\"([^\"]+)\"\s*\]\s*=\s*([+-]?[0-9]+(?:\.[0-9]+)?)\s*;", code):
        key, val = mm.group(1), mm.group(2)
        if key not in obj:
            obj[key] = float(val) if "." in val else int(val)

    for mm in re.finditer(rf"{re.escape(doc_var)}\s*\[\s*\"([^\"]+)\"\s*\]\s*\[\s*(\d+)\s*\]\s*=\s*([+-]?[0-9]+(?:\.[0-9]+)?)\s*;", code):
        key, idx, val = mm.group(1), int(mm.group(2)), mm.group(3)
        arrays_by_key.setdefault(key, {})[idx] = float(val) if "." in val else int(val)

    for mm in re.finditer(rf"{re.escape(doc_var)}\s*\[\s*\"([^\"]+)\"\s*\]\s*\[\s*(\d+)\s*\]\s*=\s*\"(.*?)\"\s*;", code):
        key, idx, val = mm.group(1), int(mm.group(2)), mm.group(3)
        arrays_by_key.setdefault(key, {})[idx] = val

    for mm in re.finditer(r"([A-Za-z_]\w*)\s*\[\s*\"([^\"]+)\"\s*\]\s*=\s*\"(.*?)\"\s*;", code):
        var, key, val = mm.group(1), mm.group(2), mm.group(3)
        if var in created_objs:
            top = created_objs[var]
            obj.setdefault(top, {})[key] = val

    for k, idxmap in arrays_by_key.items():
        maxidx = max(idxmap.keys())
        arr = [None] * (maxidx + 1)
        for i, v in idxmap.items():
            arr[i] = v
        if k in obj and isinstance(obj[k], list):
            for i, v in enumerate(arr):
                if i < len(obj[k]) and obj[k][i] is None:
                    obj[k][i] = v
                elif i >= len(obj[k]):
                    obj[k].append(v)
        else:
            obj[k] = arr

    if not obj:
        mm = re.search(r"const\s+char\s*\*?\s*\w+\s*=\s*R?[\"\']\s*(\{.*?\})\s*[\"\']\s*;", code, flags=re.S)
        if mm:
            try:
                parsed = _json.loads(mm.group(1))
                return _json.dumps(parsed, separators=(",", ":"))
            except Exception:
                pass

    return _json.dumps(obj, separators=(",", ":"))


def analyze_file(path: str, project_root: str) -> dict:
    with open(path, "r", encoding="utf-8", errors="ignore") as f:
        code = f.read()

    includes = collect_includes(code)
    lex_error: Optional[str] = None
    try:
        tokens = lex(code)
    except SyntaxError as exc:
        tokens = []
        lex_error = str(exc)

    parse_issues = parse_checks(tokens) if tokens else []
    if tokens:
        semantic_issues, found_funcs = semantic_checks(tokens, includes)
    else:
        semantic_issues = []
        found_funcs = []
        if lex_error:
            semantic_issues.append("Análise semântica não executada devido a erro léxico.")

    compile_res = try_compile_and_run(path, project_root)
    json_output: Optional[str] = None
    if compile_res.get("ok") and compile_res.get("status") == "ok":
        stdout = (compile_res.get("stdout") or "").strip()
        if stdout:
            json_output = stdout

    return {
        "path": path,
        "tokens_count": len(tokens),
        "includes": includes,
        "lex_error": lex_error,
        "parse_issues": parse_issues,
        "semantic_issues": semantic_issues,
        "arduino_funcs_found": found_funcs,
        "compile_run": compile_res,
        "json_output": json_output,
        "json_from_fallback": False,
    }


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Analisador/compilador mínimo para sketches ArduinoJson."
    )
    parser.add_argument("path", nargs="?", help="Arquivo C++ a ser analisado")
    parser.add_argument(
        "--project-root",
        dest="project_root",
        default=os.path.join(os.path.dirname(__file__), ".."),
        help="Diretório que contém a pasta ArduinoJson embarcada.",
    )
    parser.add_argument(
        "--gui",
        action="store_true",
        help="Força a abertura da interface gráfica, ignorando a execução por linha de comando.",
    )

    args = parser.parse_args(argv)

    project_root = os.path.abspath(args.project_root)
    if args.gui or not args.path:
        try:
            from .interface import launch_gui
        except ImportError:  # pragma: no cover - execução direta
            from interface import launch_gui

        launch_gui(analyze_file, project_root=project_root)
        return 0

    target = os.path.abspath(args.path)
    result = analyze_file(target, project_root)
    print(json.dumps(result, indent=2, ensure_ascii=False))
    compile_ok = result.get("compile_run", {}).get("ok", False)
    return 0 if compile_ok else 1


if __name__ == "__main__":
    sys.exit(main())
