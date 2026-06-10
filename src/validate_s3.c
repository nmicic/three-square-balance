/* validate_s3.c -- independent validator for the three-square record-location sequence.
 *
 * Purpose: confirm the phase-1 record-location claims with an engine written from
 * scratch. The core s3(n) here searches x ASCENDING (smallest largest-part first),
 * whereas threesquare.c searches DESCENDING; agreement is a genuine cross-check,
 * not a shared bug.
 *
 * This is the reference/arbiter: correctness over speed. It is single-threaded; use
 * the optimized threesquare.c engine for long production scans.
 *
 * Build:  cc -O2 -o validate_s3 validate_s3.c -lm
 * Run:    ./validate_s3 <K>
 *         scans k = 0..K once, prints PASS/FAIL for each claim:
 *           [I] identity   s3(4k) == 2*s3(k)                  (sanity guard)
 *           [S] seeds      primitive record locations == {1,10,37,58,130,445}
 *
 * Limits: uses signed 64-bit; valid while 4k and x*x stay below ~9.2e18, i.e. k up to ~2e18.
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static int sq64[64];
static void init_sq(void){ for(int i=0;i<64;i++) sq64[i]=0; for(int i=0;i<64;i++) sq64[(i*i)&63]=1; }

/* exact floor(sqrt(x)) via FP seed + integer correction (FP-precision independent) */
static long long isqrtll(long long x){
    if(x<0) return -1; if(x==0) return 0;
    long long r=(long long)sqrtl((long double)x);
    while(r>0 && r*r>x) r--;
    while((r+1)*(r+1)<=x) r++;
    return r;
}
static int isq(long long x){
    if(x<0) return 0;
    if(!sq64[x&63]) return 0;           /* cheap reject of ~7/8 of non-squares */
    long long r=isqrtll(x); return r*r==x;
}

/* minimal three-square spread: min over n=x^2+y^2+z^2, x>=y>=z>=0, of (x-z); -1 if no rep.
 * Independent of threesquare.c: fix z, then scan x UPWARD from ceil(sqrt(m/2)); first valid x
 * gives the smallest spread for that z. Early breaks once x-z can no longer beat best. */
static long long s3(long long n){
    if(n==0) return 0;
    long long best=-1;
    long long zr=isqrtll(n/3);                       /* largest z with 3z^2<=n */
    for(long long z=zr; z>=0; z--){
        long long m=n-z*z;                           /* = x^2+y^2, with x>=y>=z */
        long long xlo=isqrtll(m/2); while(2*xlo*xlo<m) xlo++;   /* ceil(sqrt(m/2)) so y<=x */
        if(best>=0 && xlo-z>=best) break;            /* xlo-z grows as z falls -> done */
        long long xhi=isqrtll(m);                    /* x<=sqrt(m) (y>=0) */
        for(long long x=xlo; x<=xhi; x++){
            if(best>=0 && x-z>=best) break;
            long long y2=m-x*x;
            if(isq(y2)){ long long y=isqrtll(y2); if(y>=z){ best=x-z; break; } }
        }
    }
    return best;                                     /* -1 iff n = 4^a(8b+7) */
}

static const long long KNOWN_SEEDS[6]={1,10,37,58,130,445};

int main(int argc,char**argv){
    if(argc<2){ fprintf(stderr,"usage: %s K\n",argv[0]); return 2; }
    init_sq();
    long long K=atoll(argv[1]);
    long long recloc[1024]; int nrec=0;                    /* record locations            */
    long long seeds[1024]; int nseed=0; int anomaly=0;     /* primitive records (seeds)   */
    long long rmax=-1;

    for(long long k=0;k<=K;k++){
        long long s=s3(k);
        if(s<0) continue;
        if(k>=1 && s>rmax){                                /* new record (positive k only; T2 is offset 1) */
            rmax=s;
            int prim;
            if((k&3)!=0) prim=1;                            /* 4 not | k  => primitive   */
            else { prim=1; for(int i=0;i<nrec;i++) if(recloc[i]==k/4){ prim=0; break; }
                   if(prim) anomaly=1; }                    /* 4|k but k/4 not a record! */
            if(prim && nseed<1024) seeds[nseed++]=k;
            if(nrec<1024) recloc[nrec++]=k;
        }
        if(k>0 && (k%100000000)==0) fprintf(stderr,"  ...%lld (rmax=%lld)\n",k,rmax);
    }

    int fail=0;

    /* [I] identity s3(4k)==2 s3(k), checked up to min(K,1e7) */
    { long long tb=K/4; if(tb>10000000) tb=10000000; long long bad=0;
      for(long long k=1;k<=tb;k++){ long long sk=s3(k); if(sk>=0 && s3(4*k)!=2*sk) bad++; }
      printf("[I] identity s3(4k)=2 s3(k) to k=%lld : %s (violations=%lld)\n",
             tb,bad?"FAIL":"PASS",bad); if(bad) fail=1; }

    /* [S] seeds == {1,10,37,58,130,445} (when K>=445) */
    { int ok = (K<445) ? 1 : (nseed==6);
      if(K>=445) for(int i=0;i<6 && i<nseed;i++) if(seeds[i]!=KNOWN_SEEDS[i]) ok=0;
      printf("[S] seeds    found %d primitive record(s):",nseed);
      for(int i=0;i<nseed;i++) printf(" %lld",seeds[i]);
      printf("  : %s%s\n", ok?"PASS":"FAIL", anomaly?"  *** ANOMALY: a 4|k record whose k/4 is not a record ***":"");
      if(!ok||anomaly) fail=1; }

    printf("\n==== %s ==== (scan k=0..%lld)\n", fail?"FAIL":"ALL PASS", K);
    return fail?1:0;
}
