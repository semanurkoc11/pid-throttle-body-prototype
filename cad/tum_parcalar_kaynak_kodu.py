# Gaz kelebegi prototipi - tum parcalar tek ortak modelden.
# Kullanim: python tum_parcalar_kaynak_kodu.py stl
# Global eksenler: x = mil ekseni, y = hava akisi, z = yukari. Tahta yuzeyi z=0. Mil ekseni z=AX.
import manifold3d as m, numpy as np, trimesh, sys, os, json
OUT=sys.argv[1]; os.makedirs(OUT,exist_ok=True)
M=m.Manifold
def box(x0,y0,z0,x1,y1,z1): return M.cube([x1-x0,y1-y0,z1-z0]).translate([x0,y0,z0])
def cz(x,y,d,z0,z1,n=64): return M.cylinder(z1-z0,d/2,d/2,n).translate([x,y,z0])
def cx(y,z,d,x0,x1,n=64): return M.cylinder(x1-x0,d/2,d/2,n).rotate([0,90,0]).translate([x0,y,z])
def cy(x,z,d,y0,y1,n=96): return M.cylinder(y1-y0,d/2,d/2,n).rotate([-90,0,0]).translate([x,y0,z])
def slot_z(x,y0,y1,d,z0,z1): return cz(x,y0,d,z0,z1,32)+cz(x,y1,d,z0,z1,32)+box(x-d/2,y0,z0,x+d/2,y1,z1)
def slot_zx(x0,x1,y,d,z0,z1): return cz(x0,y,d,z0,z1,32)+cz(x1,y,d,z0,z1,32)+box(x0,y-d/2,z0,x1,y+d/2,z1)

# ---------------- OLCULER (hepsi mm) ----------------
AX=32.0          # mil ekseni yuksekligi
ROD=4.0          # duz celik cubuk
HOLE_ROD=3.9     # cubuk deligi cizim olcusu (baskida ~3,7-3,8 cikar, 4,0 matkapla acilir)
SCREW_TAP=2.5    # M3 vidanin PLA'ya kendi disini actigi delik
BORE=40.0; TUBE_OD=48.0; FLANGE=64.0; DEPTH=40.0; FL_T=4.0
PLATE_D=38.8; PLATE_T=2.0; HUB_D=9.0; HUB_L=36.0; PBOSS_D=12.0; PBOSS_L=10.0
BOSS_D=12.0      # govdedeki yatak cikintilari
POT_NECK=7.0; POT_NECK_HOLE=7.4; POT_NECK_L=6.0; NUT_T=2.0; WASHER_T=0.5
POT_WALL=2.5     # 6 - 2,5 - 2 - 0,5 = 1 mm fazla dis kalir
POT_SHAFT=6.0; POT_SHAFT_HOLE=5.9; POT_SHAFT_L=13.0; POT_BODY_D=16.0; POT_BODY_T=7.0; POT_LEG=16.0
MCPL_L=25.0; MCPL_D=12.0   # metal kaplin (tahmini; motor braketi kanaliyla +-9 mm ayarlanir)
GAP=2.0
# GA25-370 motor (kullanicinin olcusu): mil 13 mm, redüktör ön yüzünden (cikinti dahil) olculdu; cikinti Ø7 x 3
MOTOR_SHAFT_L=13.0; MOTOR_BOSS_D=7.0; MOTOR_BOSS_H=3.0; MOTOR_WALL=4.0
# Motor vidasi DIN 7985 M3 (bas Ø5,6 x 2,4). 3 Aralik: duvar on yuzune 1,5 mm bas yuvasi eklendi.
# Bas artik 2,4 yerine 0,9 mm cikiyor; kalin kaplin (Ø11,4 ustu) duvara daha cok yaklasir, motor mili kapline daha derin girer.
# Vida M3x6 olmali: 2,5 mm PLA + 3,5 mm motora (motordaki dis ~4,5 mm derin). M3x8 motorun icine fazla girer.
HEAD_D=5.6; HEAD_K=2.4; MOTOR_CB_D=6.4; MOTOR_CB=1.5
# x konumlari
BOSS_END=FLANGE/2                     # 32
MWALL_FRONT=-63.0                     # motor duvarinin kaplin tarafindaki yuzu (tahta sablonu buna gore)
MC_X0=MWALL_FRONT+(HEAD_K-MOTOR_CB)+0.5; MC_X1=MC_X0+MCPL_L   # kaplin vida baslarina 0,5 mm kala: -61,6..-36,6
PC_X0=BOSS_END+GAP; PC_L=22.0; PC_X1=PC_X0+PC_L  # pot kaplini 34..56
PC_D=13.0
POT_SHAFT_IN=10.0
POT_TIP=PC_X1-POT_SHAFT_IN            # 46
PWALL_FRONT=POT_TIP+POT_SHAFT_L+(POT_NECK_L-POT_WALL)   # 46+13+3 = 62
ROD_X1=PC_X0+10.0                     # pot kaplinindeki deligin dibi (44)
ROD_L=MCPL_L+68.0                     # cubuk boyu = kaplin boyu + 68 mm (25 mm kaplinde 93 mm)
ROD_X0=ROD_X1-ROD_L
parts={}

