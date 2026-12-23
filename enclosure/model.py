"""HeHeInfo HH40. FreeCAD 1.0, Maße in mm. Aus dem Modellordner starten."""
import FreeCAD as App, Part, MeshPart
from math import sin,cos,radians
V=App.Vector
W,H,D=136,84,65
angle=20
s,c=sin(radians(angle)),cos(radians(angle))
wall,seam=2.6,16
# Platine M3 × 4 × 5, Rückschale M3 × 8 × 5. Je 1,2 mm Reserve.
insert,mouth,lead=4.65,5.30,.4
board_depth=5.2
# Schraubenlänge ab Kopfunterseite, ohne Scheibe. Achsen normal zur Front.
rear_screw=20
case_depth=8.0+1.2
head_seat=seam+16.0  # Kopfauflagen unverändert wie V4
engagement=rear_screw-(head_seat-seam)
assert 0 < engagement < case_depth < seam-wall and rear_screw > engagement
board_radius=3.65
usb=1       # +1 rechts, -1 links (von vorne)
seat=7.4    # PCB-Vorderseite. Glas bei 3.35
board=[(x,y) for x in (-52.055,52.055) for y in (-26.64,26.64)]
case=[(x,y) for x in (-61.8,61.8) for y in (-28,16.5)]
def box(x,y,z,a,b,d):
    return Part.makeBox(a,b,d,V(x,y,z))
def cyl(x,y,z,r,h):
    return Part.makeCylinder(r,h,V(x,y,z))
def rounded(b,r):
    return b.makeFillet(r,[e for e in b.Edges if e.BoundBox.ZLength>0.1])
def window(w,h,z):
    return [V(x*w/2,y*h/2,z) for x,y in [(-1,-1),(1,-1),(1,1),(-1,1),(-1,-1)]]
def prism(t):
    # Horizontale Ober- und Unterseite, senkrechte Rückwand
    a=box(-W/2+t,-H/2+t,-55,W-2*t,H-2*t,D-H*s/(2*c)-t+55)
    a=rounded(a,5.5-t)
    a.rotate(V(),V(1,0,0),angle)
    return a
def slab(start,end):
    return box(-90,-100,start,180,200,end-start)
outer=prism(0)
inner=prism(wall)
front=outer.common(slab(0,seam)).cut(inner.common(slab(wall,80)))
# Freistellung für den resistiven Touch, umlaufende Fase
cx=-2.675*usb
opening=Part.makeLoft([Part.makePolygon([p+V(cx,0,0) for p in window(w,h,z)])
        for w,h,z in [(90,62,-1),(90,62,0),(86.6,58.6,1.7),(86.6,58.6,4)]],True,True)
front=front.cut(opening)
# DJ28 R6: Fenster 13,8 × 7,3 mm. Beim HH40 liegt die Fuge
# hinter der Öffnung, deshalb auch die beiden hinteren Ecken abrunden.
usb_axis=seat+1.6+1.6  # Platinenstärke und geschätzte Buchsenmitte ab PCB
def usb_profile(width,height,radius):
    tool=box(54 if usb==1 else -74,-width/2,usb_axis-height/2,20,width,height)
    return tool.makeFillet(radius,[e for e in tool.Edges if e.BoundBox.XLength>19])
front=front.cut(usb_profile(13.8,7.3,1.65))
def boss(body,x,y,end,r,depth):
    body=body.fuse(cyl(x,y,2,r,end-2))
    body=body.cut(cyl(x,y,end-depth,insert/2,depth+.2))
    return body.cut(Part.makeCone(insert/2,mouth/2,lead,V(x,y,end-lead)))
for x,y in board:
    front=boss(front,x,y,seat,board_radius,board_depth)
for x,y in case:
    front=boss(front,x,y,seam,4.85,case_depth)
# Umlaufender Falz, auch um die vier Schraubkanäle. Die obere
# Innenkante muss beim axialen Einführen bereits durch die Fuge passen.
lip_height,clearance,lip_width=2.2,.35,1.4
def contour(gap,travel=lip_height):
    boundary=prism(wall+gap)
    entry=boundary.copy()
    entry.translate(V(0,0,travel))
    boundary=boundary.common(entry)
    for x,y in case:
        boundary=boundary.cut(cyl(x,y,10,4.85+gap,15))
    return boundary
limit=contour(clearance)
core=contour(clearance+lip_width)
lip=limit.cut(core).common(slab(seam,seam+lip_height))
assert len(lip.Solids)==1
# Stufenweise nach innen wachsen, damit die Lippe im Druck aufliegt.
for step in range(1,10):
    fraction=step/9
    z=seam-(10-step)*.4
    inset=contour((clearance+lip_width)*fraction,lip_height*fraction)
    base=outer.common(slab(z,z+.4)).cut(inset)
    for x,y in case:
        base=base.cut(cyl(x,y,10,3.8,10))
    front=front.fuse(base)
front=front.fuse(lip).cut(usb_profile(13.8,7.3,1.65))
rear=outer.cut(inner).common(slab(seam,90))
for x,y in case:
    rear=rear.fuse(cyl(x,y,seam,4.85,60).common(outer))
    rear=rear.cut(cyl(x,y,seam-1,1.75,65)).cut(cyl(x,y,head_seat,3.55,60))
