from http.server import BaseHTTPRequestHandler
import json
import re
import time

URDU_KEYWORDS = {
    "rakho", "int", "float", "ashariya", "string", "bool",
    "likho", "parho", "agar", "warna", "jab_tak", "wapis", "sahi", "galat"
}

def tokenize_urdu(code):
    spec = [
        ("STRING",  r'"[^"]*"|\'[^\']*\''),
        ("FLOAT",   r'\b\d+\.\d+\b'),
        ("INT",     r'\b\d+\b'),
        ("OP",      r'==|!=|<=|>=|&&|\|\||[+\-*/%=<>!]'),
        ("DELIM",   r'[()\[\]{};,.:#]'),
        ("IDENT",   r'[A-Za-z_][A-Za-z0-9_]*'),
        ("SKIP",    r'[ \t\r]+'),
        ("UNKNOWN", r'.')
    ]
    rx = "|".join(f"(?P<{n}>{p})" for n, p in spec)
    tokens = []
    for line_no, raw in enumerate(code.splitlines(), 1):
        line = raw.split("//")[0]
        for m in re.finditer(rx, line):
            k = m.lastgroup
            v = m.group()
            if k == "SKIP":
                continue
            if k == "IDENT":
                cat = f"KW_{v.upper()}" if v in URDU_KEYWORDS else "IDENTIFIER"
            elif k == "FLOAT":
                cat = "FLOAT_LITERAL"
            elif k == "INT":
                cat = "INT_LITERAL"
            elif k == "STRING":
                cat = "STRING_LITERAL"
            elif k == "OP":
                cat = "OPERATOR"
            elif k == "DELIM":
                cat = "DELIMITER"
            else:
                cat = "UNKNOWN"
            tokens.append({"line": line_no, "type": cat, "category": cat, "lexeme": v, "value": v})
    return tokens

def detect_language_mismatch(code, target):
    stripped = "\n".join(l.split("//")[0].split("# ")[0] for l in code.splitlines())
    has_cpp = bool(re.search(r'(#include\s*<iostream>|using\s+namespace\s+std|cout\s*<<|cin\s*>>)', code))
    has_c = bool(re.search(r'(#include\s*<stdio\.h>|printf\s*\(|scanf\s*\()', code))
    has_java = bool(re.search(r'(public\s+class\s+|System\.out\.println|Scanner\s+\w+\s*=\s*new\s+Scanner)', code))
    has_py = bool(re.search(r'(^\s*def\s+\w+\s*\(|^\s*elif\s+|int\s*\(\s*input\s*\(\s*\)\s*\)|^\s*print\s*\()', stripped, re.M)) and not (has_cpp or has_c or has_java)

    if "py" in target:
        if has_cpp:
            return "Language Mismatch Error: C++ syntax (#include <iostream> / cout / cin) detected while Target is set to Python 3!"
        if has_c:
            return "Language Mismatch Error: C syntax (#include <stdio.h> / printf / scanf) detected while Target is set to Python 3!"
        if has_java:
            return "Language Mismatch Error: Java syntax (public class / System.out.println) detected while Target is set to Python 3!"
    elif "cpp" in target or "c++" in target:
        if has_py:
            return "Language Mismatch Error: Python syntax (print / input / indentation) detected while Target is set to C++ (G++)!"
        if has_java:
            return "Language Mismatch Error: Java syntax (public class / System.out) detected while Target is set to C++ (G++)!"
    elif "java" in target:
        if has_py:
            return "Language Mismatch Error: Python syntax detected while Target is set to Java (JDK)!"
        if has_cpp or has_c:
            return "Language Mismatch Error: C/C++ syntax (#include / cout / printf) detected while Target is set to Java (JDK)!"
    else:  # Target: C (GCC)
        if has_py:
            return "Language Mismatch Error: Python syntax (print / input) detected while Target is set to C (GCC)!"
        if has_cpp:
            return "Language Mismatch Error: C++ syntax (<iostream> / cout / cin) detected while Target is set to C (GCC)!"
        if has_java:
            return "Language Mismatch Error: Java syntax (public class / System.out) detected while Target is set to C (GCC)!"
    return ""

