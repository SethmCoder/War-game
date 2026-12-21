"""Original expedition prop masters. Run with --write to bake OBJ and runtime data."""
from math import sin, cos, pi, hypot
from pathlib import Path
from hashlib import sha256
import sys

ROOT = Path(__file__).resolve().parent
COLORS = dict(graphite='202a30', steel='74848a', olive='636846', paint='344c55',
              paper='e0d7ae', amber='e88e28', red='ae392c', glass='57bcae', brass='b19254')
D,S,G,B,P,A,R,L,H = COLORS
models = {}
parts = []


def finish(name):
    models[name] = parts.copy()
    parts.clear()


def loft(color, rings):
    n = len(rings[0])
    vertices = [p for ring in rings for p in ring]
    top = len(vertices)-n
    faces = [tuple(reversed(range(n))),tuple(range(top,top+n))]
    for j in range(0,top,n):
        for i in range(n):
            a,b=j+i,j+(i+1)%n
            faces.append((a,b,b+n,a+n))
    parts.append((color,vertices,faces))


def slab(c,x,y,z,w,d,h,r=0):
    a,b=w/2,d/2
    assert 0<=r<min(a,b) and h>0
    outline = [(-a,-b),(a,-b),(a,b),(-a,b)] if not r else [
        (-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]
    loft(c,[[(x+i,y+j,z+k) for i,j in outline] for k in (-h/2,h/2)])


def rod(c,start,end,r,n=12):
    axis = [b-a for a,b in zip(start,end)]
    def unit(v):
        return [i/hypot(*v) for i in v]
    def cross(a,b):
        return [a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3)]
    w=unit(axis)
    u=unit(cross(w,[0,0,1] if abs(w[2])<.9 else [1,0,0]))
    v=cross(w,u)
    def ring(p):
        return [tuple(a+r*(b*cos(t)+d*sin(t)) for a,b,d in zip(p,u,v))
                for t in [2*pi*i/n for i in range(n)]]
    loft(c,[ring(start),ring(end)])


def case(body,width,depth,height):
    slab(body,0,0,height*.44,width,depth,height*.88,2)
    slab(D,0,0,height*.81,width+.6,depth+.6,1.1,2)
    slab(body,0,0,height*.93,width+.4,depth+.4,height*.14,2)
    for x in (-width*.32,width*.32):
        slab(S,x,-depth/2,height*.78,4,1.6,5,.4)
        slab(D,x,0,height,3,depth-2,.6)
    rod(D,(-6,-depth/2-2,height*.52),(6,-depth/2-2,height*.52),.8)
    for x in (-6,6):
        rod(S,(x,-depth/2-2,height*.52),(x,-depth/2+1,height*.52),1)


def cross_mark(z):
    slab(R,0,0,z,13,4,.4)
    slab(R,0,0,z,4,13,.45)


def paper(x,y,z,w,d,ink):
    slab(P,x,y,z+.34,w,d,.68,.25)
    slab(ink,x-w*.24,y+d*.32,z+.7,w*.38,d*.09,.08)
    for i in range(6):
        slab(ink,x,y+d*(.13-i*.085),z+.7,w*(.72 if i%3 else .54),.36,.08)


def radio(z):
    slab(G,0,0,z+10,39,24,20,2)
    slab(D,0,-12,z+10,36,1,17)
    slab(L,6,-12.6,z+14,18,.4,5)
    for x in (-14,-12,-10,-8,-6):
        slab(S,x,-12.7,z+11,1,.5,11)
    for x in (1,8,15):
        rod(S,(x,-12,z+6),(x,-15,z+6),2.2)
        slab(D,x,-15,z+7,.45,.3,1.6)
    rod(D,(16,8,z+19),(16,8,z+38),.6)
    rod(S,(16,8,z+37),(16,8,z+48),.28)


