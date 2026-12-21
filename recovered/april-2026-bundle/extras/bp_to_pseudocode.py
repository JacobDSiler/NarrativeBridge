#!/usr/bin/env python3
"""
bp_to_pseudocode.py — UE5 Blueprint clipboard to pseudocode
============================================================
USAGE:
  python bp_to_pseudocode.py my_nodes.txt          # from file
  python bp_to_pseudocode.py --clipboard           # from clipboard
  cat my_nodes.txt | python bp_to_pseudocode.py -  # from stdin
  python bp_to_pseudocode.py my_nodes.txt -o out.txt

HOW TO GET INPUT:
  1. Open Blueprint in UE5
  2. Select nodes (Ctrl+A for all)
  3. Ctrl+C to copy
  4. Paste into a .txt file  OR  use --clipboard
"""

import re, sys, io, argparse
from collections import defaultdict

NODE_LABELS = {
    "Event":"EVENT","CallFunction":"CALL","IfThenElse":"IF",
    "MacroInstance":"MACRO","VariableGet":"GET","VariableSet":"SET",
    "DynamicCast":"CAST","EnhancedInputAction":"INPUT",
    "ComponentBoundEvent":"EVENT","CustomEvent":"CUSTOM_EVENT",
    "FunctionEntry":"FUNCTION","FunctionResult":"RETURN",
    "AddDelegate":"BIND","RemoveDelegate":"UNBIND",
    "Timeline":"TIMELINE","SpawnActorFromClass":"SPAWN",
    "ForEachLoop":"FOR_EACH","WhileLoop":"WHILE","ForLoop":"FOR",
    "Sequence":"SEQUENCE","ExecutionSequence":"SEQUENCE","Select":"SELECT",
    "SwitchEnum":"SWITCH","SwitchInteger":"SWITCH",
    "SwitchString":"SWITCH","SwitchName":"SWITCH",
    "MakeArray":"MAKE_ARRAY","MakeStruct":"MAKE_STRUCT",
    "BreakStruct":"BREAK_STRUCT","Knot":"REROUTE",
}
EVENT_TYPES = {"Event","CustomEvent","FunctionEntry","ComponentBoundEvent","EnhancedInputAction"}
EXEC_CATS   = {"exec",""}
SKIP_PINS   = {"execute","then","else","self","OutputDelegate"}

# Matches a CustomProperties Pin (...) where the value may contain ONE level of
# nested parens (e.g. LinkedTo=(NodeA NodeA,) or PinType.PinSubCategoryObject=...)
PIN_RE = re.compile(r"CustomProperties Pin \(([^()]*(?:\([^()]*\)[^()]*)*)\)")


# ── Parsing ───────────────────────────────────────────────────────────────────

def parse_blocks(text):
    """
    Parse top-level Begin Object blocks from UE5 clipboard text.

    UE5 format nests a duplicate inner block inside each outer block:
        Begin Object Class=X Name="NodeA"      <- real outer block
           Begin Object Class=X Name="NodeA"   <- inner duplicate — SKIP
           End Object
           NodePosX=100                         <- real properties
           CustomProperties Pin (...)
        End Object

    We skip the inner duplicate entirely and collect only the outer block's
    own property lines.
    """
    blocks, lines = [], text.splitlines()
    depth, meta, body_lines = 0, None, []

    for line in lines:
        s = line.strip()
        if s.startswith("Begin Object") and depth == 0:
            depth = 1
            body_lines = []
            meta = re.match(r'Begin Object Class=([^\s]+)\s+Name="([^"]+)"', s)
        elif s.startswith("Begin Object") and depth > 0:
            depth += 1          # inner block starts — stop collecting
        elif s == "End Object" and depth > 1:
            depth -= 1          # inner block ends — resume collecting
        elif s == "End Object" and depth == 1:
            depth = 0
            if meta:
                blocks.append({"cls": meta.group(1), "name": meta.group(2),
                                "body": "\n".join(body_lines)})
            meta, body_lines = None, []
        elif depth == 1:
            body_lines.append(line)
        # depth > 1: inside inner duplicate — silently skip

    return blocks


def make_node(block):
    cls   = block["cls"]
    body  = block["body"]
    short = cls.split(".")[-1].replace("K2Node_", "")
    return {
        "name":    block["name"],
        "type":    short,
        "label":   _label(short, body),
        "pos_x":   _int(body, "NodePosX"),
        "pos_y":   _int(body, "NodePosY"),
        "pins":    _pins(body),
        "comment": _str(body, "NodeComment"),
    }


def _label(short, body):
    pfx = NODE_LABELS.get(short, short.upper())
    for pat in [
        r'FunctionReference=\([^)]*MemberName="([^"]+)"',
        r'EventReference=\([^)]*MemberName="([^"]+)"',
        r'CustomFunctionName="([^"]+)"',
        r'VariableReference=\([^)]*MemberName="([^"]+)"',
        r'MacroGraphReference=\([^)]*MacroName="([^"]+)"',
        r'DelegatePropertyName="([^"]+)"',
        r'TimelineName="([^"]+)"',
    ]:
        m = re.search(pat, body)
        if m:
            return f"{pfx} {m.group(1)}"
    m = re.search(r"InputAction=([^\s,\)]+)", body)
    if m:
        return f"{pfx} {m.group(1).split('.')[-1].strip(chr(39)+chr(34))}"
    return pfx


