#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){int n=atoi(v[1]);unsigned B=0;for(char*p=v[2];*p;p++)B|=1u<<(*p-'0');int N=n+2,best=0;
 for(unsigned long g=0;g<(1UL<<(n*n));g++){int pc=__builtin_popcountl(g);if(pc<=best)continue;int ok=1;
  for(int r=-1;r<=n&&ok;r++)for(int q=-1;q<=n&&ok;q++){int cnt=0;
   for(int dr=-1;dr<=1;dr++)for(int dq=-1;dq<=1;dq++){if(!dr&&!dq)continue;int a=r+dr,b=q+dq;if(a>=0&&a<n&&b>=0&&b<n)cnt+=(g>>(a*n+b))&1;}
   int al=(r>=0&&r<n&&q>=0&&q<n)?(g>>(r*n+q))&1:0; if(al){if(cnt!=2&&cnt!=3)ok=0;}else if((B>>cnt)&1)ok=0;}
  if(ok)best=pc;}
 printf("brute n=%d B%s max=%d\n",n,v[2],best);}
