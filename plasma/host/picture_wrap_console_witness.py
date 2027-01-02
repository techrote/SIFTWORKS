"""Fictional palette wrap CLI integration only; no simulated process commands."""
import pathlib
import re
import subprocess
import sys
import tempfile

def main():
    exe = pathlib.Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as temp:
        path = pathlib.Path(temp)
        cmds = """save before.txt
reference
picture begin
picture add rect 0 0 1 1 7 any single
picture preview
picture wrap-stage 0 0 3 2 1 0
picture wrap-review 0 0 3 2 1 0
picture wrap-stage 0 0 3 2 4 0
picture wrap-review 0 0 3 2 1 0
picture undo
picture redo
picture wrap-stage 0 0 3 2 1 0
picture wrap-review 0 0 3 2 1 0
picture wrap-stage 0 0 3 2 1 0
picture preview
picture undo
picture preview
picture redo
picture preview
save staged.txt
picture accept FRESH
reference
save accepted.txt
load accepted.txt
reference
save reopened.txt
picture begin
picture wrap-review 0 0 1 1 -2 3
picture wrap-review 0 0 3 2 2147483648 0
picture wrap-review 999 0 3 2 1 0
picture cancel
quit
"""
        run = subprocess.run([str(exe)],cwd=path,input=cmds,text=True,capture_output=True,check=True)
        frames=[]
        current=[]
        for line in run.stdout.splitlines():
            while line.startswith("> "):line=line[2:]
            if re.fullmatch(r"[.#MFSgA]+",line):
                current.append(line)
            elif current:
                frames.append(current);current=[]
        if current:frames.append(current)
        assert len(frames)==10, len(frames)
        original, drawn, review1, review2, review3, staged, undone, redone, accepted, reopened=frames
        assert drawn!=original
        expected=[list(row) for row in drawn]
        for y in range(2):
            for x in range(3):
                expected[y][(x+1)%3]=drawn[y][x]
        expected=["".join(row) for row in expected]
        assert expected!=drawn
        assert review1==review2==review3==staged==redone==accepted==reopened==expected
        assert undone==drawn
        assert (path/"before.txt").read_bytes()==(path/"staged.txt").read_bytes()
        assert (path/"accepted.txt").read_bytes()==(path/"reopened.txt").read_bytes()
        assert (path/"before.txt").read_bytes()!=(path/"accepted.txt").read_bytes()
        errors=run.stderr.splitlines()
        assert errors.count("Wrap review stale, mismatched or full draft; review again.")==3, errors
        assert "Wrap is invalid or unchanged." in errors
        assert errors.count("Invalid wrap selection or signed shift.")==2, errors
        assert run.stdout.count("Wrap staged as one edit; committed picture unchanged.")==1
        stale=subprocess.run([str(exe)],cwd=path,text=True,capture_output=True,check=True,input="""load accepted.txt
picture begin
picture wrap-review 0 0 3 2 -1 0
load before.txt
picture wrap-stage 0 0 3 2 -1 0
picture accept FRESH
save retained.txt
quit
""")
        assert "Wrap reviewed;" in stale.stdout
        assert "Wrap staged" not in stale.stdout
        assert "Begin an unchanged fresh picture draft first." in stale.stderr
        assert "Fresh nonempty unchanged-source draft" in stale.stderr
        assert (path/"retained.txt").read_bytes()==(path/"before.txt").read_bytes()
        print("PASS: 10 exact picture frames, three stale/mismatch refusals, invalid/no-op refusal, one atomic stage, byte-identical staged and reopened saves, stale committed source rejected.")

if __name__=="__main__":
    main()

