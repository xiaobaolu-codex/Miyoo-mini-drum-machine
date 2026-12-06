#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "kit.h"

typedef bool (*environment_fn)(unsigned, void *);
static environment_fn env;
static void (*video)(const void *,unsigned,unsigned,size_t);
static size_t (*audio)(const int16_t *,size_t);
static void (*sample)(int16_t,int16_t);
static void (*poll)(void);
static int16_t (*input)(unsigned,unsigned,unsigned,unsigned);
struct system_info {const char *name,*version,*ext; bool path,block;};
struct game_info {const char *path; const void *data; size_t size; const char *meta;};
struct av_info {struct {unsigned w,h,mw,mh; float aspect;} geometry; struct {double fps,hz;} timing;};
static struct Song {uint32_t magic; uint16_t grid[4][8]; uint16_t bpm;} song;
static int row,col,bank,live,upper,playing,armed,step,clock_units,previous,frames;
static unsigned select_frames;
static unsigned pos[8],end[8],flash[8];
static uint16_t screen[480][640];
static int16_t stereo[534*2];
static const char names[8][8]={"KICK","SNARE","CH HAT","OP HAT","RIM","CLAP","LO TOM","RIDE"};
#define RGB(r,g,b) (((r>>3)<<11)|((g>>2)<<5)|(b>>3))
enum {bg=RGB(17,19,17), panel=RGB(30,34,28),line=RGB(58,65,52),ink=RGB(243,245,232),muted=RGB(170,181,160),lime=RGB(220,250,139),orange=RGB(255,137,111)};
static const unsigned colors[]={lime,orange,0xe68f,0xe68f,0xbe3e,orange,0xbe3e,0xe68f};
static void box(int x,int y,int w,int h,unsigned color){
    for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) screen[j][i]=color;
}
/* Five columns per glyph, low bit at top. */
static const unsigned char glyph[][5]={
{126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},{63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},{7,8,112,8,7},{97,81,73,69,67},
{62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},{6,73,73,41,30}};
static void label(int x,int y,const char *s,int scale,unsigned color){
    for(;*s;s++,x+=6*scale){
        int k=*s>='A'&&*s<='Z'?*s-'A':*s>='0'&&*s<='9'?26+*s-'0':-1;
        if(k<0)continue;
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(glyph[k][i]&(1<<j))box(x+i*scale,y+j*scale,scale,scale,color);
    }
}
static void number(int x,int y,int n,unsigned color){
    char digits[4]; int i=3; digits[i]=0;
    do {digits[--i]='0'+n%10;n/=10;} while(n);
    label(x,y,digits+i,2,color);
}
static unsigned mute;
static void draw(void){
    box(0,0,640,480,bg); label(18,16,"BREAKDECK",5,ink);
    label(20,62,live?"LIVE PADS":"STEP TRACKER",2,muted);
    box(372,12,250,65,panel); label(385,22,playing?"PLAY":"STOP",2,lime);
    number(455,22,song.bpm,lime);label(500,22,"BPM",2,muted);
    label(385,49,"PAT",2,muted);number(430,49,bank+1,ink);
    label(481,49,armed?"REC ON":"REC OFF",2,armed?orange:muted);
    static const char keys[][2]={"A","B","X","Y"};
    for(int v=0;v<8;v++){
        int x=18+152*(v%4),y=94+48*(v/4);
        box(x,y,146,42,flash[v]?colors[v]:panel);box(x,y,146,3,colors[v]);
        label(x+8,y+15,names[v],2,flash[v]?bg:ink);
        if(live && v/4==upper)label(x+124,y+15,keys[v%4],2,flash[v]?bg:colors[v]);
    }
    for(int c=0;c<16;c++)if(c%4==0)number(126+31*c,200,c+1,muted);
    if(playing)box(126+31*step,216,26,3,lime);
    for(int v=0;v<8;v++){
        int y=224+23*v;
        label(18,y+2,names[v],2,(mute&(1u<<v))?orange:v==row?ink:muted);
        for(int c=0;c<16;c++){
            int x=126+c*31;unsigned fill=(song.grid[bank][v]&(1u<<c))?colors[v]:c/4%2?line:panel;
            box(x,y,26,17,fill);
            if(!live && v==row && c==col){
                box(x-2,y-2,30,2,ink);box(x-2,y+17,30,2,ink);
                box(x-2,y,2,17,ink);box(x+26,y,2,17,ink);
            }
        }
    }
    box(18,414,604,1,line);
    label(18,425,live?"ABXY HIT   UP DOWN PAD BANK   L2 REC":"A STEP   B HIT   X MUTE ROW   Y PADS",2,ink);
    label(18,452,live?"SELECT TRACKER   START PLAY   L R BPM":"SELECT PADS   START PLAY   L R BPM",2,muted);
}
static void hit(int v){
    if(v==2)pos[3]=end[3];
    pos[v]=offsets[v]; end[v]=offsets[v+1]; flash[v]=6;
}
static void defaults(void){
    song=(struct Song){.magic=0x42443031,.grid={{0x0101,0x1010,0x5555,0x8000}},.bpm=110};
}
static void trigger_step(void){
    for(int v=0;v<8;v++)if(!(mute&(1u<<v)) && (song.grid[bank][v]&(1u<<step)))hit(v);
}
enum {B,Y,SELECT,START,UP,DOWN,LEFT,RIGHT,A,X,L,R,L2,R2};
#define TAP(k) (press & (1u<<(k)))
static void buttons(void){
    unsigned held=0;poll();
    for(int i=0;i<14;i++)if(input(0,1,0,i))held|=1u<<i;
    unsigned press=held & ~previous;previous=held;
    if(held & (1u<<SELECT)){
        if(++select_frames==75)env(7,0);
    }else select_frames=0;
    if(TAP(SELECT) || (!live && TAP(Y))){live=!live;return;}
    if(TAP(L) && song.bpm>40)song.bpm--;
    if(TAP(R) && song.bpm<240)song.bpm++;
    if(TAP(R2))bank=(bank+1)%4;
    if(TAP(L2))armed=!armed;
    if(TAP(START)){playing=!playing;step=0;clock_units=0;if(playing)trigger_step();}
    if(live){
        if(TAP(UP))upper=0;
        if(TAP(DOWN))upper=1;
        const int keys[]={A,B,X,Y};
        for(int i=0;i<4;i++)if(TAP(keys[i])){
            int v=upper*4+i;hit(v);
            if(armed && playing)song.grid[bank][v]|=1u<<((step+(clock_units>=240000))%16);
        }
    }else{
        row=(row+8+!!TAP(DOWN)-!!TAP(UP))%8;
        col=(col+16+!!TAP(RIGHT)-!!TAP(LEFT))%16;
        if(TAP(A))song.grid[bank][row]^=1u<<col;
        if(TAP(B))hit(row);
        if(TAP(X))mute^=1u<<row;
    }
}
void retro_run(void){
    if(song.magic!=0x42443031 || song.bpm<40 || song.bpm>240)defaults();
    buttons();
    int count=(++frames==3)?534:533;if(frames==3)frames=0;
    for(int i=0;i<count;i++){
        int sum=0;
        for(int v=0;v<8;v++)if(pos[v]<end[v])sum+=pcm[pos[v]++];
        if(sum>32767)sum=32767;
        if(sum< -32768)sum=-32768;
        stereo[2*i]=stereo[2*i+1]=(int16_t)sum;
        if(playing && (clock_units+=song.bpm)>=480000){
            clock_units-=480000; step=(step+1)%16; trigger_step();
        }
    }
    if(audio)audio(stereo,count);else if(sample)for(int i=0;i<count;i++)sample(stereo[i*2],stereo[i*2+1]);
    draw();video(screen,640,480,1280);
    for(int i=0;i<8;i++)if(flash[i])flash[i]--;
}
void retro_set_environment(environment_fn f){env=f;}
void retro_set_video_refresh(void(*f)(const void*,unsigned,unsigned,size_t)){video=f;}
void retro_set_audio_sample(void(*f)(int16_t,int16_t)){sample=f;}
void retro_set_audio_sample_batch(size_t(*f)(const int16_t*,size_t)){audio=f;}
void retro_set_input_poll(void(*f)(void)){poll=f;}
void retro_set_input_state(int16_t(*f)(unsigned,unsigned,unsigned,unsigned)){input=f;}
void retro_get_system_info(struct system_info *s){*s=(struct system_info){"Breakdeck","1.0","deck",false,false};}
void retro_get_system_av_info(struct av_info *s){*s=(struct av_info){{640,480,640,480,4.f/3},{60,32000}};}
void retro_reset(void){playing=armed=step=clock_units=previous=mute=0;for(int i=0;i<8;i++)pos[i]=end[i];}
bool retro_load_game(const struct game_info *g){(void)g;int fmt=2;defaults();retro_reset();return env(10,&fmt);}
void *retro_get_memory_data(unsigned id){return id==0?&song:0;}
size_t retro_get_memory_size(unsigned id){return id==0?sizeof song:0;}
unsigned retro_api_version(void){return 1;}
void retro_init(void){}
void retro_deinit(void){}
void retro_unload_game(void){}
unsigned retro_get_region(void){return 0;}
size_t retro_serialize_size(void){return sizeof song;}
bool retro_serialize(void *p,size_t n){if(n<sizeof song)return false;__builtin_memcpy(p,&song,sizeof song);return true;}
bool retro_unserialize(const void *p,size_t n){if(n!=sizeof song)return false;struct Song tmp;__builtin_memcpy(&tmp,p,n);if(tmp.magic!=0x42443031 || tmp.bpm<40 || tmp.bpm>240)return false;song=tmp;retro_reset();return true;}
void retro_set_controller_port_device(unsigned p,unsigned d){(void)p;(void)d;}
void retro_cheat_reset(void){}
void retro_cheat_set(unsigned i,bool e,const char *s){(void)i;(void)e;(void)s;}
bool retro_load_game_special(unsigned t,const struct game_info *g,size_t n){(void)t;(void)g;(void)n;return false;}
#ifdef BREAKDECK_FREESTANDING
void *memcpy(void *dest,const void *src,size_t n){
    unsigned char *d=dest;const unsigned char *s=src;
    while(n--)*d++=*s++;
    return dest;
}
#endif
