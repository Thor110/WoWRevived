#!/usr/bin/env python3
# (after round 546, V034-PLAN.md Phase 4) research tool: an IOB building rebuilt as a 3D mesh and seen from four sides.
# Each patch of the pre-drawn picture is one triangle of the points (its three "normal" indices name points too);
# the points projected by one affine map land on the patches (fit to their pixel boxes), and that map is the game's
# own view (screen x = x, y = 0.707 y - 0.691 h) after a rotation and scale; of the two fits the picture allows
# (mirrored along the view) the one with the model's y axis upright. Usage, from a folder of files wowdump extracted:
#   iob_fit.py NAME <extracted folder> <out.png> <NAME.bmp from wowdump --iob>
# Needs numpy, scipy and Pillow. Colours come from the bmp (BM.PAL), not the game's shade tables.
import struct, sys
import numpy as np
from scipy.optimize import least_squares
from scipy.spatial.transform import Rotation
from PIL import Image
def load(p):
    d=open(p,'rb').read()
    views,fc,lt,anim,w,f12,f16,bsp,nend=struct.unpack_from('<HIIIIIIII',d,0)
    pts=[struct.unpack_from('<hhh',d,0x22+i*6) for i in range(fc)]
    nn = fc if anim else lt
    nrm=[struct.unpack_from('<bbb',d,0x22+bsp+i*3) for i in range(nn)]
    idx=0x22+nend; patches=[]
    for i in range(lt):
        o=idx+i*18
        wb,hb,col,mode,sx,sy,a,b,c,off=struct.unpack_from('<BBBBhhHHHI',d,o)
        patches.append(dict(w=wb,h=hb,sx=sx,sy=sy,n=(a,b,c),off=off))
    return dict(fc=fc,lt=lt,smooth=anim,w=w,f12=f12,f16=f16,pts=pts,nrm=nrm,patches=patches,data=d)

def pixels(m,p):
    d=m['data']; base=0x22+p['off']
    rows = (p['w']&0x7F) if (p['h']&0x80) else p['h']
    out=[]; q=base
    for r in range(rows):
        if q+1>=len(d): break
        skip,run=d[q],d[q+1]; q+=2
        if run==0:
            if skip==0: break
            continue
        if run&0x80:
            n=run&0x7F; c=d[q]; q+=1
            for k in range(n): out.append((p['sx']+skip+k,p['sy']+r,c))
        else:
            for k in range(run): out.append((p['sx']+skip+k,p['sy']+r,d[q+k]))
            q+=run
    return out

name=sys.argv[1]; dat=sys.argv[2]; out=sys.argv[3]
m=load(f'{dat}/{name}.IOB'); P=np.array(m['pts'],float)
# the picture and each patch's pixel box
pats=[]; allpx=[]
for p in m['patches']:
    px=pixels(m,p); allpx+=px
    if len(px)>=1 and max(p['n'])<len(P): pats.append((p,np.array([[a,b] for a,b,c in px])))
xs=[a for a,b,c in allpx]; ys=[b for a,b,c in allpx]
ox,oy=min(xs),min(ys); W,H=max(xs)-ox+1,max(ys)-oy+1
bmp=np.array(Image.open(sys.argv[4]).convert('RGB'))
pic=np.zeros((H,W,4),np.uint8)
for a,b,c in allpx:
    if c and 0<=b<bmp.shape[0] and 0<=a<bmp.shape[1]: pic[b-oy,a-ox,:3]=bmp[b,a]; pic[b-oy,a-ox,3]=255
# fit M (2x4): each patch's triangle projected covers its pixels' box
def proj(M,X): return X@M[:, :3].T + M[:,3]
def res(v):
    M=v.reshape(2,4); r=[]
    for p,px in pats:
        t=proj(M,P[list(p['n'])])
        r+= [t[:,0].min()-px[:,0].min(), t[:,0].max()-(px[:,0].max()+1), t[:,1].min()-px[:,1].min(), t[:,1].max()-(px[:,1].max()+1)]
    return np.array(r)
A=np.array([list(P[list(p['n'])].mean(0))+[1] for p,_ in pats]); C=np.array([px.mean(0) for _,px in pats])
M0=np.vstack([np.linalg.lstsq(A,C[:,0],rcond=None)[0],np.linalg.lstsq(A,C[:,1],rcond=None)[0]])
M=least_squares(lambda v: res(v), M0.ravel(), loss='soft_l1').x.reshape(2,4)
print(name,'box rms', round(float(np.sqrt((res(M.ravel())**2).mean())),2))
# the game's view: screen x = x, screen y = 0.7071 y - 0.6909 z (world x east, y south, z up)
G=np.array([[1,0,0],[0,0.70711,-0.69094]])
L=M[:, :3]
best=None
for seed in Rotation.random(40, random_state=1):
    def r2(v):
        R=Rotation.from_rotvec(v[:3]).as_matrix(); return (v[3]*(G@R)-L).ravel()
    f=least_squares(r2, np.r_[seed.as_rotvec(), np.abs(L).max()])
    if best is None or f.cost<best.cost: best=f
