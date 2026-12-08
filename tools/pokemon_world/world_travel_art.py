"""Pokémon World: World Travel's art (src/world_travel_scenes.c, the rooftops' plane model).
Run from the repo root: python3 tools/pokemon_world/world_travel_art.py
Writes graphics/world_travel/*.png + *.bin (BG layers: unique tiles and a 32x32 tilemap; sprites)
and graphics/object_events/pics/misc/pw_skyla_plane.png (Skyla's plane, the rooftops' model)."""
import os, tempfile
TMP = tempfile.mkdtemp()

# ---- the planes
from PIL import Image, ImageDraw
S=8
PAL=[(0,0,0),(255,255,255),(214,222,231),(165,178,198),(115,128,148),(66,74,90),(41,99,214),(24,57,140),(99,156,239),(214,49,49),(41,49,66),(132,189,239),(255,214,74)]
def q(im,outline=True):
    W,H=im.size[0]//S,im.size[1]//S
    sm=im.resize((W,H),Image.BOX)
    out=Image.new('RGBA',(W,H),(0,0,0,0)); px=sm.load(); o=out.load()
    for y in range(H):
        for x in range(W):
            r,g,b,a=px[x,y]
            if a<110: continue
            c=min(PAL[1:],key=lambda p:(p[0]-r)**2+(p[1]-g)**2+(p[2]-b)**2)
            o[x,y]=c+(255,)
    if outline:
        res=out.copy(); r=res.load()
        for y in range(H):
            for x in range(W):
                if o[x,y][3]: continue
                if any(0<=x+dx<W and 0<=y+dy<H and o[x+dx,y+dy][3] for dx,dy in((1,0),(-1,0),(0,1),(0,-1))):
                    r[x,y]=(41,49,66,255)
        out=res
    return out
def P(pts): return [(x*S,y*S) for x,y in pts]

# ---- rooftop model, oblique top view, nose left (64x64; plane in the lower 48)
im=Image.new('RGBA',(64*S,64*S)); d=ImageDraw.Draw(im)
oy=12
# shadow
d.polygon(P([(10,oy+36),(58,oy+36),(60,oy+40),(12,oy+42)]),fill=(30,30,40,90))
# far wing (upper), foreshortened
d.polygon(P([(26,oy+20),(33,oy+20),(47,oy+5),(43,oy+5)]),fill=(165,178,198,255))
d.polygon(P([(43,oy+5),(47,oy+5),(46,oy+7),(42,oy+7)]),fill=(41,99,214,255))
d.rounded_rectangle(P([(35,oy+11),(41,oy+14)]),radius=S,fill=(115,128,148,255))
# tail fin
d.polygon(P([(50,oy+22),(59,oy+22),(61,oy+6),(57,oy+6)]),fill=(41,99,214,255))
d.polygon(P([(57,oy+6),(61,oy+6),(60.5,oy+10),(56,oy+10)]),fill=(99,156,239,255))
d.polygon(P([(52,oy+20),(56,oy+20),(58,oy+14)]),fill=(24,57,140,255))
# fuselage
d.rounded_rectangle(P([(4,oy+20),(61,oy+30)]),radius=5*S,fill=(214,222,231,255))
d.rounded_rectangle(P([(4,oy+20),(61,oy+25)]),radius=3*S,fill=(255,255,255,255))
d.rectangle(P([(6,oy+27),(60,oy+30)]),fill=(165,178,198,255))
d.rounded_rectangle(P([(4,oy+20),(12,oy+30)]),radius=5*S,fill=(255,255,255,255))
# cockpit
d.polygon(P([(6,oy+22),(10,oy+21),(10,oy+24),(6,oy+25)]),fill=(41,49,66,255))
# stripe + windows
d.rectangle(P([(12,oy+25),(58,oy+26)]),fill=(41,99,214,255))
for x in range(14,52,3): d.rectangle(P([(x,oy+23),(x+1,oy+24)]),fill=(99,156,239,255))
# near wing (lower), bigger
d.polygon(P([(24,oy+27),(34,oy+27),(50,oy+45),(44,oy+45)]),fill=(214,222,231,255))
d.polygon(P([(24,oy+27),(34,oy+27),(36,oy+30),(27,oy+30)]),fill=(165,178,198,255))
d.polygon(P([(44,oy+45),(50,oy+45),(49,oy+48),(43,oy+48)]),fill=(41,99,214,255))
d.rounded_rectangle(P([(33,oy+34),(41,oy+38)]),radius=S*2,fill=(115,128,148,255))
d.rectangle(P([(33,oy+34),(34,oy+38)]),fill=(66,74,90,255))
# rear stabilizer near
d.polygon(P([(52,oy+28),(57,oy+28),(62,oy+35),(59,oy+35)]),fill=(214,222,231,255))
# red marking near nose
d.rectangle(P([(16,oy+27),(18,oy+28)]),fill=(214,49,49,255))
q(im).save(os.path.join(TMP,'roof_plane.png'))

