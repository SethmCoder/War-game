"""Original Lost Expedition temporary assets. Source units metres. Requires numpy and trimesh."""
import numpy as np,trimesh as tm
from pathlib import Path
from math import sin,cos,pi
out=Path(__file__).parent
green='4a5442'; dark='242b2c'; glass='385564';steel='88928e'; trim='d49a35';black='151919'; tan='938560'; red='bc4631'
scene=tm.Scene()
def add(n,m,pos,col,angle=0):
 m.visual=tm.visual.TextureVisuals(material=tm.visual.material.PBRMaterial(name='Mat_'+col,baseColorFactor=list(bytes.fromhex(col+'ff')),roughnessFactor=.68,metallicFactor=.4 if col==steel else .05))
 t=tm.transformations.rotation_matrix(angle,[1,0,0]);t[:3,3]=pos
 scene.add_geometry(m,node_name=n,geom_name=n,transform=t)
def box(n,pos,size,c=green,a=0):add(n,tm.creation.box(size),pos,c,a)
def cyl(n,pos,r,h,c=steel,axis=2):
 m=tm.creation.cylinder(r,h,sections=24)
 if axis!=2:m.apply_transform(tm.transformations.rotation_matrix(pi/2,[0,1,0] if axis==0 else [1,0,0]))
 add(n,m,pos,c)
def shell(n,sections,c):
 v=[(x,y+w*cos(a*pi/12),z+h*sin(a*pi/12)) for x,y,z,w,h in sections for a in range(24)]
 f=[]
 for i in range(len(sections)-1):
  for j in range(24):
   k=i*24+j;l=i*24+(j+1)%24;f.extend([[k,l,k+24],[l,l+24,k+24]])
 for j in range(1,23):
  k=len(v)-24;f.extend([[0,j+1,j],[k,k+j,k+j+1]])
 m=tm.Trimesh(v,f);m.fix_normals();add(n,m,[0,0,0],c)
def save(name):
 global scene
 scene.apply_transform(tm.transformations.rotation_matrix(-pi/2,[1,0,0]))
 path=out/(name+'.glb');scene.export(path)
 check=tm.load(path,force='scene');assert len(check.geometry)==len(scene.geometry) and np.isfinite(check.bounds).all()
 print(name,len(scene.geometry),check.extents.round(2))
 scene=tm.Scene()
def wheel(n,x,y,r):
 cyl('Tire'+n,(x,y,r),r,r*.65,black,1);cyl('Hub'+n,(x,y,r),r*.54,r*.71,steel,1)
shell('Fuselage',[(-3.65,0,1.65,.09,.14),(-2.7,0,1.52,.23,.29),(-.8,0,1.42,.64,.55),(1.3,0,1.42,.62,.56),(2.6,0,1.43,.43,.47),(2.98,0,1.44,.29,.33)],green)
shell('Canopy',[(-1.1,0,1.81,.12,.12),(-.58,0,1.91,.51,.59),(.86,0,1.91,.52,.59),(1.5,0,1.9,.23,.13)],glass)
for i in range(3):
 a=2*pi*i/3
 box('PropBlade'+str(i),(3.18,-.57*sin(a),1.45+.57*cos(a)),(.06,.13,1.1),black,a)
 cyl('Spinner'+str(i),(3.23,0,1.45),.17,.29,trim,0) if not i else None
for side,s in [('L',-1),('R',1)]:
 shell('Wing'+side,[(-.75,2.32*s,1.18,2.3,.024),(-.15,2.8*s,1.21,2.79,.115),(.52,2.84*s,1.23,2.83,.17),(.94,2.66*s,1.22,2.64,.085),(1.03,2.57*s,1.21,2.55,.012)],steel)
 box('Aileron'+side,(-.54,4.2*s,1.19),(.33,2.1,.075),green)
 box('Nav'+side,(.36,5.63*s,1.25),(.24,.12,.1),red if s<0 else '47bc72')
 box('MainStrut'+side,(.74,.9*s,.77),(.1,.1,.97),steel,.44*s)
 wheel(side,.74,1.09*s,.28)
 box('Tailplane'+side,(-3,.82*s,1.69),(.79,1.63,.085),green)
 box('Elevator'+side,(-3.53,.82*s,1.69),(.26,1.62,.065),steel)
 for i in range(3):box('Vent'+side+str(i),(1.6+.13*i,.56*s,1.5),(.07,.04,.23),black)
box('Rudder',(-3.48,0,2.22),(.43,.095,1.4),trim)
box('Fin',(-3.08,0,2.18),(.48,.12,1.32))
box('RearStrut',(-3,0,.77),(.09,.08,1.28),steel)
wheel('Tail',-3,0,.16)
save('KestrelNine')
box('Panel',(.54,0,.91),(.08,1.06,.45),dark)
for i in range(5):
 y=(i-2)*.19
 cyl('Gauge'+str(i),(.49,y,.99),.083,.03,steel,0)
 cyl('Dial'+str(i),(.467,y,.99),.072,.02,black,0)
 box('Needle'+str(i),(.45,y,.99),(.009,.009,.115),trim,i*.7)
 box('Switch'+str(i),(.45,y,.77),(.065,.027,.05),red if i==0 else steel)
for i in range(2):
 box('Seat'+str(i),(-i*.85,0,.38),(.5,.61,.15),green)
 box('Seatback'+str(i),(-i*.85-.22,0,.8),(.12,.6,.83),green)
 box('Pedal'+str(i),(.5,i*.34-.17,.2),(.06,.17,.19),steel)