# 1) ANA GOVDE
g = cy(0,AX,TUBE_OD,-DEPTH/2,DEPTH/2)
for y0 in (-DEPTH/2, DEPTH/2-FL_T): g = g + box(-FLANGE/2,y0,0,FLANGE/2,y0+FL_T,FLANGE)
g = g + box(-FLANGE/2,-DEPTH/2,0,FLANGE/2,DEPTH/2,10)      # tabana oturan ayak
for s in (-1,1): g = g + cx(0,AX,BOSS_D, s*19 if s>0 else -BOSS_END, BOSS_END if s>0 else -19)
g = g - cy(0,AX,BORE,-DEPTH,DEPTH)
g = g - cx(0,AX,HOLE_ROD,-50,50,48)
for x in (-26,26):
    for y in (-10,10): g = g - cz(x,y,3.4,-1,11,32)
parts['1_ana_govde']=g

# 2) KELEBEK PLAKASI (kapali konumda)
p = cy(0,AX,PLATE_D,-PLATE_T/2,PLATE_T/2,128) + cx(0,AX,HUB_D,-HUB_L/2,HUB_L/2) + cx(0,AX,PBOSS_D,-PBOSS_L/2,PBOSS_L/2)
p = p ^ box(-HUB_L/2,-50,0,HUB_L/2,50,100)   # disk kenarinda dik baski icin duzlukler
p = p - cx(0,AX,HOLE_ROD,-30,30,48)
p = p - cy(0,AX,SCREW_TAP,0,PBOSS_D,32)       # tespit vidasi deligi (hava yonunde)
parts['2_kelebek_plakasi']=p

# 3) MOTOR BRAKETI (lokal cizimden donustur)
W,D,H,T,WALL=42,40,48,5,4
b=box(0,0,0,W,D,T)+box(0,0,0,W,WALL,H)
for x0 in (0,W-4):
    gg=M.extrude(m.CrossSection([[[WALL,T],[16,T],[WALL,H-6]]]),4).rotate([90,0,90]).translate([x0,0,0]); b=b+gg
b=b-cy(W/2,AX,8.0,-1,WALL+1)
for dx in (-8.5,8.5): b=b-cy(W/2+dx,AX,3.3,-1,WALL+1,32)
for dx in (-8.5,8.5): b=b-cy(W/2+dx,AX,MOTOR_CB_D,-1,MOTOR_CB,48)   # vida basi yuvasi (kaplin tarafi, y=0 yuzu)
for x in (6,W-6): b=b-slot_z(x,18,36,4.6,-1,T+1)   # 4,6 genis: yana da ~0,6 mm ayar
parts['3_motor_braketi_GA25']=b
# lokal (x,y,z) -> global (MWALL_FRONT - y, x - 21, z)
B_glob = b.rotate([0,0,-90]).translate([MWALL_FRONT,-0.0,0])
# rotate z -90: (x,y)->(y,-x). we need gx = F - ly, gy = lx - 21  => mirror; do via matrix
import numpy as np
def xf(man,mat): return man.transform(mat)
B_glob = xf(b, [[0,-1,0,MWALL_FRONT],[1,0,0,-W/2],[0,0,1,0]])

# 4) POT TUTUCU (global olarak ciz)
PX0=PWALL_FRONT; PX1=PX0+POT_WALL
pt = box(PX0,-21,0,PX1,21,48) + box(PX0,-21,0,PX0+30,21,5)
for y0 in (-21,17):
    gg=M.extrude(m.CrossSection([[[0,0],[12,0],[0,36]]]),4)   # (x,z) ucgen
    gg=xf(gg,[[1,0,0,PX1],[0,0,1,y0],[0,1,0,5]])
    pt=pt+gg
pt = pt - cx(0,AX,POT_NECK_HOLE,PX0-1,PX1+1)
for y in (-14,14): pt = pt - cz(PX0+23,y,5.0,-1,6,32)
parts['4_pot_tutucu']=pt

# 5) POT KAPLINI
pc = cx(0,AX,PC_D,PC_X0,PC_X1)
pc = pc - cx(0,AX,HOLE_ROD,PC_X0-1,PC_X0+10,48)
pc = pc - cx(0,AX,POT_SHAFT_HOLE,PC_X1-POT_SHAFT_IN,PC_X1+1,48)
pc = pc - cz(PC_X0+5,0,SCREW_TAP,AX,AX+PC_D,32)
parts['5_pot_kaplini']=pc

