"""CPU test of our own ARM ELF only, with synthetic ALSA ioctls. Run from this directory."""
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_INTR
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_R0
from struct import pack,unpack_from,iter_unpack
from pathlib import Path
elf=Path('tely-sound').read_bytes()
def words(*v):return pack('<'+'I'*len(v),*v)
names=['SLIM_0_RX Channels','RX3 MIX1 INP1','RX5 MIX1 INP1','RX4 DSM MUX','RX6 DSM MUX',
       'RX3 Digital Volume','RX5 Digital Volume']+['LINEOUT%d Volume'%n for n in range(1,5)]+[
       'SLIMBUS_0_RX Audio Mixer MultiMedia1','HDMI Mixer MultiMedia1']
types=[['One','Two'],['ZERO','RX1','RX2'],['ZERO','RX1','RX2'],['CIC_OUT','DSM_INV'],
       ['CIC_OUT','DSM_INV'],124,124,12,12,12,12,1,1]
def check(case,args,expected,wav=None,reference=None,rx=72,line=8):
    m=Uc(UC_ARCH_ARM,UC_MODE_ARM);m.mem_map(0x10000,0x80000)
    for i in range(unpack_from('<H',elf,44)[0]):
        typ,off,va,_,size=unpack_from('<5I',elf,unpack_from('<I',elf,28)[0]+i*32)
        if typ==1:m.mem_write(va,elf[off:off+size])
    argv=['tely-sound']+args.split()
    m.reg_write(UC_ARM_REG_SP,0x5ff00)
    m.mem_write(0x5ff00,words(len(argv),*[0x60000+64*i for i in range(len(argv))],0))
    for i,s in enumerate(argv):m.mem_write(0x60000+64*i,s.encode()+b'\0')
    idle=0 if case.startswith('stock') else 10
    old=[int(case.startswith('stock')),0,0,0,0,84,84,idle,idle,idle,idle,0,int(case=='hdmi')]
    vals=old.copy();target=[1,1,2,1,1,rx,rx,line,line,line,line,1,0]
    changes=sum(a!=b for a,b in zip(old,target))
    log=bytearray();writes=[];pcm=bytearray();code=[];opened=[]
    def string(p):return bytes(m.mem_read(p,90)).split(b'\0')[0].decode()
    def u32(p):return unpack_from('<I',m.mem_read(p,4))[0]
    cursor=0;closed=[];micreads=[]
    card=0 if case=='mic-reversed' else 1
    def hook(u,n,d):
        nonlocal cursor
        a,b,c,nr=[m.reg_read(UC_ARM_REG_R0+i) for i in (0,1,2,7)]
        r=0
        if nr==1:code.append(a);m.emu_stop();return
        if args=='mic-info' and nr==5:
            assert b==0
            p=string(a)
            if p.endswith('/usbid'):
                r=10 if p=='/proc/asound/card%d/usbid'%card else -2
            else:
                assert p=='/dev/snd/controlC%d'%card and case!='mic-absent'
                r=11
        elif nr==3 and a==10:
            value=b'0000:0000\n' if case=='mic-absent' else b'0b6a:4d52\n'
            m.mem_write(b,value);r=len(value)
        elif nr==54 and a==11:
            assert b==0xc2c85512 and u32(c)==0 and u32(c+4)==2
            name=string(c+16);micreads.append(name)
            if case=='mic-error' and name=='Mic Capture Volume':r=-5
            else:m.mem_write(c+72,words(int(name.endswith('Switch') and case!='mic-muted')))
        elif nr==5 and string(a)=='clip.wav':
            assert b==0o4000 and not opened
            r=9 if wav is not None else -2
        elif nr==19:
            assert a==9 and c in (0,2)
            cursor=b+(len(wav) if c==2 else 0)
            r=cursor
        elif nr==3 and a==9:
            if case in ('io-fail','scan-fail') and cursor>=44+4096:r=-5
            else:
                chunk=wav[cursor:cursor+min(c,113 if case=='short-reads' else 8192)]
                if chunk:m.mem_write(b,chunk)
                r=len(chunk);cursor+=r
        elif nr==263:
            assert a==1
            m.mem_write(b,words(12,900000000) if not pcm else words(13,300000000))
        elif nr==176:
            assert b==8
            m.mem_write(a,words(2 if case=='interrupt' and len(pcm)>8192 else 0,0))
        elif nr==5:
            path=string(a);opened.append(path)
            r=['/proc/asound/pcm','/proc/asound/card0/pcm0p/sub0/status',
               '/dev/snd/controlC0','/dev/snd/pcmC0D0p'].index(path)+5
            if args.startswith('info'):assert b==0
            if r==8:
                assert vals==target and b==0o4001
                if case=='pcm-open':r=-16
        elif nr==3:
            assert a in (5,6)
            data=(b'00-00: USB Audio' if case=='usb' else b'00-00: MultiMedia1 (*) :  : playback 1 : capture 1\n') if a==5 else (b'state: RUNNING\n' if case=='busy' else b'closed\n')
            m.mem_write(b,data);r=len(data)
        elif nr==4:
            r=c
            if a==1:log.extend(m.mem_read(b,c))
            else:
                assert a==8 and c==2048 and vals==target
                if case=='xrun' and len(pcm)>2048:r=-32
                else:pcm.extend(m.mem_read(b,c))
        elif nr==54 and a==7:
            i=u32(c)-100
            if b==0xc1105511:
                if i<0:
                    assert u32(c+4)==2
                    i=names.index(string(c+16))
                t=types[i];m.mem_write(c,words(i+100))
                m.mem_write(c+64,words(3 if type(t)==list else (1 if t==1 else 2),3,1))
                if type(t)==list:
                    m.mem_write(c+80,words(len(t)))
                    m.mem_write(c+88,t[u32(c+84)].encode()+b'\0')
                else:m.mem_write(c+80,words(0,t))
                if case=='missing' and i==4:r=-2
            elif b==0xc2c85512:m.mem_write(c+72,words(vals[i]))
            else:
                assert b==0xc2c85513 and 0<=i<12
                x=u32(c+72);writes.append((i,x))
                if (case=='write-error' and i==6) or (case=='line-error' and i==9):r=-22
                else:vals[i]=x
        elif nr==54 and a==8:
            assert b in (0xc25c4111,0x4140,0x4143)
            if b==0xc25c4111:
                assert [u32(c+i) for i in (4,36,68,512)]==[8,4,1,0xffffffff]
                assert [u32(c+260+12*j) for j in (0,1,2,3,5,7)]==[16,32,2,48000,512,8]
                m.mem_write(c+368,words(4096))
                if case=='params':r=-22
        elif nr==168:
            if case!='timeout':m.mem_write(a+6,b'\4\0');r=1
        elif nr==6:closed.append(a)
        elif nr in (162,175):pass
        else:raise AssertionError((nr,a,b))
        m.reg_write(UC_ARM_REG_R0,r&0xffffffff)
    m.hook_add(UC_HOOK_INTR,hook);m.emu_start(unpack_from('<I',elf,24)[0],0,count=650000000)
    assert code==[expected],(case,code,log)
    assert vals==old
    if args=='mic-info':
        assert not writes and not pcm
        if case=='mic-absent':assert not micreads
        else:
            assert micreads==['Mic Capture Switch','Mic Capture Volume'] and 11 in closed
            assert (b'(muted)' if case=='mic-muted' else b'(capture enabled)') in log
    if args.startswith('info') and expected==0:
        assert ('RX3/5=%d LINEOUT1-4=%d'%(rx,line)).encode() in log
        assert not writes and not pcm
    if case=='line-error':assert writes and not pcm and b'Mixer rollback checked' in log
    if case in ('usb','hdmi','busy','bad','info','missing'):
        assert not writes and not pcm and '/dev/snd/pcmC0D0p' not in opened
    if wav is not None:assert 9 in closed
    if case in ('invalid-wav','no-file','bad-play','bad-gain','scan-fail','silent'):
        assert not opened and not writes and not pcm
    if case in ('interrupt','io-fail'):assert len(writes)==2*changes and pcm
    if reference is not None:
        assert len(writes)==2*changes and b'end of WAV' in log
        assert b'elapsed ms incl. padding=400' in log
        assert ('Audio periods=%d '%((len(reference)+2047)//2048)).encode() in log
        if '--normalize' in args or '--loud' in args:assert b'Normalize: input peak' in log
        if '--lowpass' in args:
            assert b'Low-pass clipped samples=' in log
            if case.startswith('stock-real'):assert b'Low-pass clipped samples=0\n' in log
        tail=(-len(reference))%2048+8192
        assert pcm==bytes(6144)+reference+bytes(tail),case
    if expected==0 and args.startswith('beep'):
        parts=args.split(' --gain')[0].split()
        hz,ms=(660,160) if len(parts)==1 else map(int,parts[1:3])
        peak=1024 if len(parts)<4 else 32767*int(parts[3])//100
        pairs=list(iter_unpack('<hh',pcm));assert all(a==b for a,b in pairs)
        samples=[a for a,b in pairs];tone=samples[1536:1536+ms*48]
        assert not any(samples[:1536]+samples[1536+ms*48:])
        assert peak*0.975<=max(map(abs,tone))<=peak and not tone[0] and not tone[-1]
        assert abs(sum(a<=0<b for a,b in zip(tone,tone[1:]))-ms*hz/1000)<=1
        assert len(writes)==2*changes
    print(case,args,'PASS, status',expected,'mixer writes',len(writes),'PCM bytes',len(pcm))
check('info','info',0)
for case in ('mic','mic-reversed','mic-muted','mic-error','mic-absent'):
    check(case,'mic-info',int(case in ('mic-error','mic-absent')))
for args in ('beep','beep 220 50','beep 880 150','beep 1600 500'):check('ok',args,0)
for case in ('usb','busy','hdmi','missing','write-error','pcm-open','params','timeout','xrun'):check(case,'beep',1)
for args in ('beep 0 100','beep 999 501','beep 440','bad'):check('bad',args,2)

# Independently generate and resample integer PCM vectors. Include full scale
# endpoints, unequal channels, partial periods and transitions between reads.
def chunk(tag,b):
    return tag+words(len(b))+b+bytes(len(b)%2)
def riff(*chunks):
    body=b'WAVE'+b''.join(chunks)
    return b'RIFF'+words(len(body))+body
def fmt(rate,ch,width,kind=1):
    return pack('<HHIIHH',kind,ch,rate,rate*ch*width,ch*width,width*8)
def make(rate,ch,width,n,level,ext=False):
    hdr=fmt(rate,ch,width,65534 if ext else 1)
    if ext:hdr+=pack('<HHI',22,width*8,3)+bytes.fromhex('0100000000001000800000aa00389b71')
    data=bytearray();source=[]
    for j in range(n):
        pair=[]
        for k in range(ch):
            x=[-32768,32767,-4321,0,10009,1,-1,24310][(j+3*k)%8]
            if width==1:
                data.append((x+32768)//256);x=x//256*256
            else:data+=int(x*(1<<(8*width-16))).to_bytes(width,'little',signed=True)
            pair.append(x)
        source.append((pair[0],pair[-1]))
    wav=riff(chunk(b'JUNK',b'abc'),chunk(b'fmt ',hdr),chunk(b'LIST',b'INFO'),
             chunk(b'data',data),chunk(b'fact',words(n)))
    out=bytearray()
    for i in range((48000*n+rate-1)//rate):
        a,t=divmod(i*rate,48000);b=min(a+1,n-1)
        for k in range(2):
            x=int((source[a][k]*(48000-t)+source[b][k]*t)/48000)
            out+=pack('<h',int(x*level/100))
    return wav,out
for rate,ch,width,n,lev in [(48000,2,2,4097,10),(16000,2,2,2577,25),
        (44100,2,3,5000,100),(8000,1,1,203,50),(22050,1,2,2048,25),
        (32000,1,4,1666,75),(48000,2,4,512,1),(11025,2,1,1,10),
        (24000,2,3,1111,30),(12000,1,2,333,100)]:
    wav,out=make(rate,ch,width,n,lev,ext=(rate==24000))
    check('short-reads' if rate==44100 else 'wav-%d'%rate,
          'play clip.wav'+('' if lev==10 else ' '+str(lev)),0,wav,out)
validfmt=chunk(b'fmt ',fmt(48000,2,2))
data=chunk(b'data',bytes(16000))
valid=riff(validfmt,data)
for case in ['io-fail','interrupt','usb','busy','hdmi','missing','pcm-open','params','timeout','xrun','write-error']:
    check(case,'play clip.wav',1,valid)
for bad in [b'',b'x'*54,valid[:-1],riff(validfmt,data,data),riff(validfmt),
            riff(validfmt,chunk(b'data',b'')),riff(validfmt,chunk(b'data',b'abc')),
            riff(validfmt,b'JUNK'+words(0xffffffff)),riff(data),
            riff(chunk(b'fmt ',fmt(48000,2,4,3)),data),riff(chunk(b'fmt ',fmt(96000,2,2)),data),
            riff(chunk(b'fmt ',fmt(48000,6,2)),data),riff(validfmt,validfmt,data),
            riff(chunk(b'fmt ',fmt(48000,2,2,0xfffe)),data),
            riff(chunk(b'fmt ',fmt(48000,2,2)[:8]+words(1)+pack('<HH',4,16)),data)]:
    check('invalid-wav','play clip.wav',1,bad)
for args in ['play','play clip.wav 0','play clip.wav 101','play clip.wav loud','play clip.wav 5 more']:
    check('bad-play',args,2)
check('no-file','play clip.wav',1)
check('odd-final','play clip.wav 100',0, riff(chunk(b'fmt ',fmt(48000,1,1)),b'data'+words(1)+b'\xff'),pack('<hh',32512,32512))

# Two short, faded notes for the supplied 16 kHz mono test fixture.
from math import sin,pi
notes=[round(18000*sin(2*pi*(523.25 if i<3200 else 659.25)*i/16000)
             *min(1,(i%3200)/240,(3199-i%3200)/640)) for i in range(6400)]
demo=riff(chunk(b'fmt ',fmt(16000,1,2)),chunk(b'data',pack('<6400h',*notes)))
sample=Path('chime.wav')
if not sample.exists():sample.write_bytes(demo)
assert sample.read_bytes()==demo
ref=bytearray()
for i,x in enumerate(notes):
    y=notes[min(i+1,len(notes)-1)]
    for j in range(3):
        v=int(int(((3-j)*x+j*y)/3)/10);ref+=pack('<hh',v,v)
check('bundled-chime','play clip.wav',0,demo,ref)
ref100=bytearray()
for i,x in enumerate(notes):
    y=notes[min(i+1,len(notes)-1)]
    for j in range(3):
        v=int(((3-j)*x+j*y)/3);ref100+=pack('<hh',v,v)
for preset,(rx,line) in enumerate([(72,8),(78,8),(84,8),(84,10),(84,12)]):
    suffix=' --gain '+str(preset)
    check('stock-info','info'+suffix,0,rx=rx,line=line)
    check('stock-play','play clip.wav 100'+suffix,0,demo,ref100,rx,line)
    check('stock-beep','beep 880 200 10'+suffix,0,rx=rx,line=line)
check('beep-peak','beep 440 100 100',0)
check('beep-min','beep 880 100 1',0)
check('stock-default','beep --gain 1',0,rx=78)
check('stock-default','play clip.wav --gain 1',0,demo,ref,78,8)
for case in ('xrun','hdmi','busy','interrupt','line-error','pcm-open'):
    check(case,'play clip.wav 100 --gain 4',1,demo,rx=84,line=12)
for bad in ['beep 440 100 0','beep 440 100 101','beep 440 100 xx','info --gain -1',
            'play clip.wav 100 --gain 5','beep --gain 01','play clip.wav --gain x',
            'beep --gain','beep 440 100 5 --gain 3 --gain 4']:
    check('bad-gain',bad,2)

# Stereo-linked peak scan, the originally observed input peaks, silence,
# negative full scale, gain cap, optional flag order and rollback.
for peak in [1,255,256,497,5979,32768]:
    raw=[0,0,33 if peak>33 else 0,-peak//2]*700+[peak//3,-peak]
    fmt16='<%dh'%len(raw)
    wav=riff(validfmt,chunk(b'data',pack(fmt16,*raw)))
    den=max(256,peak)
    values=[(-1 if x<0 else 1)*((abs(x)*16384+den//2)//den) for x in raw]
    for level in [50,100]:
        reference=pack(fmt16,*(int(x*level/100) for x in values))
        flags='--normalize --gain 4' if level==50 else '--gain 4 --normalize'
        check('stock-normalize','play clip.wav %d %s'%(level,flags),0,wav,reference,84,12)
check('silent','play clip.wav --normalize',1,valid)
check('scan-fail','play clip.wav --normalize',1,valid)
for args in ['beep --normalize','info --normalize','play --normalize','play clip.wav --normalize --normalize']:
    check('bad-play',args,2)
for c in ['hdmi','busy','interrupt','xrun','line-error']:
    check(c,'play clip.wav 50 --normalize --gain 4',1,demo,rx=84,line=12)

# v5: compare actual ARM PCM to direct, non-ring-buffer convolution.
def render(samples,rate,flags,level):
    peak=max(abs(v) for pair in samples for v in pair)
    target=30000 if '--loud' in flags else 16384 if '--normalize' in flags else 0
    den=max(peak,(target+63)//64)
    if target:
        def scale(z):return (-1 if z<0 else 1)*int(abs(z)*target/den+0.5)
        samples=[(scale(a),scale(b)) for a,b in samples]
    frames=[]
    for i in range((len(samples)*48000+rate-1)//rate):
        a,t=divmod(i*rate,48000);b=min(a+1,len(samples)-1)
        l,r=[int(int((x*(48000-t)+y*t)/48000)*level/100) for x,y in zip(samples[a],samples[b])]
        if '--mono' in flags:l=r=int((l+r)/2)
        if '--left' in flags:r=l
        if '--right' in flags:l=r
        frames.append((l,r))
    if '--lowpass' in flags:
        from math import cos
        h=[(.15 if i==0 else sin(.15*pi*i)/(pi*i))*(.54+.46*cos(pi*i/20)) for i in range(-20,21)]
        h=[round(32768*x/sum(h)) for x in h];h[20]+=32768-sum(h)
        padded=[(0,0)]*40+frames+[(0,0)]*40
        def sat(x):return min(32767,max(-32768,int(x/32768+(.5 if x>=0 else -.5))))
        frames=[tuple(sat(sum(y*p[k] for y,p in zip(h,padded[i:i+41]))) for k in range(2))
                for i in range(len(frames)+40)]
    return b''.join(pack('<hh',*p) for p in frames)
def compare(name,raw,rate,flags,level):
    samples=list(iter_unpack('<hh',raw[44:]))
    ref=render(samples,rate,flags,level)
    check(name,'play clip.wav %d %s --gain 4'%(level,flags),0,raw,ref,84,12)
for n,peak,rate in [(1,1,48000),(512,468,48000),(1022,469,16000),(2137,32768,48000)]:
    frames=[(-peak if j%8<4 else peak-1,(j*17%peak)-peak//2) for j in range(n)]
    raw=riff(chunk(b'fmt ',fmt(rate,2,2)),chunk(b'data',b''.join(pack('<hh',*p) for p in frames)))
    for flags in ['--mono','--left','--right','--loud','--lowpass','--mono --lowpass --normalize','--loud --right --lowpass']:
        compare('stock-process',raw,rate,flags,100)
for bad in ['info --mono','beep --lowpass','play clip.wav --normalize --loud','play clip.wav --left --right',
            'play clip.wav --mono --left','play clip.wav --lowpass --lowpass','play clip.wav --loud --loud']:
    check('bad-play',bad,2)
check('silent','play clip.wav --loud',1,valid)
for case in ['interrupt','xrun','busy','line-error']:
    check(case,'play clip.wav 70 --lowpass --loud --mono --gain 4',1,demo,rx=84,line=12)

# Optional: independently generated gain-only reference copies and original
# input files in a user-specified directory. Audio is not distributed.
import os
if os.getenv('TELY_REFERENCE_DIR'):
    d=Path(os.environ['TELY_REFERENCE_DIR'])
    for rate in (16,48):
        raw=(d/('tely-mic%d.wav'%rate)).read_bytes()
        comp=(d/('tely-mic%d-level-check.wav'%rate)).read_bytes()
        assert len(raw)==len(comp)==44+rate*20000
        decoded=list(iter_unpack('<hh',comp[44:]))
        stride=48//rate
        for level in (50,100):
            ref=bytearray()
            for i,a in enumerate(decoded):
                b=decoded[min(i+1,len(decoded)-1)]
                for t in range(stride):
                    pair=[int(int((x*(stride-t)+y*t)/stride)*level/100) for x,y in zip(a,b)]
                    ref+=pack('<hh',*pair)
            check('stock-real-%dk'%rate,'play clip.wav %d --normalize --gain 4'%level,0,raw,ref,84,12)
        for flags,level in ([('--loud',75),('--loud',100)] if rate==16 else
            [('--normalize --mono',100),('--normalize --lowpass',100),('--normalize --mono --lowpass',100),
             ('--normalize --left',100),('--normalize --right',100)]):
            compare('stock-real-%dk'%rate,raw,rate*1000,flags,level)
