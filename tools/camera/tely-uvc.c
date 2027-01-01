/* Tely 200, ARM EABI Linux 3.4. No libc or dynamic linker required.
 * Report sysfs names and enumerate advertised MAX64380 modes. No streams.
 * ARM ABI layout: include/linux/videodev2.h in the Tely kernel source.
 */
typedef unsigned int u32;
typedef unsigned char byte;
static int call(int nr, long a, long b, long c) {
    register long r0 asm("r0")=a, r1 asm("r1")=b, r2 asm("r2")=c;
    register long r7 asm("r7")=nr;
    asm volatile("svc 0" : "+r"(r0) : "r"(r1),"r"(r2),"r"(r7) : "cc","memory");
    return r0;
}
static void put(const char *s) {
    int n=0; while(s[n]) n++;
    while(n) { int w=call(4,1,(long)s,n); if(w==-4) continue; if(w<=0) break; s+=w; n-=w; }
}
static char *append(char *p,const char *s){while(*s) *p++=*s++; *p=0; return p;}
static char *decimal(char *p,u32 v) {
    if(v>=10) p=decimal(p,v/10);
    *p++='0'+v%10; *p=0; return p;
}
static void num(u32 v){char b[12]; decimal(b,v);put(b);}
static void field(const char *s,int n) {
    char b[256]; int i=0;
    while(i<n && i<255 && s[i] && s[i]!='\n') {
        b[i]=(s[i]>=32 && s[i]<127)?s[i]:'?'; i++;
    }
    b[i]=0;put(b);
}
static void err(const char *where,int rc) {
    put("  ");put(where);put(" errno=");num(-rc);
    if(rc==-13 || rc==-1) put(" (permission denied)");
    if(rc==-16) put(" (busy)");
    if(rc==-22 || rc==-25) put(" (unsupported or no entries)");
    put("\n");
}
static int query(int fd, u32 req, u32 *data, int n) {
    /* Clear all output and reserved words after the input prefix. */
    for(int k=n;k<32;k++) data[k]=0;
    return call(54,fd,req,(long)data);
}
static void fps(u32 numer,u32 denom) {
    if(!numer || !denom){put("?");return;}
    num(denom);
    if(numer!=1){put("/");num(numer);}
}
static void sizes(int fd,u32 fmt) {
    u32 s[32],t[32];
    for(u32 j=0;j<128;j++) {
        s[0]=j;s[1]=fmt;
        int rc=query(fd,0xc02c564aU,s,2); /* VIDIOC_ENUM_FRAMESIZES */
        if(rc<0){if(!j||rc!=-22)err("sizes",rc);return;}
        put("    ");num(s[3]);put("x");
        if(s[2]!=1){num(s[6]);put(" to ");num(s[4]);put("x");num(s[7]);put(" (range)\n");return;}
        num(s[4]);put("  fps:");
        for(u32 k=0;k<128;k++) {
            t[0]=k;t[1]=fmt;t[2]=s[3];t[3]=s[4];
            rc=query(fd,0xc034564bU,t,4); /* VIDIOC_ENUM_FRAMEINTERVALS */
            if(rc<0){if(!k||rc!=-22){put(" unavailable errno=");num(-rc);}break;}
            put(" ");
            if(t[4]!=1){fps(t[7],t[8]);put(" to ");fps(t[5],t[6]);break;}
            fps(t[5],t[6]);
        }
        put("\n");
    }
}
static void formats(int fd,u32 type) {
    u32 f[32]; put(type==1?"  CAPTURE\n":"  OUTPUT\n");
    for(u32 i=0;i<64;i++) {
        f[0]=i;f[1]=type;
        int rc=query(fd,0xc0405602U,f,2); /* VIDIOC_ENUM_FMT */
        if(rc<0){if(!i||rc!=-22)err("formats",rc);return;}
        put("  ");field((char*)&f[11],4); put("  ");field((char*)&f[3],32);
        if(f[2]&1) put(" [compressed]");
        put("\n");sizes(fd,f[11]);
    }
}
static void probe(int fd) {
    u32 q[32];
    int rc=query(fd,0x80685600U,q,0); /* VIDIOC_QUERYCAP */
    if(rc<0){err("QUERYCAP",rc);return;}
    put("  driver=");field((char*)q,16);put(" card=");field((char*)&q[4],32);
    put(" bus=");field((char*)&q[12],32);put("\n");
    u32 caps=(q[21]&0x80000000U)?q[22]:q[21];
    if(caps&0x04000000U)put("  streaming supported\n");
    if(caps&1)formats(fd,1);
    if(caps&2)formats(fd,2);
    if(!(caps&3))put("  No single-plane capture or output advertised.\n");
}
void _start(void) {
    char path[80],dev[32],name[128],link[256];
    int seen=0;
    put("Tely 200 | MAX64380 mode inventory v1 | advertised, not captured\n");
    for(int i=0;i<=127;i++) {
        char *p=decimal(append(path,"/sys/class/video4linux/video"),i);
        append(p,"/name");decimal(append(dev,"/dev/video"),i);
        int fd=call(5,(long)path,0,0); /* open sysfs O_RDONLY */
        if(fd<0){if(fd!=-2){put(dev);err("sysfs",fd);}continue;}
        int n=call(3,fd,(long)name,sizeof(name)-1);call(6,fd,0,0);
        put(dev);put("  ");
        if(n<0){err("name",n);continue;}
        name[n]=0;field(name,n);put("\n");
        append(p,"/device");
        int len=call(85,(long)path,(long)link,sizeof(link)-1);
        if(len>0){put("  parent=");field(link,len);put("\n");}
        if(n<8)continue;
        int j=0;while(j<8 && name[j]=="MAX64380"[j])j++;
        if(j!=8 || (name[8] && name[8]!='\n' && name[8]!=' ' && name[8]!=':'))continue;
        seen++;
        fd=call(5,(long)dev,04000|0100000,0); /* O_RDONLY | O_NONBLOCK | ARM O_NOFOLLOW */
        if(fd<0){err("open",fd);continue;}
        probe(fd);call(6,fd,0,0);
    }
    put("MAX64380 nodes found: ");num(seen);put("\n");
    call(1,seen?0:1,0,0);
    for(;;){}
}