glob={'1_ana_govde':g,'2_kelebek_plakasi':p,'3_motor_braketi_GA25':B_glob,'4_pot_tutucu':pt,'5_pot_kaplini':pc}
# satin alinan / hazir parcalar (kontrol icin)
hw={
 'cubuk': cx(0,AX,ROD-0.2,ROD_X0,ROD_X1),
 'metal_kaplin': cx(0,AX,MCPL_D,MC_X0,MC_X1),
 'motor_govde': cx(0,AX,25,MWALL_FRONT-4-52,MWALL_FRONT-4-0.01),
 'motor_cikinti': cx(0,AX,MOTOR_BOSS_D,MWALL_FRONT-MOTOR_WALL,MWALL_FRONT-MOTOR_WALL+MOTOR_BOSS_H),
 'motor_mili': cx(0,AX,3.8,MWALL_FRONT-MOTOR_WALL,MWALL_FRONT-MOTOR_WALL+MOTOR_SHAFT_L),   # 13 mm redüktör yüzünden
 'motor_vida_baslari': cx(-8.5,AX,HEAD_D,MWALL_FRONT-MOTOR_CB,MWALL_FRONT-MOTOR_CB+HEAD_K)+cx(8.5,AX,HEAD_D,MWALL_FRONT-MOTOR_CB,MWALL_FRONT-MOTOR_CB+HEAD_K),
 'pot_mili': cx(0,AX,POT_SHAFT-0.3,POT_TIP,PX0-(POT_NECK_L-POT_WALL)),
 'pot_boyun': cx(0,AX,POT_NECK-0.2,PX0-(POT_NECK_L-POT_WALL),PX1),
 'pot_somun_pul': cx(0,AX,11,PX0-NUT_T-WASHER_T,PX0),
 'pot_govde': cx(0,AX,POT_BODY_D,PX1,PX1+POT_BODY_T)+box(PX1,-6,AX-POT_LEG,PX1+4,6,AX),
}
rep={}
names=list(glob)+list(hw); allm={**glob,**hw}
for i,a in enumerate(names):
    for bname in names[i+1:]:
        if a in hw and bname in hw: continue
        v=(allm[a]^allm[bname]).volume()
        if v>0.01: rep[f'{a} x {bname}']=round(v,3)
# dondurulmus plaka kontrolu: 0..90 derece
sweep=[]
for ang in range(0,360,5):   # plaka tam tur serbest donebilir (mekanik dayanak yok)
    pr=p.translate([0,0,-AX]).rotate([ang,0,0]).translate([0,0,AX])
    v=(pr^g).volume(); sweep.append((ang,round(v,4)))
SHAFT_TIP=MWALL_FRONT-MOTOR_WALL+MOTOR_SHAFT_L
info=dict(MWALL_FRONT=MWALL_FRONT,MC=(MC_X0,MC_X1),PC=(PC_X0,PC_X1),POT_WALL_FRONT=PX0,ROD=(ROD_X0,ROD_X1,ROD_X1-ROD_X0),
  pot_thread_left=POT_NECK_L-POT_WALL-NUT_T-WASHER_T,
  motor_shaft_in_coupling=round(SHAFT_TIP-MC_X0,2),
  coupling_to_screw_heads=round(MC_X0-(MWALL_FRONT-MOTOR_CB+HEAD_K),2),
  rod_end_to_motor_shaft_tip=round(ROD_X0-SHAFT_TIP,2),
  rod_in_coupling=round(MC_X1-ROD_X0,2))
print(json.dumps(dict(overlap=rep,sweep_max=max(v for a,v in sweep),info=info),indent=1,ensure_ascii=False))
def save(man,fn):
    mm=man.to_mesh(); t=trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts); t.export(fn); return t
# baski icin yonlendirilmis kopyalar
lay={'1_ana_govde':g.translate([0,0,-AX]).rotate([90,0,0]),   # flans yuzu tabla
     '2_kelebek_plakasi':p.translate([0,0,-AX]).rotate([0,90,0]),   # gobek ucu tablada, dik
     '3_motor_braketi_GA25':b,'4_pot_tutucu':pt,
     '5_pot_kaplini':pc.translate([0,0,-AX]).rotate([0,-90,0])}
for k,v in lay.items():
    lo=np.array(v.bounding_box()[:3]); v=v.translate(list(-lo))
    t=save(v,f'{OUT}/{k}.stl'); print(k,'su gecirmez' if t.is_watertight else 'HATA', np.round(t.extents,1).tolist(), 'hacim cm3',round(t.volume/1000,1))