def pickups():
    case(P,32,23,15)
    cross_mark(15.4)
    finish('TraumaCase')
    case(G,40,31,21)
    slab(A,0,0,21.4,14,8,.4)
    finish('ProvisionCase')
    case(B,50,43,31)
    cross_mark(31.4)
    finish('ColdChain')
    slab(G,0,0,1,33,25,2,1)
    paper(1,0,2,29,22,D)
    slab(R,11,7,2.8,5,3,.15)
    finish('Dossier')
    slab(G,0,0,3,28,36,6,1)
    slab(D,-12,0,3.3,3,36.2,6.4)
    slab(H,2,2,6.2,14,7,.4)
    for y in (-12,12):
        slab(H,-12,y,3.4,3.4,2,6.6)
    finish('Ledger')
    paper(0,0,0,22,18,B)
    finish('Note')
    slab(D,0,0,1,19,12,2,1)
    slab(P,0,0,2,18,11,.2)
    slab(B,-5,0,2.15,5,8,.2)
    for y in (-2,0,2):
        slab(D,3,y,2.15,8,.55,.2)
    rod(S,(7,4,2),(7,4,3),1)
    finish('Pass')
    slab(P,0,0,.4,47,50,.8)
    for i in range(-4,5):
        slab(B,5*i,0,.84,.1,48,.1)
        slab(B,0,5*i,.84,45,.1,.1)
    for i in range(7):
        rod(R,(-18+5*i,9*sin(i),1),(-13+5*i,9*sin(i+1),1),.38,6)
    for x in (-22,22):
        rod(H,(x,-25,1),(x,25,1),1)
    finish('Chart')
    radio(0)
    finish('Receiver')
    slab(G,0,0,1,20,14,2,1)
    rod(P,(-7,0,4),(7,0,4),2)
    for x in (-7,5):
        rod(H,(x,0,4),(x+2,0,4),2.3)
    finish('FuseTray')
    for i in range(22):
        a=2*pi*i/22
        rod(S,(7*cos(a),10*sin(a),.36),(7*cos(a+.29),10*sin(a+.29),.36),.34,6)
    slab(S,0,-9,1,5,9,.58,1.2)
    for y in (-8,-10,-12):
        slab(D,0,y,1.31,3,.34,.1)
    finish('IdentityTag')
    blade=[(-2,-14),(2,-14),(3,16),(2,21),(-3,25)]
    loft(S,[[(x,y,z) for x,y in blade] for z in (1.7,2.3)])
    slab(D,0,-20,2,4.8,14,4,1)
    slab(H,0,-13.4,2,7,1.2,4.2)
    for y in (-24,-17):
        rod(S,(0,y,0),(0,y,4.2),.52)
    finish('Machete')
    slab(G,0,1,3,16,8,6,1)
    rod(D,(0,0,3),(0,-6,3),3)
    rod(L,(0,-6,3),(0,-6.4,3),2.45)
    slab(A,0,1,6.2,4,3,.4)
    finish('Headlamp')
    slab(A,0,0,2,30,30,4,2)
    rod(S,(0,0,4),(0,0,44),2)
    for z in (12,24,36):
        rod(A,(0,0,z),(0,0,z+6),2.2)
    rod(R,(0,0,44),(0,0,51),4)
    finish('SurveyBeacon')
    slab(B,0,0,12,33,24,24,2)
    for x in (-10,10):
        rod(S,(x,0,23),(x,0,49),1)
    for z in (29,35,41,47):
        rod(D,(-14,0,z),(14,0,z),1)
    slab(A,0,-12,13,19,1,9)
    finish('Relay')


def fort():
    slab(G,0,0,96,128,70,192,3)
    for x in (-32,32):
        slab(B,x,-35,96,61,2,185)
        for z in (32,154):
            for i in range(5):
                slab(D,x,-36,z+i*4,38,2,2)
        slab(S,x,-36,133,18,2,8)
        rod(D,(x+19,-38,87),(x+19,-38,108),2)
        for z in (87,108):
            rod(S,(x+19,-38,z),(x+19,-35,z),2.5)
    finish('Locker')
    slab(B,0,0,34,46,20,68,2)
    slab(D,0,-10,34,38,2,55)
    for x in (-11,0,11):
        rod(S,(x,-11,28),(x,-16,44),1.6)
        rod(A,(x-4,-16,44),(x+4,-16,44),2)
        rod(R,(x,-10,52),(x,-12,52),2)
    finish('Breaker')
    slab(G,0,0,78,154,76,6,2)
    for x in (-56,56):
        slab(B,x,0,38,38,68,76,2)
        for z in (17,40,63):
            slab(G,x,-34,z,34,2,21)
            slab(D,x,-36,z+4,20,3,3)
    paper(-36,0,81,43,30,D)
    radio(81)
    finish('FieldDesk')


