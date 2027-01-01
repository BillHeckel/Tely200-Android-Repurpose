/* Tely 200 internal speaker probe. No libc. Linux 3.4 ARM EABI.
 * Standalone implementation based on stock test 11 and APQ8064 ALSA ABI. */
typedef unsigned int U;
typedef unsigned char B;
static inline long sys(long nr,long a,long b,long c,long d,long e,long f){
    register long r0 asm("r0")=a,r1 asm("r1")=b,r2 asm("r2")=c;
    register long r3 asm("r3")=d,r4 asm("r4")=e,r5 asm("r5")=f,r7 asm("r7")=nr;
    asm volatile("svc 0":"+r"(r0):"r"(r1),"r"(r2),"r"(r3),"r"(r4),"r"(r5),"r"(r7):"cc","memory");
    return r0;
}
#define sc(n,a,b,c) sys(n,(long)(a),(long)(b),(long)(c),0,0,0)
#define ctl(fd,cmd,p) sc(54,fd,cmd,p)
#define closefd(fd) sc(6,fd,0,0)
static void zero(void *p,U n){B *s=p;while(n--)*s++=0;}
static int eq(const char *x,const char *y){while(*x && *x==*y){x++;y++;}return *x==*y;}
static char *add(char *s,const char *t){while(*t)*s++=*t++;*s=0;return s;}
static char *digits(char *s,U n){if(n>=10)s=digits(s,n/10);*s++='0'+n%10;*s=0;return s;}
static int sendall(int fd,const void *p,U n){
    const B *b=p;
    while(n){int r=sc(4,fd,b,n);if(r==-4)continue;if(r<=0)return r?r:-5;b+=r;n-=r;}
    return 0;
}
static void say(const char *s){U n=0;while(s[n])n++;sendall(1,s,n);}
static void num(U n){char a[12];digits(a,n);say(a);}
static int err(const char *s,int r){
    say(s);say(" errno=");num(-r);
    if(r==-13)say(" (permission denied; check adb shell id)");
    if(r==-16)say(" (busy; audio device in use)");
    say("\n");return -1;
}

/* 32-bit ARM Linux 3.4 ALSA ABI, no system library dependencies. */
typedef struct { U min,max,flags; } Interval;
typedef struct {
    U flags, masks[8][8];
    Interval it[21];
    U rmask,cmask,info,msbits,rate_num,rate_den,fifo;
    B reserved[64];
} Params;
typedef char hwsize[sizeof(Params)==604?1:-1];
#define HW_PARAMS 0xc25c4111U
#define PREPARE 0x4140
#define START 0x4142
#define DROP 0x4143
static void exact(Params *p,U index,U v){
    Interval *it=&p->it[index-8];it->min=v;it->max=v;it->flags=4;
}
static int setup(int fd,U rate){
    Params p;zero(&p,sizeof(p));
    p.masks[0][0]=1U<<3; /* RW_INTERLEAVED */
    p.masks[1][0]=1U<<2; /* S16_LE */
    p.masks[2][0]=1;     /* standard subformat */
    for(U j=0;j<12;j++)p.it[j].max=~0U;
    exact(&p,8,16);exact(&p,9,32);exact(&p,10,2);exact(&p,11,rate);
    exact(&p,13,512); /* QDSP: 2048 bytes */
    exact(&p,15,8);
    p.rmask=~0U;
    int r=ctl(fd,HW_PARAMS,&p);
    if(r<0)return err("HW_PARAMS",r);
    if(p.it[5].min!=512||p.it[2].min!=2||p.it[3].min!=rate||p.masks[1][0]!=4){
        say("Unexpected audio parameters. Stopping.\n");return -1;
    }
    say("S16_LE stereo Hz=");num(rate);say(" period frames=");num(p.it[5].min);
    say(" buffer frames=");num(p.it[9].min);say("\n");
    r=ctl(fd,PREPARE,0);if(r<0)return err("PREPARE",r);
    return 0;
}

