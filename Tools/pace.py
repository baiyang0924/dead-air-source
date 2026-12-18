"""Deterministic gameplay checks. Run from the project with Tools/test.ps1 built."""
from pathlib import Path
from argparse import ArgumentParser
from concurrent.futures import ThreadPoolExecutor
from collections import defaultdict
from statistics import mean, median
import csv, re, subprocess
root = Path(__file__).resolve().parents[1]
parser = ArgumentParser()
parser.add_argument("out",type=str)
parser.add_argument("--workers",type=int,default=2)
parser.add_argument("--seeds",type=int,nargs="+",default=[340512,184,3504,70831,4274])
parser.add_argument("--modes",type=int,nargs="+",choices=(0,1,2),default=[0,1,2])
parser.add_argument("--players",type=int,nargs="+",choices=(8,16,32,48,64),default=[64,48,32,16,8])
args=parser.parse_args()
if not re.fullmatch("[a-zA-Z0-9_]+",args.out):parser.error("invalid test folder")
exe=root/".work/core/Release/pace.exe"
out=root/"Runs"/args.out
out.mkdir(parents=True,exist_ok=False)
def run(meta):
    n,mode,map_id,seed=meta
    name=f"n{n}_m{mode}_f{map_id}_s{seed}"
    p=subprocess.run([str(exe),str(map_id),str(mode),str(n),str(seed)],capture_output=True,cwd=root,
            creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0),timeout=120)
    data=(p.stdout+p.stderr).decode("utf8","replace")
    (out/(name+".txt")).write_text(data,"utf8")
    if p.returncode:print("FAIL",name,p.returncode,data[-100:],flush=True)
    if "FINAL" not in data:raise ValueError(name)
    result=dict(players=n,mode=mode,layout=map_id,seed=seed,passed=int(not p.returncode))
    line=data.split("FINAL")[-1]
    first,second=map(int,re.search(r"score=(\d+):(\d+)",line).groups())
    result["team0"]=first
    result["team1"]=second
    for key,value in re.findall(r"(\w+)=([0-9.]+)",line):
        if key not in ("score","wall","steps","mean","max","paths"):result[key]=float(value)
    result["airSeconds"]=sum(map(int,re.findall(r"slot +\d+ 3 .*?airborne +(\d+)",data)))
    return result

jobs=[(n,mode,front,seed) for n in args.players for mode in args.modes
      for front in range(3) for seed in args.seeds]
stats=defaultdict(list)
with (out/"results.csv").open("w",newline="",encoding="utf8") as f,ThreadPoolExecutor(max_workers=max(1,args.workers)) as pool:
    for i,row in enumerate(pool.map(run,jobs)):
        if i==0:
            report=csv.DictWriter(f,fieldnames=list(row))
            report.writeheader()
        report.writerow(row);f.flush()
        stats[(row['players'],row['mode'])].append(row)
        if (i+1)%15==0:print("completed",i+1,"/",len(jobs),flush=True)
for key,rows in stats.items():
    def values(k):return [r[k] for r in rows]
    print(*key,len(rows),"rounds. duration",*(round(fn(values("t")),1) for fn in (min,median,max)),
        "mean goals",round(mean(values("goals")),2),"highest mean share",max(values("maxShare")),
        "late boards",min(values("lateBoards")),max(values("lateBoards")),
        "flights hit structures",sum(values("impacts")),"seconds aloft",sum(values("airSeconds")),
        "redeploy",min(values("minRedeploy")),max(values("longest")),"returns",sum(values("returns")),
        "team 0 wins",values("winner").count(0))
passed=sum(row["passed"] for rows in stats.values() for row in rows)
print("passed",passed,"of",len(jobs))
if passed!=len(jobs):raise SystemExit(1)
