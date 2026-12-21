/* ---- runtime part 4: built-in functions, ds_*, API ---- */
#define A0 (n>0?a[0]:U())
#define BF(nm) static V bf_##nm(V*a,int n)
static double an(V*a,int n,int i){ return i<n? num(a[i]):0; }
typedef struct { int used,type; V*v,*w; int n,cap,head; } DSx; static DSx dsl[512];
static int ds_new(int type){ for(int i=0;i<512;i++) if(!dsl[i].used){ memset(&dsl[i],0,sizeof(DSx)); dsl[i].used=1; dsl[i].type=type; return i; } return 0; }
static void ds_push(DSx*d,V v,V w){ if(d->n==d->cap){ d->cap=d->cap?d->cap*2:16; d->v=realloc(d->v,d->cap*sizeof(V)); d->w=realloc(d->w,d->cap*sizeof(V)); }
  memset(&d->v[d->n],0,sizeof(V)); memset(&d->w[d->n],0,sizeof(V)); slot_set(&d->v[d->n],v); slot_set(&d->w[d->n],w); d->n++; }
static DSx* DSget(V v){ int i=(int)num(v); if(i<0||i>=512||!dsl[i].used) return NULL; return &dsl[i]; }
static int vequal(V a,V b){ if(a.t!=b.t) return 0; if(a.t==T_S) return !strcmp(a.s,b.s); return a.d==b.d; }
BF(string){ if(n<1) return SV(""); return SV(vstr(a[0])); }
static int u8len(const char*s){ int n=0; for(const unsigned char*p=(const unsigned char*)s;*p;p++) if((*p&0xC0)!=0x80) n++; return n; }
static int u8byte(const char*s,int ci){ const unsigned char*p=(const unsigned char*)s; int n=0; while(*p){ if((*p&0xC0)!=0x80){ if(n==ci) return (int)((const char*)p-s); n++; } p++; } return (int)strlen(s); }
BF(string_length){ return R(n? u8len(vstr(a[0])):0); }
BF(string_copy){ const char*s=vstr(A0); int i=(int)an(a,n,1),c=(int)an(a,n,2),L=u8len(s); if(i<1)i=1; if(i>L||c<=0) return SV(""); if(i-1+c>L) c=L-(i-1); int b0=u8byte(s,i-1),b1=u8byte(s,i-1+c); return SV(tmpsn(s+b0,b1-b0)); }
BF(string_delete){ const char*s=vstr(A0); int i=(int)an(a,n,1),c=(int)an(a,n,2),L=u8len(s); if(i<1||i>L||c<=0) return SV(s); if(i-1+c>L)c=L-(i-1); int b0=u8byte(s,i-1),b1=u8byte(s,i-1+c); int bl=strlen(s); char*r=malloc(bl+1); memcpy(r,s,b0); strcpy(r+b0,s+b1); zpush(r); return SV(r); }
BF(string_pos){ const char*sub=vstr(A0),*s=vstr(n>1?a[1]:U()); const char*p=strstr(s,sub); return R(p&&*sub? u8len(tmpsn(s,(int)(p-s)))+1:0); }
BF(string_count){ const char*sub=vstr(A0),*s=vstr(n>1?a[1]:U()); int c=0,l=strlen(sub); if(!l) return R(0); for(const char*p=s;(p=strstr(p,sub));p+=l) c++; return R(c); }
BF(floor){ return R(floor(an(a,n,0))); } BF(ceil){ return R(ceil(an(a,n,0))); } BF(sqrt){ return R(sqrt(an(a,n,0))); } BF(power){ return R(pow(an(a,n,0),an(a,n,1))); }
static uint64_t rs=88172645463325252ULL; static double rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (rs>>11)*(1.0/9007199254740992.0); }
BF(random){ return R(rnd()*an(a,n,0)); } BF(random_range){ double x=an(a,n,0),y=an(a,n,1); return R(x+rnd()*(y-x)); }
BF(choose){ if(n<1) return U(); return a[(int)(rnd()*n)%n]; }
BF(make_color_rgb){ return R((int)an(a,n,0)|((int)an(a,n,1)<<8)|((int)an(a,n,2)<<16)); }
BF(array_create){ Arr*ar=arr_new((int)an(a,n,0)); if(n>1) for(int i=0;i<ar->n;i++) slot_set(&ar->v[i],a[1]); V v; v.t=T_A; v.sz=16; v.a=ar; return v; }
BF(array_length_1d){ return R(n&&a[0].t==T_A? a[0].a->n:0); }
BF(date_current_datetime){ time_t t=time(0); struct tm*tm=localtime(&t); return R(25569.0+(double)(t+tm->tm_gmtoff)/86400.0); }
BF(date_get_hour){ double d=an(a,n,0); return R((int)floor((d-floor(d))*24+1e-6)); }
BF(date_get_minute){ double d=an(a,n,0); double h=(d-floor(d))*24; return R((int)floor((h-floor(h+1e-6))*60+1e-6)); }
BF(date_get_weekday){ double d=an(a,n,0); return R(((int)floor(d)+6)%7); }
/* draw */
BF(draw_set_color){ draw_col=(uint32_t)an(a,n,0)&0xFFFFFF; return U(); } BF(draw_set_alpha){ draw_alpha=an(a,n,0); return U(); }
BF(draw_set_font){ draw_font=(int)an(a,n,0); return U(); } BF(draw_set_halign){ draw_halign=(int)an(a,n,0); return U(); }
BF(font_add_sprite){ if(nfonts>=16) return R(0); fonts[nfonts].spr=(int)an(a,n,0); fonts[nfonts].first=(int)an(a,n,1); fonts[nfonts].sep=(int)an(a,n,3); return R(nfonts++); }
BF(draw_rectangle){ fill_rect(an(a,n,0),an(a,n,1),an(a,n,2)-(n>4&&an(a,n,4)?0:0),an(a,n,3),(int)an(a,n,4)); return U(); }
static int subimg(Inst*in,double s){ return s<0? (in?(int)floor(in->ii):0) : (int)floor(s); }
BF(draw_sprite){ Sprite*s=spr_of((int)an(a,n,0)); if(s) draw_img(s,subimg(g_self,an(a,n,1)),an(a,n,2),an(a,n,3),1,1,0,0xFFFFFF,draw_alpha,0,0,s->w,s->h,s->ox,s->oy); return U(); }
BF(draw_sprite_ext){ Sprite*s=spr_of((int)an(a,n,0)); if(s) draw_img(s,subimg(g_self,an(a,n,1)),an(a,n,2),an(a,n,3),an(a,n,4),an(a,n,5),an(a,n,6),(uint32_t)an(a,n,7)&0xFFFFFF,an(a,n,8),0,0,s->w,s->h,s->ox,s->oy); return U(); }
BF(draw_sprite_part){ Sprite*s=spr_of((int)an(a,n,0)); int l=an(a,n,2),t=an(a,n,3),w=an(a,n,4),h=an(a,n,5); if(s) draw_img(s,subimg(g_self,an(a,n,1)),an(a,n,6),an(a,n,7),1,1,0,0xFFFFFF,draw_alpha,l,t,w,h,l,t); return U(); }
BF(draw_sprite_part_ext){ Sprite*s=spr_of((int)an(a,n,0)); int l=an(a,n,2),t=an(a,n,3),w=an(a,n,4),h=an(a,n,5); if(s) draw_img(s,subimg(g_self,an(a,n,1)),an(a,n,6),an(a,n,7),an(a,n,8),an(a,n,9),0,(uint32_t)an(a,n,10)&0xFFFFFF,an(a,n,11),l,t,w,h,l,t); return U(); }
BF(draw_self){ Inst*in=g_self; Sprite*s=in?spr_of(in->spr):NULL; if(s) draw_img(s,(int)floor(in->ii),in->x,in->y,in->xs,in->ys,in->ang,in->blend,in->alpha,0,0,s->w,s->h,s->ox,s->oy); return U(); }
BF(draw_text){ draw_str(an(a,n,0),an(a,n,1),vstr(n>2?a[2]:U()),0,0); return U(); }
BF(draw_text_ext){ draw_str(an(a,n,0),an(a,n,1),vstr(n>2?a[2]:U()),(int)an(a,n,4),(int)an(a,n,3)); return U(); }
BF(shader_set){ cur_shader=(int)an(a,n,0); return U(); } BF(shader_reset){ cur_shader=-1; return U(); }
BF(shader_get_uniform){ return R(1); } BF(shader_get_sampler_index){ return R(1); }
BF(shader_set_uniform_f){ shader_vo=an(a,n,1); return U(); }
BF(texture_set_stage){ clut_spr=(int)an(a,n,1); return U(); } BF(sprite_get_texture){ return R(an(a,n,0)); }
BF(gpu_set_texfilter_ext){ return U(); }
BF(sprite_get_width){ Sprite*s=spr_of((int)an(a,n,0)); return R(s?s->w:0); } BF(sprite_get_height){ Sprite*s=spr_of((int)an(a,n,0)); return R(s?s->h:0); }
BF(sprite_get_number){ Sprite*s=spr_of((int)an(a,n,0)); return R(s?s->nfr:0); }
BF(surface_get_width){ return R(FBW); } BF(surface_get_height){ return R(FBH); }
static int spr_cap=0;
BF(sprite_create_from_surface){ int x=an(a,n,1),y=an(a,n,2),w=an(a,n,3),h=an(a,n,4); if(w<=0||h<=0) return R(-1);
  if(spr_cap==0){ W.spr=realloc(W.spr,sizeof(Sprite)*(W.nspr+256)); spr_cap=256; } if(spr_cap<=0) return R(-1);
  Sprite*s=&W.spr[W.nspr]; memset(s,0,sizeof *s); s->name="runtime"; s->w=w; s->h=h; s->mr=w-1; s->mb=h-1; s->ox=an(a,n,7); s->oy=an(a,n,8); s->nfr=1; s->speed=1;
  s->own=malloc(sizeof(uint32_t*)); s->own[0]=malloc(w*h*4);
  for(int j=0;j<h;j++) for(int i=0;i<w;i++){ int sx=x+i,sy=y+j; uint32_t c=(sx>=0&&sy>=0&&sx<FBW&&sy<FBH)?prevfb[sy*FBW+sx]|0xFF000000:0; s->own[0][j*w+i]=c; }
  spr_cap--; return R(W.nspr++); }