typedef struct {U numid,iface,device,sub;char name[44];U index;} Id;
typedef struct {Id id; U type,access,count,owner; union {
    struct {int lo,hi,step;} i;
    struct {U items,item;char name[64];} e;
    B pad[128];} u; B extra[64];} Info;
typedef struct {Id id;U indirect,pad;int vals[128];B extra[128];} Value;
typedef char sizes[(sizeof(Info)==272 && sizeof(Value)==712)?1:-1];
#define INFO 0xc1105511U
#define READ 0xc2c85512U
#define WRITE 0xc2c85513U
typedef struct {const char *name,*option;int max,target,old,changed;U id;} Control;
/* Route last so it is disconnected first on rollback. Use reduced gains.
 * No board GPIO writes. No calls into proprietary libraries. */
#define C(n,m,t) {n,0,m,t,0,0,0}
#define E(n,s) {n,s,0,0,0,0,0}
static Control controls[]={
    E("SLIM_0_RX Channels","Two"),
    E("RX3 MIX1 INP1","RX1"), E("RX5 MIX1 INP1","RX2"),
    E("RX4 DSM MUX","DSM_INV"), E("RX6 DSM MUX","DSM_INV"),
    C("RX3 Digital Volume",124,72), C("RX5 Digital Volume",124,72),
    C("LINEOUT1 Volume",12,8), C("LINEOUT2 Volume",12,8),
    C("LINEOUT3 Volume",12,8), C("LINEOUT4 Volume",12,8),
    C("SLIMBUS_0_RX Audio Mixer MultiMedia1",1,1)
};
#define N ((int)(sizeof(controls)/sizeof(controls[0])))
/* Raw controls, not dB or perceived loudness. Never exceed the idle RX
 * value observed on stock. Keep levels local to one playback transaction. */
static U gain;
static void select_gain(void){
    static const B rx[]={72,78,84,84,84},line[]={8,8,8,10,12};
    for(int i=0;i<N;i++){
        Control *c=&controls[i];
        if(eq(c->name,"RX3 Digital Volume")||eq(c->name,"RX5 Digital Volume"))
            c->target=rx[gain];
        if(c->max==12)c->target=line[gain];
    }
    say("Gain preset ");num(gain);say(": RX3/5=");num(rx[gain]);
    say(" LINEOUT1-4=");num(line[gain]);say(" (raw targets)\n");
}
static int transfer(int fd,Control *c,int write,int x){
    Value v;zero(&v,sizeof v);v.id.numid=c->id;v.vals[0]=x;
    int r=ctl(fd,write?WRITE:READ,&v);
    if(r<0)return err(write?" mixer write":" mixer read",r);
    return write?0:v.vals[0];
}
static int inspect(int fd,Control *c){
    Info f;zero(&f,sizeof f);f.id.iface=2;add(f.id.name,c->name);
    say(c->name);say(": ");
    int r=ctl(fd,INFO,&f);
    if(r<0)return err("info",r);
    c->id=f.id.numid;
    if(!c->id||f.count!=1||(f.access&3)!=3||(f.access&0x300)){
        say("control unavailable or not scalar RW\n");return -1;
    }
    int old=transfer(fd,c,0,0);
    if(old<0){say("invalid current value\n");return -1;}
    c->old=old;say("raw=");num(old);
    if(c->option){
        if(f.type!=3||f.u.e.items>128||(U)old>=f.u.e.items){say(" unexpected enum\n");return -1;}
        U items=f.u.e.items;c->target=-1;
        for(U j=0;j<items;j++){
            zero(&f,sizeof f);f.id.numid=c->id;f.u.e.item=j;
            r=ctl(fd,INFO,&f);if(r<0)return err(" enum",r);
            f.u.e.name[63]=0;
            if(j==(U)old){say(" ");say(f.u.e.name);}
            if(eq(f.u.e.name,c->option))c->target=j;
        }
        say(" -> ");say(c->option);
        if(c->target<0){say(" (missing)\n");return -1;}
    }else{
        say(" max=");num(f.u.i.hi);
        if((f.type!=2&&!(f.type==1&&c->max==1))||f.u.i.lo!=0||f.u.i.hi!=c->max||old>c->max){
            say(" unexpected range/type\n");return -1;}
        say(" -> ");num(c->target);
    }
    say("\n");return 0;
}
static int apply(int fd){
    for(int i=0;i<N;i++){
        Control *c=controls+i;
        if(transfer(fd,c,0,0)!=c->old){say("Mixer changed: ");say(c->name);say("\n");return -1;}
        if(c->old==c->target)continue;
        c->changed=1;
        if(transfer(fd,c,1,c->target)<0||transfer(fd,c,0,0)!=c->target){
            say("Cannot set ");say(c->name);say("\n");return -1;}
    }
    return 0;
}
static int restore(int fd){
    int fail=0;
    for(int i=N-1;i>=0;i--){
        Control *c=controls+i;if(!c->changed)continue;
        int now=transfer(fd,c,0,0);if(now==c->old)continue;
        if(now!=c->target||transfer(fd,c,1,c->old)<0||transfer(fd,c,0,0)!=c->old){
            say("Check manually (changed or restore failed): ");say(c->name);say("\n");fail=1;
        }
    }
    if(!fail)say("Mixer rollback checked.\n");
    return fail;
}
static int readfile(const char *path,char *s,U cap){
    int fd=sc(5,path,0,0);if(fd<0)return err(path,fd);
    int n=sc(3,fd,s,cap-1);closefd(fd);
    if(n<0)return err(path,n);
    s[n]=0;return 0;
}
static int begins(const char *s,const char *t){while(*t)if(*s++!=*t++)return 0;return 1;}
/* Query the two single-value controls observed on this MAX64380. Use
 * ELEM_READ by name only: no INFO range probing, no mixer or PCM writes. */
