"""YI 4K QGrip v6 Screw. Based on the V5.1 Screw sleeve. Units mm. CadQuery 2.7 / Python 3.12.
Viewed from the front, X runs right, Y points to LCD, Z is up.
The flat camera end stop is at x=0. The camera front plane is y=-11.
"""
from pathlib import Path
from math import radians,cos,sin,sqrt
import cadquery as cq
import json
import trimesh as tm

W = 65.0
DEPTH = 22.0
HEIGHT = 42.5
STANDARD = 1.60
THIN = .90                   # sleeve wall, except around lens
GRIP = 1.20                  # hollow grip wall
WEB = 1.00                   # inner bridge between the two cavities
STOP = 1.30                  # camera end stop
THIN_RIM = .82
LED_X, LENS_X, LENS_R = 11.6, 50.25, 12.7
MOUTH = 23.0
# Midpoint between the original case datum and the approximate image measurement.
TRIPOD_X, TRIPOD_Y, TRIPOD_D = 51.10, .25, 7.00
BASE_WALL = 1.60             # full bottom face thickness for screw clamping
BAT_XMIN, BAT_XMAX = -4.70, 44.60
BAT_YMIN, BAT_YMAX = -7.60, 9.60
GRIP_REDUCTION = 8.0         # measured normal to the flat grip face
FOOT = 5.0                   # measured from the screw bearing plane
LATCH_EXTRA = 4.5            # extra clearance above old pocket ceiling
LED_WIDTH, LED_HEIGHT = 6.4, 1.8
LED_Z = -.10                 # keep bottom of old slot at z=-1
USB_END = 64.2               # roll off before the camera corner
ANGLE = 24.0                  # angle to optical axis in plan
REACH = 8.0                  # extension behind the screen surround
TIP = 4.8                     # peak forward of flat sleeve
HEEL = 7.5                    # palm-side convex radius
NOSE = 2.5

THUMB_DEPTH = 1.50

OUT = Path(__file__).resolve().parent

def rounded_box(dx,dy,dz,center,axis,r):
    return (cq.Workplane('XY').box(dx,dy,dz).edges('|'+axis).fillet(r)
            .translate(center))

def edge_op(obj, predicate, amount, op='fillet'):
    es = [e for e in obj.val().Edges() if predicate(e.BoundingBox(),e.Center())]
    if not es: raise ValueError("No edges match")
    return getattr(obj.newObject(es),op)(amount)

# Analytically tangent arcs keep a single flat printing surface along the grip.
s,c=sin(radians(ANGLE)),cos(radians(ANGLE))
XMIN=-29.6+GRIP_REDUCTION/c
THUMB_X = XMIN+9.85
THUMB_RADIUS = 20.
WEB_Y=13.8  # rib line y=WEB_Y + x*tan(ANGLE)
LOW=HEIGHT/2+BASE_WALL
DEEP=LOW+FOOT
BACK=DEPTH/2+STANDARD+REACH
FRONT=-DEPTH/2-STANDARD-TIP
# Follow the profile CCW from the heel toward the camera front.
heel0=(XMIN+HEEL,BACK)
heel1=(XMIN+HEEL*(1-c),BACK-HEEL*(1+s))
nose_y=FRONT+NOSE*(1-s)
nose0=(heel1[0]+(heel1[1]-nose_y)*s/c,nose_y)
nose1=(nose0[0]+NOSE*(c+s),FRONT+NOSE*(1-c))
def shoulder(B):
    rI, rT=6.,3.5
    inner0=(1.4,B)
    inner1=(inner0[0]-rI*c,B+rI*(1-s))
    ty=BACK-rT*(1-s)
    tail0=(inner1[0]-(ty-inner1[1])*s/c,ty)
    tail1=(tail0[0]-rT*c,BACK)
    
    return inner0,inner1,tail0,tail1,rI,rT

def outline(B,z=0):
    rF=6.5
    yf=-B-rF*(1-c)
    fore0=(nose1[0]+(yf-nose1[1])*c/s,yf)
    fore1=(fore0[0]+rF*s,-B)
    
    inner0,inner1,tail0,tail1,rI,rT=shoulder(B)
    p=(cq.Workplane('XY',origin=(0,0,z))
       .moveTo(*heel0).radiusArc(heel1,-HEEL)
       .lineTo(*nose0).radiusArc(nose1,-NOSE)
       .lineTo(*fore0).radiusArc(fore1,rF))
    # Keep the outer lens lip full thickness. Taper from the light front panel.
    p=p.lineTo(31.8,-B).lineTo(35.3,-DEPTH/2-STANDARD)
    return (p.lineTo(W+1,-DEPTH/2-STANDARD).lineTo(W+1,B)
            .lineTo(*inner0).radiusArc(inner1,rI)
            .lineTo(*tail0).radiusArc(tail1,-rT)
            .close())