BF(view_get_camera){ return R(an(a,n,0)); } BF(view_get_xport){ return R(0); } BF(view_get_yport){ return R(0); }
BF(camera_get_view_x){ return R(cam_x); } BF(camera_get_view_y){ return R(cam_y); }
BF(camera_set_view_pos){ cam_x=an(a,n,1); cam_y=an(a,n,2); return U(); }
BF(keyboard_check){ int k=(int)an(a,n,0); if(k==1){ for(int i=1;i<256;i++) if(keyst[i]) return R(1); return R(0);} return R(k>=0&&k<256&&keyst[k]); }
BF(room_goto){ if(DT()) fprintf(stderr,"room_goto(%g) from %s\n",an(a,n,0),cur_cn); pending_room=(int)an(a,n,0); return U(); } BF(room_restart){ pending_room=cur_room; return U(); }
BF(game_end){ rt_quit=1; return U(); } BF(show_message){ fprintf(stderr,"[show_message] %s\n",vstr(A0)); return U(); }
BF(layer_set_visible){ Room*r=&W.room[cur_room]; int id=-1; if(n&&a[0].t==T_S){ for(int k=0;k<r->nlayers;k++) if(!strcmp(r->layers[k].name,a[0].s)) id=k; } else for(int k=0;k<r->nlayers;k++) if(r->layers[k].id==(int)an(a,n,0)) id=k;
  if(id>=0&&id<128) layervis[id]=an(a,n,1)>0.5; return U(); }
BF(instance_create_layer){ int obj=(int)an(a,n,3); if(DT()&&obj>=0&&obj<W.nobj) fprintf(stderr,"create %s in %s\n",W.obj[obj].name,cur_cn); if(obj<0||obj>=W.nobj) return R(-4); Room*r=&W.room[cur_room]; int depth=0;
  if(n>2){ for(int k=0;k<r->nlayers;k++) if((a[2].t==T_S&&!strcmp(r->layers[k].name,a[2].s))||(a[2].t==T_R&&r->layers[k].id==(int)a[2].d)) depth=r->layers[k].depth; }
  Inst*in=inst_new(an(a,n,0),an(a,n,1),obj,0,depth); Inst*sv=g_self; (void)sv; run_event(in,0,0); return R(in->id); }
BF(instance_destroy){ if(DT()) fprintf(stderr,"instance_destroy in %s n=%d self=%s arg=%g\n",cur_cn,n,g_self&&g_self->obj>=0?W.obj[g_self->obj].name:"?",n?num(a[0]):0); if(n==0){ if(g_self) inst_destroy(g_self); } else { Inst*l[4096]; int k=resolve(num(a[0]),l,4096); for(int i=0;i<k;i++) inst_destroy(l[i]); } return U(); }
BF(instance_exists){ Inst*l[1]; return R(resolve(an(a,n,0),l,1)>0); }
BF(instance_deactivate_object){ Inst*l[4096]; int k=resolve(an(a,n,0),l,4096); for(int i=0;i<k;i++) if(l[i]!=g_self) l[i]->active=0; return U(); }
BF(instance_activate_region){ double x=an(a,n,0),y=an(a,n,1),w=an(a,n,2),h=an(a,n,3); int inside=an(a,n,4)>0.5;
  for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(!in->alive||in->active) continue; double l,t,r,b; inst_bbox(in,in->x,in->y,&l,&t,&r,&b);
    int ov=(l<x+w&&r>x&&t<y+h&&b>y)||(l==r&&in->x>=x&&in->x<x+w&&in->y>=y&&in->y<y+h); if(ov==inside) in->active=1; } return U(); }
