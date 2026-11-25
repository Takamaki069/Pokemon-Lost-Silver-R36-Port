/* ---- runtime part 3: events, rooms, drawing, builtins ---- */
static uint8_t keyst[256],keyprev[256];
static int find_event(int obj,int type,int sub,int*fobj){
  for(int o=obj;o>=0&&o<W.nobj;o=W.obj[o].parent){ EvList*e=&W.obj[o].ev[type]; for(int k=0;k<e->n;k++) if(e->e[k].sub==sub&&e->e[k].code>=0){ *fobj=o; return e->e[k].code; } if(W.obj[o].parent<0) break; }
  return -1;
}
static int run_event(Inst*in,int type,int sub){ int fo; int c=find_event(in->obj,type,sub,&fo); if(c<0) return 0; vm_run(c,in,NULL,NULL,0,fo,type,sub); return 1; }
static int run_event_other(Inst*in,Inst*oth,int type,int sub){ int fo; int c=find_event(in->obj,type,sub,&fo); if(c<0) return 0; vm_run(c,in,oth,NULL,0,fo,type,sub); return 1; }
static Inst* inst_new(double x,double y,int obj,int id,int depth){
  Inst*in=calloc(1,sizeof(Inst)); Obj*o=&W.obj[obj];
  in->id=id?id:next_id++; in->obj=obj; in->alive=1; in->active=1; in->x=in->xp=in->xs0=x; in->y=in->yp=in->ys0=y;
  in->spr=o->spr; in->mask=o->mask; in->vis=o->vis; in->solid=o->solid; in->depth=depth; in->pers=o->pers;
  in->xs=in->ys=1; in->alpha=1; in->blend=0xFFFFFF; in->isp=1; in->gdir=270;
  for(int i=0;i<12;i++) in->alarm[i]=-1;
  if(ninst==capinst){ capinst=capinst?capinst*2:512; insts=realloc(insts,capinst*sizeof(Inst*)); }
  insts[ninst++]=in; return in;
}
static void inst_free_dead(void){
  int j=0; for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->alive) insts[j++]=in; else { for(int k=0;k<in->nv;k++){ if(in->vv[k].t==T_S) zpush((void*)in->vv[k].s); else if(in->vv[k].t==T_A) arr_release(in->vv[k].a);} free(in->vk); free(in->vv); free(in);} }
  ninst=j;
}
static void inst_destroy(Inst*in){ if(!in->alive) return; run_event(in,1,0); in->alive=0; }
static int layer_depth_of_id(Room*r,int instid){ for(int k=0;k<r->nlayers;k++){ Layer*L=&r->layers[k]; if(L->type==2) for(int j=0;j<L->ninst;j++) if(L->inst[j]==instid) return L->depth; } return 0; }
static int layervis[128];
static void room_enter(int ri){
  Room*r=&W.room[ri];
  for(int i=0;i<ninst;i++) if(insts[i]->alive&&insts[i]->active) run_event(insts[i],7,5);
  for(int i=0;i<ninst;i++) if(!insts[i]->pers) insts[i]->alive=0;
  inst_free_dead();
  for(int i=0;i<ninst;i++) insts[i]->active=1;
  cur_room=ri; for(int k=0;k<r->nlayers&&k<128;k++) layervis[k]=r->layers[k].vis;
  cam_x=cam_y=0; if(r->nviews>0&&r->views[0].en){ cam_x=r->views[0].x; cam_y=r->views[0].y; }
  int cnt=ninst;
  Inst*made[2048]; int nm=0;
  for(int k=0;k<r->ninst;k++){ RInst*ri=&r->inst[k];
    if(ri->obj<0||ri->obj>=W.nobj) continue;
    int dup=0; if(W.obj[ri->obj].pers) for(int i=0;i<cnt;i++) if(insts[i]->obj==ri->obj&&insts[i]->alive) dup=1;
    if(dup) continue;
    Inst*in=inst_new(ri->x,ri->y,ri->obj,ri->id,layer_depth_of_id(r,ri->id));
    in->xs=ri->sx; in->ys=ri->sy; in->ang=ri->rot; in->blend=ri->col&0xFFFFFF; in->alpha=((ri->col>>24)&255)/255.0; if(ri->col==0xFFFFFFFF||ri->col==0) in->alpha=1;
    if(nm<2048) made[nm++]=in; }
  for(int k=0;k<nm;k++){ Inst*in=made[k]; run_event(in,0,0);
    for(int q=0;q<r->ninst;q++) if(r->inst[q].id==in->id&&r->inst[q].cc>=0){ vm_run(r->inst[q].cc,in,NULL,NULL,0,-1,0,0); break; } }
  if(r->cc>=0){ Inst dummy; memset(&dummy,0,sizeof dummy); dummy.alive=1; dummy.active=1; vm_run(r->cc,&dummy,NULL,NULL,0,-1,0,0); }
  for(int i=0;i<ninst;i++) if(insts[i]->alive&&insts[i]->active) run_event(insts[i],7,4);
}
/* ---------- rendering ---------- */
typedef struct { int mode; double m[12]; } Shd;   /* mode 0 none,1 matrix,2 clut */
static Shd shd_tab[64]; static int cur_shader=-1; static double shader_vo=0; static int clut_spr=-1;
static uint32_t draw_col=0xFFFFFF; static double draw_alpha=1; static int draw_halign=0, draw_font=-1;
typedef struct { int spr,first,sep; } Font; static Font fonts[16]; static int nfonts=0;
static uint32_t prevfb[FBW*FBH];
static uint32_t spr_pix(Sprite*s,int fr,int x,int y){   /* 0xAARRGGBB */
  if(x<0||y<0||x>=s->w||y>=s->h) return 0;
  if(s->own){ if(fr<0||fr>=s->nfr) return 0; return s->own[fr][y*s->w+x]; }
  if(fr<0||fr>=s->nfr||!s->fr[fr]) return 0; TPag*t=s->fr[fr];
  int lx=x-t->tx,ly=y-t->ty; if(lx<0||ly<0||lx>=t->sw||ly>=t->sh) return 0;
  uint32_t*pg=page_get(t->page); if(!pg) return 0;
  return pg[(t->sy+ly)*W.page_w[t->page]+t->sx+lx];
}
static void shaders_init(void){
  /* derive channel transforms by interpreting each shader's GLSL assignments */
  for(int i=0;i<W.nshd&&i<64;i++){
    const char*src=W.shd[i].frag; Shd*sh=&shd_tab[i]; sh->mode=0;
    if(!strcmp(W.shd[i].name,"shdPixelSwap")){ sh->mode=2; continue; }
    if(!src||!strstr(src,"gl_FragColor")) continue;
    const char*m=strstr(src,"void main"); if(!m) continue;
    double base[4][3]={{0,0,0},{1,0,0},{0,1,0},{0,0,1}}; double out[4][3];
    for(int bsel=0;bsel<4;bsel++){
      double fc[3]={base[bsel][0],base[bsel][1],base[bsel][2]}, swp=0; const char*p=m; int first=1;
      while((p=strchr(p,';'))){ p++; /* statement ended at p-1; find its start */
        const char*e=p-1,*s=e; while(s>m&&*(s-1)!=';'&&*(s-1)!='{') s--;
        while(*s==' '||*s=='\r'||*s=='\n'||*s=='\t') s++;
        char st[256]; int L=(int)(e-s); if(L<=0||L>250) continue; memcpy(st,s,L); st[L]=0;
        if(first && strstr(st,"v_vColour *")){ first=0; continue; }
        char*eq=strchr(st,'='); if(!eq) continue; *eq=0; char*lhs=st,*rhs=eq+1;
        /* tiny evaluator on rhs */
        double val=0;
        { /* tokens: terms separated by + or -, factors by * ; supports (..) one level, numbers, swap, gl_FragColor.c */
          char buf[256]; int n=0; for(char*q=rhs;*q;q++) if(*q!=' '&&*q!='\r'&&*q!='\n'&&*q!='\t') buf[n++]=*q; buf[n]=0;
          /* handle (a+b)*0.5 */
          #define CH(cc) ((cc)=='r'?fc[0]:(cc)=='g'?fc[1]:fc[2])
          char*q=buf; double acc=0; int sign=1; int started=0;
          if(buf[0]=='('){ char*close=strchr(buf,')'); double s2=0; char*t=buf+1; int sg=1; while(t<close){ if(*t=='+'){sg=1;t++;continue;} if(*t=='-'){sg=-1;t++;continue;}
              if(!strncmp(t,"gl_FragColor.",13)){ s2+=sg*CH(t[13]); t+=14; } else if(!strncmp(t,"swap",4)){ s2+=sg*swp; t+=4; } else t++; }
            double mul=1; if(close[1]=='*') mul=atof(close+2); val=s2*mul; }
          else { while(*q){ if(*q=='+'){sign=1;q++;continue;} if(*q=='-'){sign=-1;q++;continue;}
              if(!strncmp(q,"gl_FragColor.",13)){ acc+=sign*CH(q[13]); q+=14; started=1; sign=1; }
              else if(!strncmp(q,"swap",4)){ acc+=sign*swp; q+=4; sign=1; started=1; }
              else if((*q>='0'&&*q<='9')||*q=='.'){ char*end; double d=strtod(q,&end); acc+=sign*d; q=end; sign=1; started=1; }
              else q++; }
            val=acc; (void)started; }
        }
        if(!strncmp(lhs,"swap",4)) swp=val; else { char*dot=strstr(lhs,"gl_FragColor."); if(dot){ char c=dot[13]; if(c=='r') fc[0]=val; else if(c=='g') fc[1]=val; else if(c=='b') fc[2]=val; } }
        if(strstr(p,"}")==p||*p=='\0') break;
      }
      out[bsel][0]=fc[0]; out[bsel][1]=fc[1]; out[bsel][2]=fc[2];
    }
    sh->mode=1;
    for(int c=0;c<3;c++){ sh->m[c*4+3]=out[0][c]; for(int k=0;k<3;k++) sh->m[c*4+k]=out[k+1][c]-out[0][c]; }
  }
}
static inline uint32_t blend_px(uint32_t dst,int sr,int sg,int sb,int sa){
  if(sa<=0) return dst; if(sa>=255) return (sr<<16)|(sg<<8)|sb;
  int dr=(dst>>16)&255,dg=(dst>>8)&255,db=dst&255;
  dr+=((sr-dr)*sa)/255; dg+=((sg-dg)*sa)/255; db+=((sb-db)*sa)/255; return (dr<<16)|(dg<<8)|db;
}
static void draw_img(Sprite*s,int fr,double px,double py,double xs,double ys,double ang,uint32_t col,double alpha,int u0,int v0,int uw,int vh,double ox,double oy){
  if(!s||s->nfr<=0) return; if(fr<0) fr=0; fr%=s->nfr; px-=cam_x; py-=cam_y;
  double a=ang*M_PI/180,ca=cos(a),sa=sin(a);
  double cx[4]={(u0-ox)*xs,(u0+uw-ox)*xs,(u0-ox)*xs,(u0+uw-ox)*xs}, cy[4]={(v0-oy)*ys,(v0-oy)*ys,(v0+vh-oy)*ys,(v0+vh-oy)*ys};
  double minx=1e9,maxx=-1e9,miny=1e9,maxy=-1e9;
  for(int i=0;i<4;i++){ double X=px+cx[i]*ca+cy[i]*sa, Y=py-cx[i]*sa+cy[i]*ca; if(X<minx)minx=X;if(X>maxx)maxx=X;if(Y<miny)miny=Y;if(Y>maxy)maxy=Y; }
  int x0=(int)floor(minx),x1=(int)ceil(maxx),y0=(int)floor(miny),y1=(int)ceil(maxy);
  if(x0<0)x0=0; if(y0<0)y0=0; if(x1>FBW)x1=FBW; if(y1>FBH)y1=FBH;
  Shd*sh=(cur_shader>=0&&cur_shader<64)?&shd_tab[cur_shader]:NULL; Sprite*clut=(sh&&sh->mode==2)?spr_of(clut_spr):NULL;
  int cr=col&255,cg=(col>>8)&255,cb=(col>>16)&255; int A=(int)(alpha*255+0.5); if(A>255)A=255; if(A<0)A=0;
  int simple=(ang==0&&xs==1&&ys==1);
  for(int Y=y0;Y<y1;Y++) for(int X=x0;X<x1;X++){
    int u,v;
    if(simple){ u=X-(int)floor(px)+(int)ox; v=Y-(int)floor(py)+(int)oy; }
    else{ double dx=X+0.5-px,dy=Y+0.5-py; double lx=dx*ca-dy*sa,ly=dx*sa+dy*ca; u=(int)floor(lx/xs+ox); v=(int)floor(ly/ys+oy); }
    if(u<u0||v<v0||u>=u0+uw||v>=v0+vh) continue;
    uint32_t p=spr_pix(s,fr,u,v); int pa=p>>24; int pr=(p>>16)&255,pg=(p>>8)&255,pb=p&255;
    if(sh&&sh->mode==2&&clut){ int x=(int)(pr/255.0*clut->w); if(x>=clut->w)x=clut->w-1; int y=(int)(shader_vo*clut->h); if(y<0)y=0; if(y>=clut->h)y=clut->h-1;
      uint32_t q=spr_pix(clut,0,x,y); pa=q>>24; pr=(q>>16)&255;pg=(q>>8)&255;pb=q&255;
      rt_fb[Y*FBW+X]=blend_px(rt_fb[Y*FBW+X],pr,pg,pb,pa*A/255); continue; }
    if(!pa) continue;
    pr=pr*cr/255; pg=pg*cg/255; pb=pb*cb/255;
    if(sh&&sh->mode==1){ double r=pr/255.0,g=pg/255.0,b=pb/255.0; double *m=sh->m;
      double nr=m[0]*r+m[1]*g+m[2]*b+m[3], ng=m[4]*r+m[5]*g+m[6]*b+m[7], nb=m[8]*r+m[9]*g+m[10]*b+m[11];
      pr=(int)(fmin(fmax(nr,0),1)*255+0.5); pg=(int)(fmin(fmax(ng,0),1)*255+0.5); pb=(int)(fmin(fmax(nb,0),1)*255+0.5); }
    rt_fb[Y*FBW+X]=blend_px(rt_fb[Y*FBW+X],pr,pg,pb,pa*A/255);
  }
}
static void fill_rect(double x1,double y1,double x2,double y2,int outline){
  x1-=cam_x;x2-=cam_x;y1-=cam_y;y2-=cam_y; if(x1>x2){double t=x1;x1=x2;x2=t;} if(y1>y2){double t=y1;y1=y2;y2=t;}
  int cr=draw_col&255,cg=(draw_col>>8)&255,cb=(draw_col>>16)&255,A=(int)(draw_alpha*255+0.5);
  int ix1=(int)floor(x1),iy1=(int)floor(y1),ix2=(int)floor(x2),iy2=(int)floor(y2);
  for(int y=iy1;y<=iy2;y++) for(int x=ix1;x<=ix2;x++){ if(x<0||y<0||x>=FBW||y>=FBH) continue;
    if(outline&&!(x==ix1||x==ix2||y==iy1||y==iy2)) continue; rt_fb[y*FBW+x]=blend_px(rt_fb[y*FBW+x],cr,cg,cb,A); }
}
static void draw_str(double x,double y,const char*s,int wrapw,int sepy){
  if(draw_font<0||draw_font>=nfonts) return; Font*f=&fonts[draw_font]; Sprite*sp=spr_of(f->spr); if(!sp) return;
  int lh=sepy>0?sepy:sp->h; int cw=sp->w+f->sep;
  /* split lines (with optional wrapping) */
  const char*p=s; double cy=y;
  while(*p){
    const char*ls=p; int len=0,last_sp=-1; 
    while(p[len]&&p[len]!='\n'){ if(p[len]==' ') last_sp=len; if(wrapw>0&&(len+1)*cw>wrapw){ if(last_sp>=0){ len=last_sp; } break; } len++; }
    int linelen=len; double lx=x; if(draw_halign==1) lx=x-linelen*cw/2.0; else if(draw_halign==2) lx=x-linelen*cw;
    for(int i=0;i<linelen;i++){ int ch=(unsigned char)ls[i]; if(ch>32){ draw_img(sp,ch-f->first,lx+i*cw+sp->ox,cy+sp->oy,1,1,0,draw_col,draw_alpha,0,0,sp->w,sp->h,sp->ox,sp->oy); } }
    p=ls+len; if(*p==' '||*p=='\n') p++; cy+=lh;
  }
}
/* ---------- drawing pass ---------- */
typedef struct { int depth; int kind; int idx; int order; } DItem;
static int dcmp(const void*a,const void*b){ const DItem*x=a,*y=b; if(x->depth!=y->depth) return y->depth-x->depth; if(x->kind!=y->kind) return x->kind-y->kind; return x->order-y->order; }
static void draw_tilelayer(Layer*L){
  Tileset*ts=(L->tset>=0&&L->tset<W.nbg)?&W.bg[L->tset]:NULL; if(!ts||!ts->tp) return;
  uint32_t*pg=page_get(ts->tp->page); if(!pg) return; int pw=W.page_w[ts->tp->page];
  for(int ty=0;ty<L->ty;ty++){ int dy0=(int)(L->yo+ty*ts->th-cam_y); if(dy0>=FBH||dy0+ts->th<=0) continue;
   for(int tx=0;tx<L->tx;tx++){ uint32_t t=L->tiles[ty*L->tx+tx]; int id=t&0x7FFFF; if(!id) continue;
    int dx0=(int)(L->xo+tx*ts->tw-cam_x); if(dx0>=FBW||dx0+ts->tw<=0) continue;
    int col=id%ts->cols,row=id/ts->cols; int sx=ts->tp->sx+ts->bx+col*(ts->tw+2*ts->bx), sy=ts->tp->sy+ts->by+row*(ts->th+2*ts->by);
    int mir=(t>>28)&1,flp=(t>>29)&1;
    for(int y=0;y<ts->th;y++){ int Y=dy0+y; if(Y<0||Y>=FBH) continue; int syy=sy+(flp?ts->th-1-y:y);
      for(int x=0;x<ts->tw;x++){ int X=dx0+x; if(X<0||X>=FBW) continue; int sxx=sx+(mir?ts->tw-1-x:x);
        uint32_t p=pg[syy*pw+sxx]; int pa=p>>24; if(pa) rt_fb[Y*FBW+X]=blend_px(rt_fb[Y*FBW+X],(p>>16)&255,(p>>8)&255,p&255,pa); } } } }
}
static void draw_room(void){
  Room*r=&W.room[cur_room];
  uint32_t bg=0; if(r->drawbg){ uint32_t c=r->bg; bg=((c&255)<<16)|(c&0xFF00)|((c>>16)&255); }
  for(int i=0;i<FBW*FBH;i++) rt_fb[i]=bg;
  DItem*it=malloc(sizeof(DItem)*(ninst+r->nlayers+4)); int n=0;
  for(int k=0;k<r->nlayers&&k<128;k++){ Layer*L=&r->layers[k]; if(!layervis[k]) continue; if(L->type==4||L->type==1){ it[n].depth=L->depth; it[n].kind=0; it[n].idx=k; it[n].order=k; n++; } }
  for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(!in->alive||!in->active||!in->vis) continue; it[n].depth=in->depth; it[n].kind=1; it[n].idx=i; it[n].order=i; n++; }
  qsort(it,n,sizeof(DItem),dcmp);
  Inst*save=g_self;
  for(int i=0;i<n;i++){
    if(it[i].kind==0){ Layer*L=&r->layers[it[i].idx];
      if(L->type==4) draw_tilelayer(L);
      else { if(L->bspr<0){ uint32_t c=L->bcol; if((c>>24)>0){ uint32_t sv=draw_col; double sa=draw_alpha; draw_col=c&0xFFFFFF; draw_alpha=(c>>24)/255.0; fill_rect(cam_x,cam_y,cam_x+FBW,cam_y+FBH,0); draw_col=sv; draw_alpha=sa; } }
             else { Sprite*s=spr_of(L->bspr); if(s) draw_img(s,0,L->xo,L->yo,1,1,0,0xFFFFFF,1,0,0,s->w,s->h,0,0); } }
    } else { Inst*in=insts[it[i].idx]; g_self=in;
      if(!run_event(in,8,0)){ Sprite*s=spr_of(in->spr); if(s) draw_img(s,(int)floor(in->ii),in->x,in->y,in->xs,in->ys,in->ang,in->blend,in->alpha,0,0,s->w,s->h,s->ox,s->oy); } }
  }
  free(it); g_self=save; cur_shader=-1;
  for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->alive&&in->active){ run_event(in,8,72); } }
  for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->alive&&in->active){ run_event(in,8,73); } }
  { double sx=cam_x,sy=cam_y; cam_x=cam_y=0; for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->alive&&in->active&&in->vis) run_event(in,8,64); } cam_x=sx;cam_y=sy; }
}
/* ---------- step ---------- */
static void do_step(void){
  frame_no++;
  int n=ninst;
  for(int i=0;i<n;i++){ Inst*in=insts[i]; if(in->alive&&in->active){ in->xp=in->x; in->yp=in->y; run_event(in,3,1); } }
  for(int i=0;i<n;i++){ Inst*in=insts[i]; if(!(in->alive&&in->active)) continue; for(int k=0;k<12;k++) if(in->alarm[k]>0){ in->alarm[k]-=1; if(in->alarm[k]<=0){ in->alarm[k]=-1; run_event(in,2,k); if(!in->alive) break; } } }
  for(int i=0;i<n;i++){ Inst*in=insts[i]; if(!(in->alive&&in->active)) continue;
    for(int k=1;k<256;k++){ if(keyst[k]) run_event(in,5,k); if(keyst[k]&&!keyprev[k]){ vk_last=k; vk_key=k; run_event(in,9,k); } if(!keyst[k]&&keyprev[k]) run_event(in,10,k); } }
  for(int i=0;i<n;i++){ Inst*in=insts[i]; if(in->alive&&in->active) run_event(in,3,0); }
  for(int i=0;i<n;i++){ Inst*in=insts[i]; if(!(in->alive&&in->active)) continue;
    if(in->grav!=0){ in->hs+=in->grav*cos(in->gdir*M_PI/180); in->vs-=in->grav*sin(in->gdir*M_PI/180); set_spd_dir(in); }
    if(in->hs!=0||in->vs!=0){ in->x+=in->hs; in->y+=in->vs; }
    Sprite*s=spr_of(in->spr); if(s&&s->nfr>0&&in->isp!=0){ double adv=in->isp*(s->spdtype==1?s->speed:s->speed/60.0); in->ii+=adv;
      if(in->ii>=s->nfr){ in->ii-=s->nfr*floor(in->ii/s->nfr); run_event(in,7,7); } } }
  /* collisions */
  for(int i=0;i<n;i++){ Inst*a=insts[i]; if(!(a->alive&&a->active)) continue;
    for(int o=a->obj;o>=0;o=W.obj[o].parent){ EvList*e=&W.obj[o].ev[4];
      for(int k=0;k<e->n;k++){ if(e->e[k].code<0) continue; int target=e->e[k].sub;
        for(int j=0;j<ninst;j++){ Inst*b=insts[j]; if(b==a||!b->alive||!b->active||!obj_is(b->obj,target)) continue;
          double l1,t1,r1,b1,l2,t2,r2,b2; inst_bbox(a,a->x,a->y,&l1,&t1,&r1,&b1); inst_bbox(b,b->x,b->y,&l2,&t2,&r2,&b2);
          if(l1<r2&&r1>l2&&t1<b2&&b1>t2){ vm_run(e->e[k].code,a,b,NULL,0,o,4,target); if(!a->alive) break; } }
        if(!a->alive) break; }
      if(W.obj[o].parent<0) break; } }
  for(int i=0;i<n;i++){ Inst*in=insts[i]; if(in->alive&&in->active) run_event(in,3,2); }
  inst_free_dead();
}
