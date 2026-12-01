/* On-screen overlays drawn with the game's own font: reset confirmation + Save/Load menu (3 slots).  Included by main_sdl.c */
#include <time.h>
#include <sys/stat.h>
enum{ UI_NONE=0, UI_RESET, UI_MAIN, UI_SLOTS, UI_CONFIRM, UI_TOAST };
enum{ ACT_UP=1, ACT_DOWN=2, ACT_LEFT=3, ACT_RIGHT=4, ACT_OK=5, ACT_BACK=6 };
static int ui_st=UI_NONE, ui_sel=0, ui_op=0 /*0 save,1 load*/, ui_slot=0, ui_closed=0, ui_toast_t=0, ui_yes=0;
static uint32_t ui_frozen[FBW*FBH]; static char ui_dir[1200]; static char ui_msg[40];
static SlotInfo ui_info[3]; static uint32_t ui_thumb[3][FBW*FBH];
static void ui_path(int s,char*out,size_t n){ snprintf(out,n,"%s/slot%d.sav",ui_dir,s+1); }
static void ui_init(const char*savedir){ snprintf(ui_dir,sizeof ui_dir,"%s",savedir); mkdir(ui_dir,0755); }
static int ui_active(void){ return ui_st!=UI_NONE; }
static int ui_take_closed(void){ int c=ui_closed; ui_closed=0; return c; }
static void ui_refresh(void){ for(int i=0;i<3;i++){ char p[1300]; ui_path(i,p,sizeof p); rt_slot_info(p,&ui_info[i],ui_thumb[i]); } }
static void ui_close(void){ ui_st=UI_NONE; ui_closed=1; }
static void ui_open_reset(void){ memcpy(ui_frozen,rt_fb,sizeof ui_frozen); ui_st=UI_RESET; ui_yes=0; }
static void ui_open_menu(void){ memcpy(ui_frozen,rt_fb,sizeof ui_frozen); ui_st=UI_MAIN; ui_sel=0; }
static void ui_toast(const char*m){ snprintf(ui_msg,sizeof ui_msg,"%s",m); ui_st=UI_TOAST; ui_toast_t=100; }
static void ui_do_op(void){
  char p[1300]; ui_path(ui_slot,p,sizeof p); char m[40];
  if(ui_op==0){ if(rt_save_state(p,ui_frozen)==0) snprintf(m,sizeof m,"SAVED TO SLOT %d",ui_slot+1); else snprintf(m,sizeof m,"SAVE FAILED"); ui_toast(m); }
  else { int r=rt_load_state(p); if(r==0){ rt_redraw(); memcpy(ui_frozen,rt_fb,sizeof ui_frozen); snprintf(m,sizeof m,"LOADED SLOT %d",ui_slot+1); } else snprintf(m,sizeof m,"LOAD FAILED"); ui_toast(m); }
}
static void ui_input(int act){
  switch(ui_st){
  case UI_RESET:
    if(act==ACT_UP||act==ACT_DOWN||act==ACT_LEFT||act==ACT_RIGHT) ui_yes^=1;
    else if(act==ACT_BACK) ui_close();
    else if(act==ACT_OK){ if(ui_yes) rt_reset_req=1; ui_close(); }
    break;
  case UI_MAIN:
    if(act==ACT_UP) ui_sel=(ui_sel+2)%3; else if(act==ACT_DOWN) ui_sel=(ui_sel+1)%3;
    else if(act==ACT_BACK) ui_close();
    else if(act==ACT_OK){ if(ui_sel==2) ui_close(); else { ui_op=ui_sel; ui_slot=0; ui_refresh(); ui_st=UI_SLOTS; } }
    break;
  case UI_SLOTS:
    if(act==ACT_UP) ui_slot=(ui_slot+2)%3; else if(act==ACT_DOWN) ui_slot=(ui_slot+1)%3;
    else if(act==ACT_BACK) ui_st=UI_MAIN;
    else if(act==ACT_OK){ if(ui_op==1&&!ui_info[ui_slot].valid) ui_toast("SLOT IS EMPTY"); else { ui_st=UI_CONFIRM; ui_yes=0; } }
    break;
  case UI_CONFIRM:
    if(act==ACT_UP||act==ACT_DOWN||act==ACT_LEFT||act==ACT_RIGHT) ui_yes^=1;
    else if(act==ACT_BACK) ui_st=UI_SLOTS;
    else if(act==ACT_OK){ if(ui_yes) ui_do_op(); else ui_st=UI_SLOTS; }
    break;
  case UI_TOAST: if(act==ACT_OK||act==ACT_BACK){ if(ui_op==0||strncmp(ui_msg,"LOADED",6)) { ui_st=UI_SLOTS; ui_refresh(); } else ui_close(); } break;
  }
}
static void ui_slot_line(int i,char*out,size_t n){
  if(!ui_info[i].valid){ snprintf(out,n,"%d EMPTY",i+1); return; }
  time_t t=ui_info[i].time; struct tm*tm=localtime(&t); char d[32]="--/-- --:--"; if(tm) strftime(d,sizeof d,"%m/%d %H:%M",tm); snprintf(out,n,"%d %s",i+1,d);
}
static void ui_draw(void){
  if(ui_st==UI_NONE) return;
  memcpy(rt_fb,ui_frozen,sizeof ui_frozen); rt_ui_begin(); char b[64];
  switch(ui_st){
  case UI_RESET:
    rt_ui_box(14,38,145,106); rt_ui_text(24,48,"RESET GAME?");
    rt_ui_text(36,70,ui_yes?"{":" "); rt_ui_text(48,70,"YES"); rt_ui_text(36,84,ui_yes?" ":"{"); rt_ui_text(48,84,"NO"); break;
  case UI_MAIN:
    rt_ui_box(24,40,136,104); rt_ui_text(36,48,"SAVE / LOAD");
    rt_ui_text(36,66,ui_sel==0?"{":" "); rt_ui_text(48,66,"SAVE");
    rt_ui_text(36,80,ui_sel==1?"{":" "); rt_ui_text(48,80,"LOAD");
    rt_ui_text(36,94,ui_sel==2?"{":" "); rt_ui_text(48,94,"CANCEL"); break;
  case UI_SLOTS: case UI_CONFIRM: case UI_TOAST:
    rt_ui_box(4,4,156,140); rt_ui_text(12,10,ui_op==0?"SAVE  CHOOSE SLOT":"LOAD  CHOOSE SLOT");
    for(int i=0;i<3;i++){ rt_ui_text(10,26+i*12,ui_slot==i?"{":" "); ui_slot_line(i,b,sizeof b); rt_ui_text(20,26+i*12,b); }
    if(ui_info[ui_slot].valid) rt_ui_thumb(ui_thumb[ui_slot],40,64);
    else rt_ui_text(52,92,"NO DATA");
    if(ui_st==UI_CONFIRM){
      rt_ui_box(8,50,152,106);
      if(ui_op==0) snprintf(b,sizeof b,ui_info[ui_slot].valid?"OVERWRITE SLOT %d?":"SAVE TO SLOT %d?",ui_slot+1); else snprintf(b,sizeof b,"LOAD SLOT %d?",ui_slot+1);
      rt_ui_text(16,58,b); rt_ui_text(40,76,ui_yes?"{":" "); rt_ui_text(52,76,"YES"); rt_ui_text(40,90,ui_yes?" ":"{"); rt_ui_text(52,90,"NO");
    } else if(ui_st==UI_TOAST){ rt_ui_box(14,52,146,92); rt_ui_text(24,66,ui_msg); if(--ui_toast_t<=0){ if(strncmp(ui_msg,"LOADED",6)==0) ui_close(); else { ui_st=UI_SLOTS; ui_refresh(); } } }
    break;
  }
  rt_ui_end();
}