BF(place_snapped){ double hs=an(a,n,0),vs=an(a,n,1); Inst*in=g_self; if(!in) return R(0); return R((hs<=0||fmod(in->x,hs)==0)&&(vs<=0||fmod(in->y,vs)==0)); }
BF(place_meeting){ Inst*in=g_self; if(!in) return R(0); double x=an(a,n,0),y=an(a,n,1); int tgt=(int)an(a,n,2); double l1,t1,r1,b1; inst_bbox(in,x,y,&l1,&t1,&r1,&b1);
  for(int j=0;j<ninst;j++){ Inst*b=insts[j]; if(b==in||!b->alive||!b->active) continue; if(!(tgt==-3||obj_is(b->obj,tgt)||(tgt>=100000&&b->id==tgt))) continue;
    double l2,t2,r2,b2; inst_bbox(b,b->x,b->y,&l2,&t2,&r2,&b2); if(l1<r2&&r1>l2&&t1<b2&&b1>t2) return R(1); } return R(0); }
BF(event_user){ if(g_self) run_event(g_self,7,10+(int)an(a,n,0)); return U(); }
BF(event_inherited){ Frame*f=g_frame; if(!f||f->evobj<0||!g_self) return U(); int par=W.obj[f->evobj].parent; if(par<0) return U(); int fo; int c=find_event(par,f->evtype,f->evsub,&fo); if(c>=0) vm_run(c,g_self,g_other,NULL,0,fo,f->evtype,f->evsub); return U(); }
BF(method){ return n>1? a[1]:U(); }
BF(AtOther){ return R(-2); }
static int rumble_req=0; static unsigned rumble_ms=0; static float rumble_str=0;
static int battle_on(void);
static int rum_drop=1,rum_hop=1;
void rt_set_rumble_opts(int drop,int hop){ rum_drop=drop; rum_hop=hop; }
static void rumble_post(float s,unsigned ms,const char*why){ if(rumble_req&&rumble_str>=s) return; rumble_req=1; rumble_str=s; rumble_ms=ms; fprintf(stderr,"[rumble] frame=%u %s\n",frame_no,why); }
BF(audio_play_sound){ { int sid=(int)an(a,n,0); if(sid>=0&&sid<W.nsnd){ const char*sn=W.snd[sid].name; if(!strcmp(sn,"sndStrength")){ if(rum_drop) rumble_post(1.0f,600,"drop-landing"); } else if(!strcmp(sn,"sndJump")){ if(rum_hop) rumble_post(0.35f,120,"ledge-hop"); } } if(sid>=0&&sid<W.nsnd&&(!strcmp(W.snd[sid].name,"sndHurt")||!strcmp(W.snd[sid].name,"sndTyphlosion_Hurt"))&&battle_on()) rumble_post(1.0f,300,"hurt-sound"); } if(DT()) fprintf(stderr,"audio_play_sound(%g,loop=%g) in %s room=%d\n",an(a,n,0),an(a,n,2),cur_cn,cur_room); return R(aud_play((int)an(a,n,0),an(a,n,2)>0.5,1.0)); }
BF(audio_stop_sound){ int h=(int)an(a,n,0); aud_stop(h,h<W.nsnd&&h>=0?1:0); return U(); }
BF(audio_sound_get_track_position){ return R(aud_pos((int)an(a,n,0))); }
BF(audio_sound_set_track_position){ aud_setpos((int)an(a,n,0),an(a,n,1)); return U(); }
/* ds */
BF(ds_list_create){ return R(ds_new(1)); } BF(ds_map_create){ return R(ds_new(2)); } BF(ds_queue_create){ return R(ds_new(3)); }
static V U2(void){ return U(); }
BF(ds_destroy){ DSx*d=DSget(A0); if(d){ d->used=0; } return U(); }
BF(ds_list_add){ DSx*d=DSget(A0); if(d) for(int i=1;i<n;i++) ds_push(d,a[i],U2()); return U(); }
BF(ds_list_size){ DSx*d=DSget(A0); return R(d?d->n:0); }
BF(ds_list_find_value){ DSx*d=DSget(A0); int i=(int)an(a,n,1); return d&&i>=0&&i<d->n? d->v[i]:U(); }
BF(ds_list_find_index){ DSx*d=DSget(A0); if(d&&n>1) for(int i=0;i<d->n;i++) if(vequal(d->v[i],a[1])) return R(i); return R(-1); }
BF(ds_list_delete){ DSx*d=DSget(A0); int i=(int)an(a,n,1); if(d&&i>=0&&i<d->n){ memmove(&d->v[i],&d->v[i+1],(d->n-i-1)*sizeof(V)); d->n--; } return U(); }
static int vcmp_up(const void*x,const void*y){ const V*a=x,*b=y; if(a->t==T_S&&b->t==T_S) return strcmp(a->s,b->s); double p=num(*a),q=num(*b); return p<q?-1:p>q; }
static int vcmp_dn(const void*x,const void*y){ return vcmp_up(y,x); }
BF(ds_list_sort){ DSx*d=DSget(A0); if(d) qsort(d->v,d->n,sizeof(V),an(a,n,1)>0.5?vcmp_up:vcmp_dn); return U(); }
BF(ds_map_add){ DSx*d=DSget(A0); if(!d||n<3) return U(); for(int i=0;i<d->n;i++) if(vequal(d->v[i],a[1])) return U(); ds_push(d,a[1],a[2]); return U(); }
BF(ds_map_find_value){ DSx*d=DSget(A0); if(d&&n>1) for(int i=0;i<d->n;i++) if(vequal(d->v[i],a[1])) return d->w[i]; return U(); }
BF(ds_queue_enqueue){ DSx*d=DSget(A0); if(d) for(int i=1;i<n;i++) ds_push(d,a[i],U2()); return U(); }
BF(ds_queue_dequeue){ DSx*d=DSget(A0); if(!d||d->head>=d->n) return U(); return d->v[d->head++]; }
BF(ds_queue_size){ DSx*d=DSget(A0); return R(d?d->n-d->head:0); }
static struct{const char*nm;BFn f;} regs[]={
 {"string",bf_string},{"string_length",bf_string_length},{"string_copy",bf_string_copy},{"string_delete",bf_string_delete},{"string_pos",bf_string_pos},{"string_count",bf_string_count},
 {"floor",bf_floor},{"ceil",bf_ceil},{"sqrt",bf_sqrt},{"power",bf_power},{"random",bf_random},{"random_range",bf_random_range},{"choose",bf_choose},{"make_color_rgb",bf_make_color_rgb},
 {"array_create",bf_array_create},{"array_length_1d",bf_array_length_1d},{"date_current_datetime",bf_date_current_datetime},{"date_get_hour",bf_date_get_hour},{"date_get_minute",bf_date_get_minute},{"date_get_weekday",bf_date_get_weekday},
 {"draw_set_color",bf_draw_set_color},{"draw_set_alpha",bf_draw_set_alpha},{"draw_set_font",bf_draw_set_font},{"draw_set_halign",bf_draw_set_halign},{"font_add_sprite",bf_font_add_sprite},
 {"draw_rectangle",bf_draw_rectangle},{"draw_sprite",bf_draw_sprite},{"draw_sprite_ext",bf_draw_sprite_ext},{"draw_sprite_part",bf_draw_sprite_part},{"draw_sprite_part_ext",bf_draw_sprite_part_ext},
 {"draw_self",bf_draw_self},{"draw_text",bf_draw_text},{"draw_text_ext",bf_draw_text_ext},{"shader_set",bf_shader_set},{"shader_reset",bf_shader_reset},{"shader_get_uniform",bf_shader_get_uniform},
 {"shader_get_sampler_index",bf_shader_get_sampler_index},{"shader_set_uniform_f",bf_shader_set_uniform_f},{"texture_set_stage",bf_texture_set_stage},{"sprite_get_texture",bf_sprite_get_texture},
 {"gpu_set_texfilter_ext",bf_gpu_set_texfilter_ext},{"sprite_get_width",bf_sprite_get_width},{"sprite_get_height",bf_sprite_get_height},{"sprite_get_number",bf_sprite_get_number},
 {"surface_get_width",bf_surface_get_width},{"surface_get_height",bf_surface_get_height},{"sprite_create_from_surface",bf_sprite_create_from_surface},{"view_get_camera",bf_view_get_camera},
 {"view_get_xport",bf_view_get_xport},{"view_get_yport",bf_view_get_yport},{"camera_get_view_x",bf_camera_get_view_x},{"camera_get_view_y",bf_camera_get_view_y},{"camera_set_view_pos",bf_camera_set_view_pos},
 {"keyboard_check",bf_keyboard_check},{"keyboard_check_direct",bf_keyboard_check},{"room_goto",bf_room_goto},{"room_restart",bf_room_restart},{"game_end",bf_game_end},{"show_message",bf_show_message},
 {"layer_set_visible",bf_layer_set_visible},{"instance_create_layer",bf_instance_create_layer},{"instance_destroy",bf_instance_destroy},{"instance_exists",bf_instance_exists},
 {"instance_deactivate_object",bf_instance_deactivate_object},{"instance_activate_region",bf_instance_activate_region},{"place_snapped",bf_place_snapped},{"place_meeting",bf_place_meeting},
 {"event_user",bf_event_user},{"event_inherited",bf_event_inherited},{"method",bf_method},{"@@Other@@",bf_AtOther},{"audio_play_sound",bf_audio_play_sound},{"audio_stop_sound",bf_audio_stop_sound},
 {"audio_sound_get_track_position",bf_audio_sound_get_track_position},{"audio_sound_set_track_position",bf_audio_sound_set_track_position},
 {"ds_list_create",bf_ds_list_create},{"ds_map_create",bf_ds_map_create},{"ds_queue_create",bf_ds_queue_create},{"ds_list_destroy",bf_ds_destroy},{"ds_map_destroy",bf_ds_destroy},{"ds_queue_destroy",bf_ds_destroy},
 {"ds_list_add",bf_ds_list_add},{"ds_list_size",bf_ds_list_size},{"ds_list_find_value",bf_ds_list_find_value},{"ds_list_find_index",bf_ds_list_find_index},{"ds_list_delete",bf_ds_list_delete},{"ds_list_sort",bf_ds_list_sort},
 {"ds_map_add",bf_ds_map_add},{"ds_map_find_value",bf_ds_map_find_value},{"ds_queue_enqueue",bf_ds_queue_enqueue},{"ds_queue_dequeue",bf_ds_queue_dequeue},{"ds_queue_size",bf_ds_queue_size},
};
/* ---------- init / reset / frame ---------- */
static char gamedir_s[1024]; static int base_nspr=0;
static void globals_reset(void){
  aud_stop_all();
  for(int i=0;i<W.nsym;i++){ if(globals[i].t==T_S) free((void*)globals[i].s); memset(&globals[i],0,sizeof(V)); globals[i].sz=16; }
  for(int i=0;i<ninst;i++) insts[i]->alive=0; inst_free_dead();
  for(int i=0;i<512;i++) dsl[i].used=0;
  nfonts=0; draw_col=0xFFFFFF; draw_alpha=1; draw_halign=0; draw_font=-1; cur_shader=-1; pending_room=-2; cur_room=-1;
  memset(keyst,0,256); memset(keyprev,0,256);
}
static void game_start(void){
  Inst boot; memset(&boot,0,sizeof boot); boot.alive=1; boot.active=1; boot.spr=-1; boot.mask=-1; boot.xs=boot.ys=1; boot.obj=-1;
  for(int i=0;i<W.ncode;i++) if(!strncmp(W.code[i].name,"gml_GlobalScript_",17)) vm_run(i,&boot,NULL,NULL,0,-1,0,0);
  int first=W.roomorder[0]; if(first<0) first=0;
  room_enter(first);
  for(int i=0;i<ninst;i++) if(insts[i]->alive) run_event(insts[i],7,2);
}
int rt_init(const char*dir){
  snprintf(gamedir_s,sizeof gamedir_s,"%s",dir);
  char p[1100]; snprintf(p,sizeof p,"%s/data.win",dir); if(win_load(p)) return -1; base_nspr=W.nspr;
  { int no=W.nobj; isa_tab=calloc((size_t)no*no,1); ev_has=calloc((size_t)no*15,1);
    for(int o=0;o<no;o++){ for(int t=0;t<no;t++) isa_tab[o*no+t]=obj_is_slow(o,t);
      for(int ty=0;ty<15;ty++){ for(int p=o;p>=0&&p<no;p=W.obj[p].parent){ int any=0; for(int k=0;k<W.obj[p].ev[ty].n;k++) if(W.obj[p].ev[ty].e[k].code>=0) any=1; if(any){ ev_has[o*15+ty]=1; break; } if(W.obj[p].parent<0) break; } } } }
  globals=calloc(W.nsym+1,sizeof(V)); bi_of=calloc(W.nsym+1,sizeof(int));
  for(int s=0;s<W.nsym;s++){ for(int b=1;b<=G_MY;b++) if(!strcmp(W.sym[s],bnames[b])){ bi_of[s]=b; break; } }
  int nreg=sizeof regs/sizeof regs[0]; fn_ptr=calloc(W.nfunc,sizeof(BFn)); fn_warned=calloc(W.nfunc,1);
  for(int i=0;i<W.nfunc;i++) for(int k=0;k<nreg;k++) if(!strcmp(W.funcname[i],regs[k].nm)){ fn_ptr[i]=regs[k].f; break; }
  callsdbg=getenv("LS_CALLS")!=NULL; if(getenv("LS_CODES")) codecnt=calloc(W.ncode,sizeof(int)); vmtrace=getenv("LS_VM"); fn_log=calloc(W.nfunc,1); for(int i=0;i<W.nfunc;i++){ const char*n=W.funcname[i]; if(!strcmp(n,"gml_Script_scrPartyPreset")||!strcmp(n,"gml_Script_pokeClearParty")||!strcmp(n,"gml_Script_scrSlotSwitch")||!strcmp(n,"gml_Script_pokeCreate")||!strcmp(n,"gml_Script_pokeRemove")) fn_log[i]=1; }
  lslot=calloc(W.nsym+1,sizeof(int)); for(int s=0;s<=W.nsym;s++) lslot[s]=-1; for(int i=0;i<W.nvar;i++) if(W.var[i].itype==-7&&lslot[W.var[i].sym]<0) lslot[W.var[i].sym]=nloc_total++;
  if(nloc_total+1>NLOCMAX){ fprintf(stderr,"too many local names: %d\n",nloc_total); return -1; } for(int s=0;s<=W.nsym;s++) if(lslot[s]<0) lslot[s]=nloc_total; nloc_total++; fprintf(stderr,"locals: %d distinct names\n",nloc_total-1);
  shaders_init(); game_start(); return 0;
}
void rt_reset(void){ globals_reset(); game_start(); }
void rt_frame(const uint8_t*keys){
  if(rt_reset_req){ rt_reset_req=0; rt_reset(); }
  memcpy(keyprev,keyst,256); memcpy(keyst,keys,256);
  if(cur_room<0) return;
  do_step(); stuck_watch(); rumble_watch();
  if(pending_room!=-2){ int r=pending_room; pending_room=-2; if(r>=0&&r<W.nroom) room_enter(r); }
  draw_room();
  memcpy(prevfb,rt_fb,sizeof prevfb);
}
int rt_current_room(void){ return cur_room; }
const char* rt_room_name(void){ return cur_room>=0?W.room[cur_room].name:"?"; }
void rt_dump(void){ for(int i=0;i<ninst;i++){ Inst*in=insts[i]; double l,t,rr,b; inst_bbox(in,in->x,in->y,&l,&t,&rr,&b); fprintf(stderr,"  inst %d %s x=%g y=%g depth=%d vis=%d act=%d spr=%d mask=%d xs=%g ys=%g bbox=[%g,%g,%g,%g] solid=%d\n",in->id,in->obj>=0?W.obj[in->obj].name:"?",in->x,in->y,in->depth,in->vis,in->active,in->spr,in->mask,in->xs,in->ys,l,t,rr,b,in->solid); } }
void rt_codes(void){ if(!codecnt) return; for(int k=0;k<400;k++){ int b=-1; for(int i=0;i<W.ncode;i++) if(codecnt[i]>0&&(b<0||codecnt[i]>codecnt[b])) b=i; if(b<0) break; fprintf(stderr,"  %6d %s\n",codecnt[b],W.code[b].name); codecnt[b]=-codecnt[b]; } }
void rt_goto_room(int r){ pending_room=r; }
static void dumpv(V v,int depth){ if(v.t==T_U) printf("undef"); else if(v.t==T_R) printf("%g",v.d); else if(v.t==T_S) printf("\"%s\"",v.s); else { printf("["); for(int i=0;i<v.a->n&&i<64;i++){ if(i) printf(","); dumpv(v.a->v[i],depth+1);} printf("]"); } }
void rt_dump_global(const char*name){ for(int s=0;s<W.nsym;s++) if(!strcmp(W.sym[s],name)){ printf("%s = ",name); dumpv(globals[s],0); printf("\n"); } }
void rt_dump_inst(const char*obj,const char*name){ for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->obj<0||(strcmp(obj,"*")&&strcmp(W.obj[in->obj].name,obj))) continue; for(int k=0;k<in->nv;k++) if(!strcmp(W.sym[in->vk[k]],name)){ printf("%s.%s = ",W.obj[in->obj].name,name); dumpv(in->vv[k],0); printf("\n"); } } }
void rt_dump_names(const char*obj){ for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->obj<0||strcmp(W.obj[in->obj].name,obj)) continue; for(int k=0;k<in->nv;k++) printf("%s ",W.sym[in->vk[k]]); printf("\n"); } }