static int micinfo(void){
    char path[64],id[32];
    for(U i=0;i<32;i++){
        add(digits(add(path,"/proc/asound/card"),i),"/usbid");
        int f=sc(5,path,0,0);
        if(f<0)continue;
        int n=sc(3,f,id,sizeof(id)-1);closefd(f);
        if(n<=0)continue;
        id[n]=0;if(id[n-1]=='\n')id[n-1]=0;
        if(!eq(id,"0b6a:4d52"))continue;
        digits(add(path,"/dev/snd/controlC"),i);
        say("MAX64380 0b6a:4d52 read only: ");say(path);say("\n");
        f=sc(5,path,0,0);
        if(f<0){err(path,f);return 1;}
        int failed=0;
        for(int k=0;k<2;k++){
            Value v;zero(&v,sizeof v);v.id.iface=2;
            add(v.id.name,k?"Mic Capture Volume":"Mic Capture Switch");
            say(v.id.name);say(": ");
            int r=ctl(f,READ,&v);
            if(r<0){err("ELEM_READ",r);failed=1;continue;}
            int x=v.vals[0];say("ALSA value=");
            if(x<0)say("-");
            num(x<0?0U-(U)x:(U)x);
            if(!k&&(x==0||x==1))say(x?" (capture enabled)":" (muted)");
            if(k)say(" (relative index, not dB)");
            say("\n");
        }
        closefd(f);return failed;
    }
    say("No readable MAX64380 card with USB ID 0b6a:4d52.\n");return 1;
}
static int guard(void){
    char s[4096];
    if(readfile("/proc/asound/pcm",s,sizeof s))return -1;
    if(!begins(s,"00-00: MultiMedia1 ")){say("Expected stock MultiMedia1 on card 0 device 0. Stop.\n");return -1;}
    if(readfile("/proc/asound/card0/pcm0p/sub0/status",s,sizeof s))return -1;
    say("MultiMedia1 playback: ");say(s);
    return !begins(s,"closed");
}
static void pausems(U ms){U ts[2]={0,ms*1000000};sc(162,ts,0,0);}
static int period(int fd,const short *buf){
    struct {int fd;short events,revents;} p={fd,4,0};
    int r=sc(168,&p,1,750);
    if(r<0)return err("poll",r);
    if(!r||!(p.revents&4)||(p.revents&0x38)){say("Playback timeout or PCM error\n");return -1;}
    r=sc(4,fd,buf,2048);
    if(r<0)return err("PCM write",r);
    if(r!=2048){say("Short DSP period\n");return -1;}
    return 0;
}

