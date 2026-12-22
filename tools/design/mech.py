"""The action under the hood: 73 hammers, tines, tone bars, dampers and pickups, to scale (1 unit = 71 mm), seen from the player's side.
   python3 mech.py OUTDIR PERCENT SAMPLES [frame ...]      10 frames: rest, the hammer's way up, the swinging tine, the damper's return"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); which=[int(a) for a in sys.argv[4:]] or list(range(10))
s=C.reset(); N=73; W,H=14.0,4.5; P=13.72/N; MM=.0188
steel=mat('steel',(.92,.93,.96),.27,1,rvar=.05); dull=mat('dull',(.42,.42,.44),.34,1,.1,50); gold=mat('gold',(.80,.60,.30),.27,1,.05,30,rvar=.10,cvar=.10); copper=mat('copper',(.95,.36,.13),.34,1,rvar=.06,cvar=.08); blk=mat('blk',(.012,.012,.014),.32,coat=.3); chrome=mat('chrome',(.86,.87,.89),.07,1,rvar=.02)
maple=wood('maple',(.25,.130,.058),(.40,.235,.115),.42,.25,2,1.4,cvar=1); birch=wood('birch',(.12,.055,.022),(.22,.11,.048),.45,.3,0,.7); felt=mat('felt',(.11,.003,.005),.95,0,.8,160,sheen=.15); bfelt=mat('bfelt',(.02,.02,.022),.95,0,.8,160,sheen=.6)
tips=[mat('t%d'%i,c,.62,0,.15,90,coat=.05,cvar=.05) for i,c in enumerate(((.70,.64,.52),(.62,.36,.10),(.48,.035,.025),(.05,.05,.055)))]
ghost=mat('ghost',(1,.93,.82),.30,1,rvar=0,alpha=.40); ghost2=mat('ghost2',(1,.95,.86),.30,1,rvar=0,alpha=.85)
def X(i): return -13.72/2+P*(i+.5)
def key(i):
    f=440*2**((i+28-69)/12); L=max(.42,145.6*(43.65/f)**.5*MM); xs=.44-.12*i/(N-1); return f,L,L*(1-xs),L*xs        # to the pickup, to the block
hammers=[];dampers=[];tines=[];springs=[]
rod=lambda L,r,m:lathe([(r*1.6,0),(r*1.5,L*.05),(r,L*.12),(r,L-.004),(r*.6,L)],m,14)
hh=lathe([(.045,0),(.045,.06),(.04,.075),(.0,.08)],dull,18)
for i in range(N):
    f,L,a,b=key(i); x=X(i); j=lambda k:random.uniform(-k,k)
    t=link(rod(L,.0165,steel),'tine',None,(x,b,0),(math.radians(90),0,0)); tines.append(t)
    sp=link(lathe([(.012,0)]+[(.024+.007*(k%2),.004+k*.0075) for k in range(12)]+[(.012,.1)],chrome,16),'spring',None,(x,-a+.10+.10*L+j(.02),0),(math.radians(90),0,0)); springs.append(sp)
    box(x,b+.045,.02,.085,.15,.12,dull,.012)                                             # the block the tine is pressed into
    TL=max(1.15,L*.92+.25); zb=.98; y0=b+.16; bar=box(x+j(.004),y0-TL/2+.05,zb+j(.008),.112,TL,.05,gold,.014,(0,0,j(.006)))
    box(x,b+.07,.52,.05,.06,.90,dull,.012)                                               # block to tone bar
    for q in (y0-.12,y0-.50): link(lathe([(.034,0),(.034,.035),(.028,.045),(.012,.045)],chrome,6 if q>y0-.2 else 20),'nut',None,(x+j(.004),q,zb+.025),(0,0,j(1)))
    # pickup: magnet with a wedge, black bobbin, copper winding
    py=-a-.05; pz=-.012; bo=lathe([(.026,-.055,3),(.030,.0,3),(.066,.0,1),(.066,.022,1),(.052,.024,2),(.056,.05,2),(.057,.11,2),(.052,.155,2),(.066,.157,1),(.066,.18,1),(.03,.18,3),(.03,.25,3)],None,30,[blk,blk,copper,dull]); link(bo,'coil',None,(x,py,pz),(math.radians(90),0,0))
    box(x,py-.12,pz-.09,.05,.10,.10,dull,.008)
    # hammer: maple shank, a coloured tip for its zone; and the damper
    z=0 if i<16 else 1 if i<34 else 2 if i<54 else 3; e=bpy.data.objects.new('h',None); C.sc.collection.objects.link(e); e.location=(x,0,0); hammers.append(e)
    box(0,0,-1.55,.098,.17,2.70,maple,.018,par=e); box(0,0,-.135,.10,.19,.14,maple,.02,par=e); box(0,0,-.035,.082,.13,.07,tips[z],.018,par=e)
    d=bpy.data.objects.new('d',None); C.sc.collection.objects.link(d); d.location=(x,b*.55+.04,0); dampers.append(d); box(0,0,-.055,.10,.12,.075,bfelt,.015,par=d); box(0,.02,-.11,.07,.09,.03,dull,.005,par=d); box(0,.25,-.13,.045,.5,.016,dull,.004,(math.radians(-6),0,0),par=d)
# rails that follow the harp's curve
def rail(fn,z,w,h,m):
    bm=bmesh.new(); R=[]
    for k in range(75):
        i=k-1; y=fn(min(max(i,0),N-1)); x=X(i); R.append([bm.verts.new((x,y+q[0]*w/2,z+q[1]*h/2)) for q in ((-1,-1),(-1,1),(1,1),(1,-1))])
    for p,q in zip(R,R[1:]):
        for c in range(4): bm.faces.new((p[c],p[(c+1)%4],q[(c+1)%4],q[c]))
    me=bpy.data.meshes.new('r'); bm.to_mesh(me); bm.free(); o=link(me,'rail',m); b=o.modifiers.new('b','BEVEL'); b.width=.015; b.segments=3; return o
rail(lambda i:-key(i)[2]-.18,-.150,.14,.035,dull)
rail(lambda i:key(i)[3]+.36,.84,.62,.16,birch); rail(lambda i:key(i)[3]+.35,.935,.40,.025,felt)
box(0,-.30,-2.85,14.4,.10,1.30,birch,.03); box(0,-.36,-2.20,14.4,.05,.07,felt,.01)
bg=mat('bg',(.010,.009,.011),.7); box(0,3.0,0,16,.05,8,bg,0); box(0,0,-3.9,16,8,.05,bg,0)
EL=math.radians(36); cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=W; co=bpy.data.objects.new('c',cam); C.sc.collection.objects.link(co); C.sc.camera=co
mid=Vector((0,0,-.10)); co.location=mid+Vector((0,-math.cos(EL),math.sin(EL)))*20; co.rotation_euler=(math.radians(90)-EL,0,0)
world((.25,.32,.45),.10)
area((-6,-5,6),(-1,0,0),4,1.6,480,(1,.86,.68)); area((5,-7,3),(2,0,-.5),7,.7,170,(.72,.84,1)); area((0,4,5),(0,0,.6),14,.6,300,(1,.66,.34)); area((0,-6,3.2),(0,0,0),15,.7,130,(1,.86,.72)); area((-9,-1,2.2),(0,0,0),3,1.5,420,(1,.88,.72)); area((9,-1,2.2),(0,0,0),3,1.5,260,(.75,.86,1)); area((0,-2.5,-1.6),(0,.2,-.6),14,.4,150,(1,.55,.22),False)
r=C.sc.render; r.resolution_x=2800; r.resolution_y=900; r.resolution_percentage=pct; C.sc.view_settings.exposure=.30
#        hammer, damper, swing
F=[(0,0,0),(.28,.5,0),(.58,1,0),(.85,1,0),(1,1,0),(.42,1,1),(.40,1,.55),(.40,1,.25),(.40,1,0),(.18,.45,0)]
gs=[]
for n in which:
    h,d,a=F[n]
    for i in range(N):
        f,L,p,q=key(i); hammers[i].location.z=-1.02*(1-h)-.016; dampers[i].location.z=-.11*d
    for g in gs: bpy.data.objects.remove(g)
    gs.clear()
    for i in range(N):
        tines[i].hide_render=a>0; f,L,p,q=key(i); am=a*max(.07,min(.42,.46*(43.65/f)**.60))
        springs[i].hide_render=a>.3
        if a>0:
            for k in range(-4,5):
                u=math.sin(k/4*math.pi/2)*am; cu=bpy.data.curves.new('g','CURVE'); cu.dimensions='3D'; cu.bevel_depth=.0165; cu.bevel_resolution=2; sp=cu.splines.new('POLY'); sp.points.add(9)
                for c,pt in enumerate(sp.points): t=c/9; b=t*t*(1.5-.5*t); pt.co=(X(i)+math.sin(k/4*math.pi/2)*a*(.070-.028*i/72)*b,q-L*t,u*b,1)
                cu.materials.append(ghost2 if abs(k)==4 else ghost); o=bpy.data.objects.new('g',cu); C.sc.collection.objects.link(o); gs.append(o)
    if n:        # only what moves; the rest comes from picture 0 (assets.py)
        r=C.sc.render; r.use_border=True; r.border_min_x=0; r.border_max_x=1; r.border_min_y=1-830/900; r.border_max_y=1-160/900
    go(f'{out}/mech{n}.png',spp)