def stand(h,c=B):
    slab(D,0,0,5,72,82,10,5)
    slab(c,0,0,h/2,62,74,h,4)
    slab(S,0,0,h-3,72,82,6,3)
    for side in (-1,1):
        slab(D,31*side,0,42,2,55,56)
        for i in range(6):
            slab(S,32*side,0,23+5*i,2,43,2)
        slab(A,32*side,0,63,2,18,4)


def terminal(c,mode):
    stand(93,c)
    slab(D,0,0,114,37,70,42,4)
    for sign in (-1,1):
        slab(L,sign*19,0,115,1,58,29)
        for i in range(4):
            slab(D,sign*20,0,106+i*5,1,28+i*4,2)
        for i in range(5):
            slab(A if i==0 else S,sign*27,i*10-20,94,6,7,2)
    if mode=='Security':
        rod(R,(0,0,135),(0,0,145),6)
    elif mode=='Dispatch':
        for y in (-25,25):
            rod(S,(0,y,135),(0,y,165),1)
    elif mode=='Freight':
        for y in (-29,29):
            rod(A,(-29,y,98),(29,y,98),1.6)
    finish(mode)


def stations():
    for c,name in [(G,'Security'),(B,'Dispatch'),(S,'Freight'),(B,'Terminal')]:
        terminal(c,name)
    stand(99)
    paper(0,0,99,44,52,D)
    slab(H,0,21,101,24,5,2)
    finish('Register')
    stand(93,G)
    radio(93)
    finish('SignalDesk')
    stand(89)
    slab(D,0,0,91,38,44,4,3)
    rod(S,(0,14,92),(0,14,131),4)
    rod(S,(0,14,129),(0,-5,129),4)
    rod(D,(0,-5,116),(0,-5,142),5)
    rod(S,(0,-5,137),(0,-16,147),3)
    slab(S,0,-3,109,26,25,3)
    slab(L,0,-4,111,15,6,1)
    finish('Microscope')
    for helm in (True,False):
        stand(92)
        slab(B,0,0,112,30,66,40,3)
        for sign in (-1,1):
            rod(S,(sign*14,0,113),(sign*22,0,113),6)
            for i in range(24):
                def point(j):
                    return (sign*23,26*cos(pi*j/12),113+26*sin(pi*j/12))
                rod(D if helm else R,point(i),point(i+1),2.4,8)
                if i%4==0:
                    rod(S,(sign*21,0,113),point(i),1.45,8)
        if helm:
            for y in (-25,25):
                rod(S,(0,y,131),(0,y,146),1.5)
                rod(A,(0,y,145),(0,y,150),3)
        finish('Helm' if helm else 'IsolationValve')
    stand(100,G)
    slab(B,0,0,133,14,78,66,2)
    for s in (-1,1):
        slab(P,7*s,0,133,1,62,48)
        for i in range(6):
            slab(D,8*s,0,117+6*i,1,47-i,1.4)
    finish('BriefingBoard')
    slab(D,0,0,5,22,124,10,2)
    for y in (-48,48):
        rod(S,(0,y,8),(0,y,170),4)
    slab(B,0,0,110,9,112,117)
    for i,c in enumerate((P,D,P,R)):
        rod(c,(-5-i,0,113),(5+i,0,113),48-i*12,32)
    finish('RangePlate')