/* RIFF/WAVE reader: one PCM data chunk, seekable files <2 GiB.
 * An input cache holds whole frames, never the whole track. */
typedef struct {
    int fd; U rate,channels,width,align,left,at,used,start,peak,target,mode,filter;
    B cache[8192];
} Wave;
static U le16(const B *p){return (U)p[0]|(U)p[1]<<8;}
static U le32(const B *p){return le16(p)|(le16(p+2)<<16);}
static int tag(const B *p,const char *s){
    return p[0]==s[0]&&p[1]==s[1]&&p[2]==s[2]&&p[3]==s[3];
}
static int getbytes(int fd,B *p,U n){
    while(n){
        int r=sc(3,fd,p,n);
        if(r==-4)continue;
        if(r<0)return err("WAV read",r);
        if(!r){say("Unexpected end of WAV file.\n");return -1;}
        p+=r;n-=(U)r;
    }
    return 0;
}
static int seekto(int fd,U pos){
    int r=sc(19,fd,pos,0);
    if(r<0)return err("WAV seek",r);
    if((U)r!=pos){say("WAV seek mismatch.\n");return -1;}
    return 0;
}
static int header(Wave *w,const char *path){
    B b[40];U pos=12,data=0,bytes=0,seen=0;
    int fd=sc(5,path,04000,0); /* read only, nonblocking */
    if(fd<0)return err("WAV open",fd);
    w->fd=fd;w->at=w->used=0;
    int size=sc(19,fd,0,2);
    if(size<12){say("Need a seekable WAV file smaller than 2 GiB.\n");return -1;}
    if(seekto(fd,0)||getbytes(fd,b,12))return -1;
    if(!tag(b,"RIFF")||!tag(b+8,"WAVE")){say("Not a RIFF/WAVE file.\n");return -1;}
    U end=le32(b+4);
    if(end<4||end>(U)size-8)goto malformed;
    end+=8;
    while(pos<end){
        if(end-pos<8||++seen>4096)goto malformed;
        if(seekto(fd,pos)||getbytes(fd,b,8))return -1;
        U len=le32(b+4);pos+=8;
        if(len>end-pos)goto malformed;
        if(tag(b,"fmt ")){
            if(w->rate||len<16)goto malformed;
            if(getbytes(fd,b,len<40?len:40))return -1;
            U kind=le16(b),bits=le16(b+14);
            if(kind==0xfffe){
                static const B pcmguid[]={1,0,0,0,0,0,16,0,128,0,0,170,0,56,155,113};
                if(len<40||le16(b+16)<22||le16(b+16)>len-18||le16(b+18)>bits)goto malformed;
                for(U j=0;j<16;j++)if(b[24+j]!=pcmguid[j])goto unsupported;
            }else if(kind!=1)goto unsupported;
            w->channels=le16(b+2);w->rate=le32(b+4);
            if((w->channels!=1&&w->channels!=2)||w->rate<8000||w->rate>48000||
               (bits!=8&&bits!=16&&bits!=24&&bits!=32))goto unsupported;
            w->width=bits/8;w->align=w->width*w->channels;
            if(le16(b+12)!=w->align||le32(b+8)!=w->rate*w->align)goto malformed;
        }else if(tag(b,"data")){
            if(data||!len)goto malformed;
            data=pos;bytes=len;
        }
        pos+=len;
        if((len&1)&&pos<end)pos++; /* accept unpadded final odd data */
    }
    if(!data||!w->rate||bytes%w->align)goto malformed;
    w->left=bytes;w->start=data;
    if(seekto(fd,data))return -1;
    say("WAV: ");num(w->rate);say(" Hz, ");num(w->channels);
    say(" ch, ");num(w->width*8);say("-bit PCM, ");num(bytes/w->align);say(" frames.\n");
    return 0;
unsupported:
    say("Use integer PCM WAV: 8/16/24/32 bits, mono or stereo, 8000-48000 Hz.\n");return -1;
malformed:
    say("Malformed, empty, or truncated WAV. Check format and chunk lengths.\n");return -1;
}
static int sample(const B *p,U width){
    if(width==1)return ((int)p[0]-128)*256;
    return (short)le16(p+width-2);
}
typedef struct {int l,r;} Frame;
/* Scale both channels with a common denominator before interpolation.
 * Use nearest integer; clamp if another process changes the file mid-play. */
