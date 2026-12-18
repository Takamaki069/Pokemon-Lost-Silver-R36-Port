/* ---- runtime part 1: values, memory, instances, variables, VM ---- */
#include "rti.h"
#include <stdarg.h>
#define NSTACK 65536
uint32_t rt_fb[FBW*FBH]; int rt_quit=0, rt_reset_req=0;
static V stk[NSTACK]; static int sp=0;
V R(double d){ V v; v.t=T_R; v.sz=8; v.d=d; return v; }
static V U(void){ V v; memset(&v,0,sizeof v); v.sz=16; return v; }
static V SV(const char*s){ V v; v.t=T_S; v.sz=16; v.s=s; return v; }
static int vmdepth=0;
/* deferred frees */
static void **zomb; static int nz=0,capz=0; static Arr**zarr; static int nza=0,capza=0;
static void zpush(void*p){ if(nz==capz){capz=capz?capz*2:256; zomb=realloc(zomb,capz*sizeof(void*));} zomb[nz++]=p; }
static void arr_release(Arr*a){ if(!a) return; if(--a->rc<=0){ if(nza==capza){capza=capza?capza*2:256; zarr=realloc(zarr,capza*sizeof(Arr*));} zarr[nza++]=a; } }
static void gc_flush(void){
  while(nza>0){ Arr*a=zarr[--nza]; if(a->rc>0) continue;
    for(int i=0;i<a->n;i++){ V*e=&a->v[i]; if(e->t==T_S) zpush((void*)e->s); else if(e->t==T_A) arr_release(e->a); }
    free(a->v); free(a); }
  for(int i=0;i<nz;i++) free(zomb[i]); nz=0;
}
static const char* tmps(const char*s){ char*c=strdup(s); zpush(c); return c; }
static const char* tmpsn(const char*s,int n){ char*c=malloc(n+1); memcpy(c,s,n); c[n]=0; zpush(c); return c; }
static Arr* arr_new(int n){ Arr*a=calloc(1,sizeof(Arr)); a->n=n; a->cap=n?n:4; a->v=calloc(a->cap,sizeof(V)); for(int i=0;i<a->cap;i++) a->v[i].sz=16; return a; }
static void arr_grow(Arr*a,int n){ if(n>a->cap){ int nc=a->cap*2; if(nc<n) nc=n; a->v=realloc(a->v,nc*sizeof(V)); for(int i=a->cap;i<nc;i++){memset(&a->v[i],0,sizeof(V));a->v[i].sz=16;} a->cap=nc; } if(n>a->n) a->n=n; }
static void slot_set(V*d,V v){
  V old=*d;
  if(v.t==T_S){ v.s=strdup(v.s); } else if(v.t==T_A) v.a->rc++;
  *d=v; d->sz=16;
  if(old.t==T_S) zpush((void*)old.s); else if(old.t==T_A) arr_release(old.a);
}
static Arr* arr_clone(Arr*a){ Arr*c=arr_new(a->n); for(int i=0;i<a->n;i++){ c->v[i]=a->v[i]; if(c->v[i].t==T_S) c->v[i].s=strdup(c->v[i].s); else if(c->v[i].t==T_A) c->v[i].a->rc++; } return c; }
/* make slot hold a uniquely-owned array (COW) */
static Arr* slot_arr_w(V*s){
  if(s->t!=T_A){ Arr*a=arr_new(0); a->rc=1; V old=*s; s->t=T_A; s->sz=16; s->a=a; if(old.t==T_S) zpush((void*)old.s); return a; }
  if(s->a->rc>1){ Arr*c=arr_clone(s->a); c->rc=1; s->a->rc--; s->a=c; }
  return s->a;
}
static double num(V v){ return v.t==T_R? v.d : (v.t==T_S? atof(v.s):0); }
static int truthy(V v){ return v.t==T_R && v.d>0.5; }
static const char* fmtnum(double d){
  char b[64]; if(d==floor(d) && fabs(d)<1e15) snprintf(b,sizeof b,"%.0f",d); else { snprintf(b,sizeof b,"%.2f",d); char*e=b+strlen(b)-1; while(*e=='0') *e--=0; if(*e=='.') *e=0; }
  return tmps(b);
}
static const char* vstr(V v){ if(v.t==T_S) return v.s; if(v.t==T_R) return fmtnum(v.d); return ""; }
/* ---- instances ---- */
static Inst **insts; static int ninst=0,capinst=0; static int next_id=300000;
static Inst *g_self,*g_other;
static V *globals; /* by sym */
static int *bi_of; /* sym -> builtin id */
#define NLOCMAX 1024
static int *lslot; static int nloc_total=0;
enum{B_NONE=0,B_X,B_Y,B_XP,B_YP,B_HS,B_VS,B_SPD,B_DIR,B_FRIC,B_GRAV,B_GDIR,B_SPR,B_II,B_ISP,B_XS,B_YS,B_ANG,B_ALPHA,B_BLEND,B_NUM,B_VIS,B_SOLID,B_DEPTH,B_PERS,B_ID,B_OBJ,B_MASK,B_ALARM,B_SW,B_SH,B_BL,B_BR,B_BT,B_BB,B_XST,B_YST,B_LAYER,
 G_ROOM,G_RW,G_RH,G_RSPD,G_KEY,G_LKEY,G_VCAM,G_APPSURF,G_TIME,G_FPS,G_ARGC,G_MX,G_MY,B_ARG};
