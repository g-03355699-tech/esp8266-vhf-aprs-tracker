#include "ax25.h"
#include "kiss.h"
#include "aprs.h"
#include <cassert>
int main(){
  PosData p{3.33333,101.25,90,30.0f/1.852f,100};
  char info[128];
  aprsPosition(info,128,p,'/','>',false,true,"Test 12.6V"); printf("%s\n",info);
  double la,lo; assert(aprsParsePosition((uint8_t*)info,strlen(info),la,lo)); printf("parse %f %f\n",la,lo);
  aprsPosition(info,128,p,'/','>',true,true,"Test"); printf("%s\n",info);
  assert(aprsParsePosition((uint8_t*)info,strlen(info),la,lo)); printf("parse c %f %f\n",la,lo);
  p.lat=59.99999; aprsPosition(info,128,p,'/','>',false,false,""); printf("%s\n",info);
  uint8_t fr[300]; size_t n=ax25Encode(fr,300,"APZ100","9M2IBR",9,"WIDE1-1,WIDE2-1","!0320.00N/10115.00E>");
  for(size_t i=0;i<n;i++)printf("%02X ",fr[i]); printf("\n");
  Ax25Frame f; assert(ax25Decode(fr,n,f)); char l[200]; ax25ToTnc2(f,l,200); printf("%s\n",l);
  uint8_t k[600]; uint8_t data[]={1,0xC0,2,0xDB,3}; size_t kn=kissEncode(k,600,data,5);
  KissDecoder d; bool got=false; for(size_t i=0;i<kn;i++) if(d.feed(k[i])) got=true;
  assert(got && d.frameLen()==5 && !memcmp(d.frame(),data,5));
  // full chain via KISS
  kn=kissEncode(k,600,fr,n); KissDecoder d2; for(size_t i=0;i<kn;i++) if(d2.feed(k[i])){ assert(ax25Decode(d2.frame(),d2.frameLen(),f)); }
  printf("dist %.1f km brg %d\n", distanceKm(3.1,101.5,3.33,101.25), bearingDeg(3.1,101.5,3.33,101.25));
  // empty path
  n=ax25Encode(fr,300,"APZ100","9M2IBR",9,"",">hi"); assert(ax25Decode(fr,n,f)); ax25ToTnc2(f,l,200); printf("%s\n",l);
  puts("OK");
}
