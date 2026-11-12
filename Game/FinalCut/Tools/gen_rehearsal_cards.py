# Backstage cards for Lvl_Rehearsal: talchum mask rack + rehearsal chalkboard (bridges magic show -> talchum)
from PIL import Image, ImageDraw, ImageFont
import random, math
random.seed(5)
OUT='C:/Dev/UnrealItchJam/RawAssets/Props2D/'
INK=(26,22,18,255); PAPER=(226,212,178,255); RED=(170,48,32,255); WHITE=(236,230,214,255); DARK=(60,52,44,255)
F='C:/Dev/UnrealItchJam/RawAssets/Fonts/'
def wob(d, pts, w=5, col=INK):
    pts=[(x+random.uniform(-1.5,1.5), y+random.uniform(-1.5,1.5)) for x,y in pts]; d.line(pts, fill=col, width=w, joint='curve')
def ell(d,cx,cy,rx,ry,fill,w=5):
    d.ellipse([cx-rx,cy-ry,cx+rx,cy+ry], fill=fill, outline=INK, width=w)
# --- mask rack 1024x512 ---
im=Image.new('RGBA',(1024,512),(0,0,0,0)); d=ImageDraw.Draw(im)
d.rectangle([40,60,984,82], fill=DARK, outline=INK, width=4)        # rail
for x in (70,954): d.rectangle([x-10,60,x+10,500], fill=DARK, outline=INK, width=4)  # legs
d.rectangle([20,488,1004,508], fill=DARK, outline=INK, width=4)
kinds=['yangban','gaksi','malttugi','bune']
for i,k in enumerate(kinds):
    cx=180+i*220; cy=250
    wob(d,[(cx,82),(cx,140)],4)                                       # string
    if k=='yangban':   # smiling nobleman: crescent eyes, separate jaw
        ell(d,cx,cy,85,105,WHITE); 
        for s in (-1,1): d.arc([cx+s*38-26,cy-40,cx+s*38+26,cy-4],200,340,fill=INK,width=6); d.arc([cx+s*38-30,cy-70,cx+s*38+30,cy-40],200,340,fill=INK,width=5)
        d.arc([cx-50,cy+5,cx+50,cy+55],20,160,fill=INK,width=6)
        d.chord([cx-60,cy+60,cx+60,cy+130],0,180,fill=WHITE,outline=INK,width=5)   # hanging jaw
        wob(d,[(cx-60,cy+62),(cx+60,cy+62)],4)
    elif k=='gaksi':   # bride: white face, red cheek dots, small mouth
        ell(d,cx,cy,75,100,WHITE)
        d.rectangle([cx-80,cy-110,cx+80,cy-70], fill=INK)               # hair band
        for s in (-1,1): d.line([(cx+s*38-14,cy-20),(cx+s*38+14,cy-20)],fill=INK,width=5); ell(d,cx+s*45,cy+25,14,14,RED,3)
        ell(d,cx,cy+60,10,7,RED,3); ell(d,cx,cy-45,8,8,RED,2)
    elif k=='malttugi':  # servant: dark red face, big nose, grin
        ell(d,cx,cy,88,108,RED)
        ell(d,cx,cy+5,22,30,RED); 
        for s in (-1,1): ell(d,cx+s*40,cy-35,18,13,WHITE,4); d.ellipse([cx+s*40-6,cy-41,cx+s*40+6,cy-29],fill=INK)
        d.chord([cx-55,cy+40,cx+55,cy+90],0,180,fill=WHITE,outline=INK,width=5)
        for t in range(-40,50,18): d.line([(cx+t,cy+42),(cx+t,cy+60)],fill=INK,width=3)
    else:  # bune: pale, narrow eyes, red lips, beauty marks
        ell(d,cx,cy,72,98,WHITE)
        d.pieslice([cx-80,cy-120,cx+80,cy-30],180,360,fill=INK)
        for s in (-1,1): d.line([(cx+s*34-16,cy-15),(cx+s*34+16,cy-12)],fill=INK,width=5)
        ell(d,cx,cy+55,16,9,RED,3); d.ellipse([cx+30,cy+20,cx+38,cy+28],fill=INK)
im.save(OUT+'T_MaskRack.png')
# --- chalkboard 768x512 ---
im=Image.new('RGBA',(768,512),(0,0,0,0)); d=ImageDraw.Draw(im)
d.rectangle([20,20,748,430], fill=(38,40,36,255), outline=(90,62,40,255), width=18)
for x in (120,648): d.line([(x,430),(x-40,505)],fill=(90,62,40,255),width=14)
CH=(222,216,200,255)
t=ImageFont.truetype(F+'GochiHand-Regular.ttf',58); b=ImageFont.truetype(F+'PatrickHand-Regular.ttf',36)
d.text((60,40),'REHEARSAL - call 7pm',font=t,fill=CH)
d.line([(60,112),(560,118)],fill=CH,width=3)
lines=['Sc.0  warm-up: swing, parry, edit','Sc.1  "Nekormancer" - magic show','Sc.2  madang - TALCHUM (masks!)','       ...bring the drums']
for i,l in enumerate(lines): d.text((70,140+i*62),l,font=b,fill=CH)
d.ellipse([272,262,452,326],outline=(200,80,60,255),width=4)
im.save(OUT+'T_Chalkboard.png')
print('ok')
