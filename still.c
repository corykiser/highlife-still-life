#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
// max live cells of a still life in an n x n box, rule B<birthmask>/S23, by frontier (tensor-network) contraction
int main(int argc,char**argv){
  int n=atoi(argv[1]); unsigned B=0; for(char*p=argv[2];*p;p++) B|=1u<<(*p-'0');
  int L=2*n+2; uint64_t S=1ULL<<L, mask=S-1;
  uint8_t *a=calloc(S,1),*b=calloc(S,1); a[0]=1;
  uint64_t m1[64],m2=0; 
  for(int j=0;j<n;j++){ uint64_t m=0; if(j>=1){ m=(1ULL<<(2*n+1))|(1ULL<<(2*n))|(1ULL<<n)|2|1; if(j>=2) m|=(1ULL<<(2*n+2))|(1ULL<<(n+2))|4; } m1[j]=m; }
  m2=(1ULL<<(2*n+1))|(1ULL<<(2*n))|(1ULL<<(n+1))|2|1;
  uint64_t v3=(1ULL)|(1ULL<<n)|(1ULL<<(2*n));
  for(int i=0;i<n+2;i++) for(int j=0;j<n;j++){
    memset(b,0,S);
    int maxbit=(i<n)?1:0;
    for(uint64_t s=0;s<S;s++){ uint8_t v=a[s]; if(!v) continue;
      for(int bit=0;bit<=maxbit;bit++){
        uint64_t x=(s<<1)|bit;
        if((j==0||j==n-1)&&((x&v3)==v3)) continue;
        if(j>=1){ int c=__builtin_popcountll(x&m1[j]); int al=(x>>(n+1))&1;
          if(al){ if(c!=2&&c!=3) continue; } else if((B>>c)&1) continue; }
        if(j==n-1){ int c=__builtin_popcountll(x&m2); int al=(x>>n)&1;
          if(al){ if(c!=2&&c!=3) continue; } else if((B>>c)&1) continue; }
        uint64_t t=x&mask; uint8_t nv=v+bit; if(nv>b[t]) b[t]=nv;
      } }
    uint8_t*t=a;a=b;b=t;
  }
  int best=0; for(uint64_t s=0;s<S;s++) if(a[s]>best) best=a[s];
  printf("n=%d B%s/S23 max=%d\n",n,argv[2],best-1); return 0;
}