static int scaled(int v,U peak,U target){
    U mag=(U)(v<0?-v:v);
    if(mag>peak)mag=peak;
    int y=(int)((mag*target+peak/2)/peak);
    return v<0?-y:y;
}
static int nextframe(Wave *w,Frame *s){
    if(w->at==w->used){
        if(!w->left)return 0;
        U n=w->align*1024;
        if(n>w->left)n=w->left;
        if(getbytes(w->fd,w->cache,n))return -1;
        w->left-=n;w->at=0;w->used=n;
    }
    const B *p=w->cache+w->at;w->at+=w->align;
    s->l=sample(p,w->width);s->r=w->channels==1?s->l:sample(p+w->width,w->width);
    if(w->peak){s->l=scaled(s->l,w->peak,w->target);s->r=scaled(s->r,w->peak,w->target);}
    return 1;
}
static int normalize(Wave *w){
    U bytes=w->left;int peak=0,r;Frame s;
    while((r=nextframe(w,&s))>0){
        int l=s.l<0?-s.l:s.l,rr=s.r<0?-s.r:s.r;
        if(l>peak)peak=l;
        if(rr>peak)peak=rr;
    }
    if(r<0)return -1;
    if(!peak){say("Silent WAV. No playback.\n");return -1;}
    if(seekto(w->fd,w->start))return -1;
    w->left=bytes;w->at=w->used=0;
    /* A 64x ceiling limits amplification of noise-only inputs. */
    U floor=(w->target+63)/64;
    w->peak=(U)peak<floor?floor:(U)peak;
    say("Normalize: input peak ");num(peak);say(" -> ");num(scaled(peak,w->peak,w->target));
    say(" before playback percent");if((U)peak<floor)say(" (64x cap)");
    say("\n");return 0;
}
static short mix(int a,int b,int t,int level){
    /* Weighted sum fits signed 32 bits even for full-scale input. */
    int v=(a*(48000-t)+b*t)/48000;
    return (short)(v*level/100);
}
/* 41-tap Hamming-windowed sinc, 3600 Hz at the fixed 48 kHz output.
 * Q15 coefficients sum to 32768, absolute sum 42880: int32 is safe.
 * Keep separate channel history across periods. Drain into the tail. */
