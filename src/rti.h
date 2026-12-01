#ifndef RTI_H
#define RTI_H
#include "gm.h"
#include "rt.h"
#include <time.h>
enum{T_U=0,T_R,T_S,T_A};
typedef struct Arr Arr;
typedef struct { uint8_t t,sz; union{double d;const char*s;Arr*a;}; } V;
struct Arr{int rc,n,cap;V*v;};
typedef struct Inst { int id,obj,alive,active,created,layerdepth; double x,y,xp,yp,hs,vs,spd,dir,fric,grav,gdir,xs0,ys0;
  int spr,mask,vis,solid,depth,pers; double ii,isp,xs,ys,ang,alpha; uint32_t blend; double alarm[12];
  int rev; double cx,cy; int *vk; V*vv; int nv,cap; } Inst;
V R(double d);
#endif