/* The game's own scrMusicCheck only starts music for rooms listed in its switch (e.g. rmTinTowerRoof is missing even though
   roomSong/songDB map it to songTinTower).  After room start, if its tables want a real song and nothing is playing, play it. */
static V* find_iv(Inst*in,const char*nm){ for(int k=0;k<in->nv;k++) if(!strcmp(W.sym[in->vk[k]],nm)) return &in->vv[k]; return NULL; }
static void fallback_music(void){
  if(aud_any()) return; Inst*c=NULL; for(int i=0;i<ninst;i++) if(insts[i]->alive&&insts[i]->obj>=0&&!strcmp(W.obj[insts[i]->obj].name,"objCtrl")){ c=insts[i]; break; }
  if(!c) return; V*rs=find_iv(c,"roomSong"),*sd=find_iv(c,"songDB"),*cs=find_iv(c,"currentSongID"); if(!rs||!sd||rs->t!=T_A||sd->t!=T_A) return;
  int ci=-1; for(int k=0;k<W.ncode;k++) if(!strcmp(W.code[k].name,"gml_Script_convertEnumFromRoom")){ ci=k; break; } if(ci<0) return;
  V arg=R(cur_room); V e=vm_run(ci,c,NULL,&arg,1,-1,0,0); int ei=(int)num(e); if(ei<0||ei>=rs->a->n||rs->a->v[ei].t!=T_A||rs->a->v[ei].a->n<1) return;
  int si=(int)num(rs->a->v[ei].a->v[0]); if(si<=0||si>=sd->a->n||sd->a->v[si].t!=T_A) return;
  int snd=(int)num(sd->a->v[si].a->v[0]); if(snd<=0||snd>=W.nsnd||strcmp(W.snd[snd].name,"songTinTower")) return;   /* only the verified-missing Tin Tower music */
  if(aud_play(snd,1,1.0)&&cs) slot_set(cs,R(si));
}
double rt_call_script(const char*name,const char*obj,double*args,int n){
  char full[128]; snprintf(full,sizeof full,"gml_Script_%s",name); int ci=-1; for(int k=0;k<W.ncode;k++) if(!strcmp(W.code[k].name,full)){ci=k;break;} if(ci<0){ fprintf(stderr,"no script %s\n",name); return -999; }
  Inst*self=NULL; for(int i=0;i<ninst;i++) if(insts[i]->alive&&insts[i]->obj>=0&&!strcmp(W.obj[insts[i]->obj].name,obj)){ self=insts[i]; break; } if(!self) return -998;
  V a[16]; for(int i=0;i<n&&i<16;i++){ a[n-1-i]=R(args[i]); a[n-1-i].sz=16; }   /* args[0] must be a[0]; VM passes a[k]=arg k */
  for(int i=0;i<n;i++) a[i]=R(args[i]);
  V r=vm_run(ci,self,NULL,a,n,-1,0,0); return r.t==T_R? r.d:-777;
}
void rt_fire_event(const char*obj,int type,int sub){ for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->alive&&in->obj>=0&&!strcmp(W.obj[in->obj].name,obj)){ run_event(in,type,sub); return; } } fprintf(stderr,"no instance %s\n",obj); }
void rt_set_player(double x,double y){ for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->alive&&in->obj>=0&&!strcmp(W.obj[in->obj].name,"objPlayer")){ in->x=in->xp=x; in->y=in->yp=y; } } }

