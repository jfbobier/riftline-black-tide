# SPDX-License-Identifier: MIT
"""Rebuild the world-space prop library offline with Python, NumPy and Pillow."""
import struct
import sys
import numpy as np
import Bake as b

# Catalog order matches streets.hpp. Units are metres in local X/Y/Z.
catalog = [
    ["japanese-ramen-shop", 4.48, 4.37, 3.6, 2048],
    ["ramen-shop-interior", 4.64, 3.26, 3.57, 2048],
    ["japanese-convenience-store", 5.74, 6.1, 4.81, 1536],
    ["chinese-restaurant", 4.69, 4.36, 3.8, 1536],
    ["indonesian-warung-stall", 4.62, 3.54, 4.12, 1536],
    ["indian-kirana-grocery-shop", 4.62, 3.76, 3.87, 1536],
    ["indian-market-shop-row", 11, 7.04, 8, 1024],
    ["cyberpunk-city-building", 11, 54, 11, 1024],
    ["hong-kong-apartment-tower", 10, 45, 10, 1536],
    ["glass-skyscraper-tower", 13, 61, 13, 1024],
    ["modern-office-skyscraper", 16, 48, 16, 1024],
    ["cyberpunk-city-block", 39, 38, 27, 1024],
    ["cyberpunk-motorcycle", 0.74, 1.14, 2.23, 1536],
    ["sci-fi-hover-car", 2.11, 1.26, 4.5, 768],
    ["outdoor-vending-machine", 1.11, 1.96, 0.86, 1024],
    ["street-electrical-box", 0.74, 1.34, 0.71, 1024],
    ["outdoor-ac-condenser", 1.04, 1.18, 0.5, 768],
    ["sci-fi-antenna-dish", 4.41, 5.41, 3.5, 1024],
    ["sci-fi-cargo-crate", 1.76, 1.18, 1.06, 1024],
    ["sci-fi-cryo-pod", 1.39, 2.47, 1.15, 1536],
    ["sci-fi-computer-terminal", 0.96, 1.73, 0.93, 1024],
    ["sci-fi-airlock-door", 4.32, 4.32, 2.03, 1024],
]

def skyline():
    from impostor import bake
    b.out=b.out.parent/'city'
    for k in range(7,11):
        name,w,h,depth,_=catalog[k]
        g=b.asset(name)
        _,d,m,p,_,idx=next(item for item in b.unpack(g) if item[2]==0)
        dims=np.array([w,h,depth])
        p=(p-p.min(axis=0))*(dims/np.ptp(p,axis=0))-dims*[.5,0,.5]
        color=g.g['materials'][m]['pbrMetallicRoughness']['baseColorTexture']
        bake(b.out/(str(k)+'-sky.png'),p,idx,d['TEXCOORD_0'],g.image(color['index']),dims)
        print(name, len(idx), 'triangles to 8 views')

def build():
    b.out=b.out.parent/'city'
    with (b.out/'streets.bin').open('wb') as f:
        f.write(struct.pack('<4sI',b'CTY1',len(catalog)))
        for k,(name,w,h,depth,res) in enumerate(catalog):
            g=b.asset(name)
            # Omit the secondary transparent grille on the outdoor condenser.
            [(i,d,m,p,n,idx)]=[item for item in b.unpack(g) if item[2]==0]
            dims=np.array([w,h,depth])
            scale=dims/np.ptp(p,axis=0)
            p=(p-p.min(axis=0))*scale-dims*[.5,0,.5]
            n=b.unit(n/scale)
            uv=d['TEXCOORD_0']
            v=np.c_[p,n,b.tangent(p,n,uv,idx),uv].astype('<f4')
            assert v.shape[1]==12 and idx.max()<len(v)<65536 and np.isfinite(v).all()
            f.write(struct.pack('<IIfff',len(v),idx.size,*dims))
            f.write(v.tobytes())
            f.write(idx.astype('<u2').tobytes())
            b.surface(g,m,k,res)
            print(name,len(idx),'triangles')

if __name__=='__main__':
    if '--skyline' in sys.argv:
        skyline()
    else:
        build()
