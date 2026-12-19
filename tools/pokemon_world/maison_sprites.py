#!/usr/bin/env python3
"""Pokemon World: the Battle Chatelaines (Nita, Evelyn, Dana, Morgan) for the World Championships.

No sprites of them exist, so the battle pictures are Pokemon X and Y's official art (given by the owner:
graphics/side_story_wip/source/maison_*_art.png) brought down to 64x64: the head enlarged to Gen 3's proportions, the
art's own flat colours kept, an outline, and the faces finished by hand. The walking sprites are Fantina's ball gown and
Diantha's head (both already in the game) in each sister's colours, under a top hat. Run from the repository root."""
from PIL import Image
SRC='graphics/side_story_wip/source/'
OW='graphics/object_events/pics/people/'
N={'red':'dana','green':'morgan','yellow':'nita','blue':'evelyn'}
# name: (neck y, head centre x, head scale, height) in the art's own pixels
CFG={'red':(150,88,1.28,62),'green':(118,100,1.30,62),'yellow':(160,95,1.18,60),'blue':(150,135,1.28,62)}
OUT=(24,16,24); WHITE=(248,248,248); SKIN=(248,216,192); SKIN2=(216,160,136); BALL=(208,48,48)
def dist(a,b): return 2*(a[0]-b[0])**2+4*(a[1]-b[1])**2+3*(a[2]-b[2])**2
def warp(im,neck,cx,s):
    blend=50
    # rows: source y for each destination row, scale 1/s above the neck and 1 well below it
    ys=[];y=0.0
    def sc(y): return s if y<neck else (1 if y>neck+blend else s+(1-s)*(y-neck)/blend)
    while y<im.height: ys.append((y,sc(y))); y+=1/sc(y)
    pad=60; o=Image.new('RGBA',(im.width+2*pad,len(ys)),(0,0,0,0)); ip=im.load(); op=o.load()
    for j,(sy,k) in enumerate(ys):
        for i in range(o.width):
            sx=cx+(i-pad-cx)/k
            if 0<=sx<im.width: op[i,j]=ip[int(sx),int(sy)]
    return o.crop(o.split()[3].getbbox())