/* Reset confirmation overlay, drawn with the game's own font */
void rt_prompt_draw(int sel){
  if(nfonts<1) return;
  uint32_t sc=draw_col; double sa=draw_alpha; int sf=draw_font,sh=draw_halign; double cx=cam_x,cy=cam_y; int ss=cur_shader;
  cam_x=cam_y=0; cur_shader=-1; draw_alpha=1; draw_halign=0; draw_font=0;
  draw_col=0x000000; fill_rect(14,38,145,106,0);
  draw_col=0xFFFFFF; fill_rect(16,40,143,104,0);
  draw_col=0xFFFFFF; draw_str(24,48,"RESET GAME?",0,0);
  draw_str(36,70,sel==1?"{":" ",0,0); draw_str(48,70,"YES",0,0);
  draw_str(36,84,sel==0?"{":" ",0,0); draw_str(48,84,"NO",0,0);
  draw_col=sc; draw_alpha=sa; draw_font=sf; draw_halign=sh; cam_x=cx; cam_y=cy; cur_shader=ss;
}

static void log_party(const char*tag){
  Inst*c=NULL; for(int i=0;i<ninst;i++) if(insts[i]->alive&&insts[i]->obj>=0&&!strcmp(W.obj[insts[i]->obj].name,"objCtrl")){ c=insts[i]; break; } if(!c) return;
  V*pp=NULL; for(int k=0;k<c->nv;k++) if(!strcmp(W.sym[c->vk[k]],"pParty")) pp=&c->vv[k]; if(!pp||pp->t!=T_A) return;
  fprintf(stderr,"[party-now] %s:",tag);
  for(int s=1;s<=6&&s<pp->a->n;s++){ V r=pp->a->v[s]; if(r.t!=T_A||r.a->n<9||num(r.a->v[1])==0){ fprintf(stderr," [%d empty]",s); continue; }
    fprintf(stderr," [%d sp=%g L%g hp=%g%s%s]",s,num(r.a->v[1]),num(r.a->v[6]),num(r.a->v[8]),(r.a->n>44&&num(r.a->v[44])>0)?" egg":"", ""); }
  fprintf(stderr,"\n");
}
void rt_log_party(const char*t){ log_party(t); }

