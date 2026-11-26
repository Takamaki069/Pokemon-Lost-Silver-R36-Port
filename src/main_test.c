/* headless harness: lostsilver_test <gamedir> <frames> [-k vk:from-to]... [-s frame:file.ppm]... */
#include "rt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int rt_current_room(void); const char* rt_room_name(void); void rt_dump(void); void rt_dump_global(const char*); void rt_dump_inst(const char*,const char*); void rt_dump_names(const char*); void rt_goto_room(int); void rt_codes(void);
int main(int argc,char**argv){
  if(argc<3){ fprintf(stderr,"usage\n"); return 1; }
  int frames=atoi(argv[2]); struct{int vk,a,b;} ks[8192]; int nk=0; struct{int f; char*p;} ss[256]; int ns=0; int trace=0; int gf=-1,gr=-1;
  for(int i=3;i<argc;i++){
    if(!strcmp(argv[i],"-k")&&i+1<argc){ sscanf(argv[++i],"%d:%d-%d",&ks[nk].vk,&ks[nk].a,&ks[nk].b); nk++; }
    else if(!strcmp(argv[i],"-s")&&i+1<argc){ char*c=strchr(argv[++i],':'); *c=0; ss[ns].f=atoi(argv[i]); ss[ns].p=c+1; ns++; }
    else if(!strcmp(argv[i],"-t")) trace=1;
    else if(!strcmp(argv[i],"-g")&&i+1<argc){ sscanf(argv[++i],"%d:%d",&gf,&gr); }
  }
  if(rt_init(argv[1])) return 2;
  uint8_t keys[256]; int lastroom=-1;
  for(int f=0;f<frames;f++){
    memset(keys,0,256); for(int k=0;k<nk;k++) if(f>=ks[k].a&&f<=ks[k].b) keys[ks[k].vk]=1;
    if(f==gf) rt_goto_room(gr);
    rt_frame(keys);
    if(trace&&rt_current_room()!=lastroom){ lastroom=rt_current_room(); fprintf(stderr,"frame %d room %s\n",f,rt_room_name()); }
    for(int s=0;s<ns;s++) if(ss[s].f==f){ FILE*o=fopen(ss[s].p,"wb"); fprintf(o,"P6\n%d %d\n255\n",FBW,FBH); for(int i=0;i<FBW*FBH;i++){ uint32_t c=rt_fb[i]; fputc(c>>16,o); fputc(c>>8,o); fputc(c,o);} fclose(o); }
    if(rt_quit){ fprintf(stderr,"game_end at frame %d\n",f); break; }
  }
  if(getenv("LS_DUMP")) rt_dump(); if(getenv("LS_GLOBAL")) rt_dump_global(getenv("LS_GLOBAL")); if(getenv("LS_NAMES")) rt_dump_names(getenv("LS_NAMES")); if(getenv("LS_INST")){ char o[64],v[64]; sscanf(getenv("LS_INST"),"%[^.].%s",o,v); rt_dump_inst(o,v);} rt_codes();
  return 0;
}