def blank(B,H):
    # Extrude the grip and shell to the foot, then shape the long S-curve.
    p=outline(B,-DEEP).extrude(H+DEEP)
    tool=(cq.Workplane("XZ",origin=(0,38,0)).moveTo(-5.8,-DEEP)
          .bezier([(-.9,-DEEP),(1.45,-LOW),(6.35,-LOW)],includeCurrent=True)
          .lineTo(74,-LOW).lineTo(74,-DEEP-5).lineTo(-5.8,-DEEP-5)
          .close().extrude(72))
    p=p.cut(tool)
    # Ease the outer edge all around the foot, across the ramp and over the rails.
    p=edge_op(p,lambda b,t:b.zmin>H-.001 or b.zmax<-LOW+.001,THIN_RIM)
    p=p.cut(cq.Workplane('XY').box(8,90,90).translate((USB_END+4,0,0)))
    cavity=cq.Workplane('XY').box(W+2,DEPTH,HEIGHT,centered=(False,True,True))
    return p.cut(cavity)

def hollow(p,B,H):
    # Two open cells. The main web follows the build direction, not a horizontal roof.
    down=DEEP
    cavity=outline(B,-down-2).offset2D(-GRIP,kind="intersection").extrude(H+down+4)
    cavity=cavity.intersect(cq.Workplane("XY").box(80,100,100).translate((-40-STOP,0,0)))
    blade=(cq.Workplane("XY").box(85,WEB,100)
           .rotate((0,0,0),(0,0,1),ANGLE).translate((0.,WEB_Y,0)))
    cavity=cavity.cut(blade)
    # Fillet the intersections of the web and stop to avoid sharp stress risers.
    def pocket_edge(b,ctr):
        return (b.zlen>H+down and b.xlen<.001 and b.ylen<.001 and
                (abs(ctr.x+STOP)<.01 or
                 abs(abs(c*(ctr.y-WEB_Y)-s*ctr.x)-WEB/2)<.01))
    cavity=edge_op(cavity,pocket_edge,1.10)
    if THUMB_DEPTH>0:
        relief=cq.Workplane('XY').sphere(THUMB_RADIUS+GRIP).translate((THUMB_X,BACK+THUMB_RADIUS-THUMB_DEPTH,7.))
        cavity=cavity.cut(relief)
    p=p.cut(cavity)
    # Round the chamber rims around finger contact.
    p=edge_op(p,lambda b,q: b.zmin>H-.001 and b.xmax<=-STOP+.01 and
            b.ymin>FRONT+GRIP-.1 and b.ymax<BACK-GRIP+.1 and
            b.xmin>XMIN+GRIP-.1,.20)
    return p

def grip(p):
    if THUMB_DEPTH>0:
        # A spherical shallow rest is blended across the inner rear shoulder.
        radius=THUMB_RADIUS
        center=(THUMB_X,BACK+radius-THUMB_DEPTH,7.0)
        p=p.cut(cq.Workplane('XY').sphere(radius).translate(center))
        ed=[e for e in p.val().Edges() if
            e.BoundingBox().ymin>BACK-THUMB_DEPTH-.01 and
            e.BoundingBox().zmin>-4 and e.BoundingBox().zmax<18 and
            e.BoundingBox().xmin>XMIN+3 and e.Length()>0.8]
        if ed:p=p.newObject(ed).fillet(.9)
    return p