box('Stick',(.23,0,.55),(.05,.05,.65),black)
box('Throttle',(.11,-.37,.64),(.09,.07,.38),trim)
save('TandemCockpit')
for role in ['FuelTender','ReliefTruck','PatrolCarrier']:
 box('Frame',(0,0,.92),(6.8,2.34,.45),dark)
 box('Cab',(2.2,0,1.72),(2.17,2.37,1.38),tan)
 box('Glass',(2.23,0,2.13),(2.2,2.39,.55),glass)
 box('Roof',(2.2,0,2.57),(2.29,2.45,.18),green)
 box('Grille',(3.31,0,1.42),(.09,1.47,.47),black)
 for s in [-1,1]:
  for i,x in enumerate([-2.51,-1.26,2.35]):wheel(str(s)+'_'+str(i),x,s*1.13,.57)
  box('Lamp'+str(s),(3.33,s*.96,1.45),(.08,.29,.19),trim)
  box('Door'+str(s),(2.04,s*1.2,1.45),(1.3,.06,.74),green)
 if role=='FuelTender':
  cyl('Reservoir',(-1.25,0,2.13),1,4.39,steel,0)
  for i in range(3):cyl('Band'+str(i),(-3+i*1.77,0,2.13),1.02,.12,green,0)
 else:
  box('Body',(-1.25,0,1.96),(4.41,2.38,1.7),green)
  for s in [-1,1]:
   for i in range(4):box('Window'+str(s)+'_'+str(i),(-2.86+i*.94,1.2*s,2.34),(.62,.04,.34),glass)
  if role=='PatrolCarrier':cyl('Hatch',(-.35,0,2.86),.6,.15)
 save(role)
for use,w,l,h in [('Hangar',24,30,9),('Barracks',8,17,3.4),('MaintenanceBay',12,15,5)]:
 box('Slab',(0,0,.1),(l,w,.2),steel)
 box('Rear',(-l/2,0,h/2),(.2,w,h),green)
 for s in [-1,1]:
  box('Wall'+str(s),(0,s*w/2,h/2),(l,.18,h),tan)
  for i in range(7):box('Column'+str(s)+'_'+str(i),(-l/2+i*l/6,s*(w/2-.15),h/2),(.26,.28,h),green)
  box('Roof'+str(s),(0,s*w/4,h+w*.045),(l+.6,w*.53,.23),steel,-s*.18)
  box('SlidingDoor'+str(s),(l/2,s*w*.43,h/2),(.17,w*.14,h),green)
 box('Header',(l/2,0,h),(.38,w,.55),green)
 save(use)
for role in ['UtilityHelicopter','EscortJet','AirTransport','PatrolLaunch']:
 heli=role=='UtilityHelicopter';boat=role=='PatrolLaunch';jet=role=='EscortJet'
 size=1.5 if role=='AirTransport' else 1
 shell('Hull',[(-6,0,2,.12,.13),(-3,0,1.83,.55,.56),(-1,0,1.63,1.15,1.15),(2,0,1.63,1.14,1.16),(3,0,1.57,.86,.82),(4.4 if jet else 3.6,0,1.5,.1,.1)],green)
 shell('Windscreen',[(.2,0,2.45,.49,.3),(1,0,2.51,.88,.68),(2.3,0,2.42,.78,.57),(3.2,0,1.98,.34,.15)],glass)
 if boat:
  box('Deck',(0,0,1.1),(10,3,.28),steel)
  for s in [-1,1]:cyl('Pontoon'+str(s),(0,s*1.53,1.05),.4,9.9,black,0)
  box('Aerial',(-1,0,3.1),(.1,.1,3),steel)
  box('Radar',(-1,0,4.6),(.42,1.64,.25),steel)
 elif heli:
  cyl('Mast',(0,0,3.19),.13,1.14)
  for i in range(2):box('Rotor'+str(i),(0,0,3.8+i*.05),(12,.28,.06) if i==0 else (.28,12,.06),black)
  box('Fin',(-5.86,0,2.6),(.5,.14,1.65))
  box('TailRotor',(-5.8,-.24,2.6),(.14,.08,2.05),black)
  for s in [-1,1]:
   cyl('Skid'+str(s),(.1,s*1.14,.11),.1,4.4,steel,0)
   for i in [-1,1]:box('Strut'+str(s)+'_'+str(i),(i,s*.87,.6),(.1,.12,1.25),steel,s*.52)
   box('Door'+str(s),(0,s*1.13,1.7),(1.5,.1,1.5))
   box('Window'+str(s),(0,s*1.19,2.04),(1.27,.07,.6),glass)
 else:
  for s in [-1,1]:
   verts=[(x,s*y,z) for x,y in [(-3.8,.5),(-3.1,5.7),(-2.2 if jet else -.8,5.7),(1.6,.5)] for z in [1.48,1.67]]
   add('Wing'+str(s),tm.convex.convex_hull(np.array(verts)),[0,0,0],steel)
   box('Stabilizer'+str(s),(-5.2,s*1.2,2),(.96,2.45,.1),green)
   cyl('Engine'+str(s),(-2,s*(.95 if jet else 2.8),1.18),.53,3.4,steel,0)
   cyl('Intake'+str(s),(-.27,s*(.95 if jet else 2.8),1.18),.45,.1,black,0)
   wheel('Main'+str(s),-1,s*1.12,.35)
   box('MainGear'+str(s),(-1,s*1.12,.93),(.11,.11,1.12),steel)
  wheel('Nose',2.2,0,.29)
  box('NoseGear',(2.2,0,.62),(.11,.11,.78),steel)
  box('Fin',(-5,0,2.9),(1.1,.1,2.3))
  scene.apply_scale(size)
 save(role)