def equipment():
    # Saltwater motor pool, unoccupied logistics truck. Static cover only.
    slab(D,0,0,79,482,184,37,6)
    for x in (-166,164):
        rod(D,(x,-104,49),(x,104,49),13)
        for s in (-1,1):
            rod(D,(x,s*78,49),(x,s*110,49),49,24)
            rod(S,(x,s*110,49),(x,s*111,49),25)
            rod(G,(x,s*111,49),(x,s*113,49),14)
    slab(G,92,0,139,134,191,84,6)
    slab(B,92,0,208,128,184,63,6)
    slab(G,92,0,244,142,198,12,4)
    slab(G,197,0,129,91,185,62,5)
    for x in (34,149):
        for y in (-89,89):
            slab(G,x,y,205,9,9,68)
    for y in (-71,71):
        rod(P,(241,y,129),(246,y,129),13)
        slab(R,-242,y,96,5,24,12)
    for y in range(-45,46,10):
        slab(D,243,y,126,4,6,38)
    slab(S,243,0,83,12,213,16)
    slab(G,-109,0,110,260,204,21)
    for y in (-95,95):
        for z in (133,155,177):
            slab(G,-109,y,z,258,10,19)
        for x in (-231,-110,12):
            slab(S,x,y,151,7,14,90)
    slab(G,-232,0,143,12,189,68)
    finish('SaltwaterTruck')

    slab(D,-30,0,0,24,6,7,1)
    slab(G,-40,0,-3,6,7,15,1)
    slab(D,-43,0,-3,2,7,15)
    slab(B,-7,0,0,27,7,10,1)
    slab(D,-13,0,-10,5,4,12,.8)
    slab(G,1,0,-11,8,5,16,.6)
    slab(D,1,0,-19,9,5.5,2)
    rod(D,(5,0,1),(43,0,1),1.35)
    rod(D,(39,0,1),(44,0,1),2)
    slab(G,16,0,1,22,6,7,1)
    for x in range(7,27,3):
        slab(D,x,0,1,1,6.3,7.4)
    slab(D,-5,0,6,18,4,2)
    rod(D,(-12,0,9),(1,0,9),3)
    rod(L,(1,0,9),(1.3,0,9),2.3)
    finish('Carbine')
    slab(G,0,0,5,220,132,10,4)
    slab(B,0,0,53,214,126,91,3)
    for x in range(-90,100,36):
        slab(S,x,0,53,6,130,94)
        for z in (18,86):
            rod(D,(x,-65,z),(x,-67,z),1.6,8)
    slab(G,0,0,102,220,132,12,4)
    for x in (-84,84):
        slab(D,x,0,103,11,134,12)
        slab(H,x,-66,94,14,3,14)
    finish('StoresChest')
    slab(B,0,0,115,194,76,230,3)
    for x in (-63,0,63):
        slab(D,x,0,113,57,79,209)
        for z in range(24,220,24):
            slab(S,x,0,z,52,81,20)
            for dx in (-19,-13,-7,-1):
                slab(D,x+dx,0,z,3,82,13)
            rod(L,(x+14,39,z),(x+14,42,z),3,8)
    for i in range(9):
        slab(B if i%2 else D,0,0,234+11*i,193,78,11)
    finish('SwitchRack')
    for z in (5,830):
        slab(S,0,0,z,44,44,10,4)
    for x in (-17,17):
        for y in (-17,17):
            rod(S,(x,y,0),(x,y,840),4,8)
    for i in range(12):
        for sign in (1,-1):
            rod(B,(17*sign,-17,70*i),(17*sign,17,70*i+70),2,6)
            rod(B,(-17,17*sign,70*i),(17,17*sign,70*i+70),2,6)
    finish('LatticeMast')
    rod(D,(0,-230,82),(0,230,82),10)
    for y in range(-210,220,35):
        rod(A,(0,y,10),(0,y,155),5,8)
    finish('RelayArray')
    rod(S,(0,0,0),(0,0,106),16)
    rod(D,(0,0,91),(0,0,107),18)
    for z in (44,62):
        rod(A,(0,0,z),(0,0,z+9),16.5)
    finish('PierBollard')
    for i in range(11):
        slab(G,0,-70+i*14,100,400,13.6,12)
    for x in (-174,174):
        for y in (-60,60):
            slab(B,x,y,47,14,14,94)
    for i in range(16):
        slab(G if i%2 else H,-187+i*25,0,47,24,142,78)
    finish('MarketCounter')
    for i in range(11):
        slab(P if i%2 else R,-200+i*40,0,14,40,310,8)
        for y in (-152,152):
            slab(P if i%2 else R,-200+i*40,y,0,40,6,22)
    finish('CanvasAwning')
    for color,name in [(B,'SteelFreight'),(G,'BondedFreight')]:
        slab(color,0,0,110,295,350,216)
        for x in range(-140,150,20):
            slab(color,x,0,110,9,359,202)
        for z in (6,214):
            slab(S,0,0,z,307,362,12)
        for x in (-150,150):
            for y in (-85,85):
                slab(D,x,y,110,4,167,194)
                slab(color,x,y,110,6,158,187)
                for offset in (-53,53):
                    rod(S,(x*1.025,y+offset,14),(x*1.025,y+offset,206),3,8)
            slab(A,x,0,149,8,51,30)
        finish(name)
    slab(B,0,0,10,262,240,20,10)
    for x in (-85,0,85):
        rod(D,(x,0,14),(x,0,30),37,16)
        rod(L,(x,0,30),(x,0,49),34,16)
        rod(S,(x,0,49),(x,0,52),35,16)
    finish('DistrictBeacon')
    slab(D,0,0,60,80,230,120,4)
    for y in (-90,-45,0,45,90):
        slab(G,0,y,61,84,41,118,3)
        rod(S,(0,y,120),(0,y,134),13)
        rod(H,(0,y,132),(0,y,136),11)
    finish('FuelBank')
    slab(B,0,0,82,374,414,164,5)
    for z in (9,158):
        slab(D,0,0,z,380,420,14,4)
    for x in range(-165,166,30):
        slab(S,x,0,84,9,419,134)
    for y in (-180,-90,0,90,180):
        slab(B,0,y,167,374,7,6)
    for x in (-187,187):
        slab(A,x,0,96,5,67,46)
    finish('ArchiveFreight')