R=Rotation.from_rotvec(best.x[:3]).as_matrix(); s=best.x[3]
A3=s*R
d=np.array([0,0.69094,0.70711]); d/=np.linalg.norm(d)
Hm=np.eye(3)-2*np.outer(d,d)
# the two fits the picture can't tell apart (mirrored along the view): the one whose faces' normals face the camera
nr=np.array(m['nrm'],float)
def facing(Am):
    cnt=0
    for k,(p,_) in enumerate(pats):
        nidx = p['n'][0] if m['smooth'] else m['patches'].index(p)
        if nidx>=len(nr): continue
        n=-(np.linalg.inv(Am).T@nr[nidx])
        cnt += 1 if n@(-d) > 0 else -1   # -d: from the model toward the camera?
    return cnt
fa,fb=facing(A3),facing(Hm@A3)
print('facing', fa, fb)
B3=Hm@A3
up=lambda Am: abs(Am[2,1])/np.linalg.norm(Am[:,1])
print('upright', round(up(A3),3), round(up(B3),3))
A3 = A3 if up(A3)>=up(B3) else B3
Wd=(A3@P.T).T
print('similarity residual', round(float(np.sqrt(np.mean(best.fun**2))),4), 'scale', round(s,4), 'height range', round(Wd[:,2].min(),1), round(Wd[:,2].max(),1))
# render: textured triangles, nearest texel, z-buffer, from a turned view
def render(yaw, pitch=30, size=320):
    cy,sy_=np.cos(np.radians(yaw)),np.sin(np.radians(yaw)); cp,sp=np.cos(np.radians(pitch)),np.sin(np.radians(pitch))
    c=Wd.mean(0); V=Wd-c
    # camera looking along f
    f=np.array([cy*cp, sy_*cp, -sp]); r=np.array([-sy_,cy,0]); u=np.cross(f,r)
    X=V@r; Y=V@u; Z=V@f
    sc=size*0.8/max(np.ptp(X),np.ptp(Y))
    img=np.zeros((size,size,3),np.uint8)+40; zb=np.full((size,size),1e9)
    for p,_ in pats:
        i=list(p['n']); uv=proj(M,P[i])-[ox,oy]
        sx=X[i]*sc+size/2; syy=-Y[i]*sc+size/2; z=Z[i]
        x0,x1=int(max(0,np.floor(sx.min()))),int(min(size-1,np.ceil(sx.max()))); y0,y1=int(max(0,np.floor(syy.min()))),int(min(size-1,np.ceil(syy.max())))
        a=(sx[1]-sx[0])*(syy[2]-syy[0])-(syy[1]-syy[0])*(sx[2]-sx[0])
        if abs(a)<1e-9: continue
        gx,gy=np.meshgrid(np.arange(x0,x1+1)+0.5,np.arange(y0,y1+1)+0.5)
        w0=((sx[1]-gx)*(syy[2]-gy)-(syy[1]-gy)*(sx[2]-gx))/a; w1=((sx[2]-gx)*(syy[0]-gy)-(syy[2]-gy)*(sx[0]-gx))/a; w2=1-w0-w1
        ins=(w0>=0)&(w1>=0)&(w2>=0)
        zz=w0*z[0]+w1*z[1]+w2*z[2]; uu=w0*uv[0,0]+w1*uv[1,0]+w2*uv[2,0]; vv=w0*uv[0,1]+w1*uv[1,1]+w2*uv[2,1]
        ui=np.clip(uu.astype(int),0,W-1); vi=np.clip(vv.astype(int),0,H-1)
        tex=pic[vi,ui]
        ok=ins&(zz<zb[y0:y1+1,x0:x1+1])
        has=ok&(tex[...,3]>0)
        # a face's texels missing (outside its patch): its average colour
        sub=img[y0:y1+1,x0:x1+1]; sub[has]=tex[has][:,:3]
        zb[y0:y1+1,x0:x1+1][has]=zz[has]
    return img
views=[render(270,44)]+[render(y) for y in (225, 180, 90)]
Image.fromarray(np.hstack(views)).save(out)