def _pins(body):
    result = []
    for m in PIN_RE.finditer(body):
        p = _pin(m.group(1))
        if p:
            result.append(p)
    return result


def _pin(s):
    def get(k):
        m = re.search(rf'\b{re.escape(k)}="([^"]*)"', s)
        if m: return m.group(1)
        m = re.search(rf'\b{re.escape(k)}=([^,\)]+)', s)
        return m.group(1).strip() if m else ""

    if get("bHidden") == "True":
        return None

    links = []
    lm = re.search(r"LinkedTo=\(([^)]*)\)", s)
    if lm:
        for part in lm.group(1).split(","):
            part = part.strip()
            if part:
                links.append(part.split()[0])

    return {
        "name":      get("PinName"),
        "dir":       "in" if "Input" in get("Direction") else "out",
        "cat":       get("PinType.PinCategory") or get("PinCategory"),
        "default":   get("DefaultValue") or get("AutogeneratedDefaultValue"),
        "linked_to": links,
    }


def _int(body, key):
    m = re.search(rf"^{key}=(-?\d+)", body, re.MULTILINE)
    return int(m.group(1)) if m else 0


def _str(body, key):
    m = re.search(rf'{key}="([^"]*)"', body)
    return m.group(1) if m else ""


# ── Graph ─────────────────────────────────────────────────────────────────────

def build_graph(nodes):
    nmap  = {n["name"]: n for n in nodes}
    succs = defaultdict(list)
    dlink = defaultdict(list)

    for node in nodes:
        for p in node["pins"]:
            if p["dir"] == "out" and p["cat"] in EXEC_CATS:
                for t in p["linked_to"]:
                    if t in nmap:
                        succs[node["name"]].append((p["name"], t))
            elif p["dir"] == "in" and p["cat"] not in EXEC_CATS:
                for s in p["linked_to"]:
                    if s in nmap:
                        dlink[node["name"]].append((p["name"], s))

    return nmap, succs, dlink


def find_roots(nodes, nmap, succs):
    has_exec_in = set()
    for n in nodes:
        for p in n["pins"]:
            if p["dir"] == "in" and p["cat"] in EXEC_CATS and p["linked_to"]:
                has_exec_in.add(n["name"])

    result = []
    for n in nodes:
        is_ev        = n["type"] in EVENT_TYPES
        has_exec_out = any(p["dir"] == "out" and p["cat"] in EXEC_CATS for p in n["pins"])
        if is_ev or (has_exec_out and n["name"] not in has_exec_in):
            result.append(n["name"])

    result.sort(key=lambda k: (nmap[k]["pos_y"], nmap[k]["pos_x"]))
    return result


# ── Rendering ─────────────────────────────────────────────────────────────────

TRIVIAL = {"", "None", "()", "0", "0.0", "0,0,0", "false", "0.000000", "0,0,0,0"}


def data_inputs(name, nmap, dlink):
    result = {}
    for pin_name, src in dlink.get(name, []):
        if pin_name in SKIP_PINS:
            continue
        if src in nmap:
            s = nmap[src]
            result[pin_name] = (s["label"].replace("GET ", "")
                                if s["type"] == "VariableGet"
                                else f"<{s['label']}>")
        else:
            result[pin_name] = f"<{src}>"
    node = nmap.get(name)
    if node:
        for p in node["pins"]:
            if (p["dir"] == "in" and p["cat"] not in EXEC_CATS
                    and p["name"] not in SKIP_PINS
                    and p["name"] not in result
                    and p["default"] and p["default"] not in TRIVIAL):
                result[p["name"]] = p["default"]
    return result


def fmt(d):
    return ", ".join(f"{k}={v}" for k, v in d.items()) if d else ""