def compile_urdu_to_py_and_phases(code):
    tokens = tokenize_urdu(code)
    symbols = {}
    tac = []
    opt_tac = []
    ast_children = []
    py_lines = []
    errors = []
    t_cnt = [1]
    l_cnt = [1]

    def new_t():
        t = f"t{t_cnt[0]}"
        t_cnt[0] += 1
        return t

    def new_l():
        l = f"L{l_cnt[0]}"
        l_cnt[0] += 1
        return l

    def add_tac(op, a1, a2, res, opt=True):
        item = {"op": op, "operator": op, "arg1": str(a1), "arg2": str(a2), "result": str(res)}
        tac.append(item)
        if opt:
            opt_tac.append(item)

    def expr_ast(expr):
        expr = expr.strip()
        if expr.startswith("(") and expr.endswith(")"):
            expr = expr[1:-1].strip()
        for op in ["==", "!=", "<=", ">=", "<", ">", "+", "-", "*", "/", "%"]:
            if op in expr:
                lhs, rhs = expr.split(op, 1)
                if lhs.strip() and rhs.strip():
                    return {"kind": "BinaryOp", "label": f"BinaryOp ({op})", "children": [expr_ast(lhs), expr_ast(rhs)]}
        if re.match(r'^\d+(\.\d+)?$', expr):
            return {"kind": "Literal", "label": f"Number ({expr})", "children": []}
        if expr.startswith(('"', "'")) and expr.endswith(('"', "'")):
            return {"kind": "StringLiteral", "label": f"String ({expr})", "children": []}
        return {"kind": "Identifier", "label": f"Ident ({expr})", "children": []}

    def expr_tac(expr):
        expr = expr.strip()
        if expr.startswith("(") and expr.endswith(")"):
            expr = expr[1:-1].strip()
        for op in ["==", "!=", "<=", ">=", "<", ">", "+", "-", "*", "/", "%"]:
            if op in expr:
                lhs, rhs = expr.split(op, 1)
                lhs, rhs = lhs.strip(), rhs.strip()
                if lhs and rhs:
                    t = new_t()
                    add_tac(op, lhs, rhs, t, opt=False)
                    if re.match(r'^\d+$', lhs) and re.match(r'^\d+$', rhs) and op in ("+", "-", "*"):
                        opt_tac.append({"op": "=", "operator": "=", "arg1": str(eval(f"{lhs}{op}{rhs}")), "arg2": "", "result": t})
                    else:
                        opt_tac.append({"op": op, "operator": op, "arg1": lhs, "arg2": rhs, "result": t})
                    return t
        return expr

    indent = 0
    block_stack = []
    for line_no, raw in enumerate(code.splitlines(), 1):
        line = raw.split("//")[0].strip()
        if not line:
            continue
        if line.startswith("}"):
            indent = max(0, indent - 1)
            if block_stack:
                btype, l_start, l_end = block_stack.pop()
                if btype == "while":
                    add_tac("GOTO", "", "", l_start)
                add_tac("LABEL", "", "", l_end)
            line = line[1:].strip()
            if not line:
                continue

        pad = "    " * indent
        clean = line.rstrip(";").strip()

        m_decl = re.match(r'^(rakho|ashariya)(?:\s+(int|float|ashariya|string|bool))?\s+([A-Za-z_][A-Za-z0-9_]*)\s*(?:=\s*(.+))?$', clean)
        if m_decl:
            kw, opt_type, vname, rhs = m_decl.groups()
            rhs_val = rhs.strip() if rhs else "0"
            if opt_type in ("float", "ashariya") or kw == "ashariya" or re.match(r'^\d+\.\d+$', rhs_val):
                dtype = "float"
            elif opt_type == "string" or rhs_val.startswith(('"', "'")):
                dtype = "string"
            else:
                dtype = "int"
            symbols[vname] = {"name": vname, "type": dtype, "scope": "local" if indent > 0 else "global", "line": line_no, "value": rhs_val}
            ast_children.append({"kind": "VarDecl", "label": f"Decl ({dtype} {vname})", "children": [expr_ast(rhs_val)]})
            tr = expr_tac(rhs_val)
            add_tac("=", tr, "", vname)
            py_lines.append(f"{pad}{vname} = {rhs_val}")
            continue

        m_print = re.match(r'^likho\s*\((.*)\)$', clean)
        if m_print:
            arg = m_print.group(1).strip()
            ast_children.append({"kind": "PrintStmt", "label": f"Likho ({arg})", "children": [expr_ast(arg)]})
            tv = expr_tac(arg)
            add_tac("PRINT", tv, "", "stdout")
            py_lines.append(f"{pad}print({arg})")
            continue

        m_read = re.match(r'^parho\s*\(([A-Za-z_][A-Za-z0-9_]*)\)$', clean)
        if m_read:
            vname = m_read.group(1)
            cast = "float" if symbols.get(vname, {}).get("type") == "float" else "int"
            ast_children.append({"kind": "InputStmt", "label": f"Parho ({vname})", "children": []})
            add_tac("READ", "stdin", "", vname)
            py_lines.append(f"{pad}{vname} = {cast}(input())")
            continue

        m_while = re.match(r'^jab_tak\s*\((.*)\)\s*\{?$', clean)
        if m_while:
            cond = m_while.group(1).strip()
            ls, le = new_l(), new_l()
            add_tac("LABEL", "", "", ls)
            tc = expr_tac(cond)
            add_tac("IF_FALSE", tc, "", le)
            ast_children.append({"kind": "WhileStmt", "label": f"JabTak ({cond})", "children": [expr_ast(cond)]})
            py_lines.append(f"{pad}while {cond}:")
            indent += 1
            block_stack.append(("while", ls, le))
            continue

        m_elif = re.match(r'^warna\s+agar\s*\((.*)\)\s*\{?$', clean)
        if m_elif:
            cond = m_elif.group(1).strip()
            le = new_l()
            tc = expr_tac(cond)
            add_tac("IF_FALSE", tc, "", le)
            ast_children.append({"kind": "ElifStmt", "label": f"WarnaAgar ({cond})", "children": [expr_ast(cond)]})
            py_lines.append(f"{pad}elif {cond}:")
            indent += 1
            block_stack.append(("elif", "", le))
            continue

        m_if = re.match(r'^agar\s*\((.*)\)\s*\{?$', clean)
        if m_if:
            cond = m_if.group(1).strip()
            le = new_l()
            tc = expr_tac(cond)
            add_tac("IF_FALSE", tc, "", le)
            ast_children.append({"kind": "IfStmt", "label": f"Agar ({cond})", "children": [expr_ast(cond)]})
            py_lines.append(f"{pad}if {cond}:")
            indent += 1
            block_stack.append(("if", "", le))
            continue

        if clean.startswith("warna"):
            py_lines.append(f"{pad}else:")
            indent += 1
            block_stack.append(("else", "", new_l()))
            continue

        m_assign = re.match(r'^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.+)$', clean)
        if m_assign:
            vname, rhs = m_assign.groups()
            if vname not in symbols:
                symbols[vname] = {"name": vname, "type": "int", "scope": "global", "line": line_no, "value": rhs}
            else:
                symbols[vname]["value"] = rhs
            ast_children.append({"kind": "AssignStmt", "label": f"Assign ({vname})", "children": [expr_ast(rhs)]})
            tr = expr_tac(rhs)
            add_tac("=", tr, "", vname)
            py_lines.append(f"{pad}{vname} = {rhs}")

    py_code = "\n".join(py_lines) if py_lines else "pass"
    c_body = "\n".join("    " + l.replace(":", " {") + (";" if not l.endswith(":") and not l.strip().startswith("}") else "") for l in py_lines)
    c_code = f"#include <stdio.h>\n\nint main() {{\n{c_body}\n    return 0;\n}}"
    cpp_code = f"#include <iostream>\n\nint main() {{\n{c_body}\n    return 0;\n}}"
    java_code = f"public class Main {{\n    public static void main(String[] args) {{\n{c_body}\n    }}\n}}"

    return {
        "tokens": tokens,
        "ast": [{"kind": "Program", "label": "Program (UrduLang)", "children": ast_children}],
        "symbols": list(symbols.values()),
        "tac": tac,
        "optimized_tac": opt_tac,
        "optimized": opt_tac,
        "optimizer": opt_tac,
        "errors": errors,
        "generated_codes": {"python": py_code, "c": c_code, "cpp": cpp_code, "java": java_code}
    }

