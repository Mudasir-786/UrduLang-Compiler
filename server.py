import http.server
import socketserver
import json
import subprocess
import tempfile
import os
import re
import time

PORT = int(os.environ.get("PORT", 8000))

def is_direct_target_code(code_str, lang):
    c = (code_str or "").strip()
    is_urdu = any(k in c for k in ("rakho ", "likho(", "parho(", "jab_tak", "agar ", "agar("))
    if is_urdu:
        return False
    if lang == "java" and ("public class " in c or "System.out.print" in c):
        return True
    if lang == "c" and ("#include" in c or "int main(" in c):
        return True
    if lang == "cpp" and ("#include" in c or "std::cout" in c or "using namespace std" in c):
        return True
    if lang == "python":
        return True
    return False

def _extract_paren(label):
    m = re.search(r"\(([^)]+)\)", label or "")
    return m.group(1).strip() if m else (label or "")

def _extract_var_name(label):
    inside = _extract_paren(label)
    if "=" in inside:
        inside = inside.split("=")[0].strip()
    if ":" in inside:
        inside = inside.split(":")[0].strip()
    parts = inside.split()
    if len(parts) >= 2 and parts[0] in ("int", "float", "double"):
        return parts[-1].strip()
    return parts[0].strip() if parts else "x"

def _gen_expr(node):
    if not node:
        return "0"
    kind = (node.get("kind") or node.get("type") or "").lower()
    label = node.get("label") or ""
    ch = node.get("children") or []
    if "int" in kind or "float" in kind or "num" in kind or "lit" in kind:
        val = _extract_paren(label)
        return val.split(":")[-1].strip() if ":" in val else val
    if "ident" in kind or "var" in kind:
        val = _extract_paren(label)
        return val.split(":")[0].strip()
    if "unary" in kind:
        op = _extract_paren(label) or "-"
        return f"({op}{_gen_expr(ch[0]) if ch else '0'})"
    if "bin" in kind or "op" in kind or len(ch) == 2:
        op = _extract_paren(label)
        for sym in ["==", "!=", "<=", ">=", "&&", "||", "+", "-", "*", "/", "%", "<", ">"]:
            if sym in label:
                op = sym
                break
        return f"({_gen_expr(ch[0]) if len(ch) > 0 else '0'} {op} {_gen_expr(ch[1]) if len(ch) > 1 else '0'})"
    return _extract_paren(label) or "0"

def transpile_ast(ast_root, lang):
    out = []
    var_types = {}
    has_input = [False]

    def scan_inputs(node):
        if not node:
            return
        if isinstance(node, list):
            for x in node:
                scan_inputs(x)
            return
        k = (node.get("kind") or node.get("type") or "").lower()
        if "input" in k or "parho" in k or "read" in k:
            has_input[0] = True
        for c in (node.get("children") or []):
            scan_inputs(c)

    scan_inputs(ast_root)

    def walk(node, lvl):
        if not node:
            return
        if isinstance(node, list):
            for x in node:
                walk(x, lvl)
            return
        ind = "    " * lvl
        kind = (node.get("kind") or node.get("type") or "").lower()
        label = node.get("label") or ""
        ch = node.get("children") or []

        if "program" in kind or "block" in kind or "stmtlist" in kind:
            for c in ch:
                walk(c, lvl)
        elif "decl" in kind:
            is_flt = "float" in label.lower()
            name = _extract_var_name(label)
            var_types[name] = "float" if is_flt else "int"
            init = _gen_expr(ch[0]) if ch else ("0.0" if is_flt else "0")
            if lang == "python":
                out.append(f"{ind}{name} = {init}")
            else:
                tname = ("double" if lang == "java" else "float") if is_flt else "int"
                out.append(f"{ind}{tname} {name} = {init};")
        elif "assign" in kind:
            name = _extract_var_name(label)
            val = _gen_expr(ch[-1]) if ch else "0"
            out.append(f"{ind}{name} = {val}" if lang == "python" else f"{ind}{name} = {val};")
        elif "input" in kind or "parho" in kind or "read" in kind:
            name = _extract_var_name(label)
            if not name or name == "x":
                if ch:
                    name = _gen_expr(ch[0])
            is_flt = var_types.get(name) == "float"
            if lang == "python":
                cast_fn = "float" if is_flt else "int"
                out.append(f"{ind}{name} = {cast_fn}(input())")
            elif lang == "cpp":
                out.append(f"{ind}std::cin >> {name};")
            elif lang == "c":
                fmt = "%f" if is_flt else "%d"
                out.append(f'{ind}scanf("{fmt}", &{name});')
            elif lang == "java":
                nxt = "nextDouble()" if is_flt else "nextInt()"
                out.append(f"{ind}{name} = sc.{nxt};")
        elif "print" in kind or "likho" in kind:
            val = _gen_expr(ch[0]) if ch else "0"
            if lang == "c":
                out.append(f'{ind}printf("%g\\n", (double)({val}));')
            elif lang == "cpp":
                out.append(f"{ind}std::cout << ({val}) << std::endl;")
            elif lang == "java":
                out.append(f"{ind}System.out.println({val});")
            elif lang == "python":
                out.append(f"{ind}print({val})")
        elif "if" in kind or "agar" in kind:
            cond = _gen_expr(ch[0]) if ch else "1"
            if lang == "python":
                out.append(f"{ind}if {cond}:")
                if len(ch) > 1:
                    walk(ch[1], lvl + 1)
                if len(ch) > 2:
                    out.append(f"{ind}else:")
                    walk(ch[2], lvl + 1)
            else:
                out.append(f"{ind}if ({cond}) {{")
                if len(ch) > 1:
                    walk(ch[1], lvl + 1)
                if len(ch) > 2:
                    out.append(f"{ind}}} else {{")
                    walk(ch[2], lvl + 1)
                out.append(f"{ind}}}")
        elif "while" in kind or "jab_tak" in kind:
            cond = _gen_expr(ch[0]) if ch else "0"
            if lang == "python":
                out.append(f"{ind}while {cond}:")
                if len(ch) > 1:
                    walk(ch[1], lvl + 1)
            else:
                out.append(f"{ind}while ({cond}) {{")
                if len(ch) > 1:
                    walk(ch[1], lvl + 1)
                out.append(f"{ind}}}")
        else:
            for c in ch:
                walk(c, lvl)

    if lang == "c":
        out.extend(["#include <stdio.h>", "", "int main() {"])
        walk(ast_root, 1)
        out.extend(["    return 0;", "}"])
    elif lang == "cpp":
        out.extend(["#include <iostream>", "", "int main() {"])
        walk(ast_root, 1)
        out.extend(["    return 0;", "}"])
    elif lang == "java":
        if has_input[0]:
            out.append("import java.util.Scanner;")
            out.append("")
        out.extend(["public class Main {", "    public static void main(String[] args) {"])
        if has_input[0]:
            out.append("        Scanner sc = new Scanner(System.in);")
        walk(ast_root, 2)
        out.extend(["    }", "}"])
    elif lang == "python":
        out.append("# Generated Python 3 Code from UrduLang")
        walk(ast_root, 0)
        if len(out) == 1:
            out.append("pass")
    return "\n".join(out)