typedef struct {short x[2][64];U pos,clips;} Lowpass;
static short low(Lowpass *lp,U ch,short in){
    static const short h[]={0,21,48,79,104,105,62,-41,-203,-395,-562,
        -631,-522,-174,435,1274,2258,3256,4117,4700,4906};
    short *x=lp->x[ch]; U n=lp->pos;
    x[n]=in;
    int v=h[20]*x[(n-20)&63];
    for(U k=1;k<20;k++)v+=h[k]*(x[(n-k)&63]+x[(n-40+k)&63]);
    int y=(v+(v<0?-16384:16384))/32768;
    if(y>32767){lp->clips++;return 32767;}
    if(y< -32768){lp->clips++;return -32768;}
    return (short)y;
}
static int waveplay(int fd,Wave *w,U level){
    short buf[1024];Frame a,b;U phase=0;
    Lowpass lp;zero(&lp,sizeof lp);U tail=0;
    int have=nextframe(w,&a);if(have!=1)return -1;
    have=nextframe(w,&b);if(have<0)return -1;
    if(!have)b=a;
    U start[2],end[2],periods=0;
    int timed=sc(263,1,start,0)==0;
    zero(buf,sizeof buf);
    for(U j=0;j<3;j++)if(period(fd,buf))return -1;
    int done=0;
    while(!done||tail){
        U pending[2]={0,0};
        int r=sc(176,pending,8,0);
        if(r<0)return err("signal check",r);
        if(pending[0]&0x5007){say("Playback interrupted.\n");return -1;}
        U j=0;
        while(j<512&&(!done||tail)){
            int l=done?0:mix(a.l,b.l,phase,level);
            int r=done?0:mix(a.r,b.r,phase,level);
            if(w->mode==1)l=r=(l+r)/2;
            if(w->mode==2)r=l;
            if(w->mode==3)l=r;
            if(w->filter){
                l=low(&lp,0,l);r=low(&lp,1,r);lp.pos=(lp.pos+1)&63;
            }
            buf[2*j]=l;buf[2*j+1]=r;j++;
            if(done){tail--;continue;}
            phase+=w->rate;
            if(phase>=48000){
                phase-=48000;
                if(!have){done=1;tail=w->filter?40:0;continue;}
                a=b;have=nextframe(w,&b);if(have<0)return -1;
                if(!have)b=a;
            }
        }
        zero(buf+2*j,(512-j)*4);
        if(period(fd,buf))return -1;
        periods++;
    }
    zero(buf,sizeof buf);
    for(U j=0;j<4;j++)if(period(fd,buf))return -1;
    pausems(115);
    if(w->filter){say("Low-pass clipped samples=");num(lp.clips);say("\n");}
    say("PCM submitted: end of WAV. Audio periods=");num(periods);
    if(timed&&sc(263,1,end,0)==0){
        U elapsed=(end[0]-start[0])*1000U+end[1]/1000000U-start[1]/1000000U;
        say(" elapsed ms incl. padding=");num(elapsed);
    }
    say("\n");return 0;
}
static int tone(int fd,U hz,U ms,U level){
    /* 48 kHz stereo. One aligned DSP period per write. 32 ms lead-in,
       10 ms amplitude ramps, at least 43 ms of trailing silence. */
    short buf[1024];U phase=0,len=ms*48;
    int peak=level?(int)(32767*level/100):1024;
    say("Beep sample peak: ");num(peak);say("/32768\n");
    U stop=1536+len+2048;
    for(U base=0;base<stop;base+=512){
        for(U j=0;j<512;j++){
            U at=base+j-1536;int x=0;
            if(at<len){
                U h=phase%24000;
                int amp=(int)(h*(24000-h)/140625)*peak/1024;
                if(at<480)amp=amp*(int)at/480;
                if(len-at<=480)amp=amp*(int)(len-at-1)/480;
                x=phase<24000?amp:-amp;
                phase=(phase+hz)%48000;
            }
            buf[2*j]=buf[2*j+1]=(short)x;
        }
        if(period(fd,buf))return -1;
    }
    pausems(115);
    say("PCM submitted: ");num(hz);say(" Hz, ");num(ms);say(" ms. Verify by ear.\n");
    return 0;
}
static U parse(const char *s){U n=0;while(*s){if(*s<'0'||*s>'9'||n>9999)return 0;n=n*10+(*s++-'0');}return n;}
static int speaker(int play,U hz,U ms,Wave *w,U level){
    say(play?"Tely internal speaker v5: temporary route\n":"Tely internal speaker v5: read only; arrows are proposed values\n");
    select_gain();
    int busy=guard();if(busy<0)return 1;
    int fd=sc(5,"/dev/snd/controlC0",play?2:0,0);
    if(fd<0){err("controlC0",fd);return 1;}
    int bad=0;
    for(int i=0;i<N;i++)if(inspect(fd,&controls[i]))bad=1;
    Control hdmi=C("HDMI Mixer MultiMedia1",1,0);
    if(inspect(fd,&hdmi))bad=1;
    if(busy||hdmi.old){say("PCM busy or HDMI route active. No playback.\n");bad=1;}
    if(bad||!play){say(bad?"Preflight blocked. No writes.\n":"Preflight OK. No writes.\n");closefd(fd);return bad;}
    U mask[2]={0x5007,0}; /* defer HUP, INT, QUIT, PIPE, TERM during transaction */
    int r=sys(175,0,(long)mask,0,8,0,0);
    if(r<0){err("signal mask",r);closefd(fd);return 1;}
    int pcm=-1,rc=1;
    if(!apply(fd)){
        pcm=sc(5,"/dev/snd/pcmC0D0p",04001,0);
        if(pcm<0)err("PCM open",pcm);
        else{
            if(!setup(pcm,48000)){
                rc=(w?waveplay(pcm,w,level):tone(pcm,hz,ms,level))!=0;
                r=ctl(pcm,DROP,0);if(r<0 && r!=-77){err("DROP",r);rc=1;}
            }
            closefd(pcm);
        }
    }
    rc|=restore(fd);closefd(fd);return rc;
}
int run(int argc,char **argv){
    if(argc==2&&eq(argv[1],"mic-info"))return micinfo();
    int norm=0,havegain=0,mode=0,filter=0;
    while(argc>=3){
        const char *opt=argv[argc-1];
        if(eq(opt,"--normalize")||eq(opt,"--loud")){
            if(norm||!eq(argv[1],"play"))goto usage;
            norm=eq(opt,"--loud")?30000:16384;argc--;
        }else if(eq(opt,"--mono")||eq(opt,"--left")||eq(opt,"--right")){
            if(mode||!eq(argv[1],"play"))goto usage;
            mode=eq(opt,"--mono")?1:eq(opt,"--left")?2:3;argc--;
        }else if(eq(opt,"--lowpass")){
            if(filter||!eq(argv[1],"play"))goto usage;
            filter=1;argc--;
        }else if(argc>=4&&eq(argv[argc-2],"--gain")){
            const char *g=argv[argc-1];
            if(havegain||g[0]<'0'||g[0]>'4'||g[1])goto usage;
            gain=(U)(g[0]-'0');argc-=2;havegain=1;
        }else break;
    }
    if(argc==2&&eq(argv[1],"info"))return speaker(0,0,0,0,0);
    if((argc==2||argc==4||argc==5)&&eq(argv[1],"beep")){
        U hz=argc==2?660:parse(argv[2]),ms=argc==2?160:parse(argv[3]);
        U level=argc==5?parse(argv[4]):0;
        if(hz>=220&&hz<=1600&&ms>=50&&ms<=500&&
           (argc!=5||(level&&level<=100)))return speaker(1,hz,ms,0,level);
    }
    if((argc==3||argc==4)&&eq(argv[1],"play")&&argv[2][0]){
        U level=argc==3?10:parse(argv[3]);
        if(level>=1&&level<=100){
            Wave w;zero(&w,sizeof w);w.fd=-1;
            w.target=norm;w.mode=mode;w.filter=filter;
            int rc=1;
            if(!header(&w,argv[2])&&(!norm||!normalize(&w))){
                if(mode)say(mode==1?"Dual mono: (L+R)/2\n":mode==2?"Dual mono: left\n":"Dual mono: right\n");
                if(filter)say("Low-pass: 3600 Hz, 41 taps at 48000 Hz\n");
                say("WAV sample level: ");num(level);say("%\n");
                rc=speaker(1,0,0,&w,level);
            }
            if(w.fd>=0)closefd(w.fd);
            return rc;
        }
    }
usage:
    say("Usage: tely-sound mic-info | info | beep [Hz ms [percent]] | play FILE.wav [percent]\n"
        "Play options: [--normalize | --loud] [--mono | --left | --right] [--lowpass]\n"
        "Optional final argument: --gain 0..4 (default 0, v2 settings).\n"
        "Hz 220..1600, ms 50..500, percent 1..100, default WAV 10%, beep peak 1024.\n");
    return 2;
}
asm(".text\n.arm\n.global _start\n_start:\n"
    "ldr r0,[sp]\nadd r1,sp,#4\nbic sp,sp,#7\nbl run\nmov r7,#1\nsvc 0\nb .\n");
