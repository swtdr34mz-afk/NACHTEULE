"""The instrument's front (1 unit = 100 panel units; 15 x 9.6): walnut cheeks, the hood's window, the name rail, the control deck.
   python3 front.py OUTDIR PERCENT SAMPLES panel|knob|toggle|look"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; D='/home/claude/art/f/'
s=C.reset(8); W,H=15.0,9.6
U=lambda x,y:(x/100-W/2,H/2-y/100)          # panel units -> scene
walnut=wood('walnut',(.055,.022,.009),(.17,.075,.030),.22,.9,1,.8); lac=mat('lac',(.010,.010,.012),.10,0,.01,3,.04,coat=1)
def brushed(name,col,rough,an=.75,axis='X'):
    m=mat(name,col,rough,1,.05,60,.05,stretch=(1,46,1),aniso=an); nt=m.node_tree; b=nt.nodes['Principled BSDF']; t=nt.nodes.new('ShaderNodeTangent'); t.direction_type='RADIAL'; t.axis='Y' if axis=='X' else 'X'; nt.links.new(t.outputs[0],b.inputs['Tangent']); return m
anod=brushed('anod',(.135,.129,.125),.38,.6); rail=brushed('rail',(.10,.096,.095),.30,.5); alu=brushed('alu',(.62,.62,.64),.26); chrome=mat('chrome',(.86,.85,.84),.15,1,rvar=.02); black=mat('black',(.17,.165,.16),.30,1,rvar=.04); gap=mat('gap',(.002,.002,.003),.8)
silver=mat('silver',(.80,.78,.73),.5,.2,rvar=0,emit=(.80,.77,.70),es=.16); dim=mat('dim',(.42,.41,.39),.5,.5,rvar=0); blk=mat('blk',(.026,.025,.025),.30,0,.05,120,.06,coat=.35)
face=turned('face',(.70,.69,.68),.25); edge=turned('edge',(.86,.86,.87),.06,0); rub=mat('rub',(.010,.010,.011),.55,0,.2,120)
fonts={}
def text(t,x,y,z,size,font,m,al='CENTER',sp=1.0,ext=0,bev=0,shear=0):
    f=fonts.setdefault(font,bpy.data.fonts.load(D+font+'.ttf')); c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=f; c.size=size; c.align_x=al; c.align_y='CENTER'; c.space_character=sp; c.extrude=ext; c.bevel_depth=bev; c.bevel_resolution=4; c.shear=shear
    o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); q=U(x,y); o.location=(*q,z); c.materials.append(m); return o
def rr(x,y,w,h,r,n=10):
    ps=[]
    for cx,cy,a in ((x+w/2-r,y+h/2-r,0),(x-w/2+r,y+h/2-r,90),(x-w/2+r,y-h/2+r,180),(x+w/2-r,y-h/2+r,270)):
        for i in range(n+1): t=math.radians(a+90*i/n); ps.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return ps
def slab(outer,holes,z0,z1,m,r=.03):
    cu=bpy.data.curves.new('s','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'
    for ps in [outer]+holes:
        sp=cu.splines.new('POLY'); sp.points.add(len(ps)-1); sp.use_cyclic_u=True
        for p,q in zip(sp.points,ps): p.co=(q[0],q[1],0,1)
    cu.extrude=(z1-z0)/2-r; cu.bevel_depth=r; cu.bevel_resolution=4; cu.offset=-r
    o=bpy.data.objects.new('slab',cu); C.sc.collection.objects.link(o); o.location.z=(z0+z1)/2; cu.materials.append(m); return o
def prect(x,y,w,h,r): q=U(x+w/2,y+h/2); return rr(*q,w/100,h/100,r)
def screw(x,y,z,m=black):
    q=U(x,y); link(lathe([(.082,0),(.082,.02),(.066,.036)],m,40),'s',None,(*q,z)); 
    a=random.uniform(0,3)
    for k in (0,1): box(q[0],q[1],z+.034,.085,.018,.008,gap,0,(0,0,a+k*math.pi/2))
KN=.345
def knob(x,y,v=0,par=None):
    """black, fluted, with a turned aluminium cap and one white line"""
    q=U(x,y) if par is None else (0,0); e=bpy.data.objects.new('k',None); C.sc.collection.objects.link(e); e.location=(*q,.0)
    fl=lambda t,h:(.016*max(0,math.cos(2*math.pi*t*30))**1.5 if .05<h<.40 else 0)
    link(lathe([(KN*1.10,.012),(KN*1.10,.03),(KN*1.04,.05),(KN*1.02,.06)],blk,96),'b',None,(0,0,0),par=e)
    link(lathe([(KN,.05),(KN,.10),(KN*.965,.36),(KN*.94,.405),(KN*.90,.43),(KN*.80,.435)],blk,360,flute=fl),'b',None,(0,0,0),par=e)
    link(lathe([(KN*.80,.42),(KN*.80,.455),(KN*.77,.475),(KN*.755,.475),(KN*.755,.45)],edge,128),'e',None,(0,0,0),par=e); link(lathe([(KN*.755,.472),(KN*.4,.466),(.004,.462)],face,160),'f',None,(0,0,0),par=e)
    wh=mat('wh',(.90,.88,.82),.5,rvar=0,emit=(.9,.88,.82),es=.12); box(0,KN*.60,.4735,.030,KN*.32,.010,blk,0,par=e); box(0,KN*.885,.437,.032,KN*.16,.010,wh,.002,par=e); box(0,KN*.985,.24,.032,.012,.34,wh,.002,par=e)
    e.rotation_euler[2]=math.radians(135-270*v); return e
# ---- the layout (panel units), shared with the plugin (src/Layout.h)
YA,YB=656,838; PX=1400/14
A=[('VOLUME',0),('VOICING',1),('DISTANCE',2),('HAMMER',3),('BELL',4),('DECAY',5),('NOISE',6),('CLEAR LOW',7),('COMP',8),('DRIVE',9),('LOW',10),('MID',11),('FREQ',12),('HIGH',13)]
AX=lambda i:100+100*i
B=[('RATE','DEPTH','WAVE'),('RATE','DEPTH','MIX'),('RATE','DEPTH','MIX'),('TIME','FEEDBACK','MIX')]; BT=['VIBRATO','CHORUS','PHASER','DELAY']
BX=lambda g,i:round(62+344*(g+.5)+104*(i-1))
WAVE=(BX(0,2),YB); TOG=(AX(7),YA)
def ticks(x,y,n=11,m=silver):
    for k in range(n):
        a=math.radians(225-270*k/(n-1)); q=U(x,y); L=.055 if k in (0,n//2,n-1) else .032; r=KN*1.27+L/2
        box(q[0]+r*math.cos(a),q[1]+r*math.sin(a),.002,L,.012,.004,m,0,(0,0,a))
def panel():
    for sx in (-1,1): o=box(sx*(W/2-.16),0,-.1,.40,H+.2,.72,walnut,.09)
    x0,x1=34,1466
    slab(prect(x0,6,x1-x0,506,.10),[prect(50,44,1400,440,.13)],-.3,.20,lac,.05)                      # the hood with its window
    slab(prect(43,37,1414,454,.19),[prect(51,45,1398,438,.12)],.12,.26,chrome,.03)
    # name rail: ribs, as on the grille of an old amplifier
    slab(prect(x0,508,x1-x0,62,.03),[],-.2,.06,gap,.01)
    for k in range(9): box(0,U(0,512.5+k*6.7)[1],.07,(x1-x0)/100-.04,.042,.10,rail,.014)
    for x in (265,1235):     # the maker's plate and the display
        q=U(x,539); slab(rr(*q,3.70,.50,.09),[rr(*q,3.52,.34,.05)],.05,.19,chrome,.025); box(q[0],q[1],.06,3.56,.38,.05,gap,0)
    t=text('Nachteule',750,540,.17,.66,'Yellowtail',chrome,ext=.022,bev=.012); 
    for x in (578,922):
        p=U(x,539); link(lathe([(.155,0),(.155,.09),(.135,.13),(.112,.13),(.105,.06)],chrome,64),'z',None,(*p,.08)); link(lathe([(.104,.0),(.098,.05),(.06,.085),(.004,.095)],mat('lens',(.10,.035,.006),.08,coat=1),48),'l',None,(*p,.13))
    # the deck
    slab(prect(x0,574,x1-x0,380,.10),[],-.2,.0,anod,.03)
    for x,y in ((48,588),(1452,588),(48,940),(1452,940)): screw(x,y,0)
    def line(xa,xb,y): a=U(xa,y); b=U(xb,y); box((a[0]+b[0])/2,a[1],.002,b[0]-a[0],.012,.004,dim,0)
    def head(tx,xa,xb,y):
        w=len(tx)*5.3+12; m=(xa+xb)/2; text(tx,m,y,.004,.170,'Barlow-SemiBold',silver,sp=1.35); line(xa,m-w-6,y); line(m+w+6,xb,y)
    text('OUT',100,596,.004,.170,'Barlow-SemiBold',silver,sp=1.35); head('TINES',162,838,596); head('PREAMP',862,1038,596); head('EQUALIZER',1062,1438,596)
    for n,i in A:
        if i==13: pass
        if i!=7: ticks(AX(i),YA)
        text(n,AX(i),YA+62,.004,.170,'Barlow-Bold',silver,sp=1.04)
    text('ON',TOG[0]+34,YA-24,.004,.115,'Barlow-SemiBold',silver); text('OFF',TOG[0]+36,YA+24,.004,.115,'Barlow-SemiBold',dim)
    for g in range(4):
        x=BX(g,1); head(BT[g],x-160,x+160,YB-60)
        for i in range(3):
            if (g,i)!=(0,2): ticks(BX(g,i),YB)
            text(B[g][i],BX(g,i),YB+62,.004,.170,'Barlow-Bold',silver,sp=1.04)
    # the four waves round their knob
    x,y=WAVE
    import numpy as np
    for k in range(4):
        a=math.radians(225-90*k); cx,cy=U(x,y); cx+=.545*math.cos(a); cy+=.50*math.sin(a); w=.085; pts={0:[(-1,-.6),(-1,.6),(0,.6),(0,-.6),(1,-.6),(1,.6)],1:[(-1,-.6),(.0,.6),(.0,-.6),(1,.6)],2:[(-1,-.6),(-.33,.6),(.33,-.6),(1,.6)],3:[(-1+t/8,.65*math.sin(math.pi*(t/8))) for t in range(17)]}[k]
        cu=bpy.data.curves.new('w','CURVE'); cu.dimensions='3D'; cu.bevel_depth=.0075; sp=cu.splines.new('POLY'); sp.points.add(len(pts)-1)
        for pt,q in zip(sp.points,pts): pt.co=(cx+q[0]*w,cy+q[1]*w,.004,1)
        cu.materials.append(silver); o=bpy.data.objects.new('w',cu); C.sc.collection.objects.link(o)
def toggle(up):
    x,y=TOG if what!='toggle' else (750,480); q=U(x,y); wash=turned('wash',(.62,.62,.63),.30,.7)
    link(lathe([(.225,0),(.225,.018),(.215,.026),(.09,.026)],wash,96),'w',None,(*q,0)); slab([(q[0]+.185*math.cos(math.pi/3*k+.21),q[1]+.185*math.sin(math.pi/3*k+.21)) for k in range(6)],[],.02,.11,chrome,.018)
    link(lathe([(.125,0),(.125,.09),(.115,.10),(.085,.10),(.07,.05),(.0,.04)],chrome,96),'n',None,(*q,.10))
    link(lathe([(.045,0),(.052,.15),(.066,.40),(.078,.52),(.080,.57),(.070,.615),(.045,.645),(.004,.655)],chrome,64),'l',None,(*q,.14),(math.radians(-27 if up else 27),0,0))
def lights():
    world((.10,.095,.09),.35); room=set(bpy.data.objects)
    area((-7,7,8),(0,0,0),5,2.4,700,(1,.94,.86)); area((8,5,5),(2,-1,0),3,6,40,(1,.92,.84)); area((-13,-3,3),(0,-2,0),3,8,300,(1,.88,.74)); area((0,-13,4),(0,-2,0),14,2,170,(1,.80,.60)); o=area((-3,-1,14),(-1,-1.5,0),10,6,300,(1,.93,.85)); o.visible_glossy=False
    # the turned caps mirror nothing but their own two lamps
    c=bpy.data.collections.new('room')
    for o in C.sc.objects:
        if o.type in('MESH','FONT','CURVE') and not any(m and m.name.split('.')[0]=='face' for m in o.data.materials): c.objects.link(o)
    for o in bpy.data.objects:
        if o.type=='LIGHT' and o not in room: o.light_linking.receiver_collection=c
    def only(names,ls):
        c=bpy.data.collections.new('x')
        for o in C.sc.objects:
            if getattr(o.data,'materials',None) and any(m and m.name.split('.')[0] in names for m in o.data.materials): c.objects.link(o)
        for l in ls:     # an empty collection would mean: everything
            if len(c.objects): l.light_linking.receiver_collection=c
            else: bpy.data.objects.remove(l)
    only(('chrome','wash','edge'),(area((0,0,16),(0,0,0),16,12,85,(1,.95,.90)),area((-5,3,13),(-3,1,0),5,2,170,(1,.95,.88)),area((-6,7,11),(0,0,0),7,3,430,(1,.95,.88)),area((7,-5,10),(0,0,0),4,5,190,(1,.82,.62)),area((1,2,15),(0,0,0),9,5,90,(1,.96,.92)),area((-12,3,2.5),(0,0,0),4,8,600,(1,.93,.84)),area((12,-6,2.5),(0,0,0),4,8,200,(1,.80,.60)),area((0,-12,3),(0,0,0),14,3,170,(1,.90,.80)),area((0,13,4),(0,0,0),14,2,240,(1,.95,.90))))
    g=float(os.environ.get('CAP','1'))
    only(('face',),(area((-4.2,5.6,14),(0,0,0),1.6,1.2,190*g,(1,.95,.88)),area((4.6,-5.2,14),(0,0,0),1.2,1.4,95*g,(1,.84,.66)),area((0,0,16),(0,0,0),12,12,56*g,(1,.96,.92))))
    only(('black',),(area((-3,4,12),(0,0,0),9,5,260,(1,.94,.86)),area((9,-7,7),(4,-2,0),5,5,120,(1,.88,.74))))
    only(('anod',),(area((-6.5,-1.2,13),(-4.2,-2.4,0),5,3.2,62,(1,.93,.84)),area((3,-6,17),(2,-3,0),13,6,26,(1,.90,.80)),area((7.5,-2,13),(6,-3.4,0),3,3,14,(.80,.88,1))))
    only(('rail',),(area((-3,6,11),(-1,-.6,0),12,2.5,200,(1,.94,.86)),))
def camera(x,y,w,h,ppu):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=max(w,h); o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=(x,y,20); r=C.sc.render; r.resolution_x=round(w*ppu); r.resolution_y=round(h*ppu); r.resolution_percentage=pct
C.sc.view_settings.exposure=.35
def catch():
    o=box(0,0,-.05,30,30,.1,anod,0); o.is_shadow_catcher=True; C.sc.render.film_transparent=True; C.sc.render.image_settings.color_mode='RGBA'
if what in('panel','look'):
    panel(); camera(0,0,W,H,200)
    if what=='look':
        random.seed(3)
        for n,i in A:
            if i!=7: knob(AX(i),YA,.5+random.uniform(-.25,.25))
        for g in range(4):
            for i in range(3): knob(BX(g,i),YB,.4+random.uniform(-.3,.3))
        toggle(True)
    box(0,0,-1,40,40,.1,gap,0); lights(); r=C.sc.render
    if len(sys.argv)>5: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960      # one part again
    go(f'{out}/{sys.argv[9] if len(sys.argv)>9 else what}.png',spp)
elif what=='knob':
    catch(); e=knob(750,480); lights(); camera(.06,-.06,1.12,1.12,200); n=96
    for k in (range(n) if len(sys.argv)<6 else map(int,sys.argv[5:])): e.rotation_euler[2]=math.radians(135-270*k/(n-1)); go(f'{out}/knob{k:02d}.png',spp)
elif what=='toggle':
    catch(); toggle(int(sys.argv[5])); lights(); camera(.04,-.04,1.0,1.0,200); go(f'{out}/toggle{sys.argv[5]}.png',spp)
