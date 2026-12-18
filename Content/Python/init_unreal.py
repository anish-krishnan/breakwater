"""Only modify editor packages in an editor session, never during cook/play."""
import runpy
from pathlib import Path
import unreal

args = unreal.SystemLibrary.get_command_line().lower().split()
if "-game" not in args and not any(arg.startswith("-run=") for arg in args):
    runpy.run_path(str(Path(__file__).with_name("setup_editor.py")))