# ---- side view for the flight scene, nose right (64x32)
im=Image.new('RGBA',(64*S,32*S)); d=ImageDraw.Draw(im)
d.polygon(P([(4,8),(10,8),(16,19),(6,19)]),fill=(41,99,214,255))          # tail fin
d.polygon(P([(4,8),(10,8),(9,11),(4,11)]),fill=(99,156,239,255))
d.rounded_rectangle(P([(4,15),(60,25)]),radius=5*S,fill=(214,222,231,255))
d.rounded_rectangle(P([(4,15),(60,20)]),radius=3*S,fill=(255,255,255,255))
d.polygon(P([(54,16),(58,17),(59,19),(54,19)]),fill=(41,49,66,255))        # cockpit
d.rectangle(P([(8,21),(52,22)]),fill=(41,99,214,255))
for x in range(12,50,3): d.rectangle(P([(x,18),(x+1,19)]),fill=(99,156,239,255))
d.polygon(P([(22,22),(36,22),(26,30),(19,30)]),fill=(165,178,198,255))      # wing
d.rounded_rectangle(P([(27,24),(37,28)]),radius=2*S,fill=(115,128,148,255)) # engine
d.rectangle(P([(36,24),(37,28)]),fill=(66,74,90,255))
d.polygon(P([(3,21),(12,21),(8,24),(2,24)]),fill=(165,178,198,255))         # stabilizer
d.rectangle(P([(44,22),(46,23)]),fill=(214,49,49,255))
q(im).save(os.path.join(TMP,'side_plane.png'))