# Entlüftung oben und unten an der Rückwand
for i in range(-5,6):
    v=box(i*7-1.6,-53,D-H*s/(2*c)-14.5,3.2,106,9.5)
    v=v.makeFillet(1.5,[e for e in v.Edges if e.BoundBox.YLength>100])
    v.rotate(V(),V(1,0,0),angle)
    rear=rear.cut(v)
front,rear=[a.removeSplitter() for a in (front,rear)]
def world(a):
    b=a.copy()
    b.rotate(V(),V(1,0,0),-angle-90)
    b.translate(V(0,H*s/(2*c),H/2))
    return b
def save(a,name):
    assert a.isValid() and len(a.Solids)==1,(name,len(a.Solids))
    m=MeshPart.meshFromShape(Shape=a,LinearDeflection=.035,AngularDeflection=.14,Relative=False)
    print(name,a.BoundBox,round(a.Volume/1000,1),m.isSolid(),flush=True)
    assert m.isSolid()
    m.write('HH40-'+name+'.stl')
assert front.common(rear).Volume<.001
for travel in (.5,1.1,1.7,2.19):
    shifted=lip.copy()
    shifted.translate(V(0,0,-travel))
    assert shifted.common(rear).Volume<.001
for envelope in [box(-55.555,-30.44,seat+.001,111.11,60.88,1.6),
                 box(-47.285,-30.44,seat-4.05,94.57,60.88,4.05),
                 usb_profile(12,6,1)]:
    for a in [front,rear]:
        overlap=a.common(envelope)
        assert overlap.Volume<.001,overlap.BoundBox
save(front,'Front')
# USB-Seite und kompakter Ausschnitt mit beiden Domhöhen
probe=front.common(box(47 if usb==1 else -68,-33,0,21,66,19))
save(probe,'USB-Probe')
save(probe.common(box(-70,-33,0,140,11,19)), 'Gewindeprobe')
def stylus(shell):
    # DeskJockey R2, X vom rechten Rand, Y von der Rückwand, Z ab Schaftmitte.
    edge=W/2
    axis=31
    def block(x,y,z,l,b,h):
        return box(edge+x,D+y,axis+z,l,b,h)
    def channel(x,length,z0,z1,ch):
        points=[(-7.875+ch,z0),(-2.325-ch,z0),(-2.325,z0+ch),
                (-2.325,z1-ch),(-2.325-ch,z1),(-7.875+ch,z1),
                (-7.875,z1-ch),(-7.875,z0+ch)]
        loop=[V(edge+x,D+y,axis+z) for y,z in points]
        return Part.Face(Part.makePolygon(loop+[loop[0]])).extrude(V(length,0,0))
    rail=block(-93,-9.45,-4.5,93,7.45,9)
    head=block(-16,-9.45,-10,16,7.45,17)
    assert block(-93,-10,-10,90,7,17).common(shell).Volume < .001
    shell=shell.fuse(rail).fuse(head)
    shell=shell.cut(channel(-90.8,92,-2.775,2.775,.78))
    shell=shell.cut(channel(-12.85,14,-5.775,2.775,.4))
    shell=shell.cut(cyl(edge+2,D+2,axis-8.5,9.3,14))
    # U-förmiger Freischnitt mit 0,6 mm Seitenspiel für die 3,1 mm breite Zunge
    shell=shell.cut(block(-37,-10,-2.15,18,3,4.3))
    profile=[(-36.3,-9.45),(-18.8,-9.45),(-18.8,-7.875),
             (-29,-7.875),(-33,-7.025),(-34,-7.025),(-36,-7.875),(-36.3,-7.875)]
    loop=[V(edge+x,D+y,axis-1.55) for x,y in profile]
    tongue=Part.Face(Part.makePolygon(loop+[loop[0]])).extrude(V(0,0,3.1))
    return shell.fuse(tongue).removeSplitter()

assembled=stylus(world(rear))
assert assembled.common(world(front)).Volume<.001
for x,y in case:
    # Durchgang und freier Zugang von hinten, einschließlich Stifthalter.
    assert assembled.common(world(cyl(x,y,head_seat+.01,3.54,60))).Volume<.001
    assert assembled.common(world(cyl(x,y,seam,1.74,head_seat-seam))).Volume<.001
    # Vollständige Kopfauflage und versenkter Zylinderkopf Ø 5,5 × 3.
    support=cyl(x,y,head_seat-.5,2.75,.5).cut(cyl(x,y,head_seat-.5,1.75,.5))
    assert support.cut(rear).Volume<.001
    assert cyl(x,y,head_seat,2.75,3).cut(outer).Volume<.001
back=assembled.copy()
back.rotate(V(),V(1,0,0),-90)
back.translate(V(0,0,D))
save(back,'Rueckschale')
save(back.common(box(W/2-41,20,-1,42,20,11)), 'Stiftprobe')
test=front.common(slab(0,seat)).common(box(-57,-32,0,114,64,9))
save(test,'Passprobe')
Part.makeCompound([world(front),assembled]).exportStep('HH40-Gehaeuse.step')