def run_python_sandbox(py_code, stdin_str):
    import io, contextlib
    lines = iter(stdin_str.splitlines())
    out_buf = io.StringIO()
    def fake_input(prompt=""):
        try:
            return next(lines)
        except StopIteration:
            return "1"
    env = {"__builtins__": __builtins__, "input": fake_input}
    try:
        with contextlib.redirect_stdout(out_buf):
            exec(py_code, env)
        return out_buf.getvalue(), ""
    except Exception as e:
        return out_buf.getvalue(), str(e)

def transpile_clike_to_py(code):
    py = []
    indent = 0
    for raw in code.splitlines():
        line = raw.split("//")[0].strip()
        if not line or line.startswith(("#", "using ", "import ", "public class", "public static void main", "int main", "Scanner ")):
            continue
        if line == "return 0;":
            continue
        if line.startswith("}"):
            indent = max(0, indent - 1)
            line = line[1:].strip()
            if not line:
                continue
        pad = "    " * indent
        if line.startswith("else if"):
            cond = re.search(r'\((.*)\)', line).group(1)
            cond = cond.replace("&&", " and ").replace("||", " or ").replace("!", " not ").replace("/", "//")
            py.append(f"{pad}elif {cond}:")
            indent += 1
            continue
        if line.startswith("else"):
            py.append(f"{pad}else:")
            indent += 1
            continue
        if line.startswith("if"):
            cond = re.search(r'\((.*)\)', line).group(1)
            cond = cond.replace("&&", " and ").replace("||", " or ").replace("!", " not ").replace("/", "//")
            py.append(f"{pad}if {cond}:")
            indent += 1
            continue
        if line.startswith("while"):
            cond = re.search(r'\((.*)\)', line).group(1)
            cond = cond.replace("&&", " and ").replace("||", " or ").replace("/", "//")
            py.append(f"{pad}while {cond}:")
            indent += 1
            continue
        clean = line.rstrip(";").strip()
        if clean.startswith("cout <<"):
            parts = [p.strip() for p in clean[7:].split("<<") if p.strip() != "endl"]
            expr = " + ".join(p if p.startswith('"') else f"str({p.replace('/', '//')})" for p in parts)
            py.append(f"{pad}print({expr})")
            continue
        if clean.startswith("System.out.println"):
            inner = re.search(r'System\.out\.println\((.*)\)', clean).group(1)
            parts = [p.strip() for p in inner.split("+")]
            expr = " + ".join(p if p.startswith('"') else f"str({p.replace('/', '//')})" for p in parts)
            py.append(f"{pad}print({expr})")
            continue
        if clean.startswith("cin >>"):
            var = clean[6:].strip()
            py.append(f"{pad}{var} = int(input())")
            continue
        if "sc.nextInt()" in clean:
            var = re.sub(r'^(int|long)\s+', '', clean.split("=")[0]).strip()
            py.append(f"{pad}{var} = int(input())")
            continue
        m_multi = re.match(r'^(int|float|double|long)\s+([A-Za-z0-9_,\s]+)$', clean)
        if m_multi and "=" not in clean:
            for v in m_multi.group(2).split(","):
                py.append(f"{pad}{v.strip()} = 0")
            continue
        clean = re.sub(r'^(int|float|double|long|boolean|bool)\s+', '', clean)
        clean = clean.replace("true", "True").replace("false", "False").replace("/", "//")
        if clean == "break":
            py.append(f"{pad}break")
        elif "=" in clean:
            py.append(f"{pad}{clean}")
    return "\n".join(py) if py else "pass"

