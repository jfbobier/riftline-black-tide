# SPDX-License-Identifier: MIT
"""Run from a directory containing the three rigged Grab3D CC0 GLBs.
Uses the same coordinate system, PBR maps and 24-joint palette as Bake.py.
"""
import hashlib,json
from pathlib import Path
import meshoptimizer as mo
import numpy as np
import Bake as B
from Bake import A, I, at, rot, swing, unit, norm

sources=('farmer-woman','construction-worker','hiker')
def transform(matrix, point):
    return matrix[:3,:3]@point+matrix[:3,3]

def pose(g,cycle,reach=0,alarm=0,crouch=0):
    points=g.bind[g.joints,:3,3]
    p=np.tile(I,(24,1,1))
    # Two-link IK. Bend knees forwards, elbows outwards. The incoming
    # mesh stores joint weights relative to the skinned bind vertices.
    def chain(a,b,c,start,target,pole):
        u,v=points[b]-points[a],points[c]-points[b]
        length=np.clip(norm(target-start),abs(norm(u)-norm(v))+.003,norm(u)+norm(v)-.001)
        d=unit(target-start)
        end=start+d*length
        x=(length**2+u@u-v@v)/(2*length)
        middle=start+x*d+unit(pole-d*(pole@d))*np.sqrt(max(0,u@u-x*x))
        p[a]=A(start,swing(u,middle-start))@A(-points[a])
        p[b]=A(middle,swing(v,end-middle))@A(-points[b])
        return end
    t=cycle*2*np.pi
    sway=.018*np.sin(t)
    p[0]=A([sway,-.012-.008*np.cos(t)-.49*crouch,-.17*crouch])
    for leg in (1,5):
        chain(leg,leg+1,leg+2,transform(p[0],points[leg]),points[leg+2],np.array([0,0,1.]))
    p[9:12]=p[0]@at(points[9],rot(0,.07+.14*reach-.095*alarm+.64*crouch)@rot(1,-.057*np.sin(t)))
    for i in (12,20):p[i]=p[11]
    p[16:20]=p[11]@at(points[16],rot(1,.22*np.sin(t)+.5*alarm)@rot(0,.13+.084*np.cos(t*2)+.25*reach+.17*crouch))
    for arm,side in ((13,1),(21,-1)):
        start=transform(p[11],points[arm])
        rest=np.array([side*.22,1.032+.042*np.sin(t*2+side),.18+.051*np.cos(t)])
        target=rest.copy()
        if side<0:target+=reach*(np.array([-.05,1.155,.495])-target)
        high=transform(p[16],points[17])+np.array([side*.172,.075,.126])
        target=target*(1-alarm)+high*alarm
        pole=np.array([side*.58,-1.,-.3])
        chain(arm,arm+1,arm+2,start,target,pole)
        p[arm+2]=p[arm+1]
    return p

def build(g,k):
    pack=B.Pack()
    assert len(g.joints)==24 and g.nodes[g.joints[23]]['name']=='RightHand'
    for i,d,m,v,n,idx in B.unpack(g):
        indices=np.ascontiguousarray(idx.reshape(-1),np.uint32)
        buf=np.empty_like(indices)
        positions=np.ascontiguousarray(v,np.float32)
        count=mo.simplify(buf,indices,positions,target_index_count=31500,target_error=.051,options=16)
        # Keep separate UV islands at clothing seams, even on dense fabrics.
        # Position-only decimation pulled unrelated atlas texels over the hat.
        if not count:raise ValueError("Empty mesh")
        keep,tri=np.unique(buf[:count],return_inverse=True)
        d={name:value[keep] for name,value in d.items()}
        pack.mesh(d,v[keep],n[keep],tri.reshape(-1,3),13+k,(d['JOINTS_0'],d['WEIGHTS_0']))
        B.surface(g,m,13+k,768)
    inverse=np.linalg.inv(g.bind[g.joints])
    clips=[[pose(g,u/30,r,a,c) for u in range(30)] for r,a,c in ((0,0,0),(1,0,0),(0,1,0),(0,1,1))]
    for action in ('run','walk'):
        frames=[]
        for frame in range(30):
            raw=B.blend(g,action,frame/30)[g.joints]
            raw[:,[0,2],3]-=raw[0,[0,2],3]
            frames.append(raw@inverse)
        clips.append(frames)
    pack.save(sources[k],clips)

if __name__=='__main__':
    meta={}
    with (B.out/'residents.rig').open('wb') as stream:
        B.stream=stream;B.put(0x32474952,len(sources))
        for k,name in enumerate(sources):
            src=Path(name+'.glb')
            meta[name]={'sha256':hashlib.sha256(src.read_bytes()).hexdigest(),
                        'url':'https://grab3d.com/models/characters/'+name+'/',
                        'license':'CC0-1.0'}
            build(B.Glb(src),k)
    (B.out/'residents.json').write_text(json.dumps(meta,indent=2)+'\n')
