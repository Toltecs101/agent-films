"""Decode the release, audit every frame and preserve review samples."""
import cv2, numpy as np, subprocess as sp, sys,os,json
from pathlib import Path
from PIL import Image
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
cv2.setNumThreads(1)
file='Sunward.mp4'
h=Path('review');h.mkdir(exist_ok=True)
s=h/'stills';s.mkdir(exist_ok=True)
probe=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-show_format','-of','json',file]))
(h/'ffprobe.json').write_text(json.dumps(probe,indent=2))
record=[];L=[];diff=[]
sheet=Image.new("RGB",(6*240,8*300))
clips=(0,1.9,5.77,7.8,9.77,12.72,15.67,18.63,20.88,24.26,26.9,28.72,31.22,33.5,35.8,38.62,42.3,45.58)
keeper={round(x*60) for x in clips}
proc=sp.Popen(['ffmpeg','-hide_banner','-loglevel','error','-xerror','-threads','5','-i',file,'-an','-filter_threads','2','-vf','scale=in_color_matrix=bt709,format=bgr24','-f','rawvideo','-'],stdout=sp.PIPE)
for a in range(2880):
 buf=proc.stdout.read(1080*1350*3)
 frame=np.frombuffer(buf,np.uint8).reshape(1350,1080,3)
 if a in keeper: cv2.imwrite(str(s/('%04d.png'%a)),frame,[cv2.IMWRITE_PNG_COMPRESSION,2])
 if a%60==0:
  small=cv2.resize(frame,(240,300),interpolation=cv2.INTER_AREA)
  sheet.paste(Image.fromarray(small[:,:,::-1]),((a//60%6)*240,(a//360)*300))
 if a in [0,120,2879]:
  cv2.imwrite(str(h/('phone_%04d.png'%a)),cv2.resize(frame,(432,540),interpolation=cv2.INTER_AREA))
 if not a: first=frame
 prevSmall=cv2.resize(frame,(216,270),interpolation=cv2.INTER_AREA)
 if a:diff.append(cv2.mean(cv2.absdiff(prev,prevSmall))[:3])
 prev=prevSmall
 b,g,r,_=cv2.mean(frame)
 L.append((.2126*r+.7152*g+.0722*b)/255)
 if a%6==0:
  hue,sat,val=cv2.split(cv2.cvtColor(frame,cv2.COLOR_BGR2HSV))
  hist=np.bincount(hue[(sat>=90)&(val>=64)]//15,minlength=12)
  record.append(dict(frame=a,second=a/60,active=int((hist>=.03*max(1,hist.sum())).sum()),brightness=round(cv2.mean(val)[0]/255,6),hues=hist.tolist()))
assert not proc.stdout.read(1)
assert proc.wait()==0
assert len(L)==2880
sheet.save(h/'contact.jpg',quality=92,subsampling=0)
join=cv2.hconcat([first,frame,cv2.convertScaleAbs(cv2.absdiff(first,frame),alpha=8)])
cv2.imwrite(str(h/'loop.jpg'),cv2.resize(join,(1296,540),interpolation=cv2.INTER_AREA))
D=np.array(diff).mean(axis=1)
stats=dict(frames=len(L),join_MAE=float(np.mean(cv2.mean(cv2.absdiff(first,frame))[:3])),adjacent_MAE_216_median=float(np.median(D)),largest_change_at_216=int(np.argmax(D)+1),max_luma_change=float(max(abs(np.diff(L)))),max_luma_frame=int(np.argmax(abs(np.diff(L)))+1),opening_bins=min(r['active'] for r in record[:50]),all_bins=min(r['active'] for r in record),opening_value=min(r['brightness'] for r in record[:50]),all_value=min(r['brightness'] for r in record),outliers=[r['second'] for r in record if r['active'] < (4 if r['second']<5 else 3) or r['brightness'] < (.28 if r['second']<5 else .12)])
print(json.dumps(stats,indent=2))
(h/'statistics.json').write_text(json.dumps(stats,indent=2))
(h/'colour.json').write_text(json.dumps(record,indent=1))
np.savetxt(h/'luma.csv',np.column_stack([np.arange(len(L))/60,L,np.r_[0,D]]),delimiter=',',header='seconds,Y709,small_RGB_change',fmt='%.7f')
fig,ax=plt.subplots(3,1,figsize=(13,6),sharex=True)
fig.set_facecolor('#0a1427')
for aa,y,col,label in zip(ax,[[r['active'] for r in record],L,D],['#54f4df','#ffbd68','#db8ef3'],['Occupied hue bins','Mean luma','Motion / frame']):
 aa.set_facecolor('#0a1427')
 aa.plot(np.arange(len(y))/(10 if len(y)==480 else 60),y,c=col,lw=1.15)
 aa.tick_params(colors='#c2cfe2',length=0)
 aa.spines[:].set_visible(False)
 aa.set_ylabel(label,color='white',fontsize=11)
 aa.set_xticks(np.arange(0,49,2))
 aa.grid(alpha=.12);aa.set_xlim(0,48);aa.set_ylim(bottom=0)
ax[0].set_title('SUNWARD    /    Encoded master    •    2,880 frames    •    60 fps',color='white',loc='left',fontsize=15,pad=17)
ax[-1].set_xlabel('Seconds',color='white')
fig.tight_layout();fig.savefig(h/'colour-and-luma.png',dpi=125)