def scenery():
    for x in (-109,109):
        for y in (-48,48):
            rod(S,(x,y,0),(x,y,65),2)
        rod(S,(x,-48,64),(x,48,64),2)
    for y in (-49,49):
        rod(S,(-110,y,36),(110,y,36),3)
    slab(D,0,0,36,216,96,4)
    slab(G,0,0,45,213,95,15,7)
    slab(P,-79,0,57,48,74,10,9)
    slab(B,53,0,55,94,97,7,3)
    for x in (17,23,32):
        slab(P,x,0,58.6,3,94,.4)
    finish('BarracksCot')
    for x in (-105,105):
        for y in (-85,85):
            slab(S,x,y,88,9,9,176)
    for z in (6,61,116,171):
        slab(B,0,0,z,225,185,8)
        if z==171:
            break
        for x in (-52,52):
            for y in (-39,39):
                slab(G,x,y,z+24,95,73,40,3)
                slab(H,x,y,z+38,96,74,5,3)
                slab(P,x,y,z+24,97,24,13)
    finish('StoresRack')
    for name,color in [('SafehouseDoor',G),('DetentionDoor',B),('ArchiveGate',S)]:
        archive=name=='ArchiveGate'
        h=440 if archive else 346
        for side in (-1,1):
            slab(color,side*75,0,h/2,149,27,h)
            for i in range(6):
                slab(D,side*75,0,30+i*(h-60)/5,131,30,8)
            for x in (10,139):
                slab(S,side*x,0,h/2,11,33,h)
            slab(D,side*25,0,129,12,36,56)
            slab(A,side*25,0,130,4,38,42)
            slab(H,side*75,0,210,68,32,20)
        finish(name)
    for name,seed in [('Basalt',1),('Tuff',4),('LavaShelf',6)]:
        rings=[]
        for level,(scale,z) in enumerate(((.91,0),(1,60),(.85,143),(.53,191))):
            ring=[]
            for i in range(11):
                t=2*pi*i/11
                a=scale*(.91+.09*sin(3*t+seed))
                ring.append((a*cos(t)*135+level*3*sin(seed),a*sin(t)*215,
                             z+(0 if not level else 9*sin(t*3+seed+level))))
            rings.append(ring)
        loft(D if seed!=4 else S,rings)
        for i in range(10):
            t=2*pi*i/10
            x,y=118*cos(t),193*sin(t)
            r=16+10*sin(i+seed)
            rod(B,(x,y,0),(x,y,r),r,7)
        finish(name)
    for count,name in [(9,'BirdsNest'),(14,'GroundPalm'),(6,'Broadleaf')]:
        for i in range(count):
            t=2.4*i
            length=47+20*sin(i*2)+count
            width=5 if count==14 else 10
            sections=[]
            for step in range(6):
                f=step/5
                r=length*f
                height=(47+23*cos(i))*sin(f*1.9)+f*(count-9)*3
                w=width*(.07+sin(f*pi))
                sections.append([(r*cos(t)-u*sin(t),r*sin(t)+u*cos(t),height+dz)
                    for u,dz in ((-w,0),(0,-1.2),(w,0),(0,1.2))])
            loft('frond' if i%3 else 'moss',sections)
        finish(name)

