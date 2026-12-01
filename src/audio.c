/* Minimal software mixer: mono/stereo PCM16 clips (embedded WAV) + one external OGG (stb_vorbis).
   Output: 44100 Hz stereo S16.  aud_mix() is SDL-independent so it can be tested headless. */
#include "gm.h"
#include "rt.h"
#include "../third_party/stb_vorbis.c"
#define NV 24
typedef struct { const uint8_t*raw; int frames,ch,rate; int own; } Clip;
typedef struct { int active; int h,snd,loop; double pos,gain; } Voice;
static Clip *clips; static Voice vo[NV]; static int next_h=100000; static char adir[1024];
void aud_set_dir(const char*d){ snprintf(adir,sizeof adir,"%s",d); }
static void clips_init(void){ if(!clips) clips=calloc(W.nsnd+1,sizeof(Clip)); }
static Clip* clip_get(int s){
  clips_init(); if(s<0||s>=W.nsnd) return NULL; Clip*c=&clips[s]; if(c->raw||c->frames==-1) return c->raw?c:NULL;
  Sound*sn=&W.snd[s];
  if((sn->flags&1)&&sn->audioid>=0&&sn->audioid<W.naudo){
    const uint8_t*b=W.snd_data[sn->audioid]; int len=W.snd_len[sn->audioid]; int p=12; int ch=1,rate=44100,bits=16;
    while(p+8<=len){ uint32_t sz=*(uint32_t*)(b+p+4);
      if(!memcmp(b+p,"fmt ",4)){ ch=*(uint16_t*)(b+p+10); rate=*(uint32_t*)(b+p+12); bits=*(uint16_t*)(b+p+22); }
      else if(!memcmp(b+p,"data",4)){ if(bits!=16){ c->frames=-1; return NULL; } c->raw=b+p+8; c->ch=ch; c->rate=rate; c->frames=sz/(2*ch); return c; }
      p+=8+sz+(sz&1); }
  } else if(sn->file&&*sn->file){
    char path[1200]; snprintf(path,sizeof path,"%s/%s",adir,sn->file); int ch,rate; short*out; int n=stb_vorbis_decode_filename(path,&ch,&rate,&out);
    if(n>0){ c->raw=(uint8_t*)out; c->own=1; c->ch=ch; c->rate=rate; c->frames=n; return c; }
    fprintf(stderr,"audio: cannot load %s\n",path);
  }
  c->frames=-1; return NULL;
}
int aud_play(int snd,int loop,double gain){
  Clip*c=clip_get(snd); if(!c) return 0;
  for(int i=0;i<NV;i++) if(!vo[i].active){ vo[i]=(Voice){1,next_h++,snd,loop,0,gain*(W.snd[snd].vol>0?W.snd[snd].vol:1.0)}; return vo[i].h; }
  return 0;
}
void aud_stop(int h,int is_snd){ for(int i=0;i<NV;i++) if(vo[i].active&&(is_snd?vo[i].snd==h:vo[i].h==h)) vo[i].active=0; }
double aud_pos(int h){ for(int i=0;i<NV;i++) if(vo[i].active&&vo[i].h==h){ Clip*c=&clips[vo[i].snd]; return vo[i].pos/c->rate; } return 0; }
void aud_setpos(int h,double t){ for(int i=0;i<NV;i++) if(vo[i].active&&vo[i].h==h){ Clip*c=&clips[vo[i].snd]; double p=t*c->rate; if(p<0)p=0; if(p>=c->frames) p=0; vo[i].pos=p; } }
void aud_gain(int h,double g){ for(int i=0;i<NV;i++) if(vo[i].active&&vo[i].h==h) vo[i].gain=g; }
size_t aud_state_bytes(void){ return sizeof(vo)+sizeof(next_h); }
void aud_state_get(void*p){ memcpy(p,vo,sizeof vo); memcpy((char*)p+sizeof vo,&next_h,sizeof next_h); }
void aud_state_set(const void*p){ memcpy(vo,p,sizeof vo); memcpy(&next_h,(const char*)p+sizeof vo,sizeof next_h); for(int i=0;i<NV;i++) if(vo[i].active&&!clip_get(vo[i].snd)) vo[i].active=0; }
void aud_stop_all(void){ for(int i=0;i<NV;i++) vo[i].active=0; }
int aud_any(void){ for(int i=0;i<NV;i++) if(vo[i].active) return 1; return 0; }
int aud_isplaying(int h){ for(int i=0;i<NV;i++) if(vo[i].active&&vo[i].h==h) return 1; return 0; }
static inline int rd(const uint8_t*r,long i){ return (int16_t)(r[2*i]|(r[2*i+1]<<8)); }
void aud_mix(int16_t*out,int frames){
  static int32_t acc[2048*2]; if(frames>2048) frames=2048; memset(acc,0,frames*8);
  for(int v=0;v<NV;v++){ Voice*x=&vo[v]; if(!x->active) continue; Clip*c=&clips[x->snd]; double step=(double)c->rate/44100.0; int g=(int)(x->gain*256);
    for(int i=0;i<frames;i++){
      long p=(long)x->pos; if(p>=c->frames){ if(x->loop){ x->pos-=c->frames; p=(long)x->pos; } else { x->active=0; break; } }
      int l,r; if(c->ch==1){ l=r=rd(c->raw,p); } else { l=rd(c->raw,p*c->ch); r=rd(c->raw,p*c->ch+1); }
      acc[2*i]+=l*g>>8; acc[2*i+1]+=r*g>>8; x->pos+=step; } }
  for(int i=0;i<frames*2;i++){ int s=acc[i]; out[i]=s>32767?32767:s<-32768?-32768:s; }
}
