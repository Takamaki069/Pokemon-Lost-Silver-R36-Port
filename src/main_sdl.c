/* Pokemon: Re:Lost Silver - R36S / ArkOS (aarch64) runner.  SDL2 front end.
   Input is RAW joystick buttons (hat/axes not required), configurable in lostsilver.cfg. */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>
#include "rt.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "../third_party/stb_image.h"
void aud_set_dir(const char*); void aud_mix(int16_t*o,int n);
#include "ui.c"
#include <signal.h>
#include <execinfo.h>
/* raw button numbers (defaults from the SONIC.EXE port) */
static int B_UP=8,B_DOWN=9,B_LEFT=10,B_RIGHT=11,B_SELECT=12,B_START=13,B_A=0,B_B=1,B_X=2,B_Y=3;
static int SCALE=0; static int FULLSCREEN=1; static int QUIT_HOLD=20; static int VOLUME=100;
static int RUMBLE=1, RUMBLE_PCT=100, RUMBLE_DROP=1, RUMBLE_HOP=1; static char RENDER[32]="opengl"; static int BORDER=1; static char BORDER_FILE[256]="border.png"; static int GAME_SCALE=2; static int FPS_LOG=1;
static void cfg_load(const char*path){
  FILE*f=fopen(path,"r"); if(!f) return; char l[256];
  while(fgets(l,sizeof l,f)){ char*e=strchr(l,'='); if(!e||l[0]=='#') continue; *e=0; int v=atoi(e+1); char*k=l;
    #define K(n,var) if(!strcmp(k,n)) var=v;
    K("up",B_UP) K("down",B_DOWN) K("left",B_LEFT) K("right",B_RIGHT) K("select",B_SELECT) K("start",B_START) K("a",B_A) K("b",B_B) K("x_reset",B_X) K("y_menu",B_Y) K("rumble",RUMBLE) K("rumble_strength",RUMBLE_PCT) K("rumble_drop",RUMBLE_DROP) K("rumble_hop",RUMBLE_HOP)
    if(!strcmp(k,"render")){ char*s=e+1; while(*s==' ')s++; char*n=strpbrk(s,"\r\n #"); if(n)*n=0; snprintf(RENDER,sizeof RENDER,"%s",s); }
    if(!strcmp(k,"border_file")){ char*s=e+1; while(*s==' ')s++; char*n=strpbrk(s,"\r\n #"); if(n)*n=0; snprintf(BORDER_FILE,sizeof BORDER_FILE,"%s",s); }
    K("border",BORDER) K("game_scale",GAME_SCALE) K("fps_log",FPS_LOG)
    K("scale",SCALE) K("fullscreen",FULLSCREEN) K("quit_hold_frames",QUIT_HOLD) K("volume",VOLUME) }
  fclose(f);
}

static void crash_handler(int sig){
  char b[600]; rt_where(b,sizeof b); char o[800]; int n=snprintf(o,sizeof o,"\n[CRASH] signal %d (%s) %s\n",sig,sig==SIGSEGV?"SIGSEGV":sig==SIGBUS?"SIGBUS":sig==SIGABRT?"SIGABRT":sig==SIGFPE?"SIGFPE":"?",b);
  if(write(2,o,n)<0){} void*bt[32]; int k=backtrace(bt,32); backtrace_symbols_fd(bt,k,2); _exit(128+sig); }
static void crash_init(void){ static char stk[65536]; stack_t ss; ss.ss_sp=stk; ss.ss_size=sizeof stk; ss.ss_flags=0; sigaltstack(&ss,NULL);
  struct sigaction sa; memset(&sa,0,sizeof sa); sa.sa_handler=crash_handler; sa.sa_flags=SA_ONSTACK|SA_RESETHAND; sigemptyset(&sa.sa_mask);
  int sigs[]={SIGSEGV,SIGBUS,SIGABRT,SIGFPE,SIGILL}; for(unsigned i=0;i<sizeof sigs/sizeof sigs[0];i++) sigaction(sigs[i],&sa,NULL); }