class handler(BaseHTTPRequestHandler):
    def do_POST(self):
        t0 = time.perf_counter()
        clen = int(self.headers.get("Content-Length", 0))
        body = self.rfile.read(clen).decode("utf-8")
        data = json.loads(body) if body else {}
        code = data.get("code", "")
        target = str(data.get("target", "python")).lower().strip()
        user_stdin = data.get("stdin", "")

        is_urdu = any(k in code for k in ("rakho ", "likho(", "parho(", "jab_tak", "agar ", "agar("))
        if is_urdu:
            res_obj = compile_urdu_to_py_and_phases(code)
            out, err = run_python_sandbox(res_obj["generated_codes"]["python"], user_stdin)
            res_obj["output"] = out
            if err:
                res_obj["errors"].append({"phase": "RUNTIME", "line": 0, "message": err})
        else:
            mismatch_err = detect_language_mismatch(code, target)
            if mismatch_err:
                res_obj = compile_urdu_to_py_and_phases(code)
                res_obj["output"] = ""
                res_obj["errors"].append({"phase": "SYNTAX / TARGET CHECK", "line": 1, "message": mismatch_err})
            elif "py" in target:
                res_obj = compile_urdu_to_py_and_phases(code)
                res_obj["ast"][0]["label"] = "Program (Python 3)"
                res_obj["generated_codes"] = {lg: (code if "py" in lg else "# Direct Python 3 mode") for lg in ("c", "cpp", "java", "python")}
                out, err = run_python_sandbox(code, user_stdin)
                res_obj["output"] = out
                if err:
                    res_obj["errors"].append({"phase": "PYTHON", "line": 0, "message": err})
            else:
                lang_key = "cpp" if ("cpp" in target or "c++" in target) else ("java" if "java" in target else "c")
                res_obj = compile_urdu_to_py_and_phases(code)
                res_obj["ast"][0]["label"] = f"Program ({lang_key.upper()})"
                res_obj["generated_codes"] = {lg: (code if lg == lang_key else f"// Direct {lang_key.upper()} mode") for lg in ("c", "cpp", "java", "python")}
                py_equiv = transpile_clike_to_py(code)
                out, err = run_python_sandbox(py_equiv, user_stdin)
                res_obj["output"] = out
                if err:
                    res_obj["errors"].append({"phase": lang_key.upper(), "line": 0, "message": err})

        res_obj["target"] = target
        res_obj["exec_ms"] = round((time.perf_counter() - t0) * 1000, 2)
        out_bytes = json.dumps(res_obj).encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(out_bytes)))
        self.end_headers()
        self.wfile.write(out_bytes)
