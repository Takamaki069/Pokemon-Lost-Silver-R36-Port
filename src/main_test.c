/* headless harness: lostsilver_test <gamedir> <frames> [-k vk:from-to]... [-s frame:file.ppm]... */
#include "rt.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#ifdef AUDIO_THREAD
#include <pthread.h>
#include <unistd.h>
void aud_mix(int16_t*o,int n);
static volatile int g_stop=0;
static void* aud_thread(void*a){ static int16_t b[2048*2]; while(!g_stop){ aud_mix(b,1024); usleep(500); } return 0; }
#endif
#ifdef WITH_AUDIO
void aud_set_dir(const char*); void aud_mix(int16_t*o,int n);
#endif
int rt_current_room(void); const char* rt_room_name(void); void rt_dump(void); void rt_dump_global(const char*); void rt_dump_inst(const char*,const char*); void rt_dump_names(const char*); double rt_call_script(const char*,const char*,double*,int); void rt_goto_room(int); void rt_fire_event(const char*,int,int); void rt_set_player(double,double); void rt_prompt_draw(int); void rt_codes(void);
int main(int argc,char**argv){
  if(argc<3){ fprintf(stderr,"usage\n"); return 1; }
  int frames=atoi(argv[2]); struct{int vk,a,b;} ks[8192]; int nk=0; struct{int f; char*p;} ss[256]; int ns=0; int trace=0; int sf=-1,lf=-1,sf2=-1; char spath[256]="",lpath[256]="",spath2[256]=""; int cf=-1; char cn[64]=""; double ca[8]={0}; int cna=0; int qf=-1,qs=0; int pf=-1; double px_=0,py_=0; int ef=-1,et=0,es=0; char eo[64]=""; int gf=-1,gr=-1;
  for(int i=3;i<argc;i++){
    if(!strcmp(argv[i],"-k")&&i+1<argc){ sscanf(argv[++i],"%d:%d-%d",&ks[nk].vk,&ks[nk].a,&ks[nk].b); nk++; }
    else if(!strcmp(argv[i],"-s")&&i+1<argc){ char*c=strchr(argv[++i],':'); *c=0; ss[ns].f=atoi(argv[i]); ss[ns].p=c+1; ns++; }
    else if(!strcmp(argv[i],"-t")) trace=1;
    else if(!strcmp(argv[i],"-S")&&i+1<argc){ char*c=strchr(argv[++i],':'); *c=0; sf=atoi(argv[i]); strcpy(spath,c+1); }
    else if(!strcmp(argv[i],"-L")&&i+1<argc){ char*c=strchr(argv[++i],':'); *c=0; lf=atoi(argv[i]); strcpy(lpath,c+1); }
    else if(!strcmp(argv[i],"-S2")&&i+1<argc){ char*c=strchr(argv[++i],':'); *c=0; sf2=atoi(argv[i]); strcpy(spath2,c+1); }
    else if(!strcmp(argv[i],"-c")&&i+1<argc){ char*s=strdup(argv[++i]); char*t=strtok(s,":"); cf=atoi(t); t=strtok(NULL,":"); strcpy(cn,t); while((t=strtok(NULL,","))&&cna<8) ca[cna++]=atof(t); }
    else if(!strcmp(argv[i],"-q")&&i+1<argc){ sscanf(argv[++i],"%d:%d",&qf,&qs); }
    else if(!strcmp(argv[i],"-p")&&i+1<argc){ sscanf(argv[++i],"%d:%lf:%lf",&pf,&px_,&py_); }
    else if(!strcmp(argv[i],"-e")&&i+1<argc){ sscanf(argv[++i],"%d:%[^:]:%d:%d",&ef,eo,&et,&es); }
    else if(!strcmp(argv[i],"-g")&&i+1<argc){ sscanf(argv[++i],"%d:%d",&gf,&gr); }
  }
  if(rt_init(argv[1])) return 2;
#ifdef WITH_AUDIO
  aud_set_dir(argv[1]);
#endif
#ifdef AUDIO_THREAD
  { pthread_t th; pthread_create(&th,0,aud_thread,0); }
#endif
  uint8_t keys[256]; int lastroom=-1;
  for(int f=0;f<frames;f++){
    memset(keys,0,256); for(int k=0;k<nk;k++) if(f>=ks[k].a&&f<=ks[k].b) keys[ks[k].vk]=1;
    if(f==sf){ int r=rt_save_state(spath,rt_fb); fprintf(stderr,"save -> %d\n",r); }
    if(f==lf){ int r=rt_load_state(lpath); rt_redraw(); fprintf(stderr,"load -> %d\n",r); }
    if(f==sf2){ int r=rt_save_state(spath2,rt_fb); fprintf(stderr,"save2 -> %d\n",r); }
    if(f==gf) rt_goto_room(gr);
    if(f==cf) rt_call_script(cn,"objCtrl",ca,cna);
    if(f==pf) rt_set_player(px_,py_);
    if(f==ef) rt_fire_event(eo,et,es);
    { static struct timespec t0; static int cnt=0; if(getenv("LS_TIMING")){ if(cnt==0) clock_gettime(CLOCK_MONOTONIC,&t0); } rt_frame(keys); if(getenv("LS_TIMING")&&++cnt==250){ struct timespec t1; clock_gettime(CLOCK_MONOTONIC,&t1); fprintf(stderr,"timing: frames %d-%d avg %.3f ms\n",f-249,f,((t1.tv_sec-t0.tv_sec)*1e3+(t1.tv_nsec-t0.tv_nsec)/1e6)/250); cnt=0; } }
#ifdef WITH_AUDIO
#ifndef AUDIO_THREAD
    { static int16_t ab[2048*2]; aud_mix(ab,735); }
#endif
#endif
    if(trace&&rt_current_room()!=lastroom){ lastroom=rt_current_room(); fprintf(stderr,"frame %d room %s\n",f,rt_room_name()); }
    if(f==qf) rt_prompt_draw(qs);
    for(int s=0;s<ns;s++) if(ss[s].f==f){ FILE*o=fopen(ss[s].p,"wb"); fprintf(o,"P6\n%d %d\n255\n",FBW,FBH); for(int i=0;i<FBW*FBH;i++){ uint32_t c=rt_fb[i]; fputc(c>>16,o); fputc(c>>8,o); fputc(c,o);} fclose(o); }
    if(rt_quit){ fprintf(stderr,"game_end at frame %d\n",f); break; }
  }
  if(getenv("LS_DUMP")) rt_dump(); if(getenv("LS_GLOBAL")) rt_dump_global(getenv("LS_GLOBAL")); if(getenv("LS_CALL")){ char nm[64]; double a[8]={0}; int n=0; char*s=strdup(getenv("LS_CALL")); char*t=strtok(s,":"); strcpy(nm,t); while((t=strtok(NULL,","))&&n<8) a[n++]=atof(t); printf("%s -> %g\n",nm,rt_call_script(nm,"objCtrl",a,n)); }
  if(getenv("LS_NAMES")) rt_dump_names(getenv("LS_NAMES")); if(getenv("LS_INST")){ char o[64],v[64]; sscanf(getenv("LS_INST"),"%[^.].%s",o,v); rt_dump_inst(o,v);} rt_codes();
  return 0;
}
