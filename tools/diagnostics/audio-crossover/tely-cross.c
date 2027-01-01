/* Local diagnostic for the five-second WAVs written by tely-audio.
   No audio device access. Linux ARM EABI; fixed-size signed stereo PCM. */
typedef unsigned int U;
static inline int call(int nr,long a,long b,long c){
    register long r0 asm("r0")=a,r1 asm("r1")=b,r2 asm("r2")=c,r7 asm("r7")=nr;
    asm volatile("svc 0":"+r"(r0):"r"(r1),"r"(r2),"r"(r7):"cc","memory");
    return r0;
}
#define sc(n,a,b,c) call(n,(long)(a),(long)(b),(long)(c))
static void say(const char *p){int n=0;while(p[n])n++;sc(4,1,p,n);}
static int transfer(int op,int fd,void *data,int n){
    char *p=data;
    while(n){
        int r=sc(op,fd,p,n);
        if(r==-4)continue;
        if(r<=0)return 1;
        p+=r;n-=r;
    }
    return 0;
}
enum {N=80000,M=240000};
typedef short Pair[2];
static Pair small[N],large[M],tmp[M];
static void header(U *h,U frames){
    h[0]=0x46464952;h[1]=36+frames*4;h[2]=0x45564157;h[3]=0x20746d66;
    h[4]=16;h[5]=0x00020001;h[6]=frames/5;h[7]=h[6]*4;
    h[8]=0x00100004;h[9]=0x61746164;h[10]=frames*4;
}
static int load(const char *name,Pair *p,int n,int target){
    U h[11],want[11];header(want,n);
    int fd=sc(5,name,04000,0);
    say("Input: ");say(name);say("\n");
    if(fd<0)return 1;
    int bad=sc(19,fd,0,2)!=44+n*4||sc(19,fd,0,0)!=0||transfer(3,fd,h,44);
    for(int i=0;i<11&&!bad;i++)bad=h[i]!=want[i];
    if(!bad)bad=transfer(3,fd,p,n*4);
    sc(6,fd,0,0);
    if(bad)return 1;
    int peak=0;
    for(int i=0;i<n;i++)for(int c=0;c<2;c++){
        int v=p[i][c];if(v<0)v=-v;if(v>peak)peak=v;
    }
    if(!peak)return 1;
    if(peak<(target+63)/64)peak=(target+63)/64;
    for(int i=0;i<n;i++)for(int c=0;c<2;c++){
        int v=p[i][c],y=((v<0?-v:v)*target+peak/2)/peak;
        p[i][c]=v<0?-y:y;
    }
    return 0;
}
static int save(const char *name,Pair *p,int n){
    U h[11];header(h,n);
    int fd=sc(5,name,0301,0600); /* WRONLY|CREAT|EXCL, no truncation */
    if(fd<0){say("Cannot create (already exists or not writable): ");say(name);say("\n");return 1;}
    int bad=transfer(4,fd,h,44)||transfer(4,fd,p,4*n);
    if(sc(6,fd,0,0)<0)bad=1;
    if(bad){say("Incomplete write: ");say(name);say("\n");return 1;}
    say("Saved ");say(name);say("\n");return 0;
}
static void up(void){
    for(int i=0;i<N;i++)for(int c=0;c<2;c++){
        int x=small[i][c],y=small[i+1<N?i+1:i][c];
        tmp[i*3][c]=x;tmp[i*3+1][c]=(2*x+y)/3;tmp[i*3+2][c]=(x+2*y)/3;
    }
}
static void down(void){
    /* Symmetric 63-tap Hamming/sinc, cutoff 6800 Hz. Unity DC Q15.
       Absolute coefficient sum 57364, normalized input <=16384. */
    static const short h[]={17,29,20,-8,-40,-50,-18,49,101,82,-23,-152,-195,-76,
        157,334,276,-47,-440,-577,-252,408,939,829,-69,-1288,-1895,-1019,1542,5045,8073,9264};
    for(int i=0;i<N;i++)for(int c=0;c<2;c++){
        int v=0;
        for(int k=-31;k<=31;k++){
            int idx=i*3+k;
            if((U)idx<M)v+=large[idx][c]*h[31-(k<0?-k:k)];
        }
        small[i][c]=(v+(v<0?-16384:16384))/32768;
    }
}
int run(void){
    if(load("tely-mic16.wav",small,N,30000)||load("tely-mic48.wav",large,M,16384)){
        say("Need both original five-second tely-audio files, standard header and nonzero audio.\n");
        return 1;
    }
    up();if(save("xa48.wav",tmp,M))return 1;
    down();if(save("xb16.wav",small,N))return 1;
    up();if(save("xc48.wav",tmp,M)||save("xd48.wav",large,M))return 1;
    say("Ready: A, B, C, D. Play without normalization.\n");return 0;
}
asm(".text\n.arm\n.global _start\n_start:\n"
    "bic sp,sp,#7\nbl run\nmov r7,#1\nsvc 0\nb .\n");
