# Regenerates the knob-grid ornamentation in res/FractalXY.svg (two rows of five).
# Usage: python3 tools/panel_grid.py res/FractalXY.svg
# Keep the geometry here in step with src/PanelPresentation.hpp.
import sys,re
path=sys.argv[1]; L=open(path).read().split('\n')
start=next(i for i,l in enumerate(L) if 'L8.995 68.525' in l or 'data-grid' in l)
end=next(i for i,l in enumerate(L) if i>start and l.startswith('<g transform="translate(0 0) scale(1 1)">'))
GOLD,TEAL,DIM='#c18c57','#53908d','#406165'
W=142.24; CW=(W-4)/5; MX=2+CW; MD=12.6
def P(d,stroke,w,fill='none'): return f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"/>'
import math
def ticks(cx,ky,k=1):
    o=[]
    # angles measured from straight down, both sides; k scales with the knob
    for side in (-1,1):
        for j,(ang,major) in enumerate(((45,1),(67.5,0),(90,0),(112.5,1),(135,0))):
            r0=5.22*k; r1=(6.4 if major else 5.85)*k
            t=math.radians(ang); dx=side*math.sin(t); dy=math.cos(t)
            o.append(P(f'M{cx+dx*r0:.3f} {ky+dy*r0:.3f}L{cx+dx*r1:.3f} {ky+dy*r1:.3f}',GOLD if major else TEAL,.37 if major else .28))
    return o
def wing(cx,ky,s,full=True,off=0):
    cx+=s*off
    o=[P(f'M{cx+s*6.5:.3f} {ky-.9:.3f}l{s*1.5} -1.8h{s*2.5}m{-s*.25} 1.1h{-s*1.55}l{-s*.9} 1.1',GOLD,.34),
       P(f'M{cx+s*7:.3f} {ky+1.05:.3f}h{s*2.9}',TEAL,.35)]
    if full:
        o+=[P(f'M{cx+s*10.9:.3f} {ky-2.7:.3f}l{s*.7} .7h{s*1.3}',GOLD,.3),
            P(f'M{cx+s*7.6:.3f} {ky+2.2:.3f}h{s*1.7}',TEAL,.26),
            diamond(cx+s*11.5,ky+1.05,.5)]
    return o
def diamond(x,y,r,fill='#365252'): return P(f'M{x-r*.68:.3f} {y:.3f}l{r*.68:.3f} {-r:.3f} {r*.68:.3f} {r:.3f} {-r*.68:.3f} {r:.3f}Z',GOLD,.26,fill)
def control(cx,row,left=True,right=True,lfull=True,rfull=True,k=1):
    ky=64+31*row; jy=81.9+31*row
    off=5*k-5
    o=ticks(cx,ky,k)
    if left: o+=wing(cx,ky,-1,lfull,off)
    if right: o+=wing(cx,ky,1,rfull,off)
    o+=[diamond(cx,jy+.05,.94), P(f'M{cx-1.2:.3f} {jy+.05:.3f}h-1.7M{cx+1.2:.3f} {jy+.05:.3f}h1.7',TEAL,.26)]
    return o
def section(x0,x1,row,title_half=None):
    y0=54.7+30.9*row; y1=y0+30.9; o=[]
    for sx,x in ((1,x0),(-1,x1)):
        o.append(P(f'M{x+sx*.9:.3f} {y0+2.6:.3f}v-1.6h{sx*1.6}',TEAL,.28))
        o.append(P(f'M{x+sx*.9:.3f} {y1-2.6:.3f}v1.6h{sx*1.6}',TEAL,.28))
    return o
def flank(cx,row,inner):
    ty=57.3+31*row
    return [P(f'M{cx+s*inner:.3f} {ty:.3f}h{s*1.7}m{s*.5} 0h{s*.01}',GOLD,.3) for s in (-1,1)]
out=['<g data-grid="5+5">']
for row in range(2):
    for k in range(1,5):
        if row==0 and k==1: continue
        x=2+CW*k; y0=55.0+30.9*row
        out+=[P(f'M{x:.3f} {y0:.3f}v13.6M{x:.3f} {y0+16.7:.3f}v13.6',DIM,.28), diamond(x,y0+15.15,.8,'#1d303a')]
# MORPH: X and Y share one double-width section
out+=control(MX-MD,0,rfull=False,k=.8)+control(MX+MD,0,lfull=False,k=.8)
out+=section(2,2+2*CW,0)
out+=[diamond(MX,64.15,1.0), P(f'M{MX:.3f} 59.6v2.9M{MX:.3f} 65.9v2.4',DIM,.28)]
out+=[P(f'M{MX-MD+2.2:.3f} 57.3h4.6M{MX+MD-2.2:.3f} 57.3h-4.6',GOLD,.3)]
for c in (2,3,4):
    cx=2+CW*(c+.5); slew=c<4
    out+=control(cx,0,right=not slew)+section(2+CW*c,2+CW*(c+1),0)+flank(cx,0,11.0)
for c in range(5):
    cx=2+CW*(c+.5)
    out+=control(cx,1)+section(2+CW*c,2+CW*(c+1),1)+flank(cx,1,11.0)
out.append('</g>')
open(path,'w').write('\n'.join(L[:start]+out+L[end:]))