COLORS.update(frond="315327",moss="647634")
scenery()
equipment()
pickups()
fort()
stations()


def bake():
    files = {}
    lines = ['// Generated by Art/field_kit.py. Units: 0.01 cm.',
             'static const uint32 Palette[]={'+','.join('0x'+c for c in COLORS.values())+'};']
    files['Field.mtl']=''.join('newmtl '+k+'\nKd '+' '.join(f'{(int(v[i:i+2],16)/255)**2.2:.6f}' for i in (0,2,4))+'\n' for k,v in COLORS.items())
    catalog=['model,vertices,triangles,sha256']
    for name,model in models.items():
        obj=['# Original temporary prop, centimeters, Z up','mtllib Field.mtl','o '+name]
        points=[]
        tris=[]
        for color,vertices,faces in model:
            start=len(points)
            obj.append('usemtl '+color)
            for p in vertices:
                q=tuple(round(v*100) for v in p)
                assert max(map(abs,q))<2147483648
                points.append(q)
                obj.append('v '+' '.join(str(v/100) for v in q))
            for face in faces:
                for j in range(1,len(face)-1):
                    tri=[start+i for i in (face[0],face[j],face[j+1])]
                    tris.append((*tri,list(COLORS).index(color)))
                    obj.append('f '+' '.join(str(i+1) for i in tri))
        data='\n'.join(obj)+'\n'
        files[name+'.obj']=data
        catalog.append(f'{name},{len(points)},{len(tris)},'+sha256(data.encode()).hexdigest())
        for kind,suffix,items in [('KitPoint','V',points),('KitFace','F',tris)]:
            lines.append('static const '+kind+' '+name+suffix+'[]={')
            for i in range(0,len(items),8):
                lines.append(''.join('{'+','.join(map(str,row))+'},' for row in items[i:i+8]))
            lines.append('};')
    lines.append('static const KitMesh Library[]={')
    for name in models:
        lines.append('    {TEXT("'+name+'"),'+name+'V,'+name+'F,UE_ARRAY_COUNT('+name+'F),UE_ARRAY_COUNT('+name+'V)},')
    lines.append('};')
    files['Models.csv']='\n'.join(catalog)+'\n'
    return files,'\n'.join(lines)+'\n'


def verify(root,write=False):
    files,code=bake()
    folder=root/'Props'
    compiled=root.parent/'Source/LostExpedition/FieldKitData.inl'
    paths={folder/k:v for k,v in files.items()}
    if write or root==ROOT:
        paths[compiled]=code
    if write:
        folder.mkdir(exist_ok=True)
    for path,data in paths.items():
        if write:
            path.write_bytes(data.encode())
        if not path.exists() or path.read_text()!=data:
            raise ValueError('Unreviewed field kit change: '+str(path))
    return {'Props/'+k for k in files if not k.endswith('.csv')}


if __name__=='__main__':
    verify(ROOT,'--write' in sys.argv)
    print(len(models),'original temporary meshes verified')
