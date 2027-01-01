/* Tely 200 MAX64380 H.264 stage test. ARM EABI, Linux 3.4, no libc.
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
/* Inspect only local files. Count markers across read boundaries. No decoding. */
static int inspect(const char *path){
    B data[4096];U zeroes=0,next=0,total=0,sps=0,pps=0,idr=0,nonidr=0;
    say("Inspect only: ");say(path);say("\n");
    int fd=sc(5,path,0100000|04000,0);
    if(fd<0)return err("sample open",fd);
    for(;;){
        int nr=sc(3,fd,data,sizeof(data));
        if(nr==-4)continue;
        if(nr<0){closefd(fd);return err("sample read",nr);}
        if(nr==0)break;
        if(total+(U)nr>16*1024*1024){closefd(fd);say("Sample exceeds 16 MiB limit.\n");return 1;}
        total+=nr;
        for(int i=0;i<nr;i++){
            U c=data[i];
            if(next){
                if(!(c&128))switch(c&31){
                    case 7:sps++;break;case 8:pps++;break;
                    case 5:idr++;break;case 1:nonidr++;break;
                }
                next=0;
            }
            if(c==1 && zeroes>=2)next=1;
            zeroes=c?0:zeroes+1;
        }
    }
    closefd(fd);say("File bytes=");num(total);say("\nAnnex B markers: SPS=");num(sps);
    say(" PPS=");num(pps);say(" IDR slices=");num(idr);say(" non-IDR slices=");num(nonidr);
    say("\nMarker counts are not decoded frames.\n");return 0;
}
static int capture(int fd,int out,U goal){
    U fmt[51],parm[51],req[5],type=1,sz[4],mapped=0;
    U width=1280,height=720,code=0x34363248U;
    B *data[4];Buf b;int r,started=0,result=1;
    U saved=0,total=0;
#define CHECK(op,arg) do{say("> " #op "\n");r=ctl(fd,op,arg);if(r<0){err(#op,r);goto done;}}while(0)
    zero(fmt,sizeof(fmt));fmt[0]=1;fmt[1]=width;fmt[2]=height;fmt[3]=code;
    CHECK(S_FMT,fmt);
    say("Negotiated ");sendall(1,fmt+3,4);say(" ");num(fmt[1]);say("x");num(fmt[2]);
    say(" sizeimage=");num(fmt[6]);say("\n");
    if(fmt[1]!=width||fmt[2]!=height||fmt[3]!=code){say("Mode changed by driver; stopped.\n");goto done;}
    zero(parm,sizeof(parm));parm[0]=1;parm[3]=1;parm[4]=30;
    say("> S_PARM\n");r=ctl(fd,S_PARM,parm);
    if(r<0)err("S_PARM; using driver default",r);
    else {say("Driver fps=");num(parm[4]);say("/");num(parm[3]);say(" (not measured)\n");}
    zero(req,sizeof(req));req[0]=4;req[1]=1;req[2]=1;
    CHECK(REQBUFS,req);
    if(!req[0]||req[0]>4){say("Invalid buffer count.\n");goto done;}
    for(U i=0;i<req[0];i++){
        initbuf(&b,i);CHECK(QUERYBUF,&b);
        if(!b.length||b.length>16*1024*1024||(b.offset&4095)){say("Invalid V4L2 mapping.\n");goto done;}
        say("> mmap2 index=");num(i);say("\n");long a=sys(192,0,b.length,3,1,fd,b.offset>>12);
        if((U)a>=0xfffff001U){err("mmap2",a);goto done;}
        data[i]=(B*)a;sz[i]=b.length;mapped++;
        initbuf(&b,i);CHECK(QBUF,&b);
    }
    CHECK(STREAMON,&type);started=1;say("Stream started.\n");
    for(U attempt=0;attempt<goal;attempt++){
        struct {int fd;short events,revents;} p={fd,1,0};
        say("> poll #");num(attempt+1);say("\n");
        r=sc(168,&p,1,3000);
        if(r<0){err("poll",r);goto done;}
        if(r==0){say("poll timeout\n");goto done;}
        if(!(p.revents&1)){say("poll flags=");num(p.revents);say("\n");goto done;}
        initbuf(&b,0);CHECK(DQBUF,&b);
        U i=b.index,n=b.bytes;
        say("DQBUF ok index=");num(i);say(" bytes=");num(n);say(" flags=");num(b.flags);
        say(" sequence=");num(b.sequence);say("\n");
        if(i>=mapped || !n || n>sz[i] || (b.flags&0x40) || n>16*1024*1024-total){
            say("Stopped: invalid, empty, over-limit or error buffer.\n");goto done;
        }
        say("> write raw payload\n");
        r=sendall(out,data[i],n);if(r<0){err("write",r);goto done;}
        total+=n;saved++;
        say("write ok, total=");num(total);say("\n");
        if(saved==goal)break;
        initbuf(&b,i);CHECK(QBUF,&b);say("requeue ok\n");
    }
    result=0;
done:
    if(started){
        say("> STREAMOFF\n");r=ctl(fd,STREAMOFF,&type);
        if(r<0){err("STREAMOFF",r);result=1;}else say("STREAMOFF ok\n");
    }
    for(U i=0;i<mapped;i++){
        say("> munmap index=");num(i);say("\n");r=sc(91,data[i],sz[i],0);
        if(r<0){err("munmap",r);result=1;}
    }
    say("Completed writes=");num(saved);say(" bytes=");num(total);say("\n");
    return result;
}
int run(int argc,char **argv){
    const char *one="/data/local/tmp/tely-one.h264",*four="/data/local/tmp/tely-four.h264";
    if(argc==2 && eq(argv[1],"inspect"))return inspect("/data/local/tmp/tely.h264");
    if(argc==2 && eq(argv[1],"inspect-one"))return inspect(one);
    if(argc==2 && eq(argv[1],"inspect-four"))return inspect(four);
    if(argc!=2 || (!eq(argv[1],"one") && !eq(argv[1],"four"))){
        say("Usage: tely-step inspect | one | inspect-one | four | inspect-four\n");return 2;
    }
    U count=eq(argv[1],"one")?1:4;
    const char *path=count==1?one:four;
    int out=sc(5,path,0100000|0100|0200|1,0600);
    if(out<0){err(path,out);return 1;}
    say("New output: ");say(path);say("\n");
    int fd=findcam("1-1:1.0");
    if(fd<0){closefd(out);say("Empty diagnostic output retained.\n");return 1;}
    int rc=capture(fd,out,count);
    say("> camera close\n");int r=closefd(fd);if(r<0){err("camera close",r);rc=1;}
    say("> output close\n");r=closefd(out);if(r<0){err("output close",r);rc=1;}
    say(rc?"Stopped; output retained.\n":"Completed. Check file separately.\n");return rc;
}
asm(".text\n.arm\n.global _start\n_start:\n"
    "ldr r0,[sp]\nadd r1,sp,#4\nbic sp,sp,#7\nbl run\nmov r7,#1\nsvc 0\nb .\n");