/* stuck-input watchdog: player locked (allowInput=0) with no textbox/fade/question/battle alive for ~10 s */
static int stuck_frames=0, stuck_logged=0;
static void stuck_watch(void){
  if(frame_no%30) return; Inst*pl=NULL; int busy=0;
  for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(!in->alive||in->obj<0) continue; const char*n=W.obj[in->obj].name;
    if(!strcmp(n,"objPlayer")) pl=in;
    else if(!strcmp(n,"objTextbox")||!strcmp(n,"objFade")||!strcmp(n,"objQuestion")||!strncmp(n,"objBattle",9)||!strcmp(n,"objMenu")||!strncmp(n,"objParty",8)||!strncmp(n,"objPokedex",10)||!strcmp(n,"objPack")||!strcmp(n,"objPokegear")||!strcmp(n,"objEggAnimation")) busy=1; }
  if(!pl){ stuck_frames=0; return; }
  V*ai=find_iv(pl,"allowInput"); int locked=ai&&ai->t==T_R&&ai->d<0.5;
  int anyalarm=0; for(int k=0;k<12;k++) if(pl->alarm[k]>0) anyalarm=1;
  if(locked&&!busy&&!anyalarm&&!keyst[0]){ stuck_frames+=30; } else { stuck_frames=0; stuck_logged=0; }
  if(stuck_frames>=600&&!stuck_logged){ stuck_logged=1;
    fprintf(stderr,"[stuck?] player locked >10s in %s at (%g,%g): ",cur_room>=0?W.room[cur_room].name:"?",pl->x,pl->y);
    const char*vars[]={"allowInput","actType","moveByOther","jump","canInteract","SnappedToGrid","NoKey","step","textFeed","scriptAction"};
    for(int k=0;k<10;k++){ V*v=find_iv(pl,vars[k]); if(v&&v->t==T_R) fprintf(stderr,"%s=%g ",vars[k],v->d); }
    fprintf(stderr,"| alive:"); int c=0; for(int i=0;i<ninst&&c<25;i++){ Inst*in=insts[i]; if(!in->alive||in->obj<0) continue; const char*n=W.obj[in->obj].name; if(!strcmp(n,"objWall")||!strcmp(n,"objGrass")||!strncmp(n,"objLedge",8)||!strcmp(n,"objWarp")) continue; fprintf(stderr," %s",n); c++; }
    fprintf(stderr,"\n"); }
}

/* ===================== save states ===================== */
typedef struct{uint8_t*d;size_t n,cap;}Buf;
static void bw(Buf*b,const void*p,size_t n){ if(b->n+n>b->cap){ b->cap=b->cap?b->cap:65536; while(b->cap<b->n+n) b->cap*=2; b->d=realloc(b->d,b->cap);} memcpy(b->d+b->n,p,n); b->n+=n; }
static void bw32(Buf*b,uint32_t v){ bw(b,&v,4); } static void bwd(Buf*b,double v){ bw(b,&v,8); }
static void bwV(Buf*b,V v){ uint8_t t=v.t; bw(b,&t,1);
  if(t==T_R) bwd(b,v.d); else if(t==T_S){ uint32_t l=strlen(v.s); bw32(b,l); bw(b,v.s,l); }
  else if(t==T_A){ bw32(b,v.a->n); for(int i=0;i<v.a->n;i++) bwV(b,v.a->v[i]); } }
typedef struct{const uint8_t*d;size_t n,p;int err;}Rd;
static int rdb(Rd*r,void*o,size_t n){ if(r->p+n>r->n){ r->err=1; memset(o,0,n); return 0; } memcpy(o,r->d+r->p,n); r->p+=n; return 1; }
static uint32_t rd_u32(Rd*r){ uint32_t v; rdb(r,&v,4); return v; } static double rd_dbl(Rd*r){ double v; rdb(r,&v,8); return v; }
static void rdV(Rd*r,V*o){ memset(o,0,sizeof(V)); o->sz=16; uint8_t t; if(!rdb(r,&t,1)) return;
  if(t==T_R){ o->t=T_R; o->d=rd_dbl(r); }
  else if(t==T_S){ uint32_t l=rd_u32(r); if(l>(1u<<24)||r->err){ r->err=1; return; } char*s=malloc(l+1); rdb(r,s,l); s[l]=0; o->t=T_S; o->s=s; }
  else if(t==T_A){ uint32_t n=rd_u32(r); if(n>(1u<<24)||r->err){ r->err=1; return; } Arr*a=arr_new(n); a->rc=1; for(uint32_t i=0;i<n&&!r->err;i++) rdV(r,&a->v[i]); o->t=T_A; o->a=a; } }
