"""Run our cross helper with in-memory files. Optional v5 playback verification."""
import os,sys,io,wave,struct
from pathlib import Path
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_ARM,UC_HOOK_INTR
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_R0
import numpy as np
from scipy.signal import firwin

elf=Path('tely-cross').read_bytes()
def simulate(files,fail=False):
    m=Uc(UC_ARCH_ARM,UC_MODE_ARM);m.mem_map(0x10000,0x400000)
    for i in range(struct.unpack_from('<H',elf,44)[0]):
        typ,off,va,_,size=struct.unpack_from('<5I',elf,struct.unpack_from('<I',elf,28)[0]+i*32)
        if typ==1 and size:m.mem_write(va,elf[off:off+size])
    m.reg_write(UC_ARM_REG_SP,0x400000)
    handles={};out={};log=bytearray();codes=[]
    def handler(u,n,d):
        a,b,c,nr=[m.reg_read(UC_ARM_REG_R0+i) for i in (0,1,2,7)]
        r=0
        if nr==1:codes.append(a);m.emu_stop();return
        if nr==5:
            name=bytes(m.mem_read(a,40)).split(b'\0')[0].decode()
            if b==0o4000:
                if name not in files:r=-2
            else:
                assert b==0o301 and c==0o600
                if name in files or name in out:r=-17
                else:out[name]=bytearray()
            if not r:r=7;handles[r]=[name,0]
        elif nr==19:
            assert c in (0,2) and b==0
            name=handles[a][0];r=0 if not c else len(files[name]);handles[a][1]=r
        elif nr==3:
            name,pos=handles[a];buf=files[name][pos:pos+min(8191,c)]
            r=len(buf);handles[a][1]+=r
            if r:m.mem_write(b,buf)
        elif nr==4:
            if a==1:r=c;log.extend(m.mem_read(b,c))
            elif fail:r=-28
            else:r=min(c,8191);out[handles[a][0]].extend(m.mem_read(b,r))
        elif nr==6:del handles[a]
        else:raise AssertionError(nr)
        m.reg_write(UC_ARM_REG_R0,r&0xffffffff)
    m.hook_add(UC_HOOK_INTR,handler)
    m.emu_start(struct.unpack_from('<I',elf,24)[0],0,count=400000000)
    assert len(codes)==1 and not handles,log
    return codes[0],{k:bytes(v) for k,v in out.items()}

def sample(rate):
    f=io.BytesIO()
    with wave.open(f,'wb') as w:
        w.setparams((2,2,rate,0,'NONE','NONE'))
        w.writeframes(np.random.default_rng(rate).integers(-497,498,(rate*5,2),dtype='<i2').tobytes())
    return f.getvalue()
def decode(w):return np.frombuffer(w[44:],dtype='<i2').reshape(-1,2).astype(np.int64)
def norm(x,t):
    peak=max(abs(x).max(),(t+63)//64)
    return np.sign(x)*np.floor(abs(x)*t/peak+.5).astype(np.int64)
def up(x):
    result=np.empty((3*len(x),2),dtype=np.int64)
    for k in range(2):
        result[:,k]=np.trunc(np.interp(np.arange(3*len(x)),3*np.arange(len(x)),x[:,k]))
    return result
def down(x):
    h=np.rint(firwin(63,6800,fs=48000)*32768).astype(np.int64)
    h[31]+=32768-h.sum()
    y=np.column_stack([np.convolve(col,h,'same')[::3] for col in x.T])
    return np.sign(y)*((abs(y)+16384)//32768)
def verify(files):
    rc,out=simulate(files);assert rc==0
    a=up(norm(decode(files[f16]),30000));d=norm(decode(files[f48]),16384)
    b=down(d);c=up(b)
    assert list(out)==['xa48.wav','xb16.wav','xc48.wav','xd48.wav']
    for name,y in zip(out,[a,b,c,d]):
        with wave.open(io.BytesIO(out[name]),'rb') as w:
            assert w.getnchannels()==2 and w.getsampwidth()==2
            assert w.getframerate()*5==w.getnframes()==len(y)
        np.testing.assert_array_equal(decode(out[name]),y)
        print(name,'verified; peak',abs(y).max())
    return out
f16='tely-mic16.wav';f48='tely-mic48.wav'
files={f16:sample(16000),f48:sample(48000)}
for bad in [{},{f16:files[f16]},dict(files,**{f16:files[f16][:-1]}),
            dict(files,**{f48:b'BAD!'+files[f48][4:]}),
            dict(files,**{f16:files[f16][:44]+bytes(320000)}),dict(files,**{'xa48.wav':b'keep'})]:
    assert simulate(bad)==(1,{})
assert simulate(files,True)[0]==1
print('7 guard checks passed')
out=verify(files)
if len(sys.argv)>1:
    files={f:(Path(sys.argv[1])/f).read_bytes() for f in (f16,f48)}
    out=verify(files)
if len(sys.argv)>2:
    # Use the unmodified v5 suite from the separately extracted v5 archive.
    import runpy
    os.chdir(sys.argv[2])
    check=runpy.run_path('test-arm.py')['check']
    for raw,flags,ref in [(files[f16],'--loud','xa48.wav'),(out['xa48.wav'],'','xa48.wav'),
                          (out['xb16.wav'],'','xc48.wav'),(out['xc48.wav'],'','xc48.wav'),
                          (files[f48],'--normalize','xd48.wav'),(out['xd48.wav'],'','xd48.wav')]:
        for level in (75,100):
            expected=np.trunc(decode(out[ref])*level/100).astype('<i2').tobytes()
            check('stock-cross-'+ref,'play clip.wav %d %s --gain 4'%(level,flags),0,raw,expected,84,12)
