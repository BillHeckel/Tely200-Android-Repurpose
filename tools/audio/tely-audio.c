/* Tely 200 MAX64380 diagnostic. ARM EABI, Linux 3.4, no libc.
 * Layouts: include/sound/asound.h and arch/arm/include/asm/unistd.h */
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
    if(r==-16)say(" (busy; capture device in use)");
    if(r==-17)say(" (file exists; pull and remove it before retrying)");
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
    exact(&p,13,rate/50); /* period of 20 ms */
    exact(&p,15,8);
    p.rmask=~0U;
    int r=ctl(fd,HW_PARAMS,&p);
    if(r<0)return err("HW_PARAMS",r);
    if(p.it[2].min!=2||p.it[3].min!=rate||p.masks[1][0]!=4){
        say("Unexpected audio parameters. Stopping.\n");return -1;
    }
    say("S16_LE stereo Hz=");num(rate);say(" period frames=");num(p.it[5].min);
    say(" buffer frames=");num(p.it[9].min);say("\n");
    r=ctl(fd,PREPARE,0);if(r<0)return err("PREPARE",r);
    return 0;
}
static int findcard(char *dev,int info){
    for(U i=0;i<32;i++){
        char p[80],id[32],*end=digits(add(p,"/proc/asound/card"),i);add(end,"/usbid");
        int f=sc(5,p,0,0);if(f<0)continue;
        int n=sc(3,f,id,31);closefd(f);
        if(n<=0)continue;
        id[n]=0;if(id[n-1]=='\n')id[n-1]=0;
        if(!eq(id,"0b6a:4d52"))continue;
        add(digits(add(dev,"/dev/snd/pcmC"),i),"D0c");
        say("MAX64380 USB 0b6a:4d52 card=");num(i);say(" capture=");say(dev);say("\n");
        if(info){
            add(end,"/stream0");f=sc(5,p,0,0);if(f<0)return err("stream0",f);
            char b[1024];while((n=sc(3,f,b,sizeof(b)))>0)sendall(1,b,n);
            closefd(f);if(n<0)return err("stream0 read",n);
        }
        return 0;
    }
    say("No readable MAX64380 usbid in /proc/asound/card*/usbid. No PCM opened.\n");return -1;
}
static int clockms(U *ms){
    U t[2];int r=sc(263,1,t,0);if(r<0)return err("clock",r);
    *ms=t[0]*1000+t[1]/1000000;return 0;
}
static int record(int fd,int out,U rate){
    U len=5*4*rate,header[11]={0x46464952,len+36,0x45564157,0x20746d66,16,
                                0x00020001,rate,rate*4,0x00100004,0x61746164,len};
    int r=sendall(out,header,sizeof(header));if(r<0)return err("header",r);
    U start,now,total=0,left=0,right=0,different=0,clip=0;
    short b[1920];
    if(clockms(&start))return -1;
    say("Starting five seconds of local microphone capture.\n");
    r=ctl(fd,START,0);if(r<0)return err("START",r);
    while(total<len){
        if(clockms(&now))return -1;
        if(now-start>=10000){say("Capture time limit reached.\n");return -1;}
        struct {int fd;short events,revents;} pollfd={fd,1,0};
        r=sc(168,&pollfd,1,1500);
        if(r==-4)continue;
        if(r<0)return err("poll",r);
        if(!r){say("No audio for 1.5 seconds.\n");return -1;}
        if(!(pollfd.revents&1)){say("PCM polling error flags=");num(pollfd.revents);say("\n");return -1;}
        U wanted=rate*4/50;if(wanted>len-total)wanted=len-total;
        r=sc(3,fd,b,wanted);
        if(r==-11||r==-4)continue;
        if(r<0)return err("PCM read",r);
        if(!r||r%4||(U)r>wanted){say("Invalid PCM read size.\n");return -1;}
        U n=r;
        for(U j=0;j<n/2;j+=2){
            int l=b[j],rr=b[j+1];
            if(l!=rr)different++;
            if(l==-32768||l==32767||rr==-32768||rr==32767)clip++;
            U a=l<0?-l:l,c=rr<0?-rr:rr;
            if(a>left)left=a;
            if(c>right)right=c;
        }
        r=sendall(out,b,n);if(r<0)return err("write",r);total+=n;
    }
    r=ctl(fd,DROP,0);if(r<0)return err("DROP",r);
    say("Frames=");num(total/4);say(" Peak L=");num(left);say(" R=");num(right);
    say(" Different LR frames=");num(different);say(" Full-scale frames=");num(clip);say("\n");
    if(!left&&!right)say("All input samples were zero.\n");
    return 0;
}
int run(int argc,char **argv){
    char dev[48];U rate=0;
    if(argc==2 && eq(argv[1],"info"))return findcard(dev,1)?1:0;
    if(argc==2 && eq(argv[1],"rec16"))rate=16000;
    if(argc==2 && eq(argv[1],"rec48"))rate=48000;
    if(!rate){say("Usage: tely-audio info | rec16 | rec48\n");return 2;}
    if(findcard(dev,0))return 1;
    const char *name=rate==16000?"/data/local/tmp/tely-mic16.wav":"/data/local/tmp/tely-mic48.wav";
    int out=sc(5,name,0100000|0100|0200|1,0600);
    if(out<0){err(name,out);return 1;}
    int fd=sc(5,dev,0100000|04000,0),rc=-1;
    if(fd<0)err("PCM open",fd);
    else{
        if(!setup(fd,rate))rc=record(fd,out,rate);
        closefd(fd);
    }
    int r=closefd(out);if(r<0)rc=err("close output",r);
    if(rc){sc(10,name,0,0);say("No completed recording.\n");return 1;}
    say("Saved ");say(name);say("\n");return 0;
}
asm(".text\n.arm\n.global _start\n_start:\n"
    "ldr r0,[sp]\nadd r1,sp,#4\nbic sp,sp,#7\nbl run\nmov r7,#1\nsvc 0\nb .\n");
