/* Tely 200 MAX64380 diagnostic. ARM EABI, Linux 3.4, no libc.
 * Layouts: include/linux/videodev2.h and arch/arm/include/asm/unistd.h */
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
enum { QUERYCAP=0x80685600U, S_FMT=0xc0cc5605U, S_PARM=0xc0cc5616U,
       REQBUFS=0xc0145608U, QUERYBUF=0xc0445609U, QBUF=0xc044560fU,
       DQBUF=0xc0445611U, STREAMON=0x40045612U, STREAMOFF=0x40045613U };
typedef struct {
    U index,type,bytes,flags,field,ts[2],tc[4],sequence,memory,offset,length,input,reserved;
} Buf;
typedef char check_buffer[sizeof(Buf)==68?1:-1];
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
    if(r==-16)say(" (busy; close camera preview)");
    if(r==-17)say(" (file exists; pull and remove it before retrying)");
    say("\n");return -1;
}
static int findcam(const char *iface){
    char path[80],dev[32],name[64],link[256];
    for(U i=0;i<128;i++){
        char *end=digits(add(path,"/sys/class/video4linux/video"),i);
        add(end,"/name");
        int fd=sc(5,path,0,0);if(fd<0)continue;
        int n=sc(3,fd,name,sizeof(name)-1);closefd(fd);
        if(n<=0)continue;
        name[n]=0;if(name[n-1]=='\n')name[n-1]=0;
        if(!eq(name,"MAX64380"))continue;
        add(end,"/device");n=sc(85,path,link,sizeof(link)-1);
        if(n<=0)continue;
        link[n]=0;char *last=link;for(int j=0;j<n;j++)if(link[j]=='/')last=link+j+1;
        if(!eq(last,iface))continue;
        digits(add(dev,"/dev/video"),i);
        say(dev);say(" MAX64380 USB ");say(iface);say("\n");
        fd=sc(5,dev,0100000|04000|2,0); /* ARM NOFOLLOW | NONBLOCK | RDWR */
        if(fd<0)return err("camera open",fd);
        U q[26];zero(q,sizeof(q));int r=ctl(fd,QUERYCAP,q);
        if(r<0){closefd(fd);return err("QUERYCAP",r);}
        U caps=(q[21]&0x80000000U)?q[22]:q[21];
        ((char*)q)[15]=0;((char*)q)[47]=0;
        if(!eq((char*)q,"uvcvideo")||!eq((char*)(q+4),"MAX64380")||
           (caps&0x04000001U)!=0x04000001U){
            closefd(fd);say("Wrong UVC identity or capabilities; stopped.\n");return -1;
        }
        return fd;
    }
    say("No matching MAX64380 on ");say(iface);say(". Run tely-uvc first.\n");return -1;
}
static void initbuf(Buf *b,U i){zero(b,sizeof(*b));b->type=1;b->memory=1;b->index=i;}
static int millis(U *v){
    U ts[2];int r=sc(263,1,ts,0);if(r<0)return err("clock_gettime",r);
    *v=ts[0]*1000+ts[1]/1000000;return 0;
}
static U jpeg_len(const B *p,U n){
    if(n<4||p[0]!=255||p[1]!=216)return 0;
    while(n>=4){if(p[n-2]==255 && p[n-1]==217)return n;n--;}
    return 0;
}
static U nalflags(const B *p,U n){
    U flags=0;for(U i=3;i<n;i++)
        if(!p[i-3]&&!p[i-2]&&p[i-1]==1)flags|=1U<<(p[i]&31);
    return flags;
}
static int capture(int fd,int out,int video,int hd){
    U fmt[51],parm[51],req[5],type=1,sz[4],mapped=0;
    U width=hd?1280:640,height=hd?720:480,code=video?0x34363248U:0x47504a4dU;
    B *data[4];Buf b;int r,started=0,result=1;
    U start,now,valid=0,saved=0,total=0,nals=0,skipped=0;
#define CHECK(op,arg) do{r=ctl(fd,op,arg);if(r<0){err(#op,r);goto done;}}while(0)
    zero(fmt,sizeof(fmt));fmt[0]=1;fmt[1]=width;fmt[2]=height;fmt[3]=code;
    CHECK(S_FMT,fmt);
    say("Negotiated ");sendall(1,fmt+3,4);say(" ");num(fmt[1]);say("x");num(fmt[2]);
    say(" sizeimage=");num(fmt[6]);say("\n");
    if(fmt[1]!=width||fmt[2]!=height||fmt[3]!=code){say("Mode changed by driver; stopped.\n");goto done;}
    zero(parm,sizeof(parm));parm[0]=1;parm[3]=1;parm[4]=video?30:15;
    r=ctl(fd,S_PARM,parm);
    if(r<0)err("S_PARM; using driver default",r);
    else {say("Driver fps=");num(parm[4]);say("/");num(parm[3]);say(" (not measured)\n");}
    zero(req,sizeof(req));req[0]=4;req[1]=1;req[2]=1;
    CHECK(REQBUFS,req);
    if(!req[0]||req[0]>4){say("Invalid buffer count.\n");goto done;}
    for(U i=0;i<req[0];i++){
        initbuf(&b,i);CHECK(QUERYBUF,&b);
        if(!b.length||b.length>16*1024*1024||(b.offset&4095)){say("Invalid V4L2 mapping.\n");goto done;}
        long a=sys(192,0,b.length,3,1,fd,b.offset>>12);
        if((U)a>=0xfffff001U){err("mmap2",a);goto done;}
        data[i]=(B*)a;sz[i]=b.length;mapped++;
        initbuf(&b,i);CHECK(QBUF,&b);
    }
    CHECK(STREAMON,&type);started=1;say("Stream started.\n");
    if(millis(&start))goto done;
    for(U attempt=0;attempt<256;attempt++){
        if(millis(&now))goto done;
        U elapsed=now-start;
        if(elapsed>=10000)break;
        struct {int fd;short events,revents;} p={fd,1,0};
        U wait=10000-elapsed;if(wait>3000)wait=3000;
        r=sc(168,&p,1,wait);
        if(r==-4)continue;
        if(r<0){err("poll",r);goto done;}
        if(!r){say("No buffer within poll timeout.\n");break;}
        if(!(p.revents&1)){say("poll revents=");num(p.revents);say("\n");goto done;}
        initbuf(&b,0);r=ctl(fd,DQBUF,&b);
        if(r==-11||r==-4)continue;
        if(r<0){err("DQBUF",r);goto done;}
        U i=b.index,n=b.bytes;
        if(i>=mapped||n>sz[i]){say("Invalid payload length or index.\n");goto done;}
        if(!valid && !skipped){say("First buffer bytes=");num(n);say(" flags=");num(b.flags);say("\n");}
        if(b.flags&0x40)n=0;
        if(!video)n=jpeg_len(data[i],n);
        if(n)valid++;else skipped++;
        if(n && (video||valid>=5)){
            if(n>16*1024*1024-total){say("16 MiB limit.\n");break;}
            if(video)nals|=nalflags(data[i],n);
            r=sendall(out,data[i],n);if(r<0){err("write",r);goto done;}
            total+=n;saved++;
            if(!video||saved==60)break;
        }
        initbuf(&b,i);CHECK(QBUF,&b);
    }
    say("Saved buffers=");num(saved);say(" bytes=");num(total);say(" invalid=");num(skipped);
    if(!millis(&now)){say(" elapsed_ms=");num(now-start);}say("\n");
    if(video){
        say("Annex B markers: SPS=");num((nals>>7)&1);say(" PPS=");num((nals>>8)&1);
        say(" IDR=");num((nals>>5)&1);say(" (diagnostic only)\n");
    }
    if(saved)result=0;
    else say("No usable sample.\n");
done:
    if(started){r=ctl(fd,STREAMOFF,&type);if(r<0)err("STREAMOFF",r);}
    for(U i=0;i<mapped;i++)sc(91,data[i],sz[i],0);
    return result;
}
int run(int argc,char **argv){
    int video=0,hd=1,alt=0;const char *file=0;
    if(argc==2){
        if(eq(argv[1],"jpg")){hd=0;file="/data/local/tmp/tely.jpg";}
        if(eq(argv[1],"jpg720"))file="/data/local/tmp/tely720.jpg";
        if(eq(argv[1],"h264")){video=1;file="/data/local/tmp/tely.h264";}
        if(eq(argv[1],"h264-alt")){video=alt=1;file="/data/local/tmp/tely-alt.h264";}
    }
    if(!file){say("Usage: tely-grab jpg | jpg720 | h264 | h264-alt\n");return 2;}
    int fd=findcam(video&&!alt?"1-1:1.0":"1-1:1.2");if(fd<0)return 1;
    int out=sc(5,file,0100000|0100|0200|1,0600);
    if(out<0){err(file,out);closefd(fd);return 1;}
    int rc=capture(fd,out,video,hd);
    closefd(fd);int r=closefd(out);
    if(r<0){err("close output",r);rc=1;}
    if(rc){sc(10,file,0,0);say("Capture failed.\n");}
    else {say("Saved ");say(file);say(" - verify decoding on host.\n");}
    return rc;
}
asm(".text\n.arm\n.global _start\n_start:\n"
    "ldr r0,[sp]\nadd r1,sp,#4\nbic sp,sp,#7\nbl run\nmov r7,#1\nsvc 0\nb .\n");
