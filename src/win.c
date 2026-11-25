#include "gm.h"
#include <bzlib.h>
#include <stdarg.h>
Win W;
static inline uint32_t rd32(size_t o){ uint32_t v; memcpy(&v,W.d+o,4); return v; }
static inline float rdf(size_t o){ float v; memcpy(&v,W.d+o,4); return v; }
#define U32(o) rd32(o)
#define I32(o) ((int32_t)rd32(o))
#define F32(o) rdf(o)
static const char* S(uint32_t o){ return o? (const char*)(W.d+o):""; }
const char* win_str(uint32_t i){ return i<(uint32_t)W.nstr? W.str[i]:""; }
static int tpcmp(const void*a,const void*b){ return 0; }
static uint32_t *tpaddr;
TPag* win_tp(uint32_t addr){
  int lo=0,hi=W.ntp-1;
  while(lo<=hi){int m=(lo+hi)/2; if(tpaddr[m]==addr) return &W.tp[m]; if(tpaddr[m]<addr) lo=m+1; else hi=m-1;}
  return NULL;
}
static int intern(const char*s){
  for(int i=0;i<W.nsym;i++) if(!strcmp(W.sym[i],s)) return i; /* slow but only at load; fine (3k names) */
  W.sym=realloc(W.sym,sizeof(char*)*(W.nsym+1)); W.sym[W.nsym]=s; return W.nsym++;
}
/* ---- QOI (GameMaker variant, after bz2) ---- */
static inline int sx(int v,int bits){ int m=1<<(bits-1); return (v^m)-m; }
static uint32_t* qoi_decode(const uint8_t*b,int len,int w,int h){
  /* GameMaker QOI variant ('fioq'), per UndertaleModTool QoiConverter */
  uint32_t*out=malloc((size_t)w*h*4); if(!out) return NULL;
  int dl=b[8]|(b[9]<<8)|(b[10]<<16)|(b[11]<<24); if(dl+12>len||dl<=0) dl=len-12;
  const uint8_t*p=b+12,*end=b+12+dl; uint8_t r=0,g=0,bl=0,a=255; uint8_t idx[64][4]; memset(idx,0,sizeof idx);
  long run=0, n=(long)w*h;
  for(long i=0;i<n;i++){
    if(run>0) run--;
    else if(p<end){
      int c=*p++;
      if((c&0xC0)==0x00){ r=idx[c][0]; g=idx[c][1]; bl=idx[c][2]; a=idx[c][3]; }
      else if((c&0xE0)==0x40) run=c&0x1F;
      else if((c&0xE0)==0x60){ int b2=*p++; run=(((c&0x1F)<<8)|b2)+32; }
      else if((c&0xC0)==0x80){ r+=sx((c>>4)&3,2); g+=sx((c>>2)&3,2); bl+=sx(c&3,2); }
      else if((c&0xE0)==0xC0){ int b2=*p++; int m=(c<<8)|b2; r+=sx((m>>8)&31,5); g+=sx((m>>4)&15,4); bl+=sx(m&15,4); }
      else if((c&0xF0)==0xE0){ int b2=*p++,b3=*p++; int m=(c<<16)|(b2<<8)|b3; r+=sx((m>>15)&31,5); g+=sx((m>>10)&31,5); bl+=sx((m>>5)&31,5); a+=sx(m&31,5); }
      else { if(c&8) r=*p++; if(c&4) g=*p++; if(c&2) bl=*p++; if(c&1) a=*p++; }
      int hsh=(r^g^bl^a)&63; idx[hsh][0]=r;idx[hsh][1]=g;idx[hsh][2]=bl;idx[hsh][3]=a;
    }
    out[i]=((uint32_t)a<<24)|((uint32_t)r<<16)|((uint32_t)g<<8)|bl;
  }
  return out;
}
static unsigned frame_ctr=0, page_bytes=0;
uint32_t* page_get(int p){
  Page*pg=&W.page[p]; pg->last=++frame_ctr; if(pg->px) return pg->px;
  const uint8_t*b=W.d+W.page_off[p];
  int w=W.page_w[p],h=W.page_h[p];
  uint32_t*res=NULL;
  if(!memcmp(b,"2zoq",4)){
    unsigned ulen=*(uint32_t*)(b+8); uint8_t*tmp=malloc(ulen+16);
    unsigned olen=ulen+16;
    if(BZ2_bzBuffToBuffDecompress((char*)tmp,&olen,(char*)b+12,W.page_len[p]-12>0?W.page_len[p]-12:0x7fffffff,0,0)<0 && olen==0){ free(tmp); return NULL; }
    res=qoi_decode(tmp,olen,w,h); free(tmp);
  } else if(!memcmp(b,"fioq",4)){ res=qoi_decode(b,W.page_len[p],w,h); }
  pg->px=res; pg->w=w; pg->h=h; page_bytes+=w*h*4;
  /* evict LRU if over budget (~160MB) */
  while(page_bytes>160u*1024*1024){
    int best=-1; unsigned bl=0xffffffff;
    for(int i=0;i<W.npage;i++) if(W.page[i].px && i!=p && W.page[i].last<bl){bl=W.page[i].last;best=i;}
    if(best<0) break; free(W.page[best].px); W.page[best].px=NULL; page_bytes-=W.page_w[best]*W.page_h[best]*4;
  }
  return res;
}
static int cmpu(const void*a,const void*b){ uint32_t x=*(uint32_t*)a,y=*(uint32_t*)b; return x<y?-1:x>y; }
int win_load(const char*path){
  FILE*f=fopen(path,"rb"); if(!f){perror(path);return -1;}
  fseek(f,0,SEEK_END); W.size=ftell(f); fseek(f,0,SEEK_SET);
  W.d=malloc(W.size); if(fread(W.d,1,W.size,f)!=W.size){fclose(f);return -1;} fclose(f);
  if(memcmp(W.d,"FORM",4)){fprintf(stderr,"not a data.win\n");return -1;}
  struct{char n[5];uint32_t o,l;} ch[40]; int nch=0; size_t p=8;
  while(p+8<=W.size && nch<40){ memcpy(ch[nch].n,W.d+p,4); ch[nch].n[4]=0; ch[nch].l=U32(p+4); ch[nch].o=p+8; p+=8+ch[nch].l; nch++; }
  #define CH(nm) ({uint32_t _o=0; for(int _i=0;_i<nch;_i++) if(!strcmp(ch[_i].n,nm)) _o=ch[_i].o; _o;})
  #define CHL(nm) ({uint32_t _o=0; for(int _i=0;_i<nch;_i++) if(!strcmp(ch[_i].n,nm)) _o=ch[_i].l; _o;})
  uint32_t g=CH("GEN8"); if(W.d[g+1]!=17 && W.d[g+1]!=16 && W.d[g+1]!=15){fprintf(stderr,"unsupported bytecode %d\n",W.d[g+1]);}
  W.winw=U32(g+60); W.winh=U32(g+64); W.nroomorder=U32(g+128); if(W.nroomorder>512) W.nroomorder=512;
  for(int i=0;i<W.nroomorder;i++) W.roomorder[i]=I32(g+132+4*i);
  /* strings */
  uint32_t o=CH("STRG"); W.nstr=U32(o); W.str=malloc(sizeof(char*)*W.nstr);
  for(int i=0;i<W.nstr;i++) W.str[i]=(const char*)(W.d+U32(o+4+4*i)+4);
  /* TPAG */
  o=CH("TPAG"); W.ntp=U32(o); W.tp=malloc(sizeof(TPag)*W.ntp); tpaddr=malloc(4*W.ntp);
  for(int i=0;i<W.ntp;i++){ uint32_t a=U32(o+4+4*i); tpaddr[i]=a; memcpy(&W.tp[i],W.d+a,22); }
  { /* ensure sorted */ int sorted=1; for(int i=1;i<W.ntp;i++) if(tpaddr[i]<tpaddr[i-1]) sorted=0; if(!sorted){fprintf(stderr,"tpag unsorted\n");return -1;} }
  /* TXTR */
  o=CH("TXTR"); W.npage=U32(o); W.page=calloc(W.npage,sizeof(Page)); W.page_off=malloc(4*W.npage); W.page_len=malloc(4*W.npage); W.page_w=malloc(4*W.npage); W.page_h=malloc(4*W.npage);
  { uint32_t*offs=malloc(4*W.npage);
    for(int i=0;i<W.npage;i++){ uint32_t e=U32(o+4+4*i); W.page_len[i]=U32(e+8); W.page_w[i]=U32(e+12); W.page_h[i]=U32(e+16); offs[i]=U32(e+24); W.page_off[i]=offs[i]; }
    free(offs);
    /* real blob lengths: the stored size field is the decoded-width field here; compute from next blob */
    uint32_t*sorted=malloc(4*(W.npage+1)); for(int i=0;i<W.npage;i++) sorted[i]=W.page_off[i]; sorted[W.npage]=CH("TXTR")+CHL("TXTR"); qsort(sorted,W.npage+1,4,cmpu);
    for(int i=0;i<W.npage;i++){ for(int k=0;k<W.npage;k++) if(sorted[k]==W.page_off[i]){W.page_len[i]=sorted[k+1]-sorted[k];break;} }
    free(sorted);
  }
  /* SPRT */
  o=CH("SPRT"); W.nspr=U32(o); W.spr=calloc(W.nspr,sizeof(Sprite));
  for(int i=0;i<W.nspr;i++){ uint32_t s=U32(o+4+4*i); Sprite*sp=&W.spr[i];
    sp->name=S(U32(s)); sp->w=U32(s+4); sp->h=U32(s+8); sp->ml=I32(s+12); sp->mr=I32(s+16); sp->mb=I32(s+20); sp->mt=I32(s+24); sp->ox=I32(s+48); sp->oy=I32(s+52);
    uint32_t q=s+56; sp->speed=1;
    if(U32(q)==0xFFFFFFFF){ uint32_t ver=U32(q+4), type=U32(q+8); q+=12; if(ver>=2){sp->speed=F32(q);sp->spdtype=U32(q+4);q+=8;} if(ver>=3) q+=8;
      if(type!=0){ sp->nfr=0; continue; } }
    sp->nfr=U32(q); sp->fr=malloc(sizeof(TPag*)*(sp->nfr+1));
    for(int k=0;k<sp->nfr;k++) sp->fr[k]=win_tp(U32(q+4+4*k)); }
  /* BGND (tilesets) */
  o=CH("BGND"); W.nbg=U32(o); W.bg=calloc(W.nbg,sizeof(Tileset));
  for(int i=0;i<W.nbg;i++){ uint32_t s=U32(o+4+4*i); Tileset*t=&W.bg[i]; t->name=S(U32(s)); t->tp=win_tp(U32(s+16));
    t->tw=U32(s+24); t->th=U32(s+28); t->bx=U32(s+32); t->by=U32(s+36); t->cols=U32(s+40); t->count=U32(s+48); }
  /* CODE */
  o=CH("CODE"); W.ncode=U32(o); W.code=calloc(W.ncode,sizeof(Code));
  W.codeoff=o; W.codesz=CHL("CODE");
  for(int i=0;i<W.ncode;i++){ uint32_t e=U32(o+4+4*i); Code*c=&W.code[i]; c->name=S(U32(e)); c->len=U32(e+4);
    { uint16_t a2,b2; memcpy(&a2,W.d+e+8,2); memcpy(&b2,W.d+e+10,2); c->nloc=a2; c->nargs=b2&0x7fff; } int32_t rel=I32(e+12); c->code=W.d+e+12+rel+U32(e+16); c->end=W.d+e+12+rel+c->len; }
  /* resolve variable / function operand references (chains) */
  size_t nw=W.codesz/4+4; W.chainvar=calloc(nw,4); W.chainfn=calloc(nw,4);
  uint32_t cbase=o; /* word index = (addr-cbase)/4 */
  o=CH("VARI"); uint32_t end=o+CHL("VARI"); uint32_t q=o+12; int nv=0;
  W.var=malloc(sizeof(VarDef)*((end-q)/20+1));
  while(q+20<=end){ VarDef*v=&W.var[nv]; v->name=S(U32(q)); v->itype=I32(q+4); v->vid=I32(q+8); int oc=U32(q+12); int32_t fa=I32(q+16);
    v->sym=intern(v->name);
    if(oc>0&&fa>0){ uint32_t a=fa; for(int k=0;k<oc;k++){ W.chainvar[(a+4-cbase)/4]=nv+1; a+=U32(a+4)&0x07FFFFFF; } }
    nv++; q+=20; }
  W.nvar=nv;
  o=CH("FUNC"); int nf=U32(o); W.funcname=malloc(sizeof(char*)*nf); W.funcscript=malloc(4*nf); W.nfunc=nf; q=o+4;
  for(int i=0;i<nf;i++){ W.funcname[i]=S(U32(q)); int oc=U32(q+4); int32_t fa=I32(q+8); q+=12; W.funcscript[i]=-1;
    if(oc>0&&fa>0){ uint32_t a=fa; for(int k=0;k<oc;k++){ W.chainfn[(a-cbase)/4]=i+1; a+=U32(a)&0x07FFFFFF; } } }
  for(int i=0;i<nf;i++) if(!strncmp(W.funcname[i],"gml_Script_",11)){ for(int c=0;c<W.ncode;c++) if(!strcmp(W.code[c].name,W.funcname[i])){W.funcscript[i]=c;break;} }
  /* OBJT */
  o=CH("OBJT"); W.nobj=U32(o); W.obj=calloc(W.nobj,sizeof(Obj));
  for(int i=0;i<W.nobj;i++){ uint32_t s=U32(o+4+4*i); Obj*ob=&W.obj[i]; ob->name=S(U32(s)); ob->spr=I32(s+4); ob->vis=U32(s+8); ob->solid=U32(s+16); ob->depth=I32(s+20); ob->pers=U32(s+24); ob->parent=I32(s+28); ob->mask=I32(s+32);
    uint32_t vc=U32(s+68); uint32_t eq=s+84+vc*8; int nt=U32(eq); if(nt>15) nt=15;
    for(int t=0;t<nt;t++){ uint32_t lp=U32(eq+4+4*t); int n=U32(lp); ob->ev[t].n=n; ob->ev[t].e=malloc(sizeof(Ev)*(n+1));
      for(int k=0;k<n;k++){ uint32_t ep=U32(lp+4+4*k); ob->ev[t].e[k].sub=U32(ep); int na=U32(ep+4); ob->ev[t].e[k].code=-1; if(na>0){ uint32_t ac=U32(ep+8); ob->ev[t].e[k].code=I32(ac+32);} } } }
  /* SCPT */
  o=CH("SCPT"); W.nscr=U32(o); W.scr=malloc(sizeof(Script)*(W.nscr+1));
  for(int i=0;i<W.nscr;i++){ uint32_t s=U32(o+4+4*i); W.scr[i].name=S(U32(s)); W.scr[i].code=I32(s+4); }
  /* SOND + AUDO */
  o=CH("AUDO"); W.naudo=U32(o); W.snd_data=malloc(sizeof(uint8_t*)*(W.naudo+1)); W.snd_len=malloc(4*(W.naudo+1));
  for(int i=0;i<W.naudo;i++){ uint32_t a=U32(o+4+4*i); W.snd_len[i]=U32(a); W.snd_data[i]=W.d+a+4; }
  o=CH("SOND"); W.nsnd=U32(o); W.snd=calloc(W.nsnd,sizeof(Sound));
  for(int i=0;i<W.nsnd;i++){ uint32_t s=U32(o+4+4*i); Sound*sn=&W.snd[i]; sn->name=S(U32(s)); sn->flags=U32(s+4); sn->file=S(U32(s+12)); sn->vol=F32(s+20); sn->audioid=I32(s+32); }
  /* SHDR */
  o=CH("SHDR"); W.nshd=U32(o); W.shd=calloc(W.nshd,sizeof(Shader));
  for(int i=0;i<W.nshd;i++){ uint32_t s=U32(o+4+4*i); W.shd[i].name=S(U32(s)); W.shd[i].frag=(char*)S(U32(s+8+12)); }
  /* ROOM */
  o=CH("ROOM"); W.nroom=U32(o); W.room=calloc(W.nroom,sizeof(Room));
  for(int i=0;i<W.nroom;i++){ uint32_t s=U32(o+4+4*i); Room*r=&W.room[i]; r->name=S(U32(s)); r->w=U32(s+8); r->h=U32(s+12); r->pers=U32(s+20); r->bg=U32(s+24); r->drawbg=U32(s+28); r->cc=I32(s+32);
    uint32_t vp=U32(s+40); r->nviews=U32(vp); if(r->nviews>8) r->nviews=8;
    for(int k=0;k<r->nviews;k++){ uint32_t v=U32(vp+4+4*k); View*vw=&r->views[k]; vw->en=U32(v); vw->x=I32(v+4); vw->y=I32(v+8); vw->w=I32(v+12); vw->h=I32(v+16); vw->px=I32(v+20); vw->py=I32(v+24); vw->pw=I32(v+28); vw->ph=I32(v+32); }
    uint32_t ip=U32(s+48); r->ninst=U32(ip); r->inst=malloc(sizeof(RInst)*(r->ninst+1));
    for(int k=0;k<r->ninst;k++){ uint32_t a=U32(ip+4+4*k); RInst*ri=&r->inst[k]; ri->x=I32(a); ri->y=I32(a+4); ri->obj=I32(a+8); ri->id=I32(a+12); ri->cc=I32(a+16); ri->sx=F32(a+20); ri->sy=F32(a+24); ri->ispd=F32(a+28); ri->iidx=I32(a+32); ri->col=U32(a+36); ri->rot=F32(a+40); ri->pre=I32(a+44); }
    uint32_t lp=U32(s+8+4*20); r->nlayers=U32(lp); r->layers=calloc(r->nlayers+1,sizeof(Layer));
    for(int k=0;k<r->nlayers;k++){ uint32_t l=U32(lp+4+4*k); Layer*L=&r->layers[k]; L->name=S(U32(l)); L->id=U32(l+4); L->type=U32(l+8); L->depth=I32(l+12); L->xo=F32(l+16); L->yo=F32(l+20); L->hs=F32(l+24); L->vs=F32(l+28); L->vis=U32(l+32);
      uint32_t dd=l+48;
      if(L->type==2){ L->ninst=U32(dd); L->inst=malloc(4*(L->ninst+1)); for(int j=0;j<L->ninst;j++) L->inst[j]=U32(dd+4+4*j); }
      else if(L->type==4){ L->tset=I32(dd); L->tx=U32(dd+4); L->ty=U32(dd+8); L->tiles=(uint32_t*)(W.d+dd+12); }
      else if(L->type==1){ L->bfg=U32(dd+4); L->bspr=I32(dd+8); L->bth=U32(dd+12); L->btv=U32(dd+16); L->bstretch=U32(dd+20); L->bcol=U32(dd+24); L->bspd=F32(dd+32); L->vis = L->vis && U32(dd); } }
  }
  fprintf(stderr,"loaded: %d sprites %d objs %d rooms %d code %d vars %d funcs %d syms\n",W.nspr,W.nobj,W.nroom,W.ncode,W.nvar,W.nfunc);
  return 0;
}
