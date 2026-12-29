# SPDX-License-Identifier: MIT
"""Bake CC0 expansion meshes to metre-space triangle batches with sampled base colour.
Run in a folder containing the downloaded sources. The output folder must be provided.
"""
import sys, struct, hashlib, json
from pathlib import Path
import numpy as np
import trimesh
import meshoptimizer as mo

out=Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=True)
catalog={}
def batch(model,name,select,budget,origin=None):
    scene=trimesh.load_scene(model)
    parts=[]
    for node in sorted(scene.graph.nodes_geometry):
        if not select(node): continue
        transform,key=scene.graph[node]
        mesh=scene.geometry[key].copy()
        mesh.apply_transform(transform)
        parts.append((node,mesh))
    count=sum(len(m.faces) for _,m in parts)
    a,b=scene.bounds
    if origin is None:origin=(a+b)*.5
    data=[]
    for node,m in parts:
        pos=np.ascontiguousarray(m.vertices-origin,dtype=np.float32)
        idx=np.ascontiguousarray(m.faces.flatten(),dtype=np.uint32)
        target=max(24,3*int((len(idx)//3)*budget/count))
        if len(idx)>target:
            buf=np.empty_like(idx)
            size=mo.simplify(buf,idx,pos,target_index_count=target,target_error=.08,options=16)
            if size>target*1.6:
                n=mo.simplify_sloppy(buf,idx,pos,target_index_count=target,target_error=.12)
                if n:size=n
            if size:idx=buf[:size]
        faces=idx.reshape(-1,3)
        mat=m.visual.material
        glow='glow' in node.lower()
        factor=mat.baseColorFactor
        base=np.array(factor[:3] if factor is not None else [255]*3,dtype=float)
        colors=np.tile(base,(len(faces),1))
        if mat.baseColorTexture is not None and m.visual.uv is not None:
            pixels=np.asarray(mat.baseColorTexture.convert('RGB'))
            uv=m.visual.uv[faces].mean(axis=1)
            x,y=(uv%1*np.array([pixels.shape[1],pixels.shape[0]])).astype(int).T
            colors=pixels[-1-y,x,:]*colors/255
        if glow:colors[:]=[95,210,255] if 'pink' not in node else [255,82,36]
        if not glow:colors=np.clip(colors*1.07+4,6,226)
        block=np.zeros((len(faces),40),dtype=np.uint8)
        block[:,:36]=pos[faces].reshape(-1,9).view(np.uint8)
        block[:,36:39]=colors.astype(np.uint8)
        block[:,39]=int(glow)
        data.append(block)
    data=np.concatenate(data)
    binary=struct.pack('<4sI',b'BTM1',len(data))+data.tobytes()
    (out/(name+'.btm')).write_bytes(binary)
    print(name,count,'->',len(data),'bounds',scene.extents.round(2))
    catalog[name]=dict(source=model,sha256=hashlib.sha256(Path(model).read_bytes()).hexdigest(),triangles=len(data))
def all_parts(node):return True
batch('overhead_crane.gltf','gantry',lambda n:'winch' not in n,4500)
batch('overhead_crane.gltf','hoist',lambda n:'winch' in n,2400)
batch('drill_press_01.gltf','press',all_parts,3200)
batch('iss.glb','array',all_parts,7400)
batch('space-capsule.glb','capsule',all_parts,3100)
batch('space-telescope.glb','scope',all_parts,4100)
batch('cargo-shuttle.glb','shuttle',all_parts,3900)
(out/'models.json').write_text(json.dumps(catalog,indent=2)+'\n')
