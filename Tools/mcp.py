"""Tiny Unreal MCP client (streamable HTTP, stdlib only). Works from any shell/provider.
  python Tools/mcp.py --list                       # list toolsets
  python Tools/mcp.py --describe <Toolset>         # tool schemas of a toolset
  python Tools/mcp.py <Toolset> <Tool> '<json>'    # call a tool via call_tool
  python Tools/mcp.py - <MetaTool> '<json>'        # call a top-level tool (list_toolsets, describe_toolset, ...)
  python Tools/mcp.py --raw tools/list             # raw JSON-RPC method
Env: UE_MCP_URL (default http://127.0.0.1:8000/mcp).
"""
import json, os, sys, urllib.request

URL = os.environ.get("UE_MCP_URL", "http://127.0.0.1:8000/mcp")
_sid = None
_id = 0


def rpc(method, params=None, notify=False):
    global _sid, _id
    body = {"jsonrpc": "2.0", "method": method}
    if params is not None:
        body["params"] = params
    if not notify:
        _id += 1
        body["id"] = _id
    h = {"Content-Type": "application/json", "Accept": "application/json, text/event-stream"}
    if _sid:
        h["Mcp-Session-Id"] = _sid
    req = urllib.request.Request(URL, json.dumps(body).encode(), h)
    with urllib.request.urlopen(req, timeout=600) as r:
        _sid = r.headers.get("Mcp-Session-Id", _sid)
        raw = r.read().decode("utf-8", "replace")
    if notify or not raw.strip():
        return None
    if raw.lstrip().startswith("{"):
        return json.loads(raw)
    for line in raw.splitlines():  # SSE
        if line.startswith("data:"):
            d = json.loads(line[5:].strip())
            if d.get("id") == _id:
                return d
    return None


def init():
    rpc("initialize", {"protocolVersion": "2025-03-26", "capabilities": {},
                       "clientInfo": {"name": "main-cli", "version": "1"}})
    rpc("notifications/initialized", notify=True)


def tool(name, args):
    r = rpc("tools/call", {"name": name, "arguments": args})
    return r.get("result", r) if r else r


def show(r):
    if isinstance(r, dict) and "content" in r:
        for c in r["content"]:
            print(c.get("text", json.dumps(c)))
        if r.get("isError"):
            print("[isError]")
    else:
        print(json.dumps(r, indent=1))


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        print(__doc__); sys.exit(1)
    init()
    if a[0] == "--list":
        show(tool("list_toolsets", {}))
    elif a[0] == "--describe":
        show(tool("describe_toolset", {"toolset_name": a[1]}))
    elif a[0] == "--raw":
        print(json.dumps(rpc(a[1], json.loads(a[2]) if len(a) > 2 else None), indent=1))
    elif a[0] == "-":
        show(tool(a[1], json.loads(a[2]) if len(a) > 2 else {}))
    else:
        show(tool("call_tool", {"toolset_name": a[0], "tool_name": a[1],
                                "arguments": json.loads(a[2]) if len(a) > 2 else {}}))