def openings(p,B,H):
    # LCD access. The two rails continue to the end of the sleeve.
    rear = rounded_box(W+1,6,35.4,(4.0+(W+1)/2,B,-0.25),'Y',2.6)
    p=p.cut(rear)
    # The V5.1 shutter opening is unchanged.
    # Equal 7.95 mm semicircles, nominal x limits 3.45..58.80 mm.
    top=(cq.Workplane("XY",origin=(31.125,.25,H-3))
         .slot2D(55.35,15.90,angle=0).extrude(5))
    p=p.cut(top)
    p=edge_op(p,lambda b,c:b.zmin>H-.001 and b.xmin>3. and b.xmax<60 and abs(c.y)<9,.28,'chamfer')
    # Flat, strengthened bottom face. The full through bore is 7.00 mm;
    # 0.15 mm external edge break is outside the functional bore.
    down=HEIGHT/2+BASE_WALL
    p=p.cut(cq.Workplane('XY',origin=(TRIPOD_X,TRIPOD_Y,-down-1)).circle(TRIPOD_D/2).extrude(5))
    p=edge_op(p,lambda b,c:b.zmax<-down+.001 and b.xmin>46 and b.xmax<56 and abs(c.y)<9,.15,'chamfer')
    # Open the flat part of the base, leaving a collar at the tripod hole.
    # Battery sweep, including the 4 mm slide into the grip and vertical removal.
    lo,hi=-DEEP-2.,-18.70+LATCH_EXTRA
    bottom=rounded_box(BAT_XMAX-BAT_XMIN,BAT_YMAX-BAT_YMIN,hi-lo,
                       ((BAT_XMIN+BAT_XMAX)/2,(BAT_YMIN+BAT_YMAX)/2,(lo+hi)/2),'Z',.35)
    p=p.cut(bottom)
    # Lens relief and rounded entrance for side loading.
    half=MOUTH/2
    x1=W-1.7
    dx=x1-LENS_X
    a=dx*dx+half*half
    xt=LENS_R*(LENS_R*dx-half*sqrt(a-LENS_R**2))/a
    zt=sqrt(LENS_R**2-xt**2)
    lens=(cq.Workplane('XZ',origin=(0,-B+3,0)).moveTo(W+2,half+3.7)
        .lineTo(x1,half).lineTo(LENS_X+xt,zt)
        .threePointArc((LENS_X-LENS_R,0),(LENS_X+xt,-zt))
        .lineTo(x1,-half).lineTo(W+2,-half-3.7).close().extrude(6))
    lens=edge_op(lens,lambda b,c: abs(c.x-x1)<.005 and b.ylen>5.9,1.25)
    p=p.cut(lens)
    # No bevel on the LED: exact visible dimensions on the front surface.
    p=p.cut(cq.Workplane('XZ',origin=(LED_X,0,LED_Z)).slot2D(LED_WIDTH,LED_HEIGHT).extrude(24))
    return p

def round_usb_end(p):
    # Round over the two thin rear rail tips and two lens lips in side elevation.
    p=edge_op(p,lambda b,q:b.xmin>USB_END-.001 and b.ylen>.4 and b.zlen<.001 and q.y>10.99 and abs(q.z)<19.,1.7)
    p=edge_op(p,lambda b,q:b.xmin>USB_END-.001 and b.ylen>.4 and b.zlen<.001 and q.y<-10.99 and abs(q.z)<15.,1.45)
    # Tangent edges propagate the soft roll around the external perimeter.
    p=edge_op(p,lambda b,q:b.xmin>USB_END-.001 and b.ylen>20 and abs(q.z)>22,.68)
    p=edge_op(p,lambda b,q:b.xmin>USB_END-.001 and (b.ylen>20 and abs(abs(q.z)-21.25)<.001 or b.zlen>1.3 and abs(abs(q.y)-11)<.001),.16)
    return p

def soften_underside(p):
    p=edge_op(p,lambda b,q: b.zmax<-DEEP+.001 and b.xlen>9 and b.ymin>5 and b.ymax<12 and b.xmax<-5.7,.18)
    p=edge_op(p,lambda b,q:b.zmax<-LOW+.001 and b.xlen>35 and abs(q.y-1)<8.61,.22)
    p=edge_op(p,lambda b,q:abs(q.z+18.7-LATCH_EXTRA)<.001 and b.ylen>15 and b.xmin>-1.31 and b.xmax<.01,.20)
    return p

def build():
    B,H=DEPTH/2+THIN,HEIGHT/2+THIN
    p=blank(B,H)
    p=grip(p)
    p=hollow(p,B,H)
    p=openings(p,B,H)
    p=round_usb_end(p)
    return soften_underside(p)

def write(obj, name):
    solid=obj.val()
    assert solid.isValid() and len(solid.Solids())==1, name
    print(name,'volume',round(solid.Volume(),3),'mm3',flush=True)
    solid.exportStep(str(OUT/(name+'.step')))
    r=solid.rotate((0,0,0),(0,0,1),-ANGLE).rotate((0,0,0),(0,1,0),-90)
    b=r.BoundingBox()
    delta=(-(b.xmin+b.xmax)/2,-(b.ymin+b.ymax)/2,-b.zmin)
    print('XYZ print sizes:',b.xlen,b.ylen,b.zlen,'translation:',delta,flush=True)
    (OUT/(name+'.json')).write_text(json.dumps({'angle':ANGLE,'print_translation':delta},indent=2))
    r=r.translate(delta)
    # OCC can collapse coincident end vertices at blend tangent points on STL export.
    file=OUT/(name+'.stl')
    r.exportStl(str(file),tolerance=.008,angularTolerance=.075,relative=False)
    mesh=tm.load(file,force='mesh')
    mesh.update_faces(mesh.nondegenerate_faces() & mesh.unique_faces())
    mesh.remove_unreferenced_vertices()
    assert mesh.is_volume and mesh.body_count==1 and mesh.is_watertight
    mesh.export(file)
    sc=tm.Scene()
    sc.add_geometry(mesh,geom_name=name,node_name=name)
    sc.units='mm'
    sc.export(str(OUT/(name+'.3mf')))

if __name__=='__main__':
    write(build(),'Yi4K_QGrip_v6_Screw')
