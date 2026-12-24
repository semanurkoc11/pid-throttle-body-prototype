import csv, matplotlib
matplotlib.use('Agg'); import matplotlib.pyplot as plt
B='../'  # results klasorunden calistirin
rows=list(csv.DictReader(open(B+'data/acik_cevrim_motor_testleri.csv')))
tests={}
for r in rows: tests.setdefault(r['test'],[]).append(r)
BLUE='#257de0'; ORANGE='#f47230'; AQUA='#00b894'; T1='#191919'; T2='#666666'; GRID='#e6e6e6'
col={60:BLUE,80:ORANGE,100:AQUA,150:'#6a4ce2'}
plt.rcParams.update({'font.family':'DejaVu Sans','font.size':12,'axes.edgecolor':GRID,'axes.labelcolor':T2,'xtick.color':T2,'ytick.color':T2})
fig,axs=plt.subplots(1,2,figsize=(12,5.6),dpi=150,sharey=True)
speeds={}
for ax,yon,ttl in ((axs[0],'acma','Açma yönü (45° → 90°)'),(axs[1],'kapama','Kapama yönü')):
    ax.grid(True,color=GRID,lw=0.8); ax.set_axisbelow(True)
    for s in ('top','right'): ax.spines[s].set_visible(False)
    for tid,rs in tests.items():
        if rs[0]['yon']!=yon: continue
        p=int(rs[0]['pwm_ayar'])
        drv=[r for r in rs if r['motor']=='suruluyor']; st=[r for r in rs if r['motor']!='suruluyor']
        t=[int(r['t_ms'])/1000 for r in rs]; a=[float(r['aci_derece']) for r in rs]
        ax.plot([int(r['t_ms'])/1000 for r in drv],[float(r['aci_derece']) for r in drv],color=col[p],lw=2,marker='o',ms=5)
        if st:
            ax.plot([int(drv[-1]['t_ms'])/1000]+[int(r['t_ms'])/1000 for r in st],[float(drv[-1]['aci_derece'])]+[float(r['aci_derece']) for r in st],color=col[p],lw=2,ls=(0,(2,2)),marker='o',ms=5,mfc='white')
        lx=int(rs[-1]['t_ms'])/1000; ly=float(rs[-1]['aci_derece'])
        off={('acma',150):3,('acma',100):-3}.get((yon,p),0)
        ax.text(lx+0.04,ly+off,f'PWM {p}',color=T1,fontsize=10,va='center')
        a1=[int(r['a1']) for r in drv]
        d=[abs(a1[i+1]-a1[i]) for i in range(len(a1)-1)]
        speeds[(yon,p)]=max(d)*90/350/0.1
    ax.set_title(ttl,loc='left',color=T1,fontsize=13)
    ax.set_xlabel('Zaman (s), satırlar 100 ms arayla'); ax.set_xlim(0,1.35)
axs[0].set_ylabel('Kelebek açısı (°)'); axs[0].set_ylim(0,95)
fig.suptitle('Açık çevrim motor testleri (PID yok, sabit PWM, 16 Aralık)',x=0.06,ha='left',color=T1,fontsize=15,fontweight='bold')
fig.text(0.06,0.895,'Dolu nokta: motor sürülüyor. Boş nokta ve kesikli çizgi: fren sonrası kayma. İlk 200 ms PWM yarıdan başlayıp yükselir.',color=T2,fontsize=10)
fig.subplots_adjust(left=0.06,right=0.97,top=0.83,bottom=0.12,wspace=0.08)
fig.savefig(B+'results/02_acik_cevrim_motor_testleri.png',facecolor='white')
for k,v in sorted(speeds.items()): print(k,round(v,1))
# speed vs pwm
fig,ax=plt.subplots(figsize=(8,5),dpi=150)
ax.grid(True,color=GRID,lw=0.8); ax.set_axisbelow(True)
for s in ('top','right'): ax.spines[s].set_visible(False)
kp=sorted(p for (y,p) in speeds if y=='kapama'); ap=sorted(p for (y,p) in speeds if y=='acma')
ax.plot(kp,[speeds[('kapama',p)] for p in kp],color=BLUE,lw=2,marker='o',ms=8,label='Kapama')
ax.plot(ap,[speeds[('acma',p)] for p in ap],color=ORANGE,lw=2,marker='o',ms=8,label='Açma')
ax.plot([30,150],[0,1.3*120],color='#999999',lw=1.2,ls=(0,(5,3)),label='≈ 1,3 × (PWM − 30)')
ax.text(207,66,'Not: PID testinde (PWM 186–192)\nhız en az ≈ 150–180 °/s.\nKararlı hıza ulaşılmadı;\ntavan kanıtlanamıyor.',color=T2,fontsize=9,ha='right',va='top')
ax.axvline(60,color='#bbbbbb',lw=1,ls=(0,(4,3))); ax.text(62,8,'kalkış eşiği ≈ 60',color=T2,fontsize=10)
ax.set_xlabel('PWM (255 üzerinden)'); ax.set_ylabel('En yüksek hız (°/s)'); ax.set_xlim(0,210); ax.set_ylim(0,180)
ax.legend(frameon=False,loc='upper left')
ax.set_title('Kelebek hızı ve PWM',loc='left',color=T1,fontsize=14,fontweight='bold')
fig.tight_layout(); fig.savefig(B+'results/03_hiz_pwm_iliskisi.png',facecolor='white')
