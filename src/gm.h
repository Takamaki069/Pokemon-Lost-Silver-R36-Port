#ifndef GM_H
#define GM_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef struct { uint16_t sx,sy,sw,sh,tx,ty,tw,th,bw,bh,page; } TPag;
typedef struct { int w,h; uint32_t *px; unsigned last; } Page;     /* ABGR->we store as 0xAARRGGBB */
typedef struct { const char*name; int w,h,ml,mr,mt,mb,ox,oy,nfr; TPag **fr; float speed; int spdtype;
  uint32_t **own; /* runtime-created: per-frame RGBA (0xAARRGGBB) w*h */ } Sprite;
typedef struct { const char*name; TPag*tp; int tw,th,bx,by,cols,count; } Tileset;
typedef struct { int ev[15][1]; } Dummy;
typedef struct { int sub; int code; } Ev;
typedef struct { Ev*e; int n; } EvList;
typedef struct { const char*name; int spr,vis,solid,depth,pers,parent,mask; EvList ev[15]; } Obj;
typedef struct { float x,y; int obj,id,cc; float sx,sy,ispd; int iidx; uint32_t col; float rot; int pre; } RInst;
typedef struct { int en,x,y,w,h,px,py,pw,ph; } View;
typedef struct { const char*name; int id,type,depth,vis; float xo,yo,hs,vs;
  int ninst; int*inst; int tset,tx,ty; uint32_t*tiles;
  int bspr,bfg,bth,btv,bstretch; uint32_t bcol; float bspd; } Layer;
typedef struct { const char*name; int w,h,pers; uint32_t bg; int drawbg,cc; View views[8]; int nviews;
  int ninst; RInst*inst; int nlayers; Layer*layers; } Room;
typedef struct { const char*name; uint8_t*code,*end; int len; int nloc,nargs; } Code;
typedef struct { const char*name; int ref_chain_dummy; int vid, itype; int sym; } VarDef;
typedef struct { const char*name; int code; } Script;
typedef struct { const char*name; int flags; const char*file; float vol; int audioid; } Sound;
typedef struct { const char*name; int type; char*frag; } Shader;
typedef struct {
  uint8_t*d; size_t size;
  int nstr; const char**str;
  int nspr; Sprite*spr; int nbg; Tileset*bg; int nobj; Obj*obj; int nroom; Room*room;
  int ncode; Code*code; int nvar; VarDef*var; int nfunc; const char**funcname; int *funcscript;
  int nscr; Script*scr; int nsnd; Sound*snd; uint8_t**snd_data; int*snd_len; int naudo;
  int nshd; Shader*shd; int npage; Page*page; uint32_t*page_off; int*page_len; int*page_w,*page_h;
  int ntp; TPag*tp;
  int roomorder[512]; int nroomorder; int winw,winh;
  uint8_t*codebase; int codebase_off;
  int nsym; const char**sym;   /* interned var names */
  int *varsym;                 /* per VARDEF -> sym */
  int *chainvar, *chainfn;     /* by code-address/4 : resolved index (+1) for operand words */
  size_t codeoff, codesz;
} Win;
extern Win W;
int win_load(const char*path);
TPag* win_tp(uint32_t addr);
uint32_t* page_get(int p);
const char* win_str(uint32_t i);
#endif
