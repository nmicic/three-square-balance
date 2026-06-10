/* threesquare.c -- three-square minimal spread s3(n) = min over reps of (x - z)
 * with x>=y>=z>=0 and x^2+y^2+z^2 = n.
 * Defined only when n is a sum of three squares (Legendre: n != 4^a*(8b+7)).
 *
 * Fast path: for each z (smallest part, top-down), minimize x in x^2+y^2 = n-z^2
 * with y>=z; first perfect-square hit gives min x for that z; take min spread x-z.
 * QR-filtered perfect-square test + pruned z/x loops. u64 only (valid for n < 2^62).
 *
 * build: gcc -O3 -march=native -flto -fopenmp threesquare.c -o threesquare -lm
 * run:   ./threesquare <n>                      # print s3(n) and the tightest tuple
 *        ./threesquare --check N                # validate s3(n) by full enumeration on 1..N
 *        ./threesquare --records N [LO G0]      # stream s3-records (n s) to stdout over [LO,N]
 *        ./threesquare --records N OUTFILE [LO] # same, but checkpointed+resumable in OUTFILE
 *        ./threesquare --bfile N FILE           # write b-file of s3 over representable n=1..N
 *        ./threesquare --bin LO HI PREFIX       # write (x,y,z) of the min-spread rep, n=LO..HI
 *
 * Long record runs with OUTFILE are SIGNAL-SAFE + RESUMABLE:
 *   - SIGINT/SIGTERM/SIGHUP -> finish the current chunk, dump partial OUTFILE, exit 130.
 *   - OUTFILE is rewritten atomically every chunk (kill -9 loses <=1 chunk).
 *   - Re-running the same command resumes from OUTFILE's "# state: cursor=..." line.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <omp.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
typedef unsigned __int128 u128; typedef uint64_t u64;

/* ---- graceful-stop on signal (modeled on k-tuplet-search/src/cuda/kt_signal) ----
 * SIGINT/SIGTERM/SIGHUP only set a flag (the one thing async-signal-safe); the scan
 * loop polls it at chunk boundaries and does a clean drain: dump the in-progress
 * output + checkpoint, then exit. SIGHUP matters for ssh-disconnect / tmux-detach. */
static volatile sig_atomic_t g_stop = 0;
static void on_stop(int sig){ (void)sig; g_stop = 1; }
static void arm_signals(void){
    struct sigaction sa; memset(&sa,0,sizeof sa); sa.sa_handler=on_stop; sigemptyset(&sa.sa_mask);
    sigaction(SIGINT,&sa,0); sigaction(SIGTERM,&sa,0); sigaction(SIGHUP,&sa,0);
}
/* fsync a path's directory so a rename is durable across a crash (best-effort). */
static void fsync_dir(const char*path){
    char d[1024]; snprintf(d,sizeof d,"%s",path);
    char*sl=strrchr(d,'/'); if(sl)*sl=0; else strcpy(d,".");
    int fd=open(d,O_RDONLY
#ifdef O_DIRECTORY
        |O_DIRECTORY
#endif
        ); if(fd>=0){ (void)fsync(fd); close(fd); }
}
static uint8_t SQ256[256],SQ63[63],SQ25[25],SQ11[11];
static void sqi(void){for(int i=0;i<256;i++)SQ256[(i*i)&255]=1;for(int i=0;i<63;i++)SQ63[(i*i)%63]=1;
  for(int i=0;i<25;i++)SQ25[(i*i)%25]=1;for(int i=0;i<11;i++)SQ11[(i*i)%11]=1;}
static inline u64 isq64(u64 x){if(!x)return 0;u64 r=(u64)sqrt((double)x);   /* fast double guess */
  while(r>0&&(u128)r*r>x)r--;while((u128)(r+1)*(r+1)<=x)r++;return r;}        /* exact (u128 correct, all u64) */
static inline int issq(u64 x){if(!SQ256[x&255]||!SQ63[x%63]||!SQ25[x%25]||!SQ11[x%11])return 0;
  u64 r=isq64(x);return r*r==x;}