def compile_and_run_target(code_str, lang, user_stdin=""):
    with tempfile.TemporaryDirectory() as td:
        try:
            if lang == "c":
                s, e = os.path.join(td, "prog.c"), os.path.join(td, "prog")
                open(s, "w").write(code_str)
                c = subprocess.run(["gcc", s, "-o", e], capture_output=True, text=True, timeout=5)
                if c.returncode != 0:
                    return "", c.stderr
                r = subprocess.run([e], input=user_stdin, capture_output=True, text=True, timeout=5)
                return r.stdout, r.stderr
            elif lang == "cpp":
                s, e = os.path.join(td, "prog.cpp"), os.path.join(td, "prog")
                open(s, "w").write(code_str)
                c = subprocess.run(["g++", s, "-o", e], capture_output=True, text=True, timeout=5)
                if c.returncode != 0:
                    return "", c.stderr
                r = subprocess.run([e], input=user_stdin, capture_output=True, text=True, timeout=5)
                return r.stdout, r.stderr
            elif lang == "java":
                s = os.path.join(td, "Main.java")
                open(s, "w").write(code_str)
                c = subprocess.run(["javac", s], capture_output=True, text=True, timeout=8)
                if c.returncode != 0:
                    return "", c.stderr
                r = subprocess.run(["java", "-cp", td, "Main"], input=user_stdin, capture_output=True, text=True, timeout=5)
                return r.stdout, r.stderr
            elif lang == "python":
                s = os.path.join(td, "prog.py")
                open(s, "w").write(code_str)
                r = subprocess.run(["python3", s], input=user_stdin, capture_output=True, text=True, timeout=5)
                return r.stdout, r.stderr
        except Exception as ex:
            return "", str(ex)
    return "", ""

class CompilerHandler(http.server.SimpleHTTPRequestHandler):
    def do_POST(self):
        if self.path == "/compile":
            t0 = time.perf_counter()
            content_len = int(self.headers.get("Content-Length", 0))
            body = self.rfile.read(content_len).decode("utf-8")
            data = json.loads(body) if body else {}
            code = data.get("code", "")
            target = data.get("target", "tac")
            user_stdin = data.get("stdin", "")

            if target in ("c", "cpp", "java", "python") and is_direct_target_code(code, target):
                out, err = compile_and_run_target(code, target, user_stdin)
                res_obj = {
                    "tokens": [],
                    "ast": [],
                    "symbols": [],
                    "tac": [],
                    "output": out,
                    "errors": [{"phase": target.upper(), "line": 0, "message": err}] if err else [],
                    "target": target,
                    "generated_codes": {lg: (code if lg == target else f"// Direct {target.upper()} mode active") for lg in ("c", "cpp", "java", "python")}
                }
            else:
                with open("temp_web.urdu", "w", encoding="utf-8") as f:
                    f.write(code)
                subprocess.run(["./build/urdulang", "temp_web.urdu", "output.json"], input=user_stdin, text=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                with open("output.json", "r", encoding="utf-8") as f:
                    res_obj = json.load(f)
                res_obj["target"] = target
                res_obj["generated_codes"] = {lg: transpile_ast(res_obj.get("ast", []), lg) for lg in ("c", "cpp", "java", "python")}
                if target in ("c", "cpp", "java", "python") and not res_obj.get("errors"):
                    out, err = compile_and_run_target(res_obj["generated_codes"][target], target, user_stdin)
                    res_obj["output"] = out
                    if err:
                        res_obj.setdefault("errors", []).append({"phase": target.upper(), "line": 0, "message": err})

            res_obj["exec_ms"] = round((time.perf_counter() - t0) * 1000, 2)
            payload = json.dumps(res_obj).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            self.wfile.write(payload)
        else:
            self.send_error(404)

class ReusableServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True

if __name__ == "__main__":
    print(f"UrduLang Live Visualizer running at: http://localhost:{PORT}/visualizer/")
    with ReusableServer(("", PORT), CompilerHandler) as httpd:
        httpd.serve_forever()