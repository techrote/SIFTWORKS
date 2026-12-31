#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Black-box virtual coating display versus independently decoded native saves."""
import pathlib
import re
import subprocess
import sys
import tempfile
from workflow_cli_qa import model, open_air

checks = 0
def expect(ok, message):
    global checks
    checks += 1
    if not ok:
        raise AssertionError(message)

def main(exe, directory):
    def run(commands, error=None):
        result = subprocess.run([exe], input="\n".join(commands+["quit"])+"\n",
                                text=True, capture_output=True, cwd=directory,
                                timeout=60, check=True)
        expect((error in result.stderr) if error else not result.stderr,
               "expected CLI diagnostic")
        pieces = result.stdout.split("> ")
        expect(len(pieces) == len(commands)+2, "response count")
        return [p for c,p in zip(commands,pieces[1:]) if c == "coating-observation"]
    def data(name):
        return (directory/name).read_bytes()
    def account(name, display, windows, selected, pending=None):
        tick, reference, live, ledger = model(directory/name)
        w,h,before,_ = reference
        _,_,after,_ = live
        lines = data(name).decode().splitlines()
        idx = next(i for i,line in enumerate(lines) if re.fullmatch(r"SIFT_PLASMA [1-3]",line))
        version = int(lines[idx].split()[1])
        # History follows both grids and ends at END. No canonical report code.
        history = [list(map(int,line.split())) for line in lines[-tick-1:-1]] if tick else []
        expect(lines[-1]=="END" and len(history)==tick,"actual history count")
        ray=cycles=ray_issued=a_issued=a_active=b_issued=accepted=0
        for row in history:
            expect(row[0]==1,"deposit-only history")
            residual = row[-9:] if version>=3 else row[-6:]
            emitted,etched,deposited = residual[:3]
            expect(etched==0,"no removal")
            accepted+=deposited
            if version>=3 and residual[6]:
                cycles+=1; a_issued+=residual[7]; a_active+=residual[8]; b_issued+=emitted
            elif emitted:
                ray+=1; ray_issued+=emitted
        expect(accepted==ledger[3],"history sum matches ledger")
        label=("mixed ray film and completed surface cycles" if ray and cycles else
               "completed surface cycles" if cycles else "ray film" if ray else "none")
        expect("ACTUAL committed history: "+label in display,"actual committed label")
        expect("CURRENT selection: "+selected+" (not executed history)" in display,"selection independently identified")
        expect(f"Ray entries / completed cycles: {ray} / {cycles}" in display,"history shape")
        expect(f"Ray issued / completed A issued / A activated / B issued: {ray_issued} / {a_issued} / {a_active} / {b_issued}" in display,"virtual count readout")
        expect(f"Committed accepted film cells (whole trial): {accepted}" in display,"accepted film history")
        expect(("Pending next phase: "+pending+" (not credited as committed)") in display if pending else "No pending phase." in display,"pending status")
        accessible=open_air(before,w,h)
        for a,b in windows:
            film=set(); covered=[0]*3; exposed=[0]*3
            for y in range(h):
                for x in range(a,b):
                    old,new=before[y][x],after[y][x]
                    expect(old==new or old==0 and new==3,"coating-only grid change")
                    if old!=new: film.add((x,y))
                    if old in (0,2,3): continue
                    for nx,ny,d in ((x,y-1,0),(x-1,y,1),(x+1,y,1),(x,y+1,2)):
                        if (nx,ny) in accessible:
                            exposed[d]+=1
                            covered[d]+=after[ny][nx]==3
            cov=" ".join(f"{c}/{e}" for c,e in zip(covered,exposed))
            line=f"[{a},{b}) film {len(film)} | inaccessible {len(film-accessible)} | coated/exposed {cov}"
            expect(line in display,"independent region geometry: "+line)
        expect(len(re.findall(r"(?m)^\[\d+,\d+\) film ", display))==len(windows),"no extra/replaced windows")
        return ray,cycles,accepted

    # Distinct CLI session arms and actual persisted virtual state. Reading never
    # advances the model or silently changes editable measurement windows.
    for name,setup,selected,pending,expected in [
        ("fresh",["coating","ald"],"Cyclic ALD",None,(0,0)),
        ("pending",["coating","ald","step"],"Cyclic ALD","Purge A",(0,0)),
        ("zero",["coating","deposit","source 0","step"],"Reference film",None,(0,0)),
        ("ray",["coating","deposit","step"],"Reference film",None,(1,0)),
        ("committed",["coating","ald","run 4","deposit"],"Reference film",None,(0,1)),
        ("mixed",["coating","ald","run 4","deposit","step"],"Reference film",None,(1,1)),
    ]:
        windows=[(0,9),(17,31),(40,63)]
        cmds=setup+["regions 0 9 17 31 40 63","save "+name,"coating-observation","save "+name+"_after"]
        observed=run(cmds)[0]
        expect(data(name)==data(name+"_after"),"read only: "+name)
        counts=account(name,observed,windows,selected,pending)
        expect(counts[:2]==expected,"expected matched history")
        reopened=run(["load "+name,"coating-observation","save "+name+"_reopen"])[0]
        expect(data(name)==data(name+"_reopen"),"exact reopen: "+name)
        expect(reopened==observed,"display exact reopen: "+name)
        print(name,counts)

    # Matched opened/sealed virtual specimen, equal count issuance but different
    # actual grid-access coverage. Different windows reveal locality.
    for name,setup in [("open",["sealed","mask 24"]),("closed",["sealed"])]:
        observed=run(setup+["regions 0 24 24 25 25 96","ald","run 8","save "+name,
                            "coating-observation","save "+name+"_after"])[0]
        expect(data(name)==data(name+"_after"),"open control read only")
        counts=account(name,observed,[(0,24),(24,25),(25,96)],"Cyclic ALD")
        expect(counts[:2]==(0,2),"two completed virtual cycles")
        expect(("coated/exposed 1/1 0/0 0/0" in observed)==(name=="open"),"opening coverage differs")
        reopened=run(["load "+name,"coating-observation","save "+name+"_reopen"])[0]
        expect(data(name)==data(name+"_reopen") and reopened==observed,"matched control exact reopen")
        print(name,counts)
    # Explicit invalid argument refusal, and unsupported history/reference.
    for name,setup,reason in [
        ("etch",["coating","etch","step"],"Coating-only comparison refused"),
        ("other",["inp"],"Unavailable: requires coating or mesa reference"),
        ("checkpoint",["mesa","etch","step","checkpoint"],"Unavailable: requires coating or mesa reference"),
    ]:
        result=run(setup+["save "+name,"coating-observation","save "+name+"_after"])[0]
        expect(reason in result and "Current measurement windows" not in result,"refusal without coverage")
        expect(data(name)==data(name+"_after"),"refusal cannot mutate state")
    run(["load mixed","save invalid_before","coating-observation extra","save invalid_after"],
        error="coating-observation takes no arguments")
    expect(data("invalid_before")==data("invalid_after"),"invalid command cannot mutate state")
    print("Coating observation independent CLI QA PASS",checks,"checks")

if __name__=="__main__":
    with tempfile.TemporaryDirectory(prefix="sift-coating-cli-") as d:
        main(str(pathlib.Path(sys.argv[1]).resolve()),pathlib.Path(d))
