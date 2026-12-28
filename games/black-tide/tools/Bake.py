# SPDX-License-Identifier: MIT
"""Build the offline skinned model pack. Requires Python 3, NumPy and Pillow."""
import numpy as np,json,io,struct,sys,os
from pathlib import Path
from PIL import Image
np.set_printoptions(suppress=True,precision=3)
I=np.eye(4)
def unit(x):
    return x/np.maximum(np.linalg.norm(x,axis=-1,keepdims=True),1e-10)
def norm(x):
    return np.linalg.norm(x,axis=-1)
def rotation(q):
    x,y,z,w=unit(np.array(q))
    return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
def trs(t=(0,0,0),r=(0,0,0,1),s=(1,1,1)):
    m=I.copy()
    m[:3,:3]=rotation(r)*s
    m[:3,3]=t
    return m
def xf(m,p):return p@m[:3,:3].T+m[:3,3]
class Glb:
    def __init__(self,file):
        b=Path(file).read_bytes()
        n=int.from_bytes(b[12:16],'little')
        self.g=g=json.loads(b[20:20+n])
        self.data=b[28+n:]
        self.nodes=g['nodes']
        self.names=[x.get('name',str(i)) for i,x in enumerate(self.nodes)]
        self.parents={k:i for i,x in enumerate(self.nodes) for k in x.get('children',[])}
        self.local=np.array([np.array(x['matrix']).reshape(4,4).T if 'matrix' in x else trs(x.get('translation',[0]*3),x.get('rotation',[0,0,0,1]),x.get('scale',[1]*3)) for x in self.nodes])
        self.bind=self.world(self.local)
        self.joints=g.get('skins',[{'joints':[]}])[0]['joints']
        self.anims={a['name']:a for a in g.get('animations',[])}
    def world(self,local):
        done={}
        def get(i):
            if i not in done:done[i]=get(self.parents[i])@local[i] if i in self.parents else local[i]
            return done[i]
        return np.array([get(i) for i in range(len(self.nodes))])
    def buf(self,k):
        v=self.g['bufferViews'][k];i=v.get('byteOffset',0)
        return self.data[i:i+v['byteLength']]
    def acc(self,k):
        a=self.g['accessors'][k];v=self.g['bufferViews'][a['bufferView']]
        dt=np.dtype({5120:'i1',5121:'u1',5122:'i2',5123:'u2',5125:'u4',5126:'f4'}[a['componentType']])
        d={'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16,'SCALAR':1}[a['type']]
        arr=np.ndarray((a['count'],d),dtype=dt,buffer=self.data,offset=v.get('byteOffset',0)+a.get('byteOffset',0),strides=(v.get('byteStride',d*dt.itemsize),dt.itemsize))
        if a.get('normalized'):arr=arr/np.iinfo(dt).max
        return arr.copy()
    def image(self,id):
        t=self.g['textures'][id]
        k=t.get('source',t.get('extensions',{}).get('EXT_texture_webp',{}).get('source'))
        img=self.g['images'][k]
        return Image.open(io.BytesIO(self.buf(img['bufferView'])))
    def parts(self):
        def walk(i):
            n=self.nodes[i]
            if 'mesh' in n:
                for a in self.g['meshes'][n['mesh']]['primitives']:
                    yield i,{k:self.acc(v) for k,v in a['attributes'].items()},self.acc(a['indices']).reshape(-1,3),a.get('material',0)
            for k in n.get('children',[]):yield from walk(k)
        for i in self.g['scenes'][self.g.get('scene',0)]['nodes']:yield from walk(i)

out=Path(__file__).resolve().parents[1]/"assets"/"actors"
def asset(stem):return Glb(out/'source'/(stem+'.glb'))
def A(t=(0,0,0),R=np.eye(3),s=1):
    a=I.copy();a[:3,3]=t;a[:3,:3]=R*s;return a
def at(p,R):return A(p,R)@A(-np.array(p))
def rot(i,t):
    q=np.zeros(4);q[i]=np.sin(t/2);q[3]=np.cos(t/2);return rotation(q)
def swing(a,b):
    a,b=unit(np.array(a)),unit(np.array(b))
    return rotation(np.r_[np.cross(a,b),max(1e-6,1+a@b)])
def blend(g,name,t):
    k=g.anims[name];local=g.local.copy()
    parts={}
    for c in k['channels']:
        i=c['target']['node'];s=k['samplers'][c['sampler']]
        time=g.acc(s['input']).ravel();keys=g.acc(s['output'])
        u=np.interp(t*time[-1],time,np.arange(len(keys)))
        j=int(u);a=keys[j];b=keys[min(j+1,len(keys)-1)]
        if c['target']['path']=='rotation' and a@b<0:b=-b
        parts.setdefault(i,{})[c['target']['path']]=a+(b-a)*(u-j)
    for i,p in parts.items():
        n=g.nodes[i]
        v=lambda k,d:p.get(k,n.get(k,d))
        local[i]=trs(v('translation',[0]*3),v('rotation',[0,0,0,1]),v('scale',[1]*3))
    return g.world(local)
def unpack(g):
    for i,d,ind,m in g.parts():
        if 'JOINTS_0' in d:
            ib=g.acc(g.g['skins'][0]['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1)
            mat=g.bind[g.joints]@ib
            b=(mat[d["JOINTS_0"]]*d['WEIGHTS_0'][:,:,None,None]).sum(1)
            v=(b[:,:3,:3]@d['POSITION'][:,:,None]).squeeze()+b[:,:3,3]
            n=unit((b[:,:3,:3]@d['NORMAL'][:,:,None]).squeeze())
        else:
            v=xf(g.bind[i],d['POSITION'])
            n=unit(d['NORMAL']@g.bind[i][:3,:3].T)
        yield i,d,m,v,n,ind.astype(int)
def surface(g,m,k,size):
    if '--geometry-only' in sys.argv:return
    mat=g.g['materials'][m];pbr=mat['pbrMetallicRoughness']
    def tex(t):
        return g.image(t['index']).convert('RGB').resize((size,size),Image.Resampling.LANCZOS)
    tex(pbr['baseColorTexture']).save(out/(str(k)+'c.jpg'),quality=96,subsampling=0)
    normal=tex(mat['normalTexture'])
    if 'metallicRoughnessTexture' in pbr:
        _,rough,metal=tex(pbr['metallicRoughnessTexture']).split()
    else:
        rough=Image.new('L',(size,size),176);metal=Image.new('L',(size,size),20)
    # Linear texture data. Store tangent X/Y, roughness and metal in one RGBA map.
    Image.merge('RGBA',(*normal.split()[:2],rough,metal)).save(out/(str(k)+'s.png'),compress_level=3)
def tangent(v,n,uv,idx):
    a,b,c=idx.T
    x=v[b]-v[a];y=v[c]-v[a];u=uv[b]-uv[a];w=uv[c]-uv[a]
    d=u[:,0]*w[:,1]-u[:,1]*w[:,0]
    sign=np.sign(d)[:,None]
    t=unit((x*w[:,1:]-y*u[:,1:])*sign);r=unit((y*u[:,:1]-x*w[:,:1])*sign)
    T=np.zeros_like(v);B=np.zeros_like(v)
    for z in [a,b,c]:
        np.add.at(T,z,t);np.add.at(B,z,r)
    T=unit(T-n*(T*n).sum(1)[:,None])
    bad=norm(T)<.5
    T[bad]=unit(np.cross(n[bad],np.where(np.abs(n[bad,1:2])<.8,[0,1,0],[1,0,0])))
    return np.c_[T,np.where((np.cross(n,T)*B).sum(1)<0,-1,1)]
def put(*values):stream.write(struct.pack('<'+'I'*len(values),*values))
def blob(a):stream.write(np.ascontiguousarray(a).tobytes())
class Pack:
    def __init__(self):
        self.v=[];self.groups={};self.num=0
    def mesh(self,d,v,n,idx,texture,bones=0,matrix=I,tint=(1,1,1),emit=0):
        v=xf(matrix,v);n=unit(n@np.linalg.inv(matrix[:3,:3]))
        uv=d.get('TEXCOORD_0',v[:,[2,1]]*2.65).astype(float)
        tg=tangent(v,n,uv,idx)
        pos=np.c_[v,n,tg,uv].astype('<f4')
        assert np.isfinite(pos).all()
        j=np.zeros((len(v),4),np.uint8);w=np.zeros_like(j)
        if isinstance(bones,tuple):
            j[:]=bones[0];w[:]=np.round(bones[1]*255).astype(np.uint8)
        else:j[:,0]=bones;w[:,0]=255
        assert j.max()<24
        rgba=np.empty_like(j)
        rgba[:]=np.round(np.clip([*tint,emit],0,1)*255)
        self.v.append(np.c_[pos.view('u1'),j,w,rgba])
        self.groups.setdefault(texture,[]).append(idx+self.num)
        self.num+=len(v)
    def save(self,name,clips):
        idx=[np.concatenate(v).flatten().astype('<u4') for v in self.groups.values()]
        put(self.num,sum(map(len,idx)),len(idx),len(clips))
        print(name,self.num,'vertices',sum(map(len,idx))//3,'triangles')
        blob(np.concatenate(self.v))
        for a in idx:blob(a)
        for k,a in zip(self.groups,idx):put(k,len(a))
        for clip in clips:
            a=np.array(clip,dtype=np.float32)
            assert np.isfinite(a).all() and a.shape[1]<=24
            put(*a.shape[:2]);blob(a[:,:,:3,:])
def collapse(donor,bones,android):
    # Transfer the donor fall by matching segment directions in a common
    # coordinate system. Preserve each recipient's lengths and joint pivots.
    result=[]
    for t in np.linspace(0,.82,40):
        q=blend(donor,'death',t)[donor.joints,:3,3]
        q[:,1]+=.094
        hip=0 if android else 1
        R=swing([0,1,0],q[5]-q[0])
        chest=A(q[0]*.938,R)@A(-bones[hip])
        joints=[chest,chest] if android else [chest,chest,chest]
        for i,k in enumerate([38,9,72,66]):
            s,e,w=bones[([1,4,7,10] if android else [9,34,58,64])[i]:][:3]
            anchor=xf(chest,s)
            rot1=swing(e-s,q[k+1]-q[k]);rot2=swing(w-e,q[k+2]-q[k+1])
            a=A(anchor,rot1)@A(-s);b=A(xf(a,e),rot2)@A(-e)
            joints.extend([a,b])
            if not android or i>=2:joints.append(b)
        if not android:joints.append(chest)
        result.append(joints)
    return result
def merc():
    g=asset('soldier_tac');mocap=asset('soldier')
    pack=Pack()
    for k in range(5):surface(g,k,k,512 if k==0 else 1024)
    shift=np.array([-.176,-.003,.042])
    p=g.bind[g.joints,:3,3]+shift
    # Remap the authored skin to the joints that drive the combat pose.
    remap=np.zeros(len(g.joints),int)
    remap[2:5]=1;remap[5:8]=2;remap[8]=1;remap[9:11]=[3,4];remap[11:32]=5
    remap[32:36]=[4,1,6,7];remap[36:57]=8;remap[57]=7
    remap[58:70]=[9,10,11,11,11,10,12,13,14,14,14,13]
    for i,d,m,v,n,idx in unpack(g):
        if m>4 or 'JOINTS_0' not in d:continue
        w=d['WEIGHTS_0'].astype(float)
        w/=np.maximum(w.sum(1,keepdims=True),1e-8)
        pack.mesh(d,v+shift,n,idx,m,(remap[d['JOINTS_0']],w))
    helmet=asset('military-combat-helmet')
    surface(helmet,0,11,1024)
    for i,d,m,v,n,idx in unpack(helmet):
        pack.mesh(d,v,n,idx,11,2,A([.005,1.717,-.015],s=.173))
    def pose(name,t):
        source=blend(mocap,name,t)[mocap.joints,:3,3]
        crouch='crouch' in name
        h=(-.247 if crouch else 0)+.012*np.sin(4*np.pi*t)
        sway=.027*np.cos(t*2*np.pi)
        hip=A([sway,h,0])
        torso=hip@at(p[2],rot(0,.23 if crouch else .124)@rot(1,-.21))
        head=torso@at(p[5],rot(1,.21)@rot(0,-.112 if crouch else -.032))
        joints=[hip,torso,head]
        # Both gloves stay on the weapon. Solve elbow position for each arm.
        for j,target in [(9,[-.132,1.392,.18]),(34,[-.046,1.392,.413])]:
            s,e,w=p[j:j+3];a=xf(torso,s);b=xf(hip,np.array(target))
            ab=unit(b-a);L=norm(b-a);u=norm(e-s);r=norm(w-e)
            along=(L*L+u*u-r*r)/(2*L)
            pole=np.array([-.75 if j==9 else .7,-1.,-.16])
            mid=a+ab*along+unit(pole-ab*(ab@pole))*np.sqrt(max(.0003,u*u-along**2))
            joints.extend([A(a,swing(e-s,mid-a))@A(-s),A(mid,swing(w-e,b-mid))@A(-e),A(b,rot(0,.92))@A(-w)])
        for j,src in [(58,72),(64,66)]:
            s,e,w=p[j:j+3];a=xf(hip,s);hs,kn,an=source[src:src+3]
            # Retarget measured directions, keeping boots above the deck.
            foot=w.copy()
            foot[0]=(.156 if j==64 else -.156)+.53*(an[0]-hs[0])
            foot[1]+=.67*max(0,an[1]-min(q[1] for q in source[[68,74]]))
            foot[2]+=.52*(an[2]-hs[2])
            axis=unit(foot-a);distance=norm(foot-a)
            u,r=norm(e-s),norm(w-e)
            along=(distance**2+u*u-r*r)/(2*distance)
            forward=unit(np.array([.31 if j==64 else -.31,0,1.]))
            mid=a+along*axis+unit(forward-axis*(axis@forward))*np.sqrt(max(.0006,u*u-along**2))
            r1=swing(e-s,mid-a);r2=swing(w-e,foot-mid)
            joints.extend([A(a,r1)@A(-s),A(mid,r2)@A(-e),A(foot)@A(-w)])
        joints.append(hip@A([-.096,1.477,.252],rot(1,np.pi),.94))
        return joints
    pack.save('merc',[[pose(name,t/24) for t in range(24)] for name in mocap.anims if name.startswith(('mocap_walk_L','mocap_walk_R','mocap_crouch_L','mocap_crouch_R'))]+[collapse(mocap,p,False)])

def rigged():
    g=asset('robot');pack=Pack()
    surface(g,0,5,1536)
    for i,d,m,v,n,idx in unpack(g):
        # Fit a twelve-joint skeleton to the unrigged armored body in metres.
        v=(v+[0,.956,0])*1.047
        x,y,z=v.T;side=(x>0).astype(int)
        arm=(abs(x)>.27+np.clip(1.46-y,0,.55)*.24)&(y>.77)
        j=np.where(y>1.696,1,0)
        j=np.where(y<1.035,6+side*3+(y<.599).astype(int)+(y<.211).astype(int),j)
        j=np.where(arm,2+side*2+(y<1.271).astype(int),j)
        # Blend joint seams. Keep solid plates rigid away from the pivots.
        weights=np.zeros((len(v),4));weights[:,0]=1
        pair=np.zeros_like(weights,dtype=np.uint8);pair[:,0]=j
        for h,above,below,mask in [(1.27,2+side*2,3+side*2,arm),(1.035,0,6+side*3,~arm),(.599,6+side*3,7+side*3,~arm),(.211,7+side*3,8+side*3,~arm)]:
            b=(abs(y-h)<.052)&mask
            pair[b,0]=np.broadcast_to(above,y.shape)[b]
            pair[b,1]=np.broadcast_to(below,y.shape)[b]
            weights[b,0]=.5+(y[b]-h)/.104;weights[b,1]=1-weights[b,0]
        # Replace the fingers with integral cannon sockets at the wrists.
        idx=idx[~((y<1.067)&(abs(x)>.405))[idx].any(1)]
        pack.mesh(d,v,n,idx,5,(pair,weights))
    donor=asset('soldier')
    def pose(t,moving,aim):
        q=blend(donor,'mocap_walk_F@1.1733',t)[donor.joints,:3,3]
        step=moving*np.sin(2*np.pi*t)
        root=A([.026*step,.016*np.sin(4*np.pi*t)*moving,0])
        joints=[root@at([0,1.1,0],rot(1,.084*step)),root]
        for s in [-1,1]:
            arm=root@at([s*.317,1.567,0],rot(0,-.36-.71*aim-.18*step*s*(1-aim))@rot(2,-s*.23*aim))
            joints.extend([arm,arm@at([s*.409,1.27,0],rot(0,-.38-.12*aim))])
        for s,k in [(-1,72),(1,66)]:
            hip=np.array([s*.15,1.035,0]);knee=np.array([s*.219,.598,.037]);ankle=np.array([s*.28,.20,-.018])
            a,b,c=q[k:k+3]
            u=root@at(hip,swing(knee-hip,unit(knee-hip)*(1-moving)+moving*unit(b-a)))
            r=swing(ankle-knee,unit(ankle-knee)*(1-moving)+moving*unit(c-b))
            lower=A(xf(u,knee),r)@A(-knee)
            boot=xf(lower,ankle)-ankle;boot[1]=max(0,boot[1])
            joints.extend([u,lower,A(boot)])
        return joints
    pivots=[[0,1.035,0]]
    for s in [-1,1]:pivots.extend([[s*.317,1.567,0],[s*.409,1.27,0],[s*.502,1.002,.027]])
    for s in [-1,1]:pivots.extend([[s*.15,1.035,0],[s*.219,.598,.037],[s*.28,.20,-.018]])
    pack.save('android',[[pose(t/24,m,a) for t in range(24)] for m in [1,0] for a in [0,1]]+[collapse(donor,np.array(pivots),True)])
def firearms():
    g=asset('sci-fi-energy-blaster-pistol')
    surface(g,0,6,2048);pack=Pack()
    for i,d,m,v,n,idx in unpack(g):
        # Retain the Warden grip origin, forward -Z, muzzle at -0.261.
        v=xf(A([0,.001,-.109],rot(1,np.pi),.158),v)
        pack.mesh(d,v,n,idx,6,(v[:,1]>.023).astype(int))
    pack.save('warden',[[[I,I],[I,A([0,0,.018])]]])
    g=asset('m4a1');surface(g,0,7,2048);pack=Pack()
    for i,d,m,v,n,idx in unpack(g):
        name=g.names[i]
        if m or name in ('StockGeometry','SpareMagazineGeometry'):continue
        p=xf(A([0,.009,-.047],s=.356),v)
        pack.mesh(d,p,n,idx,7,int('ChargingHandle' in name or 'Ejector_2' in name))
    pack.save('machine',[[[I,I],[I,A([0,0,.032])]]])
    g=asset('plasma-rifle');surface(g,6,8,1024);pack=Pack()
    base=A([0,-.089,.01],rot(1,np.pi),.633)
    nodes=[]
    for i,d,m,v,n,idx in unpack(g):
        name=g.names[i]
        if name.startswith(('Shot','Heat','Muzzle_Glow','Stock')) or m==14:continue
        if i not in nodes:nodes.append(i)
        mat=g.g['materials'][m];pbr=mat['pbrMetallicRoughness']
        color=np.array(pbr.get('baseColorFactor',[1]*4)[:3])**.45
        if m==5:color=[.78,.15,.27]
        light=m in (10,11,13)
        pack.mesh(d,v,n,idx,8 if m==6 else 12,nodes.index(i),base,[1,.14,.45] if light else color,int(light))
    def fire(t):
        w=blend(g,'Fire',t)
        return [base@w[i]@np.linalg.inv(base@g.bind[i]) for i in nodes]
    pack.save('prism',[[fire(t/16) for t in range(17)]])
    g=asset('hands');surface(g,2,9,1024);pack=Pack()
    for i,d,m,v,n,idx in unpack(g):
        if m<2:continue
        v=(v-g.bind[6,:3,3])*.506+[0,-.037,-.004]
        # Keep the cuff short so the forearm can never cross the eyes.
        idx=idx[(v[idx,2].max(1)<.176)&(v[idx,1].min(1)>-.257)]
        # Keep the index aligned with the trigger. The three fingers below it
        # wrap the grip and the cuff follows the tracked pose as a single unit.
        index=np.clip((v[:,1]+.044)/.01,0,1)*np.clip((.005-v[:,2])/.042,0,1)
        v[:,2]+=.011*index
        v[:,1]+=.024*index
        bones=np.zeros((len(v),4),dtype=int);bones[:,1]=1
        weights=np.zeros((len(v),4));weights[:,0]=1-index;weights[:,1]=index
        pack.mesh(d,v,n,idx,9,(bones,weights))
    pack.save('glove',[[[I,I],[I,A([0,-.0015,.007])]]])
    g=asset('bipedal-mech-robot');surface(g,0,10,1536);pack=Pack()
    for i,d,m,v,n,idx in unpack(g):
        pack.mesh(d,v,n,idx,10,matrix=A([0,-.87,-.65],s=1.63))
    pack.save('rig',[[[I]]])
if __name__=='__main__':
    with open(out/'models.rig','wb') as stream:
        put(0x32474952,7)
        merc();rigged();firearms()
