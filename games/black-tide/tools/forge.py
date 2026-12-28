# SPDX-License-Identifier: MIT
"""Black Tide's command line author. Everything is file-based and repeatable."""
from argparse import ArgumentParser
from pathlib import Path
import json, random, subprocess, sys, tempfile, html
root = Path(__file__).resolve().parents[3]

def native_path(path, exe):
    # WSL launches the Windows game from the shared workspace. Pass the
    # Windows view of any path consumed by the game itself.
    absolute = str(path.resolve())
    if sys.platform.startswith("linux") and exe.suffix.lower()==".exe":
        return subprocess.check_output(["wslpath", "-w", absolute], text=True).strip()
    return absolute

def run(exe, source, folder, *flags):
    folder.mkdir(parents=True,exist_ok=True)
    command = [str(exe), *flags]
    if source:
        command.append("--contract=" + native_path(source,exe))
    capture = "--capture" in flags
    if not capture:
        start=(folder/"levels.json").stat().st_mtime_ns if (folder/"levels.json").exists() else -1
    process = subprocess.run(command,cwd=folder,timeout=240)
    if capture:
        if process.returncode:
            raise RuntimeError((folder/"Riftline.log").read_text()[-800:])
        return
    if not (folder/"levels.json").exists() or (folder/"levels.json").stat().st_mtime_ns==start:
        raise ValueError((folder/"Riftline.log").read_text()[-800:])
    report=json.loads((folder/"levels.json").read_text())
    if process.returncode and not report["rejected"] and report["replay"] is not False:
        raise RuntimeError((folder/"Riftline.log").read_text()[-800:])
    if process.returncode and report["replay"] is False:
        report["failure"]=(folder/"Riftline.log").read_text()[-1300:]
    return report

def score(level):
    # A search preference for traversable routes, readable starts and cover.
    # Never a proxy for player enjoyment. The raw measurements are exported.
    if not level['reachable'] or level['isolatedRooms'] or not level['detour']:
        return -10000
    return (min(level['walkMetres'],105)*.3 + min(level['coverSamples'],165)*.085
           + min(level['stairs'],5)*2 + min(level['rooms'],9)
           - 3*abs(level['peakCrossfire']-4) - 6*level['entrySightlines'])

def grids(lines):
    cells=[]
    for i,line in enumerate(lines):
        if line=="END" and i and len(lines[i-1])==7 and set(lines[i-1])<=set(".#ciaobI^v+<>"):
            first=i
            while first and len(lines[first-1])==7 and set(lines[first-1]) <= set(".#ciaobI^v+<>"):
                first-=1
            if i-first not in (5,6):
                raise ValueError("Bad footprint")
            cells.append((first,i))
    if len(cells)!=5:
        raise ValueError("A contract needs five stops")
    return cells

def vary(lines,rng):
    result=lines[:]
    for a,b in grids(lines):
        rows=[list(s) for s in lines[a:b]]
        if rng.random()<.5:
            rows=[list(''.join(row[::-1]).translate(str.maketrans("<>","><"))) for row in rows]
        options=[(r,c) for r,row in enumerate(rows) for c,k in enumerate(row) if k in '#i.' and c!=3]
        for r,c in rng.sample(options,min(len(options),5)):
            rows[r][c]=rng.choice(tuple(k for k in '.i#' if k!=rows[r][c]))
        result[a:b]=[''.join(row) for row in rows]
    return result

def optimize(exe,source,out,seed,tries):
    rng=random.Random(seed)
    original=source.read_text(encoding='utf8').splitlines()
    spans=grids(original)
    best=original[:]
    ranks=[-1e6]*5
    chosen=[-1]*5
    with tempfile.TemporaryDirectory(dir=out) as work:
        tmp=Path(work)
        candidate=tmp/"draft.rift"
        for i in range(tries):
            lines=vary(original,rng)
            candidate.write_text('\n'.join(lines)+'\n',encoding='utf8')
            report=run(exe,candidate,tmp,"--inspect")
            for j,(a,b) in enumerate(spans):
                value=score(report["levels"][j])
                if value>ranks[j] and value>=0 and lines[a:b]!=original[a:b]:
                    ranks[j]=value
                    best[a:b]=lines[a:b]
                    chosen[j]=i
    if min(chosen)<0:
        raise RuntimeError("No valid candidate for at least one stop. Increase --tries or change the seed.")
    result=out/"generated.rift"
    if source.resolve()==result.resolve():
        raise ValueError("Choose a separate output folder")
    result.write_text('\n'.join(best)+'\n',encoding='utf8')
    (out/"selection.json").write_text(json.dumps(dict(seed=seed,candidates=tries,winners=chosen,scores=ranks),indent=2))
    return result

