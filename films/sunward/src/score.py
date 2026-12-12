"""SUNWARD • original looped score and foley, no samples.

Run python3 score.py with NumPy, SciPy, matplotlib, FFmpeg. The master is
score.wav. All time values are in seconds except MIDI notes and Hz.
"""
import os
for k in ('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS'):
    os.environ[k]='1'
import numpy as np, scipy.signal as ss, scipy.ndimage as ndi
import scipy.io.wavfile as wav
from pathlib import Path
import time, subprocess as sp, re, json
from functools import lru_cache
from math import pi, sqrt, cos, sin

SR=48000
LEN=48
N=SR*LEN
report=Path('audio_report')
report.mkdir(exist_ok=True)
rng=np.random.default_rng(207761)
R=rng.uniform
now=time.time()
def log(*args): print('%6.2f'%(time.time()-now),*args,flush=True)
def hz(n): return 440*2**((n-69)/12)
def ramp(a): return np.clip(a,0.,1.)
def ease(a):
    x=ramp(a)
    return x*x*(3-2*x)
def times(d): return np.arange(round(SR*d),dtype=np.float32)/SR
def filter_(x,fc,kind='lowpass',order=2,loop=False):
    sos=ss.butter(order,fc,btype=kind,fs=SR,output='sos')
    if loop: x=np.concatenate((x[-SR:],x))
    y=ss.sosfilt(sos,x,axis=0)
    return np.asarray(y[SR:] if loop else y,dtype=np.float32)
def noise(t,fc,low=60):
    n=filter_(rng.standard_normal(len(t),dtype=np.float32),[low,fc],'band')
    return n/max(.001,n.std())
def db(x): return 20*np.log10(max(1.e-9,x))
def amp(d): return 10.**(d/20)
def rms(x): return np.sqrt(np.mean(x*x))
def buf():return np.zeros((N,2),np.float32)
grp={name:buf() for name in 'strings vox horns bass keys lead motor drums fx'.split()}
# Circular tape. Nothing is cut off at 48 s, not even a reverb reflection.
def put(bus,y,t0,gain,pan=0):
    j=round(t0*SR)%N
    s=min(len(y),N-j)
    if isinstance(bus,str):bus=grp[bus]
    for ch,level in enumerate((np.sqrt(1.-pan),np.sqrt(1.+pan))):
        q=y*(gain*level)
        bus[j:j+s,ch]+=q[:s]
        if s<len(y):bus[:len(y)-s,ch]+=q[s:]

