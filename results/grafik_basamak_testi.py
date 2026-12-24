import csv, matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
r=[{k:float(v) for k,v in x.items()} for x in csv.DictReader(open('../data/pid_basamak_testi_kp9.csv'))]
t=[x['t_ms']/1000 for x in r]; h=[x['hedef'] for x in r]; a=[x['aci'] for x in r]; p=[x['pwm'] for x in r]
BLUE='#257de0'; ORANGE='#f47230'; T1='#191919'; T2='#666666'; GRID='#e6e6e6'
plt.rcParams.update({'font.family':'DejaVu Sans','font.size':12,'axes.edgecolor':GRID,'axes.labelcolor':T2,'xtick.color':T2,'ytick.color':T2})
fig,(ax1,ax2)=plt.subplots(2,1,figsize=(12,7.2),dpi=150,sharex=True,gridspec_kw={'height_ratios':[2.3,1],'hspace':0.12})
for ax in (ax1,ax2):
    ax.grid(True,color=GRID,lw=0.8); ax.set_axisbelow(True)
    for s in ('top','right'): ax.spines[s].set_visible(False)
ax1.axhspan(18.5,21.5,color='#f2f2f2',zorder=0); ax1.axhspan(58.5,61.5,xmin=0.2,xmax=0.6,color='#f2f2f2',zorder=0)
ax1.plot(t,h,color=T2,lw=2,ls=(0,(5,3)),label='Hedef açı')
ax1.plot(t,a,color=BLUE,lw=2,label='Gerçek açı (kelebek potu)')
ax1.set_ylabel('Açı (°)'); ax1.set_ylim(0,68); ax1.set_yticks([0,20,40,60])
ax1.legend(loc='upper right',frameon=False,fontsize=11)
ax1.text(4.95,23.0,'±1,5° ölü bölge',color=T2,fontsize=10,ha='right')
ax1.annotate('%90\'a 0,31 s\naşım 1,9°',xy=(1.308,55.6),xytext=(1.55,40),color=T1,fontsize=10,arrowprops=dict(arrowstyle='-',color=T2,lw=1))
ax1.annotate('%90\'a 0,31 s\naşım 1,8°',xy=(3.313,23.5),xytext=(3.5,38),color=T1,fontsize=10,arrowprops=dict(arrowstyle='-',color=T2,lw=1))
ax1.annotate('kalıcı hata 1,1°',xy=(2.5,58.9),xytext=(2.1,48),color=T1,fontsize=10,arrowprops=dict(arrowstyle='-',color=T2,lw=1))
ax2.axhline(0,color='#bbbbbb',lw=1)
ax2.plot(t,p,color=ORANGE,lw=2,drawstyle='steps-post')
ax2.set_ylabel('PWM'); ax2.set_ylim(-230,230); ax2.set_yticks([-200,-100,0,100,200])
ax2.text(4.98,150,'+ açar',color=T2,fontsize=10,ha='right'); ax2.text(4.98,-190,'− kapatır',color=T2,fontsize=10,ha='right')
ax2.set_xlabel('Zaman (s)'); ax2.set_xlim(0,5)
fig.suptitle('PID basamak testi: 20° → 60° → 20°  (Kp 9,1 · Kd 0,30 · Ki 0)',x=0.07,ha='left',color=T1,fontsize=15,fontweight='bold',y=0.97)
fig.text(0.07,0.915,'Arduino Uno + L9110S + GA25-370, 17 Aralık 2026. Veri: Seri Monitör, ~10 ms aralık, 442 satır.',color=T2,fontsize=10.5)
fig.subplots_adjust(left=0.07,right=0.98,top=0.89,bottom=0.09)
fig.savefig('01_pid_basamak_testi_kp9.png',facecolor='white')