def svg(report,path):
    # This is a diagnostic artifact, not an editor. One group per stop.
    h=(len(report['levels'])+4)//5*720
    lines=[f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1300 {h}" width="1300" height="{h}">',
           '<rect width="100%" height="100%" fill="#0b131c"/>',
           '<g font-family="Consolas,monospace" fill="#e5f4fa">']
    for i,level in enumerate(report['levels']):
        lines.append(f'<g transform="translate({260*(i%5)+11},{720*(i//5)+10})">')
        title=html.escape(level['name']).upper()
        lines.append(f'<text y="19" font-size="15">{i+1:02}  {title}</text>')
        lines.append(f'<text y="42" font-size="12" fill="#9ab6c6">{level["walkMetres"]:.0f} m   {level["coverSamples"]} cover samples</text>')
        def pt(p):
            return (120+10*p[0],65-9*p[2])
        for x,z,n,cover in level["samples"]:
            color=['#253642','#285560','#477574','#915932','#a53f39','#d44542'][min(n,5)]
            lines.append(f'<rect x="{115+x*10}" y="{61+z*9}" width="9" height="8" fill="{color}"/>')
            if cover:
                lines.append(f'<path d="M{117+x*10} {65+z*9}h5" stroke="#f8d484"/>')
        points=' '.join('%.1f,%.1f'%pt(q) for q in level['detour'])
        lines.append(f'<polyline points="{points}" stroke="#61eff7" stroke-width="2" fill="none"/>')
        for q in level['actorPositions']:
            x,y=pt(q)
            lines.append(f'<circle cx="{x}" cy="{y}" r="4" fill="#ff6462" stroke="#351215"/>')
        x,y=pt(level["objective"])
        lines.append(f'<rect x="{x-6}" y="{y-6}" width="12" height="12" fill="#ffd970"/>')
        lines.append('</g>')
    path.write_text('\n'.join(lines+['</g></svg>']),encoding='utf8')

def main():
    parser=ArgumentParser(description=__doc__)
    parser.add_argument("mode",choices=['inspect','generate','playtest','capture'])
    parser.add_argument("contract",nargs='?',type=Path)
    parser.add_argument("--exe",type=Path,default=root/"Riftline.exe")
    parser.add_argument("--out",type=Path,required=True)
    parser.add_argument("--seed",type=int,default=81)
    parser.add_argument("--tries",type=int,choices=range(1,101),default=12,metavar="1..100")
    args=parser.parse_args()
    exe=args.exe.resolve()
    folder=args.out.resolve()
    folder.mkdir(parents=True,exist_ok=True)
    source=args.contract
    if args.mode=="generate":
        if not source:parser.error("Supply an existing .rift contract")
        source=optimize(exe,source,folder,args.seed,args.tries)
    flags=["--inspect"]
    if args.mode in ('playtest','generate'):flags.append('--playtest')
    report=run(exe,source,folder,*flags)
    svg(report,folder/"exposure.svg")
    for item in report['levels']:
        item['detourCorners']=len(item.pop('detour'))
        for key in ('samples','solids','actorPositions'):item.pop(key)
    report['contract']=str(source) if source else "campaign"
    ok=not report['rejected'] and report['replay'] is not False
    if args.mode=='capture' and ok:run(exe,source,folder,"--capture","--low")
    print(json.dumps(report,indent=2))
    return 0 if ok else 1
if __name__=='__main__':
    try:sys.exit(main())
    except (ValueError,RuntimeError,OSError,subprocess.SubprocessError) as e:
        print(json.dumps({'error':str(e)}),file=sys.stderr)
        sys.exit(2)
