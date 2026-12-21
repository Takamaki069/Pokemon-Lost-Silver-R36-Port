#ifndef RT_H
#define RT_H
#include <stdint.h>
#define FBW 160
#define FBH 144
int  rt_init(const char*gamedir);
void rt_frame(const uint8_t*keys);   /* keys[256] state by GM vk code; runs one step + draw */
extern uint32_t rt_fb[FBW*FBH];      /* 0x00RRGGBB */
extern int rt_quit, rt_reset_req;
void rt_reset(void);
/* audio hooks (audio.c) */
int  aud_play(int snd,int loop,double gain);
void aud_stop(int handle_or_snd,int is_snd);
double aud_pos(int h);
void aud_setpos(int h,double t);
void aud_gain(int h,double g);
int  aud_isplaying(int h);
int  aud_any(void);
void aud_stop_all(void);
void rt_prompt_draw(int sel);
#include <stddef.h>
size_t aud_state_bytes(void); void aud_state_get(void*); void aud_state_set(const void*);
/* save states */
typedef struct { int valid; unsigned time; char room[32]; } SlotInfo;
int  rt_save_state(const char*path,const uint32_t*thumb);
int  rt_load_state(const char*path);
int  rt_slot_info(const char*path,SlotInfo*out,uint32_t*thumb);
void rt_redraw(void);
int  rt_rumble_take(unsigned*ms,float*strength);
void rt_where(char*buf,int n);
void rt_set_rumble_opts(int drop,int hop);
/* generic overlay drawing with the game's font */
void rt_ui_begin(void); void rt_ui_end(void);
void rt_ui_box(int x1,int y1,int x2,int y2); void rt_ui_text(int x,int y,const char*s);
void rt_ui_thumb(const uint32_t*img,int x,int y);
#endif