/* Legendre three-square test: n is a sum of 3 squares iff n != 4^a*(8b+7). */
static inline int is_sum3(u64 n){
    while(n && (n&3)==0) n>>=2;
    return (n&7)!=7;
}

/* minimal three-square spread of n; writes tightest tuple to out[3].
 * Returns 0x7fffffff if n is not a sum of three squares. (u64 path: n < ~4.6e18) */
static int sval3(u64 n, u64 out[3]){
    if(!is_sum3(n)) return 0x7fffffff;       /* Legendre short-circuit: non-repr n are O(n) otherwise */
    long long zroot=(long long)isq64(n/3);   /* largest possible smallest-part z */
    int best=0x7fffffff;
    for(long long z=zroot; z>=0; z--){
        u64 z2=(u64)z*z;
        u64 m=n-z2;                           /* x^2 + y^2 = m, x>=y>=z */
        u64 xlo=isq64(m/2); while(2*xlo*xlo<m) xlo++;   /* min x is ceil(sqrt(m/2)) */
        /* lb on spread grows as z shrinks (m grows, xlo grows, -z grows): safe to stop */
        if((long long)xlo - z >= best) break;
        for(u64 x=xlo; (long long)(x-z)<best; x++){
            u64 x2=x*x; if(x2>m) break;
            u64 y2=m-x2;
            if(y2>x2) continue;               /* need y<=x */
            if(!issq(y2)) continue;
            u64 y=isq64(y2);
            if((long long)y<z) break;          /* y shrinks as x grows: no valid larger x */
            best=(int)(x-z); out[0]=x; out[1]=y; out[2]=z;
            break;                             /* min x for this z found */
        }
    }
    return best;
}

/* reference: minimal three-square spread by FULL enumeration (independent of sval3).
 * Signed loops (no unsigned underflow); takes the TRUE minimum spread x-z. */
static int sval3_brute(u64 n,u64 o[3]){
    int best=0x7fffffff; long long L=(long long)isq64(n);
    for(long long x=L; x>=0; x--){
        if(3*(u128)x*x < n) break;             /* x is the max: x >= ceil(sqrt(n/3)) */
        u64 x2=(u64)x*x; if(x2>n) continue;
        for(long long y=x; y>=0; y--){
            u64 r=x2+(u64)y*y; if(r>n) continue;
            u64 z2=n-r, z=isq64(z2);
            if(z*z==z2 && (long long)z<=y){
                int sp=(int)(x-(long long)z);
                if(sp<best){best=sp; o[0]=x;o[1]=y;o[2]=z;}
            }
        }
    }
    return best;
}

/* ---- atomic self-checkpointing dumps (the in-progress file IS the checkpoint) ----
 * Each writes <path>.tmp, fsyncs, renames over <path>, fsyncs the dir. The header
 * carries a machine-readable "# state:" line (cursor = next n to scan) so the same
 * file resumes the run. Called every chunk AND on signal, so a kill -9 loses at most
 * one chunk. */

/* --records: dump all records found so far + state (cursor, gbest, zeros). */
static void dump_records(const char*path,const u64*rn,const int*rs,int nrec,
                         u64 cursor,u64 LO,u64 N,int gbest,u64 zeros,int done){
    char tmp[1024]; snprintf(tmp,sizeof tmp,"%s.tmp",path);
    FILE*f=fopen(tmp,"w"); if(!f){ fprintf(stderr,"[ckpt] open %s: %s\n",tmp,strerror(errno)); return; }
    fprintf(f,"# threesquare --records : n s  (s3 record locations and values) in [%llu,%llu]\n",
        (unsigned long long)LO,(unsigned long long)N);
    fprintf(f,"# state: cursor=%llu N=%llu gbest=%d zeros=%llu done=%d\n",
        (unsigned long long)cursor,(unsigned long long)N,gbest,(unsigned long long)zeros,done);
    for(int i=0;i<nrec;i++) fprintf(f,"%llu %d\n",(unsigned long long)rn[i],rs[i]);
    if(fflush(f)||ferror(f)){ fprintf(stderr,"[ckpt] write %s failed\n",tmp); fclose(f); return; }
    fsync(fileno(f)); fclose(f);
    if(rename(tmp,path)){ fprintf(stderr,"[ckpt] rename %s: %s\n",path,strerror(errno)); return; }
    fsync_dir(path);
}
/* resume: load records + state from an existing --records dump. */
static u64 load_records(const char*path,u64*rn,int*rs,int*nrec,int*gbest,u64*zeros){
    FILE*f=fopen(path,"r"); if(!f) return 0;
    char line[256]; u64 cursor=0; *nrec=0;
    while(fgets(line,sizeof line,f)){
        if(line[0]=='#'){ char*p;
            if((p=strstr(line,"cursor="))) cursor=strtoull(p+7,0,10);
            if((p=strstr(line,"gbest="))) *gbest=atoi(p+6);
            if((p=strstr(line,"zeros="))) *zeros=strtoull(p+6,0,10);
            continue; }
        unsigned long long n; int s; if(sscanf(line,"%llu %d",&n,&s)==2){ rn[*nrec]=n; rs[*nrec]=s; (*nrec)++; }
    }
    fclose(f);
    if(cursor) fprintf(stderr,"[resume] %s: cursor=%llu gbest=%d records=%d\n",
        path,(unsigned long long)cursor,*gbest,*nrec);
    return cursor;
}