# Evolving additive wavetables. Timbres are normalized for the same peak
# fundamental. Two tables per player model changes in bow/breath pressure.
M=2048
@lru_cache(None)
def table(kind,n,strong):
    k=np.arange(1,70)
    f=k*hz(n)
    def gauss(mid,bw): return np.exp(-.5*((f-mid)/bw)**2)
    if kind=='strings':
        shape=(k**-.84)*(1+.8*gauss(470,170)+.37*gauss(1030,300))
        shape*=np.exp(-(f/(2150 if strong else 1090))**2)
    elif kind=='horns':
        shape=k**-.63*(.67+1.2*gauss(460,180)+.63*gauss(870,240))
        shape*=np.exp(-(f/(1620 if strong else 710))**2)
    elif kind=='vox':
        shape=k**-.82*(.095+1.5*gauss(615 if strong else 365,94)+
                      .87*gauss(1020 if strong else 850,132)+.13*gauss(2010,310))
    elif kind=='motor':
        shape=k**-.91*(1.14+.7*gauss(550,230))
        shape*=np.exp(-(f/(1880 if strong else 620))**2)
    elif kind=='bass':
        shape=k**-1.03*(1+.38*gauss(175,95))*np.exp(-(f/(700 if strong else 320))**2)
    else: raise KeyError(kind)
    phase=k*.52+np.cos(k*3.4)*1.8+np.sin(k*.87)*.5
    if kind=='vox': shape/=max(.35,np.linalg.norm(shape)*.64)
    spec=np.zeros(M//2+1,np.complex128)
    spec[1:len(k)+1]=shape*np.exp(1j*phase)
    return np.asarray(np.fft.irfft(spec)*(M/2),np.float32)
def players(kind,start,n,d,vel,p,attack=None,release=None,swell=.5):
    if d<=0:return
    count,spread,cents,attack0,release0={
        'bass':(2,.095,1.6,.048,.18), 'horns':(5,.42,4.2,.082,.26),
        'strings':(7,.62,6.5,.24,.52), 'vox':(7,.55,7.0,.43,.75),
        'motor':(3,.30,4.3,.018,.087)}[kind]
    attack=attack or min(d*.45,attack0)
    release=release or release0
    t=times(d+release)
    a=ease(t/attack)
    out=ease((d+release-t)/release)
    pulse=ease(t/d)
    env=a*out*(1.+swell*(pulse-.50))
    bright=a*out*(.42+.58*pulse)
    if kind=='motor':
        bright=np.exp(-t*5.4)
        env*=.26+.74*np.exp(-t*6)
    if kind=='horns':
        bright=ease(t/(attack*1.44))*out*(.65+.35*pulse)
    if kind=='vox':
        bright*=.5+.5*np.sin(3.4*t+.3)
    attack_dip={'horns':.011,'vox':.0045,'strings':.005,'motor':.002,'bass':.003}[kind]
    f=hz(n)
    v_amount={'horns':.002,'vox':.0032,'strings':.0036,'motor':.001,'bass':.00025}[kind]
    timbre1=table(kind,n,False)
    timbre2=table(kind,n,True)-timbre1
    for j in range(count):
        # Free-running phases, slight variations in vibrato, never identical
        # pitch automation. Section instability diminishes as a note settles.
        pos=(j/(count-1))*2-1
        det=2**((pos*cents+R(-1.,1.))/1200)
        vib=v_amount*R(.48,1.15)*np.sin(t*R(27.,34.)+R(0,2*pi))*(.15+.85*ease(t/.43))
        tune=1+vib-attack_dip*R(.7,1.24)*np.exp(-t*42.)+v_amount*.6*np.sin(5.8*t+R(0,2*pi))
        phase=np.cumsum(tune*(f*det*M/SR),dtype=np.float64)
        idx=(phase+R(0,M)).astype(np.int32)&(M-1)
        v=(timbre1[idx]+bright*timbre2[idx])*env
        put(kind,v,start+R(-.011,.014),vel*R(.88,1.10)/sqrt(count),p+pos*spread)

# Struck strings and the small star. Stretched overtones decay independently.
def felt(t0,n,v,pan=0,decay=1.35,glass=False,bus='keys'):
    t=times(decay*2.7+.13)
    f=hz(n)
    z=np.zeros_like(t)
    if glass:
        parts=[(1,1),(2.006,.225),(3.012,.11),(4.66,.072),(6.11,.021)]
    else:
        parts=[(1,1),(2,.56),(3,.235),(4,.14),(5,.074),(6,.052),(7,.022),(8,.016)]
    for k,lvl in parts:
        if k*f>6800:continue
        lf=f*k*np.sqrt(1+(.00008 if not glass else .00004)*(k*k-1))
        osc=2*pi*lf*(t+.00009*(1-np.exp(-t*65.)))
        damp=np.exp(-t*(1.74+.77*k**1.2)/decay)
        z+=lvl*damp*(.76*np.sin(osc)+.24*np.sin(osc*1.0014+.22))
    if not glass:z+=noise(t,min(1900,f*4+440))*.042*np.exp(-62*t)
    z*=ease(t/(.012 if not glass else .018))*ease((t[-1]-t)/.08)
    put(bus,z,t0,v,pan)

# Three distinct principal phrases. Meter alternates between 5/4 and 3/4
# with a half-beat displacement at the opening of the eclipse.
# start, bass, chord tones (bottom up), bow, choir, brass, motor, bass level
bars=[
(0,     38,[50,57,62,65,69],    .52,.12,.00,.75,.65), # D minor
(2.5,   34,[53,58,62,65,69],    .77,.29,.23,.82,.78), # Bbmaj7
(5,     33,[53,57,60,65,69],    .88,.45,.37,.92,.82),
(6.5,   36,[48,55,60,62,67],    .85,.32,.37,.80,.88),
(7.5,   38,[50,57,62,65,69],    .93,.31,.72,1.1,1.0),
(10,    34,[53,58,62,65,69],    .85,.36,.59,1.1,1.0),
(12.5,  31,[50,55,58,62,69],    .93,.35,.63,1.0,.93),
(13.75, 36,[48,55,60,64,67],    .89,.39,.72,.94,1.0),
(15,    41,[48,53,60,64,69],    .71,.78,.21,.00,.58),
(17.5,  31,[50,55,58,62,65],    .58,.53,.22,.00,.65),
(20,    38,[50,57,62,65,69],    .51,.14,.25,.54,.76),
(21.5,  34,[53,58,62,65,69],    .64,.22,.23,.83,.81),
(23,    36,[48,55,60,62,65],    .75,.37,.34,.90,.81),
(24.5,  36,[48,55,60,64,67],    .85,.47,.55,.96,.92),
(25.5,  34,[53,58,62,65,69],   1.16,.86,.88,1.1,1.15),
(28,    33,[53,57,60,65,69],   1.01,.81,.81,1.0,1.1),
(30.5,  38,[50,57,62,65,69],   1.09,.73,.72,1.0,1.16),
(31.75, 36,[48,55,60,64,67],   1.04,.68,.62,1.0,1.02),
(33,    36,[48,55,60,62,67],    .25,.29,.00,.00,.14),
(36,    41,[48,53,60,64,69],    .87,.81,.32,.00,.79),
(38.5,  34,[53,58,62,65,69],    .77,.67,.31,.00,.63),
(41,    31,[50,55,58,62,65],    .62,.56,.16,.00,.61),
(43,    33,[52,57,60,64,67],    .53,.51,.00,.00,.56),
(45,    34,[53,58,62,65,69],    .49,.33,.00,.29,.48),
(46.5,  36,[48,55,60,62,67],    .48,.18,.00,.47,.58)]
for b,(s,root,notes,st,vx,h,m,bass) in enumerate(bars):
    e=bars[b+1][0] if b+1<len(bars) else LEN
    d=e-s
    before_hit=e in [7.5,15,25.5,33,36]
    hold=d-(.31 if before_hit else .135)
    players('bass',s-.029,root,d-(.23 if before_hit else .09),bass*.186,0,swell=-.09)
    for j,n in enumerate(notes):
        players('strings',s-.165+j*.016,n,hold,st*[.075,.077,.066,.066,.043][j],
                [.09,.15,-.13,-.23,-.29][j],swell=.55 if m else .12)
        if vx and j in [1,2,3]:
            players('vox',s-.215+j*.042,n,hold,vx*.097,[-.08,.00,.14][j-1])
        if h and j in [0,1]:
            players('horns',s+.012*j,n,hold,h*.068,.12 if j==0 else -.10,swell=.38)
    # Low bowed figure punctuated at the phrase hinge. Vary the repeated
    # notes, accompaniment register and upper answer on every return.
    if m:
        for step in range(round(d*4)):
            a=step%10
            q=step*.25
            if before_hit and d-q<=.251:continue
            top=[0,1,2,1,0,2,1,2,3,1][a]
            n=notes[top]
            if a in [0,3,6]:n=root+12
            lv=m*[1,.54,.59,.8,.56,.72,.91,.46,.59,.55][a]
            players('motor',s+q-.008,n,.143 if a%3 else .18,lv*.143,(-.18 if a%2 else .19))
            if a in (1,4,7,9) and m>.6:
                u=notes[3 if a in [1,7] else 4]
                players('motor',s+q+.119,u,.093,m*.041,-.30)
    # Lower piano roll adds definition to each change of harmony
    if s!=33:
        felt(s,root+12,.091*bass,.07,1.28)
        for j,n in enumerate(notes[1:4]):
            felt(s+.030*j,n,.036*st,(-.16,.06,.25)[j],1.12)
log('orchestral beds')

# The upward fourth is first intimate, flies higher in the horns, then is
# answered by the tiny glass sound exactly as the star is cradled.
theme=[(0,57,.42),(.50,62,.43),(1.,64,.65),(1.75,65,.31),(2.125,64,.30),
       (2.5,60,.86),(3.5,62,1.18),(5,65,.67),(5.75,69,.54),(6.5,67,.70)]
earth=[(15,69,1.04),(16.25,72,.94),(17.5,70,1.10),(18.75,65,.85)]
summit=[(25.5,65,1.13),(26.75,69,.63),(27.5,67,.39),(28,72,1.23),
        (29.5,69,.70),(30.5,74,.76),(31.375,72,.31),(31.75,67,1.10)]
ending=[(36,57,.42),(36.50,62,.44),(37,64,.67),(37.75,65,.33),(38.125,64,.31),
        (38.50,60,.86),(39.5,62,1.18),(41,65,.84),(42,62,.85),
        (43,64,1.25),(44.5,60,.44),(45,62,1.27),(46.5,55,.78)]
for s,n,d in theme+ending:
    a=.96 if s<10 else .77
    felt(s,n,.216*a,-.10,1.20+d*.55,bus='lead')
    felt(s+.025,n+12,.085*a,.25,1.36+d*.63,True,'lead')
    if d>.6:players('strings',s-.10,n+12,d,.040*a,-.08,.18,.32)
for s,n,d in theme:
    # Clear heroic middle register under a broad octave answer
    t=s+7.5
    if t==12.5:n=65
    if t==13.25:n=67
    if t==14.0:n=64
    players('horns',t-.046,n,d+.023,.195,.01,.090,.19,swell=.05)
    players('strings',t-.076,n+12,d+.051,.066,-.19,.110,.28,swell=.18)
    felt(t,n+12,.064,.31,1.1,True,'lead')
for s,n,d in earth:
    players('vox',s-.18,n,d,.088,-.07,.30,.68,.14)
    felt(s,n,.105,.23,1.88,True,'lead')
    felt(s,n-12,.118,-.10,1.94,bus='lead')
for s,n,d in summit:
    players('strings',s-.053,n+12,d+.04,.081,-.16,.106,.32,swell=.10)
    players('horns',s-.032,n,d+.043,.225,.08,.092,.19,swell=.12)
    players('horns',s-.031,n-12,d+.03,.088,.15,.098,.21,swell=.19)
    felt(s,n,.101,-.09,1.2,bus='lead')
for s,n in [(20,45),(20.5,50),(21.,52),(21.5,53),(22.25,50),(23.,55),(23.75,60),(24.5,64)]:
    players('horns',s,n,.41,.101,-.12,.075,.225,.15)
    felt(s,n,.11,-.09,.92,bus='lead')
for s,notes,v,dt in [
    (1.,[69,74,76,81],.042,.077),(3.5,[65,69,72,74,77],.039,.084),
    (7.5,[62,69,74,77],.041,.093),(11,[65,69,72,74],.041,.094),
    (14.5,[64,67,72,76,79],.042,.09),(15.65,[81,79,76,72,69],.041,.124),
    (18.75,[65,70,74,77],.033,.16),(24.69,[55,60,64,67,72,76],.030,.099),
    (25.5,[65,69,72,74,77,81],.054,.085),(29.5,[81,79,77,72],.041,.124),
    (33.,[84,79,76,74,72,67,64,62,60,55,52,50],.068,.14),
    (35.86,[60,65,69,72,76,77,81],.054,.11),
    (38.5,[65,69,72,74,77],.044,.158),(41.48,[77,74,70,69,65],.045,.19),
    (43.25,[64,67,69,72,76],.036,.13),(46.5,[67,72,74,79],.033,.136)]:
    for j,n in enumerate(notes):
        felt(s+j*dt,n,v*(1-.54*j/len(notes)),.53*sin(j*1.64+s),1.56,True)
log('melody')

# Modal skin and wood transients. Impact length scales with head radius.
def drum(s,v,m=0,p=0):
    freq=[52.,79.,112.,157.][m]*R(.975,1.03)
    life=[1.6,1.05,.87,.64][m]
    t=times(life)
    y=np.zeros_like(t)
    for k,a,r in [(1.,1.,1.),(1.58,.52,1.43),(2.03,.45,1.67),(2.47,.25,2.3),
                  (3.38,.13,3.0),(4.24,.09,3.6),(6.36,.063,5.5),(9.1,.043,6.)]:
        y+=a*np.sin(2*pi*freq*k*(t+.0055*(1.-np.exp(-91*t))+.002*(1.-np.exp(-19*t)))+R(0,2*pi))*np.exp(-t*r*6./life)
    y+=.31*noise(t,1350+m*240,160)*np.exp(-t*31)
    y+=.16*noise(t,420,90)*np.exp(-t*11)
    y+=.1*noise(t,3800,750)*np.exp(-t*69)
    y*=ease(t/.0055)*ease((life-t)/.1)
    put('drums',y,s-.004,v*.415,p)
def strike(s,v,p):
    t=times(.57)
    y=noise(t,2280,340)*np.exp(-19*t)*.68+noise(t,7500,1400)*np.exp(-22*t)*.19
    y+=np.sin(2*pi*(193*t+.8*(1-np.exp(-50*t))))*np.exp(-22*t)
    y+=np.sin(2*pi*339*t)*np.exp(-34*t)*.63
    put('drums',y*ease(t/.004)*ease((.57-t)/.12),s,.22*v,p)
def sparkle(s,v,life,p):
    t=times(life*1.84)
    y=noise(t,8600,1750)*.38+noise(t,12000,6100)*.18
    y*=ease(t/.013)*np.exp(-t*4./life)*ease((t[-1]-t)/.11)
    put('drums',y,s,v*.091,p)
def impact(s,v):
    drum(s,v)
    drum(s+.031,v*.76,1,-.24)
    drum(s-.012,v*.48,2,.27)
    strike(s+.018,v*.75,-.15)
    sparkle(s-.011,v,3.6,.37)
    sparkle(s+.038,v*.77,3.1,-.4)
for s,v in [(1.,.78),(2.5,.67),(5.,.81),(7.5,1.21),(10.,.94),(12.5,.89),(15.,.73),
            (20.,.82),(21.5,.61),(23.,.71),(25.5,1.33),(28.,1.05),(30.5,1.21),
            (31.75,1.08),(36.,.82),(38.5,.53),(45.5,.65)]:
    impact(s,v)
for base,level in [(0,.47),(2.5,.7),(5,.81),(7.5,.94),(10,.96),(12.5,.89),
                   (25.5,1.04),(28,1.10),(30.5,1.12)]:
    for q,dyn,m in [(.375,.42,3),(.5,.58,2),(.75,.7,1),(1.,.78,2),(1.25,.24,3),
                    (1.5,.71,0),(1.75,.65,1),(2.,.79,2),(2.25,.48,3)]:
        if base+q<1.1 or (base in (5,12.5,30.5) and q>=2.): continue
        drum(base+q+R(-.009,.009),dyn*level,m,(.29 if m==3 else -.22 if m==2 else .07))
    if base>2:
        strike(base+1.003,level*.91,.11)
        strike(base+1.039,level*.62,-.18)
        if base not in (5,12.5,30.5):strike(base+2.014,level*.52,-.14)
        for j in range(10):
            sparkle(base+j*.25+.007,level*(.31 if j%2 else .18),.29,.26)
for s in [6.41,7.1,9.91,13.64,14.37,22.87,23.95,27.90,30.39,31.60,32.43]:
    for j in range(3):drum(s+.043*j,[.24,.29,.43][j],3-j,[-.30,.19,-.08][j])
for j in range(20):
    s=20.+j*.25
    drum(s,.18+.5*(j/19.)**1.3,1 if j%3 else 2,.24*sin(j*1.64))
    if j>8:
        drum(s+.125,.12+.29*(j/19.)**1.45,3,-.29*sin(j*1.39))
        if j%2==0:strike(s,.31+j*.019,.06)
log('drums')

# Design in key, quiet in the upper mids. Air comes through in moving
# stereo fields instead of a constant noise floor.
def passby(s,lead,tail,v,fc,pan=.58):
    t=times(lead+tail)
    z=t-lead
    width=ease(t/lead)*ease((lead+tail-t)/tail)
    near=np.exp(-np.abs(z)*7.)
    y=noise(t,fc*.64)*.44+noise(t,fc*1.42,fc*.42)*near*.48
    y+=.34*noise(t,fc*.31,40)
    arc=pan*np.tanh(z*4.)
    put('fx',y*v*width*(.57+.43*near),s-lead,1.,arc)
def turbine(s,d,n0,n1,v,p=0):
    t=times(d)
    f=hz(n0)*(hz(n1)/hz(n0))**ease(t/d)
    ph=np.cumsum(f*2*pi/SR,dtype=np.float64)
    y=np.sin(ph)+.45*np.sin(2*ph+.1)+.27*np.sin(3*ph-.2)+.14*np.sin(4*ph+.81)
    y+=noise(t,510)*.44
    env=ease(t/(d*.44))*ease((d-t)/(d*.55))
    put('fx',y*env,s,v,p)
def sparks(s,d,count,v):
    for j in range(count):
        t=times(R(.045,.105))
        y=noise(t,R(3000,6800),R(500,1800))*ease(t/.003)*np.exp(-t*102)*ease((t[-1]-t)/.021)
        put('fx',y,s+R(0,d),v*R(.4,1.),R(-.72,.72))
def heart(s,v):
    for offset,lvl,n in [(0,1.,38),(.19,.64,45)]:
        t=times(.47)
        phase=hz(n)*2*pi*(t+.008*(1-np.exp(-67*t)))
        y=(np.sin(phase)+.45*np.sin(2*phase)+.21*noise(t,310))*ease(t/.013)*np.exp(-t*15.)*ease((.47-t)/.14)
        put('fx',y,s+offset,v*lvl,.00)

for s,lv in [(0,.29),(1,.24),(33.36,.23),(34.50,.21),(35.43,.19),(41,.18),
             (42,.17),(43,.22),(44,.24),(45.5,.31),(47,.29)]:heart(s,lv)
sparks(46.5,4.5,83,.093)
passby(.94,.77,.67,.087,1300)
turbine(.49,1.26,45,62,.072)
for j in range(4): # alternating wing leaves
    s=3.13+j*.55
    passby(s,.36,.66,.063,1180+j*155,.70*(-1)**j)
    drum(s,.31,2,.41*(-1)**j)
    sparks(s,.37,8,.066)
passby(7.5,1.61,2.5,.17,1150)
turbine(6.22,1.86,33,50,.126)
turbine(7.34,2.04,47,26,.137)
sparks(7.35,.74,36,.086)
for j in range(8):
    passby(8.29+j*.43,.34,.54,.076,690+j*80,.76*(-1)**j)
passby(11.97,1.8,1.37,.115,1920,-.41)
passby(14.39,.95,.70,.085,890)
turbine(13.58,1.67,55,67,.062)
passby(18.93,2.72,1.62,.069,445,-.40)
turbine(18.15,3.14,41,26,.091)
for j in range(6):
    passby(21.5+j*.51,.46,.63,.045+j*.005,1200,.58*(-1)**j)
    sparks(21.5+j*.49,.23,6,.05)
turbine(22.15,3.25,36,60,.078)
passby(25.44,1.87,2.73,.19,1490)
turbine(25.36,1.62,57,29,.177)
sparks(25.48,1.88,43,.106)
for j in range(4):
    passby(26.36+j*1.5,.71,.98,.085,1010,.66*(-1)**j)
passby(32.87,1.56,.56,.125,1810,-.35)
turbine(32.90,1.71,72,48,.064,.27)
passby(35.56,2.52,.93,.075,1220)
sparks(35.41,.85,17,.060)
felt(35.50,84,.093,.14,1.24,True)
passby(36.,.50,1.80,.059,1100,-.54)
passby(41.2,.85,2.95,.041,780)
passby(45.47,2.42,1.15,.09,820,-.48)
turbine(44.97,1.48,62,38,.088)
felt(45.5,74,.071,-.26,1.94,True)
log('physical accents')

def smooth(a,seconds):
    # zero-phase circular B-spline envelope
    for _ in range(3):
        a=ndi.uniform_filter1d(a,max(1,int(seconds*SR)),mode='wrap')
    return a
def comp(a,threshold,ratio,window):
    v=np.sqrt(np.maximum(1.e-10,smooth(np.mean(a*a,axis=1),window)))
    g=(1+(v/amp(threshold))**2)**((1./ratio-1)*.5)
    return a*g[:,None]
def tone(a,hp,lp):
    return filter_(filter_(a,hp,'highpass',2,True),lp,'lowpass',2,True)

# level, high pass, low pass, send to concert hall, send to bright chamber
mix={
'strings':(.80,113,5900,.38,.12),'vox':(.74,142,4500,.46,.09),
'horns':(.87,106,5100,.33,.15),'bass':(.82,38,1750,.06,.03),
'keys':(1.08,105,6750,.39,.14),'lead':(1.34,108,6800,.34,.13),
'motor':(1.16,96,6750,.19,.13),'drums':(.95,39,10500,.13,.21),
'fx':(1.01,39,10000,.24,.08)}
dry=buf()
hall=buf()
chamber=buf()
for name,x in grp.items():
    lvl,hp,lp,to_hall,to_room=mix[name]
    y=tone(x,hp,lp)*lvl
    if name in ('fx','drums'):y=comp(y,-16,2.1,.046)
    if name in ('horns','strings'):y=comp(y,-15,1.65,.095)
    if name=='lead':
        hall+=np.roll(y[:,::-1],int(.375*SR),axis=0)*.16
        dry+=np.roll(y[:,::-1],int(.375*SR),axis=0)*.09
    dry+=y
    hall+=y*to_hall
    chamber+=y*to_room
    log('%9s    %5.1f rms    %5.1f peak'%(name,db(rms(y)),db(np.abs(y).max())))
grp.clear()

# Parametric stereo impulse responses with directional early reflections
# and a porous high-frequency ceiling. Circular convolution keeps the tail.
def room(x,rt60,pre,brite):
    t=times(rt60*1.35)
    y=buf()
    x=tone(x,164,7250)
    for ch in [0,1]:
        imp=rng.standard_normal(len(t),dtype=np.float32)
        h=filter_(imp,brite)
        ir=(h*np.exp(-(7/rt60)*t)+.34*(imp-h)*np.exp(-(13/rt60)*t))*ease(t/.044)
        ir/=np.linalg.norm(ir)
        for delay,g in [(.003,.22),(.017,.17),(.027,.16),(.049,.11),(.067,.106)]:
            ir[int((delay+R(-.002,.002))*SR)]+=g
        ir=np.roll(np.pad(ir,(0,N-len(ir))),round(pre*SR))
        y[:,ch]=np.fft.irfft(np.fft.rfft(x[:,ch]*.77+x[:,1-ch]*.23)*np.fft.rfft(ir))
    return y
master=dry+room(hall,3.45,.032,6450)+room(chamber,.88,.012,8500)
# Broad shelves bring out the glass attack and keep the string midrange open.
master+=.235*filter_(master,1140,'highpass',1,True)
master-=.135*filter_(master,[198,571],'band',1,True)
# Separate the foreground score from the scale reveal. Let the horizon
# breathe before the solar impact and the first return of the theme.
marks=[0,1,4,7.2,7.5,10,14,15,17.5,19.6,21,24.7,25.26,25.5,28,32.6,33,34.5,35.5,36,38.5,42,45.5,48]
ride=[.0,.45,-.45,-.4,.3,-.6,-.55,.20,-.65,-1.4,-.9,.25,-2.9,1.15,.7,1.19,-.3,-1.,-.4,.95,-.2,-1.,-.7,.0]
master*=10**(np.interp(times(LEN),marks,ride)[:,None].astype(np.float32)/20.)
master=tone(master,31,14100)
master=comp(master,-13,1.65,.31)
master=comp(master,-7,1.58,.044)
master-=np.mean(master,axis=0)
log('master rms',db(rms(master)),'peak',db(np.max(np.abs(master))))

def ff_run(x,options):
    p=sp.run(['ffmpeg','-hide_banner','-nostats','-f','f32le','-ar',str(SR),'-ac','2','-i','-',
              '-af',options,'-f','null','-'],input=np.ascontiguousarray(x,dtype='<f4').tobytes(),capture_output=True,check=True)
    return p.stderr.decode()
def measure(x):
    raw=ff_run(x,'ebur128=peak=true')
    summary=raw.rsplit('Summary:',1)[-1]
    grab=lambda key:float(re.search(key+r'\s*(-?\d+\.\d+)',summary).group(1))
    return grab('I:'),grab('Peak:'),grab('LRA:'),raw
# Gain is the same on both channels. A local maximum filter covers the
# entire attack, and all the envelope followers wrap around the seam.
def limit(x,gain):
    x=x*gain
    ceiling=amp(-1.85)
    pk=ndi.maximum_filter1d(np.max(np.abs(x),axis=1),int(.042*SR),mode='wrap')
    env=smooth(np.minimum(1.,ceiling/np.maximum(1.e-7,pk)),.012)
    return x*env[:,None]
LU,pk,_,_=measure(master)
target=-14.1
gain=amp(target-LU)
for i in range(4):
    out=limit(master,gain)
    LU,pk,LRA,raw=measure(out)
    log('gain %.3f, %.1f LUFS, %.1f dBTP, LRA %.1f'%(gain,LU,pk,LRA))
    if abs(LU-target)<.11:break
    gain*=amp(target-LU)
wav.write('score.wav',SR,out.astype(np.float32))
(report/'ebur128.txt').write_text(raw)
(report/'astats.txt').write_text(ff_run(out,'astats'))
f,px=ss.welch(out.T,fs=SR,nperseg=8192,noverlap=4096)
power=px.mean(axis=0)*(f[1]-f[0])
octaves={}
for mid in [63,125,250,500,1000,2000,4000,8000,16000]:
    octaves[str(mid)]=round(float(10*np.log10(np.sum(power[(f>=mid/sqrt(2))&(f<mid*sqrt(2))]))),1)
mono=out.mean(axis=1)
stats=dict(duration=LEN,sample_rate=SR,samples=N,channels=2,integrated_lufs=LU,true_peak_dbtp=pk,
    loudness_range_lu=LRA,mono_change_db=round(float(db(rms(mono)/rms(out))),3),
    correlation=round(float(np.corrcoef(*out.T)[0,1]),4),seam_max_delta=float(np.max(np.abs(out[0]-out[-1]))),
    p99_absolute_delta=float(np.quantile(np.abs(np.diff(out,axis=0)),.99)),
    max_dc_offset=float(np.max(np.abs(np.mean(out,axis=0,dtype=np.float64)))),octave_dbfs=octaves)
(report/'audio.json').write_text(json.dumps(stats,indent=2)+'\n')
log(stats)
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.colors import LinearSegmentedColormap
plt.rcParams.update({'figure.facecolor':'#081321','axes.facecolor':'#0d1d31',
                     'axes.edgecolor':'#24394d','xtick.color':'#a2bccc','ytick.color':'#a2bccc',
                     'text.color':'#d6e6ed','axes.labelcolor':'#c2d5e6','font.size':10})
fg='#ffbe61'
cool='#5ce0e8'
fig,(ax,bx,cx)=plt.subplots(3,1,figsize=(13,7),sharex=True,height_ratios=[1,1.2,2.4],constrained_layout=True)
fig.suptitle('SUNWARD     /     48 s     •     48 kHz stereo     •     %.1f LUFS     •     %.1f dBTP'%(LU,pk),fontweight='bold')
ac=mono.reshape(-1,480)
t=np.arange(len(ac))/100.
ax.fill_between(t,ac.min(axis=1),ac.max(axis=1),color=cool,lw=.25)
ax.set_ylim(-1,1)
ax.set_ylabel('Mono sum')
rec=re.findall(r't:\s*([0-9.]+).*?M:\s*(-?[.0-9]+)\s*S:\s*(-?[.0-9]+)',raw)
times=np.array(rec,float)
times[times[:,1]<-60,1]=np.nan
times[times[:,2]<-60,2]=np.nan
bx.plot(times[:,0],times[:,1],color=cool,lw=.72,alpha=.7,label='400 ms')
bx.plot(times[:,0],times[:,2],color=fg,lw=1.65,label='3 s')
bx.axhline(-14,ls=':',color='white',lw=.75,alpha=.6)
bx.set_ylim(-34,-4)
bx.set_ylabel('LUFS')
bx.legend(ncol=2,loc='lower left',frameon=False)
freq,t,spec=ss.spectrogram(mono,fs=SR,nperseg=2048,noverlap=1280,window='hann')
cmap=LinearSegmentedColormap.from_list('sky',['#081321','#122143','#235782','#2fb9be','#fff0bf','#ff9e32'])
cx.pcolormesh(t,freq[1:],10*np.log10(1.e-16+spec[1:]),cmap=cmap,vmin=-101,vmax=-39,shading='auto',rasterized=True)
cx.set_yscale('log')
cx.set_ylim(40,20000)
cx.set_yticks([63,125,250,500,1000,2000,4000,8000,16000],labels=['63','125','250','500','1k','2k','4k','8k','16k'])
cx.set_ylabel('Frequency (Hz)')
cx.set_xlabel('Time (s)')
cx.set_xlim(0,LEN)
cx.set_xticks(np.arange(0,49,2))
for x in (ax,bx,cx):
    for s in [7.5,15,20,25.5,33,36,41,45.5]:
        x.axvline(s,lw=.65,color='white',alpha=.32)
plt.savefig(report/'score.png',dpi=145)
log('done')
