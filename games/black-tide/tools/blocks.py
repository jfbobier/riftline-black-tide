# SPDX-License-Identifier: MIT
"""Headless Blender blockout interchange. Edit the tile properties on markers."""
from argparse import ArgumentParser
from pathlib import Path
import json, sys
import bpy
sys.path.insert(0, str(Path(__file__).resolve().parent))
from forge import grids

def blockout(source, report, target):
    raw = source.read_text(encoding="utf8")
    lines = raw.splitlines()
    footprints = grids(lines)
    data = json.loads(report.read_text(encoding="utf8"))
    if len(data["levels"]) != 5 or data["schema"] != 1:
        raise ValueError("Expected a Black Tide contract inspection")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene["contract"] = raw
    cube = bpy.data.meshes.new("Solid 1m")
    cube.from_pydata([(x*.5,y*.5,z*.5) for z in (-1,1) for x,y in
                     [(-1,-1),(1,-1),(1,1),(-1,1)]],[],
                     [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])
    cube.update()
    for k, (first,end) in enumerate(footprints):
        level = data["levels"][k]
        if level["name"] != lines[first-4]:
            raise ValueError("Report and contract do not match. Reinspect the source.")
        group = bpy.data.collections.new(f"{k+1:02} {level['name']}")
        scene.collection.children.link(group)
        def convert(pos):
            x,y,z=pos
            return (x+k*25,-z,y)
        def create(name, pos, mesh=None):
            obj=bpy.data.objects.new(name,mesh)
            group.objects.link(obj)
            obj.location=convert(pos)
            return obj
        for pos,size,floor in level["solids"]:
            obj=create("Deck" if floor else "Obstacle",pos,cube)
            obj.scale=(size[0],size[2],size[1])
            obj.hide_select=True
        for i in range(first,end):
            for col,tile in enumerate(lines[i]):
                row=i-first
                obj=create(f"Tile.{k}.{row}.{col}",((col-3)*2.56,.1,-24-(row+.5)*4.8))
                obj["stop"]=k
                obj["row"]=row
                obj["column"]=col
                obj["tile"]=tile
                obj.empty_display_size=.45
                obj.empty_display_type='CUBE'
                obj.show_in_front=True
        for pos in level["actorPositions"]:
            obj=create("Hostile",pos)
            obj.empty_display_type='SPHERE'
            obj.empty_display_size=.32
        create("Objective",level["objective"]).empty_display_type='CONE'
        create("Exit",level["exit"])
        if level["detour"]:
            curve=bpy.data.curves.new("Approach","CURVE")
            curve.dimensions="3D"
            curve.bevel_depth=.045
            line=curve.splines.new("POLY")
            line.points.add(len(level["detour"])-1)
            for point, (x,y,z) in zip(line.points,level["detour"]):
                point.co=(x,-z,y+.1,1)
            create("Route",(0,0,0),curve)
    bpy.ops.wm.save_as_mainfile(filepath=str(target.resolve()),compress=True)

def export(source,target):
    bpy.ops.wm.open_mainfile(filepath=str(source.resolve()),load_ui=False,use_scripts=False)
    scene=bpy.context.scene
    lines=scene["contract"].splitlines()
    spans=grids(lines)
    missing={(k,r,c) for k,(a,b) in enumerate(spans) for r in range(b-a) for c in range(7)}
    for obj in scene.objects:
        if "tile" not in obj:
            continue
        key=obj["stop"],obj["row"],obj["column"]
        tile=obj["tile"]
        if key not in missing or len(tile)!=1 or tile not in ".ic#o+I^vab<>":
            raise ValueError("Invalid marker "+obj.name)
        missing.remove(key)
        k,r,c=key
        i=spans[k][0]+r
        lines[i]=lines[i][:c]+tile+lines[i][c+1:]
    if missing:
        raise ValueError("Missing tile markers")
    target.write_text("\n".join(lines)+"\n",encoding="utf8")

def main():
    cli=ArgumentParser(description=__doc__)
    sub=cli.add_subparsers(required=True)
    make=sub.add_parser("build")
    make.add_argument("source",type=Path)
    make.add_argument("report",type=Path)
    make.add_argument("target",type=Path)
    make.set_defaults(fn=blockout)
    read=sub.add_parser("export")
    read.add_argument("source",type=Path)
    read.add_argument("target",type=Path)
    read.set_defaults(fn=export)
    args=vars(cli.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else sys.argv[1:]))
    fn=args.pop("fn")
    if args["source"].resolve()==args["target"].resolve():
        raise ValueError("Use a separate output file")
    fn(**args)

if __name__=="__main__":
    main()