static void audio_cb(void*u,Uint8*s,int len){ aud_mix((int16_t*)s,len/4); if(VOLUME!=100){ int16_t*p=(int16_t*)s; for(int i=0;i<len/2;i++) p[i]=p[i]*VOLUME/100; } }
int main(int argc,char**argv){
  char exe[1024]; strncpy(exe,argv[0],sizeof exe-1); exe[sizeof exe-1]=0; char*dir=dirname(exe);
  char gdir[1100]; snprintf(gdir,sizeof gdir,"%s/gamedata",dir);
  if(argc>1) snprintf(gdir,sizeof gdir,"%s",argv[1]);
  else { char t[1200]; snprintf(t,sizeof t,"%s/data.win",gdir); if(access(t,R_OK)){ snprintf(gdir,sizeof gdir,"gamedata"); } }
  char cfg[1200]; snprintf(cfg,sizeof cfg,"%s/lostsilver.cfg",dir); cfg_load(cfg); cfg_load("lostsilver.cfg");
  crash_init();
  if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_AUDIO|SDL_INIT_TIMER)<0){ fprintf(stderr,"SDL_Init: %s\n",SDL_GetError()); return 1; }
  rt_set_rumble_opts(RUMBLE_DROP,RUMBLE_HOP);
  if(rt_init(gdir)){ fprintf(stderr,"Could not load game data from '%s' (expecting data.win there)\n",gdir); return 2; }
  aud_set_dir(gdir);
  SDL_Window*win=SDL_CreateWindow("Re:Lost Silver",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,480,FULLSCREEN?SDL_WINDOW_FULLSCREEN_DESKTOP:0);
  if(!win){ fprintf(stderr,"window: %s\n",SDL_GetError()); return 3; }
  SDL_Renderer*ren=NULL;
  if(!strcmp(RENDER,"vulkan")){ fprintf(stderr,"render=vulkan is not implemented yet (SDL2 renderer has no Vulkan backend); using opengl\n"); strcpy(RENDER,"opengl"); }
  if(!strcmp(RENDER,"cpu")) ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
  else { SDL_SetHint(SDL_HINT_RENDER_DRIVER,"opengles2"); ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
         if(!ren){ SDL_SetHint(SDL_HINT_RENDER_DRIVER,""); ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC); } }
  if(!ren) ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
  if(!ren){ fprintf(stderr,"renderer: %s\n",SDL_GetError()); return 3; }
  { SDL_RendererInfo ri; if(SDL_GetRendererInfo(ren,&ri)==0) fprintf(stderr,"renderer: %s\n",ri.name); }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
  SDL_Texture*btex=NULL; SDL_Rect gdst={0,0,0,0};
  if(BORDER){ char bp[1300]; snprintf(bp,sizeof bp,"%s/%s",dir,BORDER_FILE); int bw,bh,bc; unsigned char*bd=stbi_load(bp,&bw,&bh,&bc,4);
    if(!bd){ snprintf(bp,sizeof bp,"%s",BORDER_FILE); bd=stbi_load(bp,&bw,&bh,&bc,4); }
    if(bd){ SDL_Surface*sf=SDL_CreateRGBSurfaceWithFormatFrom(bd,bw,bh,32,bw*4,SDL_PIXELFORMAT_RGBA32); SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"1"); btex=SDL_CreateTextureFromSurface(ren,sf); SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0"); SDL_FreeSurface(sf); stbi_image_free(bd); }
    else fprintf(stderr,"border image '%s' not found, border disabled\n",BORDER_FILE); }
  /* game_scale: 2 or 3 (integer). 0 = auto-fill (only when the border is off). */
  if(GAME_SCALE<0||GAME_SCALE==1||GAME_SCALE>3){ fprintf(stderr,"game_scale=%d invalid, using 2\n",GAME_SCALE); GAME_SCALE=2; }
  if(btex&&GAME_SCALE==0) GAME_SCALE=2;
  if(GAME_SCALE>0){ SDL_RenderSetLogicalSize(ren,640,480); gdst.w=FBW*GAME_SCALE; gdst.h=FBH*GAME_SCALE; gdst.x=(640-gdst.w)/2; gdst.y=(480-gdst.h)/2; }
  else { SDL_RenderSetLogicalSize(ren,FBW,FBH); SDL_RenderSetIntegerScale(ren,SDL_TRUE); }
  fprintf(stderr,"video: render=%s border=%d game_scale=%d\n",RENDER,btex?1:0,GAME_SCALE);
  SDL_ShowCursor(0);
  SDL_Texture*tex=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,FBW,FBH);
  SDL_AudioSpec want,have; SDL_zero(want); want.freq=44100; want.format=AUDIO_S16SYS; want.channels=2; want.samples=1024; want.callback=audio_cb;
  SDL_AudioDeviceID adev=SDL_OpenAudioDevice(NULL,0,&want,&have,0); if(adev) SDL_PauseAudioDevice(adev,0); else fprintf(stderr,"audio disabled: %s\n",SDL_GetError());
  SDL_Joystick*rjoy=NULL; SDL_Haptic*rhap=NULL; int rumble_ok=0;
  for(int i=0;i<SDL_NumJoysticks();i++){ SDL_Joystick*j=SDL_JoystickOpen(i); if(j){ fprintf(stderr,"joystick %d: %s (%d buttons)\n",i,SDL_JoystickName(j),SDL_JoystickNumButtons(j)); if(!rjoy) rjoy=j; } }
  if(RUMBLE&&rjoy){
#if SDL_VERSION_ATLEAST(2,0,9)
    if(SDL_JoystickRumble(rjoy,0x4000,0x4000,30)==0) rumble_ok=1;
#endif
    if(!rumble_ok&&SDL_JoystickIsHaptic(rjoy)){ rhap=SDL_HapticOpenFromJoystick(rjoy); if(rhap&&SDL_HapticRumbleInit(rhap)==0) rumble_ok=2; }
    fprintf(stderr,"rumble: %s\n",rumble_ok==1?"joystick rumble":rumble_ok==2?"haptic rumble":"not supported by this controller"); }
  { char sd[1200]; snprintf(sd,sizeof sd,"%s/saves",dir); ui_init(sd); }
  unsigned long nframes=0; Uint32 tbase=SDL_GetTicks();
  unsigned long tsum=0,tmax=0; int nfr=0; Uint32 tstart=SDL_GetTicks();
  uint8_t keys[256]; memset(keys,0,256); int bsel=0,bstart=0,holdq=0; Uint32 next=SDL_GetTicks(); int run=1;
  while(run&&!rt_quit){
    SDL_Event e;
    while(SDL_PollEvent(&e)){
      if(e.type==SDL_QUIT) run=0;
      else if(ui_active()&&(e.type==SDL_JOYBUTTONDOWN||e.type==SDL_KEYDOWN||e.type==SDL_JOYHATMOTION)){
        int act=0;
        if(e.type==SDL_JOYBUTTONDOWN){ int b=e.jbutton.button; act=(b==B_UP)?ACT_UP:(b==B_DOWN)?ACT_DOWN:(b==B_LEFT)?ACT_LEFT:(b==B_RIGHT)?ACT_RIGHT:(b==B_B)?ACT_OK:(b==B_A||b==B_X||b==B_Y)?ACT_BACK:0; }
        else if(e.type==SDL_JOYHATMOTION){ int h=e.jhat.value; act=(h&SDL_HAT_UP)?ACT_UP:(h&SDL_HAT_DOWN)?ACT_DOWN:(h&SDL_HAT_LEFT)?ACT_LEFT:(h&SDL_HAT_RIGHT)?ACT_RIGHT:0; }
        else if(!e.key.repeat){ SDL_Keycode k=e.key.keysym.sym; act=(k==SDLK_UP)?ACT_UP:(k==SDLK_DOWN)?ACT_DOWN:(k==SDLK_LEFT)?ACT_LEFT:(k==SDLK_RIGHT)?ACT_RIGHT:(k==SDLK_z||k==SDLK_RETURN)?ACT_OK:(k==SDLK_x||k==SDLK_ESCAPE||k==SDLK_r||k==SDLK_y)?ACT_BACK:0; }
        if(act) ui_input(act);
        if(ui_take_closed()) memset(keys,0,256);
      }
      else if(ui_active()&&(e.type==SDL_JOYBUTTONUP||e.type==SDL_KEYUP)){ /* ignore releases while a menu is open */ }
      else if(e.type==SDL_JOYBUTTONDOWN||e.type==SDL_JOYBUTTONUP){ int d=e.type==SDL_JOYBUTTONDOWN; int b=e.jbutton.button;
        if(b==B_UP) keys[38]=d; else if(b==B_DOWN) keys[40]=d; else if(b==B_LEFT) keys[37]=d; else if(b==B_RIGHT) keys[39]=d;
        else if(b==B_A) keys[88]=d; else if(b==B_B) keys[90]=d;
        else if(b==B_START){ keys[13]=d; bstart=d; } else if(b==B_SELECT){ keys[8]=d; bsel=d; }
        else if(b==B_X&&d){ memset(keys,0,256); ui_open_reset(); } else if(b==B_Y&&d){ memset(keys,0,256); ui_open_menu(); } }
      else if(e.type==SDL_JOYHATMOTION){ int h=e.jhat.value; keys[38]=!!(h&SDL_HAT_UP); keys[40]=!!(h&SDL_HAT_DOWN); keys[37]=!!(h&SDL_HAT_LEFT); keys[39]=!!(h&SDL_HAT_RIGHT); }
      else if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){ int d=e.type==SDL_KEYDOWN; if(e.key.repeat) continue;
        switch(e.key.keysym.sym){ case SDLK_UP:keys[38]=d;break; case SDLK_DOWN:keys[40]=d;break; case SDLK_LEFT:keys[37]=d;break; case SDLK_RIGHT:keys[39]=d;break;
          case SDLK_z:keys[90]=d;break; case SDLK_x:keys[88]=d;break; case SDLK_RETURN:keys[13]=d;bstart=d;break; case SDLK_BACKSPACE:keys[8]=d;bsel=d;break;
          case SDLK_r: if(d){ memset(keys,0,256); ui_open_reset(); } break; case SDLK_y: if(d){ memset(keys,0,256); ui_open_menu(); } break; case SDLK_F10: run=0; break; } }
    }
    if(bsel&&bstart){ if(++holdq>=QUIT_HOLD) run=0; } else holdq=0;
    Uint32 t0=SDL_GetTicks(); if(ui_active()){ ui_draw(); if(ui_take_closed()) memset(keys,0,256); } else {
      rt_frame(keys);
      { float rsf; unsigned rmsu; if(rumble_ok&&rt_rumble_take(&rmsu,&rsf)){ double rs=rsf*RUMBLE_PCT/100.0; if(rs>1) rs=1; int rms=(int)rmsu;
#if SDL_VERSION_ATLEAST(2,0,9)
        if(rumble_ok==1) SDL_JoystickRumble(rjoy,(Uint16)(rs*65535),(Uint16)(rs*65535),rms);
#endif
        if(rumble_ok==2) SDL_HapticRumblePlay(rhap,(float)rs,rms); } } } tsum+=SDL_GetTicks()-t0; if(tmax<SDL_GetTicks()-t0) tmax=SDL_GetTicks()-t0;
    void*px; int pitch; if(SDL_LockTexture(tex,NULL,&px,&pitch)==0){ for(int y=0;y<FBH;y++) memcpy((uint8_t*)px+y*pitch,&rt_fb[y*FBW],FBW*4); SDL_UnlockTexture(tex); }
    SDL_RenderClear(ren); if(btex){ SDL_RenderCopy(ren,btex,NULL,NULL); SDL_RenderCopy(ren,tex,NULL,&gdst); } else if(GAME_SCALE>0) SDL_RenderCopy(ren,tex,NULL,&gdst); else SDL_RenderCopy(ren,tex,NULL,NULL); SDL_RenderPresent(ren);
    { static int shot=-1,shotf=0; if(shot==-1){ const char*e=getenv("LS_SHOT"); shot=e?atoi(e):0; } if(shot>0&&++shotf==shot){ SDL_Surface*ss=SDL_CreateRGBSurface(0,640,480,32,0xFF0000,0xFF00,0xFF,0xFF000000); SDL_RenderReadPixels(ren,NULL,SDL_PIXELFORMAT_ARGB8888,ss->pixels,ss->pitch); SDL_SaveBMP(ss,"/tmp/shot.bmp"); SDL_FreeSurface(ss); } }
    if(FPS_LOG&&++nfr==300){ Uint32 now2=SDL_GetTicks(); fprintf(stderr,"perf: %.1f fps, game logic+raster avg %.2f ms max %lu ms\n",300000.0/(now2-tstart),tsum/300.0,tmax); nfr=0; tsum=0; tmax=0; tstart=now2; }
    if(nframes==120&&getenv("LS_CRASHTEST")) *(volatile int*)0=1;
    nframes++; next=tbase+(Uint32)(nframes*1000/60); Uint32 now=SDL_GetTicks(); if((int)(next-now)>0) SDL_Delay(next-now); else if((int)(now-next)>100){ tbase=now; nframes=0; next=now; }
  }
  if(adev) SDL_CloseAudioDevice(adev); SDL_Quit(); return 0;
}