def kmeans(cols,fixed,n):
    # cols: {rgb:count}; returns n centres besides the fixed ones
    pts=[(c,w) for c,w in cols.items()]; pts.sort(key=lambda t:sum(t[0])); cen=[pts[(2*i+1)*len(pts)//(2*n)][0] for i in range(n)]
    for _ in range(14):
        acc=[[0,0,0,0] for _ in cen]
        for c,w in pts:
            best=min(range(len(cen)+len(fixed)),key=lambda k:dist(c,cen[k] if k<len(cen) else fixed[k-len(cen)]))
            if best<len(cen):
                a=acc[best]; a[0]+=c[0]*w;a[1]+=c[1]*w;a[2]+=c[2]*w;a[3]+=w
        cen=[tuple(round(v/a[3]) for v in a[:3]) if a[3] else cen[k] for k,a in enumerate(acc)]
    return cen
def make(n):
    neck,cx,s,H=CFG[n]; im=Image.open(SRC+'maison_%s_art.png'%N[n]).convert('RGBA'); im=warp(im,neck,cx,s)
    W=round(im.width*H/im.height)
    if W>64: H=H*64//W; W=64
    p=im.load(); cnt={}
    for y in range(0,im.height,2):
        for x in range(0,im.width,2):
            r,g,b,a=p[x,y]
            if a>240: c=(r&~7,g&~7,b&~7); cnt[c]=cnt.get(c,0)+1
    fixed=[OUT,WHITE,SKIN,SKIN2,BALL]; pal=fixed+kmeans(cnt,fixed,10)
    near={}
    def nr(c):
        c=(c[0]&~7,c[1]&~7,c[2]&~7)
        if c not in near: near[c]=min(range(15),key=lambda k:dist(c,pal[k]))
        return near[c]
    o=[[0]*W for _ in range(H)]; sx,sy=im.width/W,im.height/H
    for y in range(H):
        for x in range(W):
            c={};tot=cov=0
            for j in range(int(y*sy),int((y+1)*sy)):
                for i in range(int(x*sx),int((x+1)*sx)):
                    tot+=1; r,g,b,a=p[i,j]
                    if a<128: continue
                    cov+=1;k=nr((r,g,b)); c[k]=c.get(k,0)+(1.25 if k==0 else 1)
            if cov*2>=tot and c: o[y][x]=max(c,key=c.get)+1
    # lone pixels take their neighbours' colour
    for y in range(1,H-1):
        for x in range(1,W-1):
            v=o[y][x]
            if not v: continue
            nb=[o[y+b][x+a] for a in(-1,0,1) for b in(-1,0,1) if a or b]
            if v not in nb:
                m=max(set(nb),key=nb.count)
                if m and nb.count(m)>=5 and v not in(1,2): o[y][x]=m
    # the outline: a dark rim just outside the shape
    G=[[0]*(W+2) for _ in range(H+2)]
    for y in range(H):
        for x in range(W): G[y+1][x+1]=o[y][x]
    R=[r[:] for r in G]
    for y in range(H+2):
        for x in range(W+2):
            if not G[y][x] and any(0<=y+b<H+2 and 0<=x+a<W+2 and G[y+b][x+a]>0 for a,b in((1,0),(-1,0),(0,1),(0,-1))): R[y][x]=1
    img=Image.new('P',(W+2,H+2)); flat=[255,0,255]
    for c in pal: flat+=list(c)
    img.putpalette(flat+[0]*(768-len(flat)))
    for y in range(H+2):
        for x in range(W+2): img.putpixel((x,y),R[y][x])
    return img

# ---- the faces and Poke Balls, by hand
def row(o,y,x,s):
    for i,c in enumerate(s):
        if c!='.': o[(x+i,y)]=int(c,16)
P={n:{} for n in('red','green','yellow','blue')}
def face(n,x,y,rows):   # '.' leaves the pixel as it is
    for k,s in enumerate(rows): row(P[n],y+k,x,s)
# Dana: an angry brow, dark red eyes, her mouth open to answer back
row(P['red'],12,30,'555')
face('red',8,13,['..B333B',
                 '..333333',
                 '.3773373',
                 'B1117311',
                 'B1273327',
                 'D3273327',
                 '.4333333',
                 '..333153',
                 '..43333',
                 '...443'])
row(P['red'],25,10,'333')
for x,y in ((8,15),(9,15),(8,16),(9,16),(8,17),(8,18)): P['red'].setdefault((x,y),0xD)
# Morgan: eyes half closed, a small smile
face('green',12,15,['...333',
                    '..39331',
                    '.111311',
                    '.329329',
                    '3333333',
                    'D333313',
                    '.43113',
                    '..433'])
for y in range(16,21): P['green'][(19,y)]=1
for y in range(16,28):
    for x in range(20,30):
        if (x+y)%5==0: P['green'][(x,y)]=('A',9)
# Nita: big amber eyes, a wide grin and the tip of her tongue
face('yellow',6,15,['.......33',
                    '.33883333',
                    '.333338833',
                    '.111331113',
                    '.128331283',
                    '.328333283',
                    '.43333334B',
                    '.38333383B',
                    '..3888853B',
                    '...33353B',
                    '....4433'])
# Evelyn: worried blue eyes, her mouth a little open
face('blue',16,17,['99433399',
                   '93733739',
                   '77333377',
                   '11133111',
                   '32833283',
                   '3A833A83',
                   '43333334',
                   '.33BB331',
                   '..4333'])
b=P['blue']
row(b,22,1,'155'); row(b,23,1,'5522'); row(b,24,3,'22'); row(b,25,3,'2'); row(b,26,16,'333333'); row(b,27,16,'333333')

# ---- the walking sprites
FA=Image.open(OW+'sinnoh/fantina.png'); DI=Image.open(OW+'pw_kalos/diantha.png')
def get(p,i,x,y):
    v=p.getpixel((i*16+x,y))
    if v==0: return None
    q=p.getpalette(); return tuple(q[3*v:3*v+3])
def skin(c): return c[0]-c[2]>45 and c[0]>=c[1]>=c[2] and c[0]>130
def lum(c): return (c[0]*3+c[1]*6+c[2])/10
S1=(255,226,206); S2=(224,160,136); BLK=(48,44,52); WH=(248,248,248)
# dark, mid, light of hair; hat crown dark, light, brim; dress dark, mid, light
C={'nita':((168,112,32),(224,176,64),(248,224,112),(184,104,40),(240,160,56),(240,224,160),(104,92,56),(168,152,80),(232,216,144)),
   'evelyn':((40,48,80),(64,80,120),(96,120,168),(88,96,136),(144,152,192),(136,192,224),(40,64,104),(72,120,168),(136,184,216)),
   'dana':((136,64,80),(184,96,112),(224,136,144),(184,72,80),(224,112,112),(200,136,144),(96,40,56),(184,104,112),(232,176,176)),
   'morgan':((24,72,72),(56,112,112),(88,152,144),(56,120,112),(96,184,168),(152,200,168),(24,80,64),(64,144,112),(160,208,168))}
def build(n):
    h0,h1,h2,k0,k1,br,d0,d1,d2=C[n]
    pal=[OUT,S1,S2,BLK,WH,h0,h1,h2,k0,k1,br,d0,d1,d2]; im=Image.new('P',(144,32),0); flat=[255,0,255]
    for c in pal: flat+=list(c)
    im.putpalette(flat+[0]*(768-len(flat)))
    def put(i,x,y,c):
        if 0<=x<16 and 0<=y<32: im.putpixel((i*16+x,y),pal.index(c)+1)
    for i in range(9):
        side=i in(2,7,8); top=min(y for y in range(32) for x in range(16) if get(DI,i,x,y))
        ftop=min(y for y in range(32) for x in range(16) if get(FA,i,x,y)); bob=1 if i>2 else 0
        cut=25+bob
        for y in range(32):
            for x in range(16):
                if y>=cut:
                    c=get(FA,i,x,y)
                    if not c: continue
                    if lum(c)<45: v=OUT
                    elif skin(c): v=S1 if lum(c)>190 else S2
                    elif lum(c)>185: v=BLK          # the gloves
                    else: v=d2 if y>=30 else d1 if (x//2+y//4)%2 else d2 if lum(c)>110 else d0
                    if y==29+(1 if bob and 0 else 0) and v not in(OUT,BLK): v=WH
                    put(i,x,y,v)
                else:
                    c=get(DI,i,x,y)
                    if not c: continue
                    if y<12+bob: continue
                    if lum(c)<40: v=OUT
                    elif skin(c): v=S1 if lum(c)>170 else S2
                    else: v=h0 if lum(c)<75 else h1 if lum(c)<120 else h2
                    put(i,x,y,v)
        # the hat
        b=12+bob; sx=-1 if side else 0
        for x in range(1,15): put(i,x+sx,b+1,OUT)
        for x in range(0,16): put(i,x+sx,b,OUT if x in(0,15) else br)
        for x in range(1,15): put(i,x+sx,b-1,OUT if x in(1,2,13,14) else br)
        for y in range(b-8,b-1):
            for x in range(4,12):
                put(i,x+sx+(1 if side else 0),y,OUT if x in(4,11) or y==b-8 else k0 if y>=b-3 or x>=9 else k1)
    return im

for n in P:
    im=make(n); p=im.load()
    for (x,y),v in P[n].items():
        if isinstance(v,tuple):
            if p[x,y]==int(v[0],16): p[x,y]=v[1]
        else: p[x,y]=v
    pal=im.getpalette(); pal[9:12]=(252,230,220) if n=='blue' else (255,226,206)
    o=Image.new('P',(64,64),0); o.putpalette(pal[:48]); o.paste(im,((64-im.width)//2,64-im.height))
    o.save('graphics/trainers/front_pics/pw_maison_%s.png'%N[n],bits=4)
    w=build(N[n]); pal=(w.getpalette()+[0]*48)[:48]; w.putpalette(pal); w.save(OW+'maison_%s.png'%N[n],bits=4)
    with open('graphics/object_events/palettes/pw_maison_%s.pal'%N[n],'w',newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n16\n'+''.join('%d %d %d\n'%tuple(pal[3*i:3*i+3]) for i in range(16)))
    print(N[n])