def render_node(name, nmap, succs, dlink, out, indent, visited, seen):
    if name not in nmap:
        out.write(" "*indent + f"→ <missing: {name}>\n"); return
    if name in visited:
        out.write(" "*indent + f"→ <loop back to: {nmap[name]['label']}>\n"); return

    visited = visited | {name}
    seen.add(name)
    n   = nmap[name]
    t   = n["type"]
    lbl = n["label"]
    pad = " " * indent
    d   = data_inputs(name, nmap, dlink)

    if n["comment"]:
        out.write(f"{pad}# {n['comment']}\n")

    # Invisible reroute node — just follow the wire
    if t == "Knot":
        for _, tgt in succs.get(name, []):
            render_node(tgt, nmap, succs, dlink, out, indent, visited, seen)
        return

    def follow(extra=2):
        for _, tgt in succs.get(name, []):
            render_node(tgt, nmap, succs, dlink, out, indent+extra, visited, seen)

    if t in EVENT_TYPES:
        out.write(f"{pad}[{lbl}]\n")
        follow()

    elif t == "IfThenElse":
        out.write(f"{pad}IF ( {d.get('Condition','?')} )\n")
        bmap = {pn: tgt for pn, tgt in succs.get(name, [])}
        for bpin, blbl in [("then","THEN"), ("else","ELSE")]:
            out.write(f"{pad}  {blbl}:\n")
            if bpin in bmap:
                render_node(bmap[bpin], nmap, succs, dlink, out, indent+4, visited, seen)
            else:
                out.write(f"{pad}    (nothing)\n")

    elif t in ("SwitchEnum","SwitchInteger","SwitchString","SwitchName"):
        sel = d.get("Selection", d.get("Index","?"))
        out.write(f"{pad}SWITCH ( {sel} )\n")
        for pn, tgt in succs.get(name, []):
            out.write(f"{pad}  CASE {pn}:\n")
            render_node(tgt, nmap, succs, dlink, out, indent+4, visited, seen)

    elif t in ("Sequence","ExecutionSequence"):
        out.write(f"{pad}SEQUENCE\n")
        for pn, tgt in sorted(succs.get(name,[]), key=lambda x: x[0]):
            out.write(f"{pad}  [{pn.upper()}]:\n")
            render_node(tgt, nmap, succs, dlink, out, indent+4, visited, seen)

    elif t in ("ForEachLoop","ForLoop","WhileLoop"):
        arr = d.get("Array", d.get("FirstIndex", d.get("Condition","?")))
        out.write(f"{pad}{lbl} ( {arr} )\n")
        body_tgt = done_tgt = None
        for pn, tgt in succs.get(name,[]):
            if "LoopBody" in pn or pn == "then": body_tgt = tgt
            else: done_tgt = tgt
        if body_tgt:
            out.write(f"{pad}  BODY:\n")
            render_node(body_tgt, nmap, succs, dlink, out, indent+4, visited, seen)
        if done_tgt:
            out.write(f"{pad}  COMPLETED:\n")
            render_node(done_tgt, nmap, succs, dlink, out, indent+4, visited, seen)

    elif t == "FunctionResult":
        out.write(f"{pad}RETURN" + (f" ( {fmt(d)} )" if d else "") + "\n")

    else:
        args = fmt(d)
        out.write(f"{pad}{lbl}" + (f"( {args} )" if args else "") + "\n")
        follow()


def render(nodes, out):
    if not nodes:
        out.write("# No nodes found.\n"); return

    nmap, succs, dlink = build_graph(nodes)
    rs = find_roots(nodes, nmap, succs)

    if not rs:
        out.write("# No entry points found.\n")
        out.write("# Tip: include Event or Function Entry nodes in your selection.\n\n")
        out.write("# All nodes (flat):\n")
        for n in sorted(nodes, key=lambda x: (x["pos_y"], x["pos_x"])):
            d = data_inputs(n["name"], nmap, dlink)
            out.write(f"  {n['label']}" + (f"( {fmt(d)} )" if d else "") + "\n")
        return

    seen = set()
    for r in rs:
        if r in seen: continue
        out.write("─"*60 + "\n")
        render_node(r, nmap, succs, dlink, out, 0, set(), seen)
        out.write("\n")


# ── CLI ───────────────────────────────────────────────────────────────────────

def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("input", nargs="?")
    ap.add_argument("--clipboard", "-c", action="store_true",
                    help="Read from system clipboard")
    ap.add_argument("--output", "-o", default=None,
                    help="Write to file instead of stdout")
    args = ap.parse_args()

    text = ""
    if args.clipboard:
        try:
            import subprocess, platform
            if platform.system() == "Darwin":
                text = subprocess.check_output(["pbpaste"]).decode("utf-8","replace")
            elif platform.system() == "Windows":
                import tkinter as tk
                r=tk.Tk(); r.withdraw(); text=r.clipboard_get(); r.destroy()
            else:
                text = subprocess.check_output(
                    ["xclip","-selection","clipboard","-o"],
                    stderr=subprocess.DEVNULL).decode("utf-8","replace")
        except Exception as e:
            sys.exit(f"Clipboard read failed: {e}")
    elif args.input == "-" or (args.input is None and not sys.stdin.isatty()):
        text = sys.stdin.read()
    elif args.input:
        try:
            text = open(args.input, encoding="utf-8", errors="replace").read()
        except FileNotFoundError:
            sys.exit(f"Not found: {args.input}")
    else:
        ap.print_help(); sys.exit(0)

    if not text.strip():
        sys.exit("Input is empty.")

    blocks = parse_blocks(text)
    if not blocks:
        sys.exit("No Blueprint nodes found.\n"
                 "Select nodes in UE5 (Ctrl+A), copy (Ctrl+C), paste into a .txt file.")

    nodes = [make_node(b) for b in blocks]

    buf = io.StringIO()
    buf.write(f"# Blueprint pseudocode  ({len(nodes)} nodes)\n\n")
    render(nodes, buf)

    result = buf.getvalue()
    if args.output:
        open(args.output, "w", encoding="utf-8").write(result)
        print(f"Written to {args.output}")
    else:
        print(result)


if __name__ == "__main__":
    main()
