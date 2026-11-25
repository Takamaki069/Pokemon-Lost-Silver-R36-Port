/* Pokemon: Re:Lost Silver - R36S / ArkOS (aarch64) runner.  SDL2 front end.
   Input is RAW joystick buttons (hat/axes not required), configurable in lostsilver.cfg. */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>
#include "rt.h"
void aud_set_dir(const char*); void aud_mix(int16_t*o,int n);
/* raw button numbers (defaults from the SONIC.EXE port) */
static int B_UP=8,B_DOWN=9,B_LEFT=10,B_RIGHT=11,B_SELECT=12,B_START=13,B_A=0,B_B=1,B_X=2;
static int SCALE=0; static int FULLSCREEN=1; static int QUIT_HOLD=20; static int VOLUME=100;
static void cfg_load(const char*path){
  FILE*f=fopen(path,"r"); if(!f) return; char l[256];
  while(fgets(l,sizeof l,f)){ char*e=strchr(l,'='); if(!e||l[0]=='#') continue; *e=0; int v=atoi(e+1); char*k=l;
    #define K(n,var) if(!strcmp(k,n)) var=v;
    K("up",B_UP) K("down",B_DOWN) K("left",B_LEFT) K("right",B_RIGHT) K("select",B_SELECT) K("start",B_START) K("a",B_A) K("b",B_B) K("x_reset",B_X)
    K("scale",SCALE) K("fullscreen",FULLSCREEN) K("quit_hold_frames",QUIT_HOLD) K("volume",VOLUME) }
  fclose(f);
}
static void audio_cb(void*u,Uint8*s,int len){ aud_mix((int16_t*)s,len/4); if(VOLUME!=100){ int16_t*p=(int16_t*)s; for(int i=0;i<len/2;i++) p[i]=p[i]*VOLUME/100; } }
int main(int argc,char**argv){
  char exe[1024]; strncpy(exe,argv[0],sizeof exe-1); exe[sizeof exe-1]=0; char*dir=dirname(exe);
  char gdir[1100]; snprintf(gdir,sizeof gdir,"%s/gamedata",dir);
  if(argc>1) snprintf(gdir,sizeof gdir,"%s",argv[1]);
  else { char t[1200]; snprintf(t,sizeof t,"%s/data.win",gdir); if(access(t,R_OK)){ snprintf(gdir,sizeof gdir,"gamedata"); } }
  char cfg[1200]; snprintf(cfg,sizeof cfg,"%s/lostsilver.cfg",dir); cfg_load(cfg); cfg_load("lostsilver.cfg");
  if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_AUDIO|SDL_INIT_TIMER)<0){ fprintf(stderr,"SDL_Init: %s\n",SDL_GetError()); return 1; }
  if(rt_init(gdir)){ fprintf(stderr,"Could not load game data from '%s' (expecting data.win there)\n",gdir); return 2; }
  aud_set_dir(gdir);
  SDL_Window*win=SDL_CreateWindow("Re:Lost Silver",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,480,FULLSCREEN?SDL_WINDOW_FULLSCREEN_DESKTOP:0);
  if(!win){ fprintf(stderr,"window: %s\n",SDL_GetError()); return 3; }
  SDL_Renderer*ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
  if(!ren) ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
  if(!ren){ fprintf(stderr,"renderer: %s\n",SDL_GetError()); return 3; }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0"); SDL_RenderSetLogicalSize(ren,FBW,FBH); SDL_RenderSetIntegerScale(ren,SDL_TRUE);
  SDL_ShowCursor(0);
  SDL_Texture*tex=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,FBW,FBH);
  SDL_AudioSpec want,have; SDL_zero(want); want.freq=44100; want.format=AUDIO_S16SYS; want.channels=2; want.samples=1024; want.callback=audio_cb;
  SDL_AudioDeviceID adev=SDL_OpenAudioDevice(NULL,0,&want,&have,0); if(adev) SDL_PauseAudioDevice(adev,0); else fprintf(stderr,"audio disabled: %s\n",SDL_GetError());
  for(int i=0;i<SDL_NumJoysticks();i++){ SDL_Joystick*j=SDL_JoystickOpen(i); if(j) fprintf(stderr,"joystick %d: %s (%d buttons)\n",i,SDL_JoystickName(j),SDL_JoystickNumButtons(j)); }
  uint8_t keys[256]; memset(keys,0,256); int bsel=0,bstart=0,holdq=0; Uint32 next=SDL_GetTicks(); int run=1;
  while(run&&!rt_quit){
    SDL_Event e;
    while(SDL_PollEvent(&e)){
      if(e.type==SDL_QUIT) run=0;
      else if(e.type==SDL_JOYBUTTONDOWN||e.type==SDL_JOYBUTTONUP){ int d=e.type==SDL_JOYBUTTONDOWN; int b=e.jbutton.button;
        if(b==B_UP) keys[38]=d; else if(b==B_DOWN) keys[40]=d; else if(b==B_LEFT) keys[37]=d; else if(b==B_RIGHT) keys[39]=d;
        else if(b==B_A) keys[90]=d; else if(b==B_B) keys[88]=d;
        else if(b==B_START){ keys[13]=d; bstart=d; } else if(b==B_SELECT){ keys[8]=d; bsel=d; }
        else if(b==B_X&&d) rt_reset_req=1; }
      else if(e.type==SDL_JOYHATMOTION){ int h=e.jhat.value; keys[38]=!!(h&SDL_HAT_UP); keys[40]=!!(h&SDL_HAT_DOWN); keys[37]=!!(h&SDL_HAT_LEFT); keys[39]=!!(h&SDL_HAT_RIGHT); }
      else if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){ int d=e.type==SDL_KEYDOWN; if(e.key.repeat) continue;
        switch(e.key.keysym.sym){ case SDLK_UP:keys[38]=d;break; case SDLK_DOWN:keys[40]=d;break; case SDLK_LEFT:keys[37]=d;break; case SDLK_RIGHT:keys[39]=d;break;
          case SDLK_z:keys[90]=d;break; case SDLK_x:keys[88]=d;break; case SDLK_RETURN:keys[13]=d;bstart=d;break; case SDLK_BACKSPACE:keys[8]=d;bsel=d;break;
          case SDLK_r: if(d) rt_reset_req=1; break; case SDLK_F10: run=0; break; } }
    }
    if(bsel&&bstart){ if(++holdq>=QUIT_HOLD) run=0; } else holdq=0;
    rt_frame(keys);
    void*px; int pitch; if(SDL_LockTexture(tex,NULL,&px,&pitch)==0){ for(int y=0;y<FBH;y++) memcpy((uint8_t*)px+y*pitch,&rt_fb[y*FBW],FBW*4); SDL_UnlockTexture(tex); }
    SDL_RenderClear(ren); SDL_RenderCopy(ren,tex,NULL,NULL); SDL_RenderPresent(ren);
    next+=1000/60; Uint32 now=SDL_GetTicks(); if((int)(next-now)>0) SDL_Delay(next-now); else if((int)(now-next)>100) next=now;
  }
  if(adev) SDL_CloseAudioDevice(adev); SDL_Quit(); return 0;
}