int main(int c,char**v){
    sqi();
    arm_signals();
    if(c>=3&&!strcmp(v[1],"--check")){
        u64 N=strtoull(v[2],0,10); int bad=0;
        for(u64 n=1;n<=N;n++){
            int rep=is_sum3(n);
            u64 a[3],b[3]; int s1=sval3(n,a),s2=sval3_brute(n,b);
            /* engine and brute must agree, and agree with Legendre on representability */
            int e1=(s1==0x7fffffff), e2=(s2==0x7fffffff);
            if(e1!=(!rep)||e2!=(!rep)||s1!=s2||(!e1&&a[0]*a[0]+a[1]*a[1]+a[2]*a[2]!=n)){
                bad++; if(bad<8)printf("BAD n=%llu fast=%d brute=%d rep=%d tuple(%llu,%llu,%llu)\n",
                    (unsigned long long)n,s1,s2,rep,(unsigned long long)a[0],(unsigned long long)a[1],(unsigned long long)a[2]);}
        }
        printf("s3(n) --check 1..%llu: %s (bad=%d)\n",(unsigned long long)N,bad?"FAIL":"OK",bad); return 0;
    }
    if(c>=3&&!strcmp(v[1],"--records")){
        u64 N=strtoull(v[2],0,10);
        /* OUTFILE mode if a non-numeric 3rd arg is given: self-checkpointing + resumable.
         * Else legacy stdout streaming: --records N [LO] [G0]. */
        const char*out = (c>3 && !(v[3][0]>='0'&&v[3][0]<='9')) ? v[3] : NULL;
        u64 LO = out ? (c>4?strtoull(v[4],0,10):1) : (c>3?strtoull(v[3],0,10):1);
        int gbest = (!out && c>4)?atoi(v[4]):-1;
        if(LO<1) LO=1;
        if(N<LO){ fprintf(stderr,"empty range\n"); return 1; }
        #define CH 10000000ULL
        int*S=malloc(CH*sizeof(int)); if(!S){ fprintf(stderr,"OOM\n"); return 1; } u64 z=0;
        u64 base=LO;
        u64 *rn=NULL; int *rs=NULL, nrec=0, CAP=1<<20;
        if(out){
            rn=malloc(CAP*sizeof(u64)); rs=malloc(CAP*sizeof(int));
            if(!rn||!rs){ fprintf(stderr,"OOM\n"); return 1; }
            u64 cur=load_records(out,rn,rs,&nrec,&gbest,&z); if(cur) base=cur;  /* resume */
        } else printf("# s3 spread records (n s) in [%llu,%llu]\n",(unsigned long long)LO,(unsigned long long)N);
        int stopped=0;
        for(;base<=N;base+=CH){u64 hi=base+CH-1; if(hi>N)hi=N; u64 cnt=hi-base+1;
            #pragma omp parallel for schedule(dynamic,2048)
            for(u64 i=0;i<cnt;i++){u64 o[3]; S[i]=sval3(base+i,o);}
            for(u64 i=0;i<cnt;i++){ if(S[i]==0)z++;
                if(S[i]!=0x7fffffff && S[i]>gbest){gbest=S[i];
                    if(out){ if(nrec<CAP){ rn[nrec]=base+i; rs[nrec]=S[i]; nrec++; } }
                    else { printf("%llu %d\n",(unsigned long long)(base+i),S[i]); fflush(stdout); } } }
            fprintf(stderr,"  ...%llu rec=%d zeros=%llu\n",(unsigned long long)hi,gbest,(unsigned long long)z);
            if(out) dump_records(out,rn,rs,nrec,hi+1,LO,N,gbest,z,(hi>=N));   /* checkpoint each chunk */
            if(g_stop){ stopped=1; fprintf(stderr,"[signal] draining at n=%llu; partial dump saved\n",
                (unsigned long long)hi); break; }
        }
        free(S);
        if(out){ if(!stopped) dump_records(out,rn,rs,nrec,N+1,LO,N,gbest,z,1);
            fprintf(stderr,"%s: %d records, gbest=%d -> %s\n",stopped?"STOPPED":"done",nrec,gbest,out);
            free(rn); free(rs); }
        return stopped?130:0;
    }
    if(c>=4&&!strcmp(v[1],"--bfile")){
        u64 N=strtoull(v[2],0,10);
        FILE*f=fopen(v[3],"w"); if(!f){ fprintf(stderr,"cannot open %s\n",v[3]); return 1; }
        u64 idx=0;                          /* positive integers only (n>=1), per OEIS framing */
        for(u64 n=1;n<=N;n++){ u64 o[3]; int s=sval3(n,o);
            if(s!=0x7fffffff){ idx++; fprintf(f,"%llu %d\n",(unsigned long long)idx,s); } }
        fclose(f);
        fprintf(stderr,"wrote %s (%llu representable terms, n=1..%llu)\n",v[3],(unsigned long long)idx,(unsigned long long)N);
        return 0;
    }
    if(c>=5&&!strcmp(v[1],"--bin")){
        u64 LO=strtoull(v[2],0,10),HI=strtoull(v[3],0,10);
        if(HI<LO){ fprintf(stderr,"--bin: need HI>=LO\n"); return 1; }
        char fb[512]; snprintf(fb,sizeof fb,"%s.xyz.bin",v[4]);
        FILE*f=fopen(fb,"wb"); if(!f){ fprintf(stderr,"cannot open %s\n",fb); return 1; }
        u64 cnt=HI-LO+1; uint32_t*B=malloc(cnt*12);
        if(!B){ fclose(f); fprintf(stderr,"OOM (%llu rows)\n",(unsigned long long)cnt); return 1; }
        #pragma omp parallel for schedule(dynamic,4096)
        for(u64 i=0;i<cnt;i++){u64 o[3]={0,0,0}; sval3(LO+i,o); uint32_t*r=&B[3*i];
            r[0]=o[0];r[1]=o[1];r[2]=o[2];}
        fwrite(B,12,cnt,f); fclose(f); free(B);
        fprintf(stderr,"wrote %s (%llu)\n",fb,(unsigned long long)cnt); return 0;
    }
    if(c<2){ fprintf(stderr,"usage: threesquare <n> | --check N | --records N [OUTFILE] [LO] | --bfile N FILE | --bin LO HI PREFIX\n  (--records with OUTFILE is checkpointed, resumable, and dumps on SIGINT/TERM/HUP)\n"); return 1; }
    u64 n=strtoull(v[1],0,10),o[3]; int s=sval3(n,o);
    if(s==0x7fffffff){ printf("n=%llu  not a sum of three squares (4^a*(8b+7))\n",(unsigned long long)n); return 0; }
    printf("n=%llu  s3(n)=%d  tightest=(%llu,%llu,%llu)  sum=%llu\n",(unsigned long long)n,s,
        (unsigned long long)o[0],(unsigned long long)o[1],(unsigned long long)o[2],
        (unsigned long long)(o[0]*o[0]+o[1]*o[1]+o[2]*o[2]));
    return 0;
}
