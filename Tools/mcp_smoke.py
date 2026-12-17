"""Exercise native UE 5.9 MCP on a new disposable GrassLab editor process."""
import atexit
import json
import socket
import subprocess
import sys
import time
import urllib.request
from pathlib import Path

VERSION = json.loads(Path("Plugins/OpenGrass/OpenGrass.uplugin").read_text())["VersionName"]

if len(sys.argv) != 3 or Path(sys.argv[2]).resolve() != Path("GrassLab.uproject").resolve():
    raise SystemExit("Use Tools/test_mcp.ps1")
editor, project = sys.argv[1:]
with socket.socket() as sock:
    sock.bind(("127.0.0.1", 0))
    port = sock.getsockname()[1]

log = Path("build/mcp.log")
log.parent.mkdir(exist_ok=True)
with log.open("wb") as output:
    process = subprocess.Popen(
        [editor, project, "-NoP4", "-unattended", "-NoCrashDialog", "-RenderOffscreen", "-nosound",
         "-NoLiveCoding", "-ModelContextProtocolStartServer", "-stdout", "-FullStdOutLogOutput",
         f"-ModelContextProtocolPort={port}"],
        stdout=output, stderr=subprocess.STDOUT,
    )

@atexit.register
def cleanup():
    if process.poll() is None:
        process.terminate()
        process.wait(timeout=15)

deadline = time.monotonic() + 240
while time.monotonic() < deadline and process.poll() is None:
    trace = log.read_text(errors="replace")
    if f"Starting MCP server on port {port}" in trace and "Completed OnFilesLoaded.Broadcast" in trace:
        break
    time.sleep(0.2)
else:
    raise RuntimeError("Editor startup failed, see build/mcp.log")

endpoint = f"http://127.0.0.1:{port}/mcp"
headers = {"Content-Type":"application/json", "Accept":"application/json, text/event-stream"}
sequence = 0
def request(method,params):
    global sequence
    sequence += 1
    body = dict(jsonrpc="2.0",method=method,params=params)
    if not method.startswith("notifications/"):
        body["id"]=sequence
    req = urllib.request.Request(endpoint,json.dumps(body).encode(),headers)
    local = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    with local.open(req,timeout=90) as reply:
        if reply.headers.get("Mcp-Session-Id"):
            headers["Mcp-Session-Id"]=reply.headers["Mcp-Session-Id"]
        if "id" not in body: return
        raw = reply.read().decode()
        if raw.startswith("event:") or raw.startswith("data:"):
            raw = next(line[5:] for line in raw.splitlines() if line.startswith("data:"))
        data = json.loads(raw)
        if "error" in data: raise RuntimeError(data["error"])
        return data["result"]

init = request("initialize",dict(protocolVersion="2025-06-18",capabilities={},clientInfo=dict(name="GrassLab",version=VERSION)))
headers["MCP-Protocol-Version"]=init["protocolVersion"]
request("notifications/initialized",{})

# Only edit a session tied to the disposable child. Keep the same session for
# the entire run, including shutdown, regardless of how long the calls take.
session = headers["Mcp-Session-Id"]
for _ in range(50):
    if process.poll() is not None:
        raise RuntimeError("Disposable editor exited during MCP startup")
    if f"Session initialized: {session}" in log.read_text(errors="replace"):
        break
    time.sleep(.1)
else:
    raise RuntimeError("Cannot confirm the MCP session in the disposable editor log")

def call(name, **kwargs):
    if process.poll() is not None or headers.get("Mcp-Session-Id")!=session:
        raise RuntimeError("Lost the disposable editor session")
    for _ in range(25):
        reply = request("tools/call",dict(name=name,arguments=kwargs))
        # The server explicitly declined the call before executing it.
        if not (reply.get("isError") and "running a slow task" in str(reply) and
                "This call made no changes" in str(reply)):
            return reply
        time.sleep(.2)
    raise RuntimeError("Editor still busy")

def invoke(name, *, editor_app=False, **kwargs):
    toolset = "EditorToolset.EditorAppToolset" if editor_app else "OpenGrassEditor.OpenGrassToolset"
    reply = call("call_tool", toolset_name=toolset, tool_name=name, arguments=kwargs)
    if reply.get("isError"):
        raise RuntimeError(reply)
    return reply.get("structuredContent", {}).get("returnValue")


def check(value, label):
    if not value:
        raise RuntimeError(f"Failed {label}. Inspect the local disposable session.")


plot = dict(center=dict(x=0, y=0, z=0), cells=dict(x=23, y=17), spacingCm=72, seed=83,
            density=1, scale=1, enterPixels=32, leavePixels=40)
before = invoke("ListMeadows")
plan = invoke("PlanMeadow", plot=plot)
check(plan["counts"]["roots"] == 391 and plan["triangles"] == 391*192, "plan")
invalid = call("call_tool", toolset_name="OpenGrassEditor.OpenGrassToolset", tool_name="PlanMeadow",
               arguments={"plot":{**plot, "density":-1}})
check(invalid.get("isError") and "Density" in str(invalid), "schema rejects invalid density")
check(invoke("PlanMeadow", plot={**plot, "leavePixels":16}).get("error"), "reject inverted thresholds")
check(invoke("ListMeadows") == before, "read-only planning")
args = dict(plot=plot, eye=dict(x=0, y=0, z=45000), horizontalFov=80, width=1920)
first = invoke("PreviewMeadow", **args)
check(first["id"] and first["counts"]["cards"] == 391 and first["triangles"] == 782, "distant preview")
check(invoke("PreviewMeadow", **{**args,"width":0}).get("error"), "reject invalid view")
check(len(invoke("ListMeadows")) == len(before)+1, "retained preview")
second = invoke("PreviewMeadow", **{**args, "eye":dict(x=0,y=0,z=180)})
check(second["counts"]["tufts"] == 391, "near preview")
check(not invoke("DiscardMeadow",id=first["id"]), "reject stale ID")
check(invoke("DiscardMeadow",id=second["id"]), "discard current preview")
check(invoke("ListMeadows") == before, "restored scene")
invoke("ExitEditor", editor_app=True, bDiscardUnsavedChanges=True)
if process.wait(timeout=90):
    raise RuntimeError("Editor exited with errors, see build/mcp.log")
print("Verified four Unreal MCP tools, counts, view changes and isolated discard.")
