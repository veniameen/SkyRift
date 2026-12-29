"""Make a 20 s loop from the silent -RiftFilmTake 30 Hz recording."""
import subprocess as sp
import sys,json
from pathlib import Path
src=Path(sys.argv[1]).resolve()
out=Path(sys.argv[2]).resolve()
out.mkdir(parents=True,exist_ok=True)
shots=[(156,218),(238,326),(367,536),(633,683),(731,862),(61,155)]
assert sum(y-x+1 for x,y in shots)==600 and shots[-1][1]+1==shots[0][0]
def probe(p):
    d=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',p]))
    assert len(d['streams'])==1
    v=d['streams'][0]
    assert v['codec_name']=='h264' and v['pix_fmt']=='yuv420p' and v['avg_frame_rate']=='30/1'
    return v
assert int(probe(src)['nb_frames'])==920
def run(*a):
    sp.run(['ffmpeg','-v','error','-nostdin','-n',*a],check=True)
run('-ss','5.2','-i',src,'-frames:v','1','-pix_fmt','yuvj420p','-q:v','2','-map_metadata','-1',out/'SkyRift-poster.jpg')
def cut(seg):
    return "select='"+'+'.join('between(n,%d,%d)'%(a,b) for a,b in seg)+"',setpts=N/(30*TB)"
graph="[0:v]"+cut(shots[:-1])+"[story];[1:v]"+cut(shots[-1:])+"[lead];[story][lead]concat=n=2:v=1:a=0,fps=30,setpts=N/(30*TB),setsar=1"
for name,w,crf,cap in [('SkyRift-web.mp4',1280,21,3300),('SkyRift-showreel-1080p.mp4',1920,16,18500)]:
    path=out/name
    run('-threads','3','-i',src,'-threads','2','-i',src,'-filter_complex_threads','2',
        '-filter_complex',graph+(',scale=1280:720:flags=lanczos' if w==1280 else '')+'[video]',
        '-map','[video]','-an','-map_metadata','-1','-c:v','libx264','-preset','medium','-threads','5',
        '-crf',str(crf),'-maxrate',str(cap)+'k','-bufsize',str(2*cap)+'k','-g','60',
        '-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
        '-movflags','+faststart',path)
    v=probe(path)
    print(path.name,path.stat().st_size,v['nb_frames'],v['duration'],flush=True)
    assert int(v['nb_frames'])==600 and v['width']==w and float(v['duration'])==20
    assert b'moov' in path.open('rb').read(256)
    run('-xerror','-threads','3','-i',path,'-f','null','-')