static const char*bnames[]={0,"x","y","xprevious","yprevious","hspeed","vspeed","speed","direction","friction","gravity","gravity_direction","sprite_index","image_index","image_speed","image_xscale","image_yscale","image_angle","image_alpha","image_blend","image_number","visible","solid","depth","persistent","id","object_index","mask_index","alarm","sprite_width","sprite_height","bbox_left","bbox_right","bbox_top","bbox_bottom","xstart","ystart","layer","room","room_width","room_height","room_speed","keyboard_key","keyboard_lastkey","view_camera","application_surface","current_time","fps","argument_count","mouse_x","mouse_y"};
static int cur_room=-1, pending_room=-2; static int vk_key=0,vk_last=0;
static double cam_x=0,cam_y=0; static unsigned frame_no=0;
static int obj_is_slow(int o,int t){ while(o>=0){ if(o==t) return 1; o=W.obj[o].parent; if(o<-1) break; } return 0; }
static uint8_t *isa_tab=NULL, *ev_has=NULL;   /* isa_tab[o*nobj+t], ev_has[o*15+type] */
static inline int obj_is(int o,int t){ if(o<0||t<0) return 0; if(isa_tab&&o<W.nobj&&t<W.nobj) return isa_tab[o*W.nobj+t]; return obj_is_slow(o,t); }
static Inst* inst_by_id(int id){ for(int i=0;i<ninst;i++) if(insts[i]->id==id && insts[i]->alive) return insts[i]; return NULL; }
static V* ivar(Inst*in,int sym,int create){
  for(int i=0;i<in->nv;i++) if(in->vk[i]==sym) return &in->vv[i];
  if(!create) return NULL;
  if(in->nv==in->cap){ in->cap=in->cap?in->cap*2:8; in->vk=realloc(in->vk,in->cap*sizeof(int)); in->vv=realloc(in->vv,in->cap*sizeof(V)); }
  in->vk[in->nv]=sym; memset(&in->vv[in->nv],0,sizeof(V)); in->vv[in->nv].sz=16; return &in->vv[in->nv++];
}
static Sprite* spr_of(int s){ return (s>=0&&s<W.nspr)? &W.spr[s]:NULL; }
static void inst_bbox(Inst*in,double x,double y,double*l,double*t,double*r,double*b){
  Sprite*s=spr_of(in->mask>=0?in->mask:in->spr);
  if(!s){ *l=x;*t=y;*r=x;*b=y;return; }
  double x1=x+(s->ml-s->ox)*in->xs, x2=x+(s->mr+1-s->ox)*in->xs, y1=y+(s->mt-s->oy)*in->ys, y2=y+(s->mb+1-s->oy)*in->ys;
  *l=x1<x2?x1:x2; *r=x1<x2?x2:x1; *t=y1<y2?y1:y2; *b=y1<y2?y2:y1;
}
static void set_spd_dir(Inst*in){ in->spd=sqrt(in->hs*in->hs+in->vs*in->vs); if(in->spd>0.0001){ double d=atan2(-in->vs,in->hs)*180/M_PI; if(d<0)d+=360; in->dir=d; } }
static void set_hv(Inst*in){ in->hs=in->spd*cos(in->dir*M_PI/180); in->vs=-in->spd*sin(in->dir*M_PI/180); }
/* resolve an instance specifier to a list */
static int resolve(double d,Inst**out,int max){
  int n=0;
  if(d==-1){ if(g_self) out[n++]=g_self; return n; }
  if(d==-2){ if(g_other) out[n++]=g_other; return n; }
  if(d==-3){ for(int i=0;i<ninst&&n<max;i++) if(insts[i]->alive&&insts[i]->active) out[n++]=insts[i]; return n; }
  if(d<0) return 0;
  if(d>=100000){ Inst*in=inst_by_id((int)d); if(in) out[n++]=in; return n; }
  for(int i=0;i<ninst&&n<max;i++) if(insts[i]->alive&&insts[i]->active&&obj_is(insts[i]->obj,(int)d)) out[n++]=insts[i];
  return n;
}
static V room_const(int b){
  switch(b){ case G_ROOM:return R(cur_room); case G_RW:return R(cur_room>=0?W.room[cur_room].w:0); case G_RH:return R(cur_room>=0?W.room[cur_room].h:0);
   case G_RSPD:return R(60); case G_KEY:return R(vk_key); case G_LKEY:return R(vk_last); case G_VCAM:return R(0); case G_APPSURF:return R(0);
   case G_TIME:return R((double)clock()*1000.0/CLOCKS_PER_SEC); case G_FPS:return R(60); case G_MX:case G_MY:return R(0); }
  return U();
}
static V bget(Inst*in,int b,int idx){
  switch(b){
   case B_X:return R(in->x); case B_Y:return R(in->y); case B_XP:return R(in->xp); case B_YP:return R(in->yp);
   case B_HS:return R(in->hs); case B_VS:return R(in->vs); case B_SPD:return R(in->spd); case B_DIR:return R(in->dir);
   case B_FRIC:return R(in->fric); case B_GRAV:return R(in->grav); case B_GDIR:return R(in->gdir);
   case B_SPR:return R(in->spr); case B_II:return R(in->ii); case B_ISP:return R(in->isp); case B_XS:return R(in->xs); case B_YS:return R(in->ys);
   case B_ANG:return R(in->ang); case B_ALPHA:return R(in->alpha); case B_BLEND:return R(in->blend);
   case B_NUM:{Sprite*s=spr_of(in->spr);return R(s?s->nfr:0);} case B_VIS:return R(in->vis); case B_SOLID:return R(in->solid);
   case B_DEPTH:return R(in->depth); case B_PERS:return R(in->pers); case B_ID:return R(in->id); case B_OBJ:return R(in->obj); case B_MASK:return R(in->mask);
   case B_ALARM:return R(idx>=0&&idx<12?in->alarm[idx]:-1);
   case B_SW:{Sprite*s=spr_of(in->spr);return R(s?s->w*in->xs:0);} case B_SH:{Sprite*s=spr_of(in->spr);return R(s?s->h*in->ys:0);}
   case B_BL:{double l,t,r,b;inst_bbox(in,in->x,in->y,&l,&t,&r,&b);return R(l);} case B_BR:{double l,t,r,b;inst_bbox(in,in->x,in->y,&l,&t,&r,&b);return R(r-1);}
   case B_BT:{double l,t,r,b;inst_bbox(in,in->x,in->y,&l,&t,&r,&b);return R(t);} case B_BB:{double l,t,r,b;inst_bbox(in,in->x,in->y,&l,&t,&r,&b);return R(b-1);}
   case B_XST:return R(in->xs0); case B_YST:return R(in->ys0); case B_LAYER:return R(0);
  }
  return U();
}
static void bset(Inst*in,int b,int idx,V v){
  double d=num(v);
  switch(b){
   case B_X:in->x=d;break; case B_Y:in->y=d;break; case B_XP:in->xp=d;break; case B_YP:in->yp=d;break;
   case B_HS:in->hs=d;set_spd_dir(in);break; case B_VS:in->vs=d;set_spd_dir(in);break;
   case B_SPD:in->spd=d;set_hv(in);break; case B_DIR:in->dir=d;set_hv(in);break;
   case B_FRIC:in->fric=d;break; case B_GRAV:in->grav=d;break; case B_GDIR:in->gdir=d;break;
   case B_SPR:if((int)d!=in->spr){ in->spr=(int)d; } break; case B_II:in->ii=d;break; case B_ISP:in->isp=d;break; case B_XS:in->xs=d;break; case B_YS:in->ys=d;break;
   case B_ANG:in->ang=d;break; case B_ALPHA:in->alpha=d;break; case B_BLEND:in->blend=(uint32_t)d;break;
   case B_VIS:in->vis=d>0.5;break; case B_SOLID:in->solid=d>0.5;break; case B_DEPTH:in->depth=(int)d;break; case B_PERS:in->pers=d>0.5;break;
   case B_MASK:in->mask=(int)d;break; case B_ALARM:if(idx>=0&&idx<12) in->alarm[idx]=d;break;
   case B_XST:in->xs0=d;break; case B_YST:in->ys0=d;break;
   case G_KEY:vk_key=(int)d;break; case G_LKEY:vk_last=(int)d;break;
  }
}
/* variable access ------------------------------------------------ */
typedef struct { Inst*self,*other; V*loc; V*args; int nargs; int evobj,evtype,evsub; } Frame;
static int dbg_trace=-1; static int DT(void){ if(dbg_trace<0) dbg_trace=getenv("LS_TRACE")!=NULL; return dbg_trace; }
Frame *g_frame;
const char*g_dbg_code=""; int g_dbg_pc=0; const char*g_dbg_stage="init"; int g_dbg_fn=-1; static const char*cur_cn="";
static const char*cur_cn_dummy;
static V getvar(Frame*f,int it,int vt,int vidx,double instv,int idx){
  VarDef*vd=&W.var[vidx]; int sym=vd->sym; int b=bi_of[sym];
  if(!strncmp(vd->name,"argument",8)&&vd->name[8]>='0'&&vd->name[8]<='9'){ int k=atoi(vd->name+8); return k<f->nargs? f->args[k]:U(); }
  if(b>=G_ROOM && b<B_ARG) return room_const(b);
  double target; 
  if(vt==0xA0||vt==0xE0){ target=it; if(vt==0xE0&&it>=0) target=it+100000; }
  else target=instv;
  if(target==-6) target=-1;
  if(target==-7) { /* local (direct or via stack-instance form) */ V*s=&f->loc[lslot[vd->sym]]; if(idx>=0&&s->t==T_A) return idx<s->a->n? s->a->v[idx]:U(); return *s; }
  if(it==-15 && vt==0xA0){ int k=atoi(vd->name+8); if(!strncmp(vd->name,"argument",8)&&vd->name[8]>='0'&&vd->name[8]<='9') return k<f->nargs? f->args[k]:U(); return U(); }
  if(target==-5 && vt==0xA0){ V*s=&globals[sym]; if(idx>=0&&s->t==T_A) return idx<s->a->n? s->a->v[idx]:U(); return *s; }
  if(b==G_ROOM) return room_const(b);
  Inst*list[1]; int n;
  if(vt==0xA0 && it>=0){ /* object: first instance */
    n=0; for(int i=0;i<ninst;i++) if(insts[i]->alive&&insts[i]->active&&obj_is(insts[i]->obj,it)){ list[n++]=insts[i]; break; }
  } else if(target==-5){ V*s=&globals[sym]; if(idx>=0&&s->t==T_A) return idx<s->a->n? s->a->v[idx]:U(); return *s; }
  else n=resolve(target,list,1);
  if(n==0) return U();
  Inst*in=list[0];
  if(b&&b<G_ROOM) return bget(in,b,idx);
  V*s=ivar(in,sym,0); if(!s) return U();
  if(idx>=0&&s->t==T_A) return idx<s->a->n? s->a->v[idx]:U();
  return *s;
}
/* slot pointer for write access (creates instance vars) */
static V* var_slot(Frame*f,int it,int vt,int vidx,double instv){
  VarDef*vd=&W.var[vidx]; int sym=vd->sym; int b=bi_of[sym]; if(b) return NULL;
  double target; if(vt==0xA0||vt==0xE0){ target=it; if(vt==0xE0&&it>=0) target=it+100000; } else target=instv; if(target==-6) target=-1;
  if(target==-7) return &f->loc[lslot[vd->sym]];
  if(target==-5) return &globals[sym];
  Inst*list[4]; int n;
  if(vt==0xA0&&it>=0){ n=0; for(int i=0;i<ninst;i++) if(insts[i]->alive&&insts[i]->active&&obj_is(insts[i]->obj,it)){ list[n++]=insts[i]; break; } }
  else n=resolve(target,list,1);
  if(n==0) return NULL; return ivar(list[0],sym,1);
}
static void setslot(V*s,int idx,V v,int forcearr){
  if(idx>=0 && (s->t==T_A||forcearr||s->t==T_U)){ Arr*a=slot_arr_w(s); arr_grow(a,idx+1); slot_set(&a->v[idx],v); }
  else slot_set(s,v);
}
static void setvar(Frame*f,int it,int vt,int vidx,double instv,int idx,V v){
  VarDef*vd=&W.var[vidx]; static const char*dbgv=(const char*)-1; if(dbgv==(const char*)-1) dbgv=getenv("LS_VAR"); if(dbgv&&!strcmp(vd->name,dbgv)) fprintf(stderr,"set %s it=%d vt=%x inst=%g val=%g in %s\n",vd->name,it,vt,instv,num(v),cur_cn); int sym=vd->sym; int b=bi_of[sym];
  double target; if(vt==0xA0||vt==0xE0){ target=it; if(vt==0xE0&&it>=0) target=it+100000; } else target=instv; if(target==-6) target=-1;
  if(target==-7){ setslot(&f->loc[lslot[vd->sym]],idx,v,0); return; }
  if(vt==0xA0&&it==-15) return;
  if(target==-5&&vt==0xA0){ setslot(&globals[sym],idx,v,0); return; }
  Inst*list[4096]; int n;
  if(vt==0xA0&&it>=0) n=resolve(it,list,4096); else if(target==-5){ setslot(&globals[sym],idx,v,0); return; } else n=resolve(target,list,4096);
  for(int k=0;k<n;k++){ Inst*in=list[k];
    if(b&&b<G_ROOM){ bset(in,b,idx,v); continue; }
    if(b>=G_ROOM&&b<B_ARG){ bset(in,b,idx,v); continue; }
    setslot(ivar(in,sym,1),idx,v,0); }
}