#define SAVE_VERSION 3
static uint32_t save_sig(void){ return (uint32_t)W.size ^ ((uint32_t)W.nsym<<8) ^ ((uint32_t)sizeof(Inst)<<20) ^ SAVE_VERSION; }
#define HDR_BYTES (8+4+4+4+32+FBW*FBH*4)
int rt_save_state(const char*path,const uint32_t*thumb){
  gc_flush(); Buf b={0};
  bw(&b,"LSSAVE01",8); bw32(&b,SAVE_VERSION); bw32(&b,save_sig()); bw32(&b,(uint32_t)time(0));
  char rn[32]={0}; if(cur_room>=0) strncpy(rn,W.room[cur_room].name,31); bw(&b,rn,32); bw(&b,thumb,FBW*FBH*4);
  bw32(&b,W.nsym); for(int s=0;s<W.nsym;s++) bwV(&b,globals[s]);
  uint32_t cnt=0; for(int i=0;i<ninst;i++) if(insts[i]->alive) cnt++; bw32(&b,cnt);
  for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(!in->alive) continue; Inst tmp=*in; tmp.vk=NULL; tmp.vv=NULL; bw(&b,&tmp,sizeof tmp);
    bw32(&b,in->nv); for(int k=0;k<in->nv;k++){ bw32(&b,in->vk[k]); bwV(&b,in->vv[k]); } }
  bw32(&b,next_id); bw32(&b,(uint32_t)cur_room); bw32(&b,(uint32_t)pending_room); bw32(&b,(uint32_t)vk_key); bw32(&b,(uint32_t)vk_last);
  bwd(&b,cam_x); bwd(&b,cam_y); bw32(&b,frame_no); bw(&b,&rs,sizeof rs); bw(&b,layervis,sizeof layervis);
  for(int i=0;i<512;i++){ DSx*d=&dsl[i]; bw32(&b,d->used); if(!d->used) continue; bw32(&b,d->type); bw32(&b,d->n); bw32(&b,d->head);
    for(int j=0;j<d->n;j++){ bwV(&b,d->v[j]); bwV(&b,d->w[j]); } }
  bw32(&b,nfonts); bw(&b,fonts,sizeof fonts); bw32(&b,draw_col); bwd(&b,draw_alpha); bw32(&b,(uint32_t)draw_halign); bw32(&b,(uint32_t)draw_font);
  bw32(&b,(uint32_t)cur_shader); bwd(&b,shader_vo); bw32(&b,(uint32_t)clut_spr);
  uint32_t extra=W.nspr-base_nspr; bw32(&b,extra);
  for(uint32_t k=0;k<extra;k++){ Sprite*s=&W.spr[base_nspr+k]; bw32(&b,s->w); bw32(&b,s->h); bw32(&b,(uint32_t)s->ox); bw32(&b,(uint32_t)s->oy); bw(&b,s->own?s->own[0]:NULL,0); 
    uint32_t has=s->own?1:0; bw32(&b,has); if(has) bw(&b,s->own[0],(size_t)s->w*s->h*4); }
  uint32_t ab=(uint32_t)aud_state_bytes(); bw32(&b,ab); if(ab){ void*t=malloc(ab); aud_state_get(t); bw(&b,t,ab); free(t); }
  bw(&b,"END!",4);
  char tmp[1200]; snprintf(tmp,sizeof tmp,"%s.tmp",path); FILE*f=fopen(tmp,"wb"); if(!f){ free(b.d); return -1; }
  size_t wr=fwrite(b.d,1,b.n,f); fclose(f); free(b.d); if(wr!=b.n){ remove(tmp); return -1; }
  return rename(tmp,path)==0?0:-1;
}
static uint8_t* slurp(const char*path,size_t*n){ FILE*f=fopen(path,"rb"); if(!f) return NULL; fseek(f,0,SEEK_END); long sz=ftell(f); fseek(f,0,SEEK_SET); if(sz<(long)HDR_BYTES){ fclose(f); return NULL; }
  uint8_t*d=malloc(sz); if(fread(d,1,sz,f)!=(size_t)sz){ fclose(f); free(d); return NULL; } fclose(f); *n=sz; return d; }
int rt_slot_info(const char*path,SlotInfo*out,uint32_t*thumb){
  memset(out,0,sizeof *out); size_t n; uint8_t*d=slurp(path,&n); if(!d) return 0;
  uint32_t ver,sig,tm; memcpy(&ver,d+8,4); memcpy(&sig,d+12,4); memcpy(&tm,d+16,4);
  if(memcmp(d,"LSSAVE01",8)||ver!=SAVE_VERSION||sig!=save_sig()){ free(d); return 0; }
  out->valid=1; out->time=tm; memcpy(out->room,d+20,32); out->room[31]=0; if(thumb) memcpy(thumb,d+52,FBW*FBH*4); free(d); return 1; }