# ---- the scenes
import struct, os, math, random
from PIL import Image, ImageDraw
OUT = 'graphics/world_travel'
os.makedirs(OUT, exist_ok=True)
random.seed(7)
BAYER = [[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]

def to_indexed(img, pal):
    """RGBA -> P with pal (index 0 transparent), nearest colour"""
    out = Image.new('P', img.size); flat=[0,0,0]*1
    p=[]
    for c in [(0,0,0)]+pal: p += list(c)
    p += [0]*(48-len(p)); out.putpalette(p[:48])
    src=img.load(); o=out.load()
    for y in range(img.size[1]):
        for x in range(img.size[0]):
            r,g,b,a = src[x,y]
            if a < 128: o[x,y]=0; continue
            o[x,y] = 1+min(range(len(pal)), key=lambda i:(pal[i][0]-r)**2+(pal[i][1]-g)**2+(pal[i][2]-b)**2)
    return out

def layer(name, img, pal, palslot):
    """img: P image 256 wide; writes name.png (unique tiles) and name.bin (32x32 map)"""
    W,H = img.size
    tiles=[bytes(64)]; index={bytes(64):0}; m=[0]*(32*32)
    px=img.load()
    for ty in range(min(H//8,32)):
        for tx in range(32):
            t=bytes(px[tx*8+x,ty*8+y] for y in range(8) for x in range(8))
            if t not in index: index[t]=len(tiles); tiles.append(t)
            m[ty*32+tx]=index[t] | (palslot<<12)
    n=len(tiles); rows=(n+15)//16
    ti=Image.new('P',(128,rows*8)); ti.putpalette(img.getpalette()); tp=ti.load()
    for i,t in enumerate(tiles):
        for y in range(8):
            for x in range(8): tp[(i%16)*8+x,(i//16)*8+y]=t[y*8+x]
    ti.save(f'{OUT}/{name}.png')
    open(f'{OUT}/{name}.bin','wb').write(struct.pack('<1024H',*m))
    print(name, n, 'tiles')

def gradient(W,H,stops,pal):
    """vertical gradient over the palette colours, Bayer-dithered"""
    im=Image.new('RGBA',(W,H))
    for y in range(H):
        t=y/(H-1)*(len(stops)-1)
        for x in range(W):
            i=int(t); f=t-i
            j=min(i+(1 if f*16>BAYER[y%4][x%4] else 0),len(stops)-1)
            im.putpixel((x,y),stops[j]+(255,))
    return im

def tiled_ellipse(d,x0,y0,x1,y1,fill):
    for off in (-256,0,256): d.ellipse((x0+off,y0,x1+off,y1),fill=fill)

# ------------------------------------------------ flight: sky, far clouds, near clouds
sky=[(56,104,200),(72,128,216),(96,152,232),(128,180,240),(160,204,248),(192,224,248)]
layer('sky', to_indexed(gradient(256,160,sky,sky),sky), sky, 0)

far=[(232,240,248),(200,216,240),(168,192,232)]
im=Image.new('RGBA',(256,160)); d=ImageDraw.Draw(im)
for cx,cy,w in [(20,40,40),(110,22,56),(190,52,36),(60,88,30),(150,100,44),(230,120,28),(90,130,34)]:
    for k in range(4):
        ox=random.randint(-w//2,w//2); oy=random.randint(-4,3); r=random.randint(w//4,w//2)
        tiled_ellipse(d,cx+ox-r,cy+oy-r//2,cx+ox+r,cy+oy+r//2,far[2]+(255,))
    for k in range(4):
        ox=random.randint(-w//3,w//3); r=random.randint(w//5,w//3)
        tiled_ellipse(d,cx+ox-r,cy-3-r//2,cx+ox+r,cy-3+r//2,far[1]+(255,))
    tiled_ellipse(d,cx-w//4,cy-6-3,cx+w//4,cy-6+3,far[0]+(255,))
layer('clouds_far', to_indexed(im,far), far, 1)

near=[(255,255,255),(224,232,248),(184,200,232),(144,164,208)]
im=Image.new('RGBA',(256,160)); d=ImageDraw.Draw(im)
def puff(cx,cy,w,h):
    for k in range(7):
        ox=random.randint(-w//2,w//2); r=random.randint(h//2,h)
        tiled_ellipse(d,cx+ox-r,cy-r+random.randint(0,h//3),cx+ox+r,cy+r,near[3]+(255,))
    for k in range(7):
        ox=random.randint(-w//2,w//2); r=random.randint(h//3,int(h*.8))
        tiled_ellipse(d,cx+ox-r,cy-r-4,cx+ox+r,cy+r-6,near[2]+(255,))
    for k in range(6):
        ox=random.randint(-w//2,w//2); r=random.randint(h//4,h//2)
        tiled_ellipse(d,cx+ox-r,cy-r-8,cx+ox+r,cy+r-10,near[1]+(255,))
    for k in range(4):
        ox=random.randint(-w//3,w//3); r=random.randint(h//5,h//3)
        tiled_ellipse(d,cx+ox-r-2,cy-r-12,cx+ox+r-2,cy+r-14,near[0]+(255,))
for cx in (30,150): puff(cx,160,70,22)
for cx in (95,215): puff(cx,152,50,16)
puff(200,8,60,12); puff(70,4,40,10)
layer('clouds_near', to_indexed(im,near), near, 2)

# ------------------------------------------------ the undersea tunnel: ocean, tube
sea=[(8,24,64),(12,40,96),(20,60,128),(32,84,156),(48,112,180),(24,48,56),(16,32,40)]
im=gradient(256,160,sea[4::-1],sea)
d=ImageDraw.Draw(im)
for x in range(-40,300,48):   # light rays
    d.polygon([(x,0),(x+14,0),(x-26,110),(x-34,110)],fill=sea[3]+(255,))
# seafloor: rocks and kelp, tileable
for off in (-256,0,256):
    for (x,w,h) in [(10,50,16),(70,30,10),(120,60,20),(190,40,12),(230,36,15)]:
        d.ellipse((x+off,150-h,x+w+off,170),fill=sea[6]+(255,))
    for x in (40,58,150,166,214):
        for k in range(5):
            d.line((x+off+k%2*3,160-k*9,x+off+(k+1)%2*3,151-k*9),fill=sea[5]+(255,),width=3)
d.rectangle((0,152,256,160),fill=sea[6]+(255,))
layer('sea', to_indexed(im,sea), sea, 0)

tube=[(40,44,56),(88,96,112),(152,160,176),(208,216,224),(140,220,240),(248,248,248),(232,120,40)]
im=Image.new('RGBA',(256,160)); d=ImageDraw.Draw(im)
# upper and lower walls
d.rectangle((0,24,256,35),fill=tube[1]+(255,)); d.rectangle((0,24,256,26),fill=tube[2]+(255,)); d.rectangle((0,35,256,37),fill=tube[0]+(255,))
d.rectangle((0,120,256,135),fill=tube[1]+(255,)); d.rectangle((0,120,256,122),fill=tube[2]+(255,)); d.rectangle((0,133,256,135),fill=tube[0]+(255,))
d.rectangle((0,117,256,119),fill=tube[0]+(255,))      # the rail
d.line((0,121,256,121),fill=tube[3]+(255,))
for x in range(0,256,8): d.rectangle((x,124,x+3,130),fill=tube[0]+(255,))   # sleepers
# glass ribs every 64 px (they hold the glass)
for x in range(0,256,64):
    d.rectangle((x,37,x+3,117),fill=tube[2]+(255,)); d.line((x,37,x,117),fill=tube[3]+(255,))
    d.rectangle((x-4,24,x+7,37),fill=tube[2]+(255,)); d.rectangle((x-4,120,x+7,135),fill=tube[2]+(255,))
    # lamp
    d.rectangle((x+28,34,x+35,37),fill=tube[5]+(255,)); d.rectangle((x+29,38,x+34,39),fill=tube[4]+(255,))
# glass glints
for x in range(16,256,64): d.line((x,46,x+10,40),fill=tube[4]+(255,)); d.line((x+4,48,x+12,42),fill=tube[4]+(255,))
layer('tube', to_indexed(im,tube), tube, 1)

# ------------------------------------------------ sprites (indexed, 15 colours + clear)
def sprite(name, img, pal):
    to_indexed(img,pal).save(f'{OUT}/{name}.png'); print(name)

plane=Image.open(os.path.join(TMP,'side_plane.png')).convert('RGBA')
ppal=sorted({c[:3] for c in plane.getdata() if c[3]})
assert len(ppal)<=15, len(ppal)
sprite('plane', plane, ppal)

# the train: a nose (right) and two cars, 64x32 each
S=8
tpal=[(41,49,66),(255,255,255),(214,222,231),(165,178,198),(115,128,148),(24,57,140),(41,99,214),(99,156,239),(232,120,40),(255,190,90),(66,74,90)]
def P(pts): return [(x*S,y*S) for x,y in pts]
def train_part(nose):
    im=Image.new('RGBA',(64*S,32*S)); d=ImageDraw.Draw(im)
    if nose:
        d.polygon(P([(0,8),(30,8),(52,14),(63,24),(63,28),(0,28)]),fill=tpal[2]+(255,))
        d.polygon(P([(0,8),(30,8),(48,13),(0,13)]),fill=tpal[1]+(255,))
        d.polygon(P([(36,10),(46,12.5),(50,16),(38,16)]),fill=tpal[0]+(255,))    # cab window
        d.rectangle(P([(0,17),(56,19)]),fill=tpal[6]+(255,)); d.rectangle(P([(0,20),(60,21)]),fill=tpal[8]+(255,))
        d.polygon(P([(56,22),(63,24),(63,26),(56,26)]),fill=tpal[9]+(255,))       # headlight
        for x in range(4,30,8): d.rectangle(P([(x,11),(x+5,15)]),fill=tpal[7]+(255,))
    else:
        d.rectangle(P([(1,8),(63,28)]),fill=tpal[2]+(255,))
        d.rectangle(P([(1,8),(63,13)]),fill=tpal[1]+(255,))
        d.rectangle(P([(1,17),(63,19)]),fill=tpal[6]+(255,)); d.rectangle(P([(1,20),(63,21)]),fill=tpal[8]+(255,))
        for x in range(5,60,9): d.rectangle(P([(x,11),(x+5,15)]),fill=tpal[7]+(255,))
        d.rectangle(P([(28,10),(34,26)]),fill=tpal[3]+(255,)); d.line(P([(31,10),(31,26)]),fill=tpal[4]+(255,),width=S)
        d.rectangle(P([(0,9),(1,27)]),fill=tpal[10]+(255,))
    d.rectangle(P([(0,26),(63 if not nose else 58,28)]),fill=tpal[4]+(255,))
    for x in ((8,48) if not nose else (8,40)):
        d.ellipse(P([(x,26),(x+6,31)]),fill=tpal[10]+(255,))
    W,H=64,32
    sm=im.resize((W,H),Image.BOX); out=Image.new('RGBA',(W,H)); s=sm.load(); o=out.load()
    for y in range(H):
        for x in range(W):
            r,g,b,a=s[x,y]
            if a>=110: o[x,y]=min(tpal,key=lambda p:(p[0]-r)**2+(p[1]-g)**2+(p[2]-b)**2)+(255,)
    res=out.copy(); rr=res.load()
    for y in range(H):
        for x in range(W):
            if o[x,y][3]: continue
            if any(0<=x+dx<W and 0<=y+dy<H and o[x+dx,y+dy][3] for dx,dy in((1,0),(-1,0),(0,1),(0,-1))): rr[x,y]=tpal[0]+(255,)
    return res
nose=train_part(True); car=train_part(False)
sheet=Image.new('RGBA',(64,64)); sheet.paste(nose,(0,0)); sheet.paste(car,(0,32))
sprite('train', sheet, tpal)

# the rooftop plane model: an object event (64x64)
roof=Image.open(os.path.join(TMP,'roof_plane.png')).convert('RGBA')
rpal=sorted({c[:3] for c in roof.getdata() if c[3]})
assert len(rpal)<=15
to_indexed(roof,rpal).save('graphics/object_events/pics/misc/pw_skyla_plane.png')
