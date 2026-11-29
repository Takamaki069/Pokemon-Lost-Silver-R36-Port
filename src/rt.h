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
#endif