int rt_load_state(const char*path){
  size_t n; uint8_t*d=slurp(path,&n); if(!d) return -1;
  uint32_t ver,sig; memcpy(&ver,d+8,4); memcpy(&sig,d+12,4);
  if(memcmp(d,"LSSAVE01",8)||ver!=SAVE_VERSION||sig!=save_sig()||memcmp(d+n-4,"END!",4)){ free(d); return -2; }
  Rd r={d,n,HDR_BYTES,0};
  /* tear down current state */
  aud_stop_all();
  for(int i=0;i<ninst;i++) insts[i]->alive=0; inst_free_dead(); gc_flush();
  for(int s=0;s<W.nsym;s++){ if(globals[s].t==T_S) free((void*)globals[s].s); memset(&globals[s],0,sizeof(V)); globals[s].sz=16; }
  for(int i=0;i<512;i++) dsl[i].used=0;
  /* globals */
  uint32_t ns=rd_u32(&r); if(ns!=(uint32_t)W.nsym){ free(d); rt_reset(); return -2; }
  for(int s=0;s<W.nsym&&!r.err;s++) rdV(&r,&globals[s]);
  uint32_t cnt=rd_u32(&r);
  for(uint32_t i=0;i<cnt&&!r.err;i++){ Inst*in=calloc(1,sizeof(Inst)); rdb(&r,in,sizeof(Inst)); in->vk=NULL; in->vv=NULL; in->nv=0; in->cap=0; in->alive=1;
    uint32_t nv=rd_u32(&r); for(uint32_t k=0;k<nv&&!r.err;k++){ uint32_t sym=rd_u32(&r); if(sym>=(uint32_t)W.nsym){ r.err=1; break; } V*slot=ivar(in,(int)sym,1); rdV(&r,slot); }
    if(ninst==capinst){ capinst=capinst?capinst*2:512; insts=realloc(insts,capinst*sizeof(Inst*)); } insts[ninst++]=in; }
  next_id=(int)rd_u32(&r); cur_room=(int)rd_u32(&r); pending_room=(int)rd_u32(&r); vk_key=(int)rd_u32(&r); vk_last=(int)rd_u32(&r);
  cam_x=rd_dbl(&r); cam_y=rd_dbl(&r); frame_no=rd_u32(&r); rdb(&r,&rs,sizeof rs); rdb(&r,layervis,sizeof layervis);
  for(int i=0;i<512&&!r.err;i++){ DSx*dd=&dsl[i]; memset(dd,0,sizeof *dd); dd->used=rd_u32(&r); if(!dd->used) continue; dd->type=rd_u32(&r); uint32_t cn=rd_u32(&r); dd->head=rd_u32(&r);
    if(cn>(1u<<22)){ r.err=1; break; } dd->cap=cn?cn:4; dd->v=calloc(dd->cap,sizeof(V)); dd->w=calloc(dd->cap,sizeof(V)); dd->n=cn;
    for(uint32_t j=0;j<cn&&!r.err;j++){ rdV(&r,&dd->v[j]); rdV(&r,&dd->w[j]); } }
  nfonts=(int)rd_u32(&r); rdb(&r,fonts,sizeof fonts); draw_col=rd_u32(&r); draw_alpha=rd_dbl(&r); draw_halign=(int)rd_u32(&r); draw_font=(int)rd_u32(&r);
  cur_shader=(int)rd_u32(&r); shader_vo=rd_dbl(&r); clut_spr=(int)rd_u32(&r);
  uint32_t extra=rd_u32(&r); if(extra>100000) r.err=1;
  if(!r.err){ W.spr=realloc(W.spr,sizeof(Sprite)*(base_nspr+extra+256)); spr_cap=256; W.nspr=base_nspr+extra;
    for(uint32_t k=0;k<extra&&!r.err;k++){ Sprite*s=&W.spr[base_nspr+k]; memset(s,0,sizeof *s); s->name="runtime"; s->w=rd_u32(&r); s->h=rd_u32(&r); s->ox=(int)rd_u32(&r); s->oy=(int)rd_u32(&r);
      s->mr=s->w-1; s->mb=s->h-1; s->nfr=1; s->speed=1; uint32_t has=rd_u32(&r);
      if(has){ if((uint64_t)s->w*s->h>(1u<<24)){ r.err=1; break; } s->own=malloc(sizeof(uint32_t*)); s->own[0]=malloc((size_t)s->w*s->h*4); rdb(&r,s->own[0],(size_t)s->w*s->h*4); } } }
  uint32_t ab=rd_u32(&r); if(ab==aud_state_bytes()&&ab&&!r.err){ void*t=malloc(ab); rdb(&r,t,ab); aud_state_set(t); free(t); } else if(ab&&!r.err){ r.p+=ab; }
  int err=r.err; free(d);
  if(err){ fprintf(stderr,"[save] corrupt state, resetting\n"); rt_reset(); return -3; }
  memset(keyst,0,256); memset(keyprev,0,256); fprintf(stderr,"[save] loaded state: room=%s instances=%d\n",cur_room>=0?W.room[cur_room].name:"?",ninst);
  return 0;
}
void rt_redraw(void){ if(cur_room>=0) draw_room(); memcpy(prevfb,rt_fb,sizeof prevfb); }
/* ----- generic overlay helpers (game's own font) ----- */
static uint32_t ui_sc; static double ui_sa; static int ui_sf,ui_sh,ui_ss; static double ui_cx,ui_cy;
void rt_ui_begin(void){ ui_sc=draw_col; ui_sa=draw_alpha; ui_sf=draw_font; ui_sh=draw_halign; ui_ss=cur_shader; ui_cx=cam_x; ui_cy=cam_y; cam_x=cam_y=0; cur_shader=-1; draw_alpha=1; draw_halign=0; draw_font=0; }
void rt_ui_end(void){ draw_col=ui_sc; draw_alpha=ui_sa; draw_font=ui_sf; draw_halign=ui_sh; cur_shader=ui_ss; cam_x=ui_cx; cam_y=ui_cy; }
void rt_ui_box(int x1,int y1,int x2,int y2){ draw_col=0x000000; fill_rect(x1,y1,x2,y2,0); draw_col=0xFFFFFF; fill_rect(x1+2,y1+2,x2-2,y2-2,0); }
void rt_ui_text(int x,int y,const char*s){ if(nfonts<1) return; draw_col=0xFFFFFF; draw_str(x,y,s,0,0); }
void rt_ui_thumb(const uint32_t*img,int x,int y){ for(int j=0;j<FBH/2;j++) for(int i=0;i<FBW/2;i++){ int X=x+i,Y=y+j; if(X<0||Y<0||X>=FBW||Y>=FBH) continue; rt_fb[Y*FBW+X]=img[(j*2)*FBW+i*2]; } }

int rt_rumble_take(unsigned*ms,float*strength){ if(!rumble_req) return 0; rumble_req=0; *ms=rumble_ms; *strength=rumble_str; return 1; }
/* damage monitor: party HP dropping while a battle is on screen */
static int hp_last=-1;
static void rumble_watch(void){
  int battle=0; Inst*c=NULL;
  for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(!in->alive||in->obj<0) continue; const char*n=W.obj[in->obj].name; if(!strcmp(n,"objBattle")) battle=1; else if(!strcmp(n,"objCtrl")) c=in; }
  if(!battle||!c){ hp_last=-1; return; }
  V*pp=find_iv(c,"pParty"); if(!pp||pp->t!=T_A){ hp_last=-1; return; }
  int sum=0; for(int s=1;s<=6&&s<pp->a->n;s++){ V r=pp->a->v[s]; if(r.t==T_A&&r.a->n>8) sum+=(int)num(r.a->v[8]); }
  if(hp_last>=0&&sum<hp_last){ float st=(hp_last-sum)>20?1.0f:0.6f; rumble_post(st,(hp_last-sum)>20?350:200,"party-hp-drop"); }
  hp_last=sum;
}

static int battle_on(void){ for(int i=0;i<ninst;i++){ Inst*in=insts[i]; if(in->alive&&in->obj>=0&&!strcmp(W.obj[in->obj].name,"objBattle")) return 1; } return 0; }

void rt_where(char*buf,int n){ snprintf(buf,n,"room=%s frame=%u stage=%s code=%s pc=%d lastcall=%s ninst=%d vmdepth=%d",cur_room>=0?W.room[cur_room].name:"?",frame_no,g_dbg_stage,g_dbg_code,g_dbg_pc,(g_dbg_fn>=0&&g_dbg_fn<W.nfunc)?W.funcname[g_dbg_fn]:"?",ninst,vmdepth); }
