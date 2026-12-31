import sys,struct,collections
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
plt.rcParams['font.family']='Malgun Gothic'; plt.rcParams['axes.unicode_minus']=False
rows=[]
for line in open(sys.argv[1],encoding='utf-8',errors='replace'):
    if line.startswith(';') or not line.strip(): continue
    p=line.split()
    if len(p)<8 or not p[0].isdigit(): continue
    dlc=int(p[7]); rows.append((float(p[1])/1000,int(p[3]),int(p[4],16),bytes(int(x,16) for x in p[8:8+dlc])))
NAVY='#13294B';BLUE='#206DF1';TEAL='#059EA8';RED='#E74C3C';ORANGE='#FBAE40'
st={0x181:([],[]),0x182:([],[]),0x183:([],[])}
dv={c:([],[]) for c in range(0x185,0x189)}
vc=collections.Counter(); mc=collections.Counter()
for t,b,c,d in rows:
    if c in st: st[c][0].append(t); st[c][1].append((struct.unpack('<i',d[0:4])[0]-80050)/160100*180)
    elif c in dv:
        if int(t*100)%5==0: dv[c][0].append(t); dv[c][1].append(struct.unpack('<i',d[4:8])[0]/10)
    if c==0 or 0x200<c<0x210 or 0x300<c<0x310 or 0x600<c<0x610: vc[int(t)]+=1
    elif 0x180<c<0x400: mc[int(t)]+=1
fig,ax=plt.subplots(3,1,figsize=(12.6,6.2),sharex=True,dpi=130)
for c,n,col in((0x181,'FL (노드 1)',BLUE),(0x182,'FR (노드 2)',TEAL),(0x183,'RL (노드 3)',ORANGE)):
    ax[0].plot(st[c][0],st[c][1],color=col,lw=1.3,label=n)
ax[0].set_ylabel('조향 위치\n(중앙 기준 환산 °)',fontsize=10); ax[0].legend(loc='upper right',ncol=3,fontsize=9,frameon=False)
for c,n,col in((0x185,'FL',BLUE),(0x186,'FR',TEAL),(0x187,'RL',ORANGE),(0x188,'RR',NAVY)):
    ax[1].plot(dv[c][0],dv[c][1],color=col,lw=1.2,label=n)
ax[1].set_ylabel('구동 속도\n(정류 주파수 Hz)',fontsize=10); ax[1].legend(loc='upper right',ncol=4,fontsize=9,frameon=False)
xs=list(range(0,142))
ax[2].step(xs,[vc[x] for x in xs],where='post',color=RED,lw=1.5,label='VCU 송신 (명령)')
ax[2].step(xs,[mc[x]/10 for x in xs],where='post',color=NAVY,lw=1.2,label='모터 송신 (피드백, ÷10)')
ax[2].set_ylabel('초당 프레임 수',fontsize=10); ax[2].set_xlabel('기록 시작 후 시간 (s)',fontsize=10); ax[2].legend(loc='upper right',ncol=2,fontsize=9,frameon=False)
for a in ax:
    a.axvline(65.07,color=RED,ls='--',lw=1.2); a.axvspan(65.07,141.6,color=RED,alpha=0.06)
    a.grid(alpha=0.25); a.tick_params(labelsize=9)
    for s in('top','right'): a.spines[s].set_visible(False)
ax[0].text(66,ax[0].get_ylim()[1]*0.55,'65.07 s  VCU 송신 중단',color=RED,fontsize=10,fontweight='bold')
ax[0].text(22,ax[0].get_ylim()[0]*0.85,'좌우 조향',color=NAVY,fontsize=9); ax[1].text(47.5,60,'직진',color=NAVY,fontsize=9,ha='right')
ax[2].set_xlim(0,142)
fig.tight_layout(); fig.savefig('timeline.png',facecolor='white')
