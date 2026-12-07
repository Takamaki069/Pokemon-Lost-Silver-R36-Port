/* ---- runtime part 2: the VM ---- */
typedef V (*BFn)(V*a,int n);
static BFn *fn_ptr; static unsigned char *fn_warned;
static V vm_run(int ci,Inst*self,Inst*other,V*args,int nargs,int evobj,int evtype,int evsub);
static inline int sg16(uint32_t x){ return (int16_t)(x&0xFFFF); }
static int tsize(int t){ switch(t){case 0:case 3:return 8;case 5:case 6:return 16;default:return 4;} }
static unsigned char *fn_log; static int callsdbg=0; static uint16_t **cslots; static int *cnslots; static int*codecnt; static V sav_arr,sav_idx; static const char*vmtrace=0;
static int cmpv(V a,V b,int k){
  int c;
  if(a.t==T_S&&b.t==T_S){ int r=strcmp(a.s,b.s); c=r<0?-1:r>0?1:0; }
  else if((a.t==T_S)!=(b.t==T_S)){ if(k==3)return 0; if(k==4)return 1; c=0; }
  else { double x=num(a),y=num(b); c=x<y?-1:x>y?1:0; if(k==3) return fabs(x-y)<1e-9; if(k==4) return fabs(x-y)>=1e-9; }
  switch(k){case 1:return c<0;case 2:return c<=0;case 3:return c==0;case 4:return c!=0;case 5:return c>=0;case 6:return c>0;}
  return 0;
}
typedef struct { Inst**list; int n,i; Inst*ss,*so; } Env;
static V vm_run(int ci,Inst*self,Inst*other,V*args,int nargs,int evobj,int evtype,int evsub){
  Code*c=&W.code[ci]; Frame f; if(codecnt) codecnt[ci]++; V loc[NLOCMAX];
  if(!cslots){ cslots=calloc(W.ncode,sizeof(uint16_t*)); cnslots=calloc(W.ncode,sizeof(int)); for(int k=0;k<W.ncode;k++) cnslots[k]=-1; }
  if(cnslots[ci]<0){ uint8_t*cb=W.d+W.codeoff; uint16_t*tmp=malloc(sizeof(uint16_t)*(nloc_total+1)); int n=0; char*seen=calloc(nloc_total+1,1);
    for(uint8_t*p=c->code;p<c->end;p+=4){ int vi=W.chainvar[(p-cb)/4]-1; if(vi>=0&&W.var[vi].itype==-7){ int s=lslot[W.var[vi].sym]; if(!seen[s]){ seen[s]=1; tmp[n++]=s; } } }
    cslots[ci]=tmp; cnslots[ci]=n; free(seen); }
  for(int q=0;q<cnslots[ci];q++) memset(&loc[cslots[ci][q]],0,sizeof(V));
  Inst*ss=g_self,*so=g_other; g_self=self; g_other=other;
  f.self=self; f.other=other; f.loc=loc; f.args=args; f.nargs=nargs; f.evobj=evobj; f.evtype=evtype; f.evsub=evsub;
  int base=sp; vmdepth++;
  uint32_t*code=(uint32_t*)c->code,*pc=code; uint8_t*cbase=W.d+W.codeoff; Env env[32]; int ne=0; V ret=U();
  static int ev_ctx_obj; (void)ev_ctx_obj;
  extern Frame *g_frame; Frame*savedf=g_frame; g_frame=&f; const char*sv_cn=cur_cn; cur_cn=c->name;
  for(;;){
    if((uint8_t*)pc>=c->end) goto done;
    g_dbg_code=c->name; g_dbg_pc=(int)(pc-code);
    uint32_t w=*pc; int op=w>>24; int t1=(w>>16)&15,t2=(w>>20)&15;
    if(vmtrace&&!strcmp(c->name,vmtrace)) fprintf(stderr,"  %s pc=%ld w=%08x sp=%d\n",c->name,(long)(pc-code),w,sp-base);
    switch(op){
    case 0x07:{ V*v=&stk[sp-1]; if(t2==2||t2==3){ if(v->t==T_R) v->d=trunc(v->d); v->sz=tsize(t2);} else if(t2==4){ v->d=truthy(*v)?1:0; v->t=T_R; v->sz=4;} else v->sz=tsize(t2); pc++; break; }
    case 0x08:case 0x09:case 0x0A:case 0x0B:case 0x0C:case 0x0D:case 0x0E:case 0x0F:case 0x10:case 0x13:case 0x14:{
      V b=stk[--sp],a=stk[--sp],r;
      if(op==0x0C&&a.t==T_S&&b.t==T_S){ size_t la=strlen(a.s),lb=strlen(b.s); char*s=malloc(la+lb+1); memcpy(s,a.s,la); memcpy(s+la,b.s,lb+1); zpush(s); r=SV(s); }
      else{ double x=num(a),y=num(b),z=0;
        switch(op){case 0x08:z=x*y;break;case 0x09:z=y!=0?x/y:0;break;case 0x0A:z=y!=0?trunc(x/y):0;break;case 0x0B:z=y!=0?fmod(x,y):0;break;
         case 0x0C:z=x+y;break;case 0x0D:z=x-y;break;case 0x0E:z=(double)((int64_t)x&(int64_t)y);break;case 0x0F:z=(double)((int64_t)x|(int64_t)y);break;
         case 0x10:z=(double)((int64_t)x^(int64_t)y);break;case 0x13:z=(double)((int64_t)x<<(int64_t)y);break;case 0x14:z=(double)((int64_t)x>>(int64_t)y);break;}
        r=R(z); r.sz=16; }
      stk[sp++]=r; pc++; break; }
    case 0x11:{ V*v=&stk[sp-1]; v->d=-num(*v); v->t=T_R; pc++; break; }
    case 0x12:{ V*v=&stk[sp-1]; if(t1==4) v->d=truthy(*v)?0:1; else v->d=(double)(~(int64_t)num(*v)); v->t=T_R; pc++; break; }
    case 0x15:{ V b=stk[--sp],a=stk[--sp]; V r=R(cmpv(a,b,(w>>8)&0xFF)); r.sz=4; stk[sp++]=r; pc++; break; }
    case 0x84:{ V v=R(sg16(w)); v.sz=4; stk[sp++]=v; pc++; break; }
    case 0xC0:case 0xC1:case 0xC2:case 0xC3:{
      if(t1==5){ int vi=W.chainvar[((uint8_t*)(pc+1)-cbase)/4]-1; uint32_t raw=pc[1]; int vt=(raw>>24)&0xF8; int it=sg16(w);
        if(vi<0){ fprintf(stderr,"unresolved var ref in %s\n",c->name); stk[sp++]=U(); pc+=2; break; }
        V v;
        if(vt==0xA0||vt==0xE0) v=getvar(&f,it,vt,vi,0,-1);
        else if(vt==0x90){ double idx=num(stk[--sp]); double inst=num(stk[--sp]); int ix=(idx==-9)?-1:(int)idx; V*sl=var_slot(&f,it,vt,vi,inst); v=U();
          if(sl){ Arr*a=slot_arr_w(sl); if(ix>=0){ arr_grow(a,ix+1); Arr*row=slot_arr_w(&a->v[ix]); v.t=T_A; v.a=row; } else { v.t=T_A; v.a=a; } } }
        else{ double idx=num(stk[--sp]); double inst=num(stk[--sp]); int ix=(idx==-9)?-1:(int)idx; v=getvar(&f,it,vt,vi,inst,ix); }
        v.sz=16; stk[sp++]=v; pc+=2; break; }
      V v; v.t=T_R; v.sz=4;
      if(t1==0){ double d; memcpy(&d,pc+1,8); v.d=d; v.sz=8; pc+=3; }
      else if(t1==3){ int64_t q; memcpy(&q,pc+1,8); v.d=(double)q; v.sz=8; pc+=3; }
      else if(t1==1){ float fl; memcpy(&fl,pc+1,4); v.d=fl; pc+=2; }
      else if(t1==2||t1==4){ v.d=(int32_t)pc[1]; pc+=2; }
      else if(t1==6){ v.t=T_S; v.sz=16; v.s=win_str(pc[1]); pc+=2; }
      else if(t1==0xF){ v.d=sg16(w); pc++; }
      else { v=U(); pc++; }
      stk[sp++]=v; break; }
    case 0x45:{
      int vi=W.chainvar[((uint8_t*)(pc+1)-cbase)/4]-1; uint32_t raw=pc[1]; int vt=(raw>>24)&0xF8; int it=sg16(w);
      V val; double inst=0; int idx=-1;
      if(vt==0xA0||vt==0xE0){ val=stk[--sp]; }
      else if(t1==2){ val=stk[--sp]; double ix=num(stk[--sp]); inst=num(stk[--sp]); idx=(ix==-9)?-1:(int)ix; }
      else { double ix=num(stk[--sp]); inst=num(stk[--sp]); val=stk[--sp]; idx=(ix==-9)?-1:(int)ix; }
      if(vi>=0) setvar(&f,it,vt,vi,inst,idx,val);
      pc+=2; break; }
    case 0x86:{ int n=w&0xFF; if(w&0x8000){ pc++; break; }
      if(t1==5){ int k=n+1; for(int i=0;i<k;i++) stk[sp+i]=stk[sp-k+i]; sp+=k; }
      else { int need=(n+1)*tsize(t1),got=0,k=0; while(got<need&&k<sp-base){ k++; got+=stk[sp-k].sz?stk[sp-k].sz:4; }
        for(int i=0;i<k;i++) stk[sp+i]=stk[sp-k+i]; sp+=k; }
      pc++; break; }
    case 0x9E: sp--; pc++; break;
    case 0x9C: ret=stk[--sp]; goto done;
    case 0x9D: goto done;
    case 0xB6:{ int off=w&0x7FFFFF; if(off&0x400000) off-=0x800000; pc+=off; break; }
    case 0xB7:case 0xB8:{ int off=w&0x7FFFFF; if(off&0x400000) off-=0x800000; int tv=truthy(stk[--sp]); if((op==0xB7)==(tv!=0)) pc+=off; else pc++; break; }
    case 0xBA:{ int off=w&0x7FFFFF; if(off&0x400000) off-=0x800000; V v=stk[--sp]; if(v.t==T_R&&v.d==-9) v=stk[--sp]; Inst*tmp[4096]; int n=resolve(num(v),tmp,4096);
      if(n==0){ uint32_t*tgt=pc+off; pc=tgt+1; break; }
      Env*e=&env[ne++]; e->list=malloc(n*sizeof(Inst*)); memcpy(e->list,tmp,n*sizeof(Inst*)); e->n=n; e->i=0; e->ss=g_self; e->so=g_other;
      g_other=g_self; g_self=e->list[0]; pc++; break; }
    case 0xBB:{
      if((w&0xFFFFFF)==0xF00000){ Env*e=&env[--ne]; g_self=e->ss; g_other=e->so; free(e->list); pc++; break; }
      int off=w&0x7FFFFF; if(off&0x400000) off-=0x800000;
      Env*e=&env[ne-1]; e->i++;
      while(e->i<e->n && !(e->list[e->i]->alive)) e->i++;
      if(e->i<e->n){ g_self=e->list[e->i]; pc+=off; }
      else { g_self=e->ss; g_other=e->so; free(e->list); ne--; pc++; }
      break; }
    case 0xD9:{
      int fi=W.chainfn[((uint8_t*)(pc+1)-cbase)/4]-1; int argc=w&0xFFFF; V a[32]; if(argc>32) argc=32;
      for(int k=0;k<argc;k++) a[k]=stk[--sp];
      g_dbg_fn=fi; V r=U(); if(fn_log&&fi>=0&&fn_log[fi]) fprintf(stderr,"[party] frame=%u %s(%g,%g) from %s room=%s\n",frame_no,W.funcname[fi]+11,argc>0?num(a[0]):0,argc>1?num(a[1]):0,c->name,cur_room>=0?W.room[cur_room].name:"?");
      if(callsdbg&&fi>=0) fprintf(stderr,"call %s(%g,%g) from %s\n",W.funcname[fi],argc>0?num(a[0]):0,argc>1?num(a[1]):0,c->name);
      if(fi<0){ fprintf(stderr,"unresolved call in %s\n",c->name); }
      else if(W.funcscript[fi]>=0) r=vm_run(W.funcscript[fi],g_self,g_other,a,argc,evobj,evtype,evsub);
      else if(fn_ptr[fi]) r=fn_ptr[fi](a,argc);
      else if(!fn_warned[fi]){ fn_warned[fi]=1; fprintf(stderr,"[unimplemented function] %s\n",W.funcname[fi]); }
      r.sz=16; stk[sp++]=r; pc+=2; break; }
    case 0x99:{ int argc=w&0xFFFF; sp-=argc+1; if(sp<base) sp=base; stk[sp++]=U(); pc++; break; }
    case 0xFF:{ int sub=sg16(w);
      switch(sub){
       case -2:case -4:{ V ix=stk[--sp],ar=stk[--sp]; V r=U(); int i=(int)num(ix); if(ar.t==T_A&&i>=0&&i<ar.a->n) r=ar.a->v[i]; r.sz=16; stk[sp++]=r; break; }
       case -3:{ V ix=stk[--sp],ar=stk[--sp],val=stk[--sp]; int i=(int)num(ix); if(ar.t==T_A&&i>=0){ arr_grow(ar.a,i+1); slot_set(&ar.a->v[i],val);} break; }
       case -5: sp--; break;
       case -8:{ sav_idx=stk[--sp]; sav_arr=stk[--sp]; break; }
       case -9:{ stk[sp++]=sav_arr; stk[sp++]=sav_idx; break; }
       case -6:{ V r=R(1); r.sz=4; stk[sp++]=r; break; }
       default: break; }
      pc++; break; }
    default: fprintf(stderr,"bad opcode %02x in %s\n",op,c->name); goto done;
    }
  }
done:
  while(ne>0){ Env*e=&env[--ne]; free(e->list); }
  g_self=ss; g_other=so; g_frame=savedf; sp=base; cur_cn=sv_cn;
  for(int q=0;q<cnslots[ci];q++){ V*lv=&loc[cslots[ci][q]]; if(lv->t==T_S) zpush((void*)lv->s); else if(lv->t==T_A) arr_release(lv->a); }
  if(ret.t==T_S){ ret.s=tmps(ret.s); }   /* survive local frees */
  vmdepth--; if(vmdepth==0) gc_flush();
  return ret;
}
