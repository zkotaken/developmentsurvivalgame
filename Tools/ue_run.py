"""Runs a Python file (or statement) inside the open Unreal Editor over Python remote execution.

Usage: python Tools/ue_run.py path/to/script.py
       python Tools/ue_run.py -c "import unreal; print(unreal.SystemLibrary.get_engine_version())"
Uses the engine's own remote_execution client over loopback (127.0.0.1).
"""
import os
import sys
import time

ENGINE_PY = r"C:/Users/seanm/Epic Games/UE_5.8/Engine/Plugins/Experimental/PythonScriptPlugin/Content/Python"
sys.path.insert(0, os.environ.get("UE_REMOTE_EXEC_PATH", ENGINE_PY))
import remote_execution as rex  # noqa: E402


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    if sys.argv[1] == "-c":
        command, mode = sys.argv[2], rex.MODE_EXEC_STATEMENT
    else:
        command, mode = os.path.abspath(sys.argv[1]).replace("\\", "/"), rex.MODE_EXEC_FILE

    config = rex.RemoteExecutionConfig()
    config.multicast_bind_address = "127.0.0.1"
    remote = rex.RemoteExecution(config)
    remote.start()
    try:
        deadline = time.time() + 10
        while not remote.remote_nodes and time.time() < deadline:
            time.sleep(0.25)
        nodes = [n for n in remote.remote_nodes if n.get("project_name") == "SurvivalGame"]
        if not nodes:
            print("No SurvivalGame editor found. Is it open with Python remote execution on?")
            return 1
        remote.open_command_connection(nodes[0]["node_id"])
        result = remote.run_command(command, unattended=True, exec_mode=mode)
        for line in result.get("output", []):
            print(line["output"], end="")
        if not result.get("success"):
            print("FAILED:", result.get("result"))
            return 1
        return 0
    finally:
        remote.stop()


if __name__ == "__main__":
    sys.exit(main())
