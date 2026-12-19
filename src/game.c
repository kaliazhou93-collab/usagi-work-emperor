#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/platform.h>
#include <stdint.h>
#include "art.h"
#include "cover.h"

extern const uint8_t icons[],digits[],tray_runner[];
extern const uint8_t *const messages[], *const nav_labels[];
enum Mode { TITLE, SELECT, PLAY, SUCCESS, MISS, CLEARED, CROWN, PAUSED, FAILED, CELEBRATE, DISPATCH, RUN_IN, INTRO };
enum Job { GRILL, CATCH, MEMORY, DELIVERY, DRUM };
enum Icon { RABBIT, BOX, BAD, STAR, FLAG, KEY, WALL, LEFT, RIGHT, UP, DOWN, CORN, A_NOTE, B_NOTE, TARGET, MARK };
const uint8_t jobs[]={GRILL,CATCH,MEMORY,DELIVERY,GRILL,CATCH,MEMORY,DELIVERY,DRUM,DRUM,CATCH,GRILL};
const uint8_t quotas[]={3,4,3,2,3,6,3,2,4,6,6,4};
const uint8_t dirs[]={J_LEFT,J_RIGHT,J_UP,J_DOWN};
const uint8_t sx[]={30,62,94,126};
const palette_color_t palettes[][4]={
 {RGB(31,29,24),RGB(30,23,12),RGB(23,12,8),RGB(7,4,5)},
 {RGB(31,30,24),RGB(31,23,8),RGB(24,10,5),RGB(7,4,5)},
 {RGB(31,29,24),RGB(28,21,13),RGB(20,10,6),RGB(6,4,3)},
 {RGB(31,30,26),RGB(29,22,16),RGB(19,10,7),RGB(6,4,3)},
 {RGB(30,29,25),RGB(26,23,16),RGB(15,12,8),RGB(5,4,3)},
 {RGB(31,29,24),RGB(30,21,12),RGB(20,8,5),RGB(6,3,2)},
 {RGB(31,29,24),RGB(29,21,11),RGB(19,11,5),RGB(6,4,2)}
};
uint8_t phase,level,job,orders,hearts,step,player,lane,kind,goal,keypos,has_key;
uint8_t pattern[5],length,preview,beat,needle,zone,half,fallen,prev,sauce,seasoned;
uint16_t age;
uint8_t wages;
uint8_t seed=71;
uint8_t noise(void){seed=(uint8_t)(seed*17u+31u);return seed^(seed>>4);}
#define EMPTY 255
static uint8_t scene_bank;

static uint8_t last_play_banner;
uint8_t pause_key(void){return job==DRUM || (job==GRILL && level==4) ? J_UP : J_B;}
void banner(uint8_t id){
    uint8_t nav=0;
    if(phase==SELECT)nav=1;
    if(phase==PLAY){nav=pause_key()==J_B?2:3;last_play_banner=id;}
    uint8_t ids[40];
    for(uint8_t i=0;i<40;i++) ids[i]=216+i;
    SWITCH_ROM(15);
    set_bkg_data(216,24,messages[id]);set_bkg_data(240,16,nav_labels[nav]);
    set_bkg_tiles(0,15,12,2,ids);set_bkg_tiles(12,15,8,2,ids+24);
    SWITCH_ROM(1);
}
void hide_actors(void){for(uint8_t i=0;i<20;i++)hide_sprite(i);}
void load_scene(uint8_t bank,uint8_t palette){
    if(palette==1 && level>=4)palette=6;
    DISPLAY_OFF;hide_actors();
    if(scene_bank>=17){
        VBK_REG=VBK_ATTRIBUTES;fill_bkg_rect(1,1,18,10,0);VBK_REG=VBK_TILES;
    }else if(scene_bank==1 || scene_bank==14){
        VBK_REG=VBK_ATTRIBUTES;fill_bkg_rect(scene_bank==1?1:5,scene_bank==1?3:1,10,10,0);VBK_REG=VBK_TILES;
    }
    scene_bank=bank;
    uint8_t rom_bank=bank>=15?bank-13:bank;
    SWITCH_ROM(rom_bank);
    set_bkg_data(0,*nList[bank],tilesList[bank]);set_bkg_tiles(0,0,20,18,mapList[bank]);
    SWITCH_ROM(1);
    if(bank>1 && bank<14)set_bkg_data(152,64,icons);
    set_bkg_palette(0,1,palettes[palette]);set_sprite_palette(0,1,palettes[palette]);
    if(bank>=17){
        set_bkg_palette(1,7,story_colors);set_bkg_attributes(1,1,18,10,story_attributes+(uint16_t)(bank-17)*180);
    }else if(bank==1 || bank==14){
        set_bkg_palette(1,7,cover_colors);set_bkg_attributes(bank==1?1:5,bank==1?3:1,10,10,cover_attributes);
    }
    SHOW_BKG;SHOW_SPRITES;DISPLAY_ON;
}
void actor(uint8_t slot,uint8_t icon,uint8_t x,uint8_t y){
    uint8_t base=slot*4;
    for(uint8_t i=0;i<4;i++){
        set_sprite_tile(base+i,icon*4+i);
        move_sprite(base+i,x+8+(i&1)*8,y+16+(i>>1)*8);
    }
}
void stamp(uint8_t x,uint8_t y,uint8_t icon){
    uint8_t ids[4];for(uint8_t i=0;i<4;i++)ids[i]=152+icon*4+i;
    set_bkg_tiles(x,y,2,2,ids);
}
void erase(uint8_t x,uint8_t y){
    SWITCH_ROM(scene_bank);
    const uint8_t *map=mapList[scene_bank]+y*20+x;
    set_bkg_tiles(x,y,2,1,map);set_bkg_tiles(x,y+1,2,1,map+20);
    SWITCH_ROM(1);
}
void tone(uint8_t high){
    NR52_REG=0x80;NR50_REG=0x55;NR51_REG=0x11;
    NR10_REG=0;NR11_REG=0x81;NR12_REG=0x82;NR13_REG=high?0xcf:0x38;NR14_REG=0x86;
}
const uint8_t status_tiles[]={
    0,0,0,0,0x3c,0x3c,0x42,0x42,0x42,0x42,0x3c,0x3c,0,0,0,0,
    0,0,0,0,0x3c,0x3c,0x7e,0x7e,0x7e,0x7e,0x3c,0x3c,0,0,0,0,
    0,0,0x66,0x66,0xff,0xff,0xff,0xff,0x7e,0x7e,0x3c,0x3c,0x18,0x18,0,0};
void hud(void){
    set_bkg_data(148,3,status_tiles);
    // Small progress pips in the top margin of the arena.
    for(uint8_t i=0;i<quotas[level];i++){
        uint8_t v=(i<orders?149:148);
        set_bkg_tiles(2+i,5,1,1,&v);
    }
    for(uint8_t i=0;i<hearts;i++){
        uint8_t v=150;set_bkg_tiles(17-i,5,1,1,&v);
    }
}
void stage_card(void){
    phase=SELECT;job=jobs[level];load_scene(level+2,job+1);actor(0,RABBIT,71,65);banner(1);
}
void payslip(void){
    uint8_t amount[]={142,132+wages/10,132+wages%10};
    set_bkg_data(132,11,digits);set_bkg_tiles(8,6,3,1,amount);
}
void start_order(void);
void result(uint8_t ok){
    hide_actors();tone(ok);
    if(!ok){hearts--;phase=hearts?MISS:FAILED;banner(hearts?4:16);return;}
    orders++;wages+=8;payslip();
    if(orders==quotas[level]){
        if(level==0){phase=CELEBRATE;age=0;load_scene(15,1);banner(22);}
        else{phase=CLEARED;banner(level==11?6:5);}
    }else if(level==9 && orders%3){start_order();banner(21);}
    else{phase=SUCCESS;banner(level==11?14:3);}
}
uint8_t wall_mask_id;
const uint8_t walls[4][3]={{1,7,10},{3,6,11},{1,8,11},{3,7,10}};
uint8_t wall(uint8_t p){
    for(uint8_t i=0;i<3;i++)if(p==walls[wall_mask_id][i])return 1;
    return 0;
}
uint8_t map_x(uint8_t p){return 3+(p%5)*3;}
uint8_t map_y(uint8_t p){return 6+(p/5)*2;}
void draw_map(void){
    for(uint8_t p=0;p<15;p++){
        if(wall(p))stamp(map_x(p),map_y(p),WALL);
        else if(p==goal)stamp(map_x(p),map_y(p),FLAG);
        else if(p==keypos&&!has_key)stamp(map_x(p),map_y(p),KEY);
        else erase(map_x(p),map_y(p));
    }
    actor(0,RABBIT,map_x(player)*8,map_y(player)*8);
}
void start_order(void){
    phase=PLAY;step=0;age=0;preview=0;half=0;seasoned=1;
    job=level==11?orders:jobs[level];
    // Relay stations reuse their own signage and control instructions.
    uint8_t bank=level==11?2+orders:2+level;
    load_scene(bank,job+1);hud();banner(level==11?17:2);
    if(job==GRILL){
        zone=36+noise()%80;needle=16;
        stamp(zone/8,9,TARGET);zone=(zone/8)*8;
        actor(0,CORN,needle,72);
        if(level==0){sauce=noise()&1;seasoned=0;banner(sauce?20:19);}
    }else if(job==CATCH){
        lane=noise()%4;player=1;fallen=47;
        kind=level==10?(orders%3==1?BOX:orders%3==2?BAD:STAR):
             level==5&&orders%3==1?BAD:BOX;
        actor(0,RABBIT,sx[player]-8,85);actor(1,kind,sx[lane]-8,fallen);
    }else if(job==MEMORY){
        length=(level==6?3:2)+(orders>=1);
        for(uint8_t i=0;i<length;i++){
            pattern[i]=noise()%4;stamp(4+i*3,8,LEFT+pattern[i]);
        }
        preview=1;banner(9);
    }else if(job==DELIVERY){
        wall_mask_id=noise()%4;player=0;goal=14;keypos=(level==7?4:EMPTY);has_key=0;
        draw_map();if(keypos!=EMPTY)banner(11);
    }else{
        beat=(noise()>>1)&1;
        if(level==9)beat=(orders+hearts)&1;
        stamp(13,9,TARGET);actor(0,beat?B_NOTE:A_NOTE,16,72);
    }
}
void update(uint8_t key){
    age++;
    if(job==GRILL){
        if(!seasoned){
            if(key&(J_LEFT|J_RIGHT)){
                if(!(key&(sauce?J_RIGHT:J_LEFT))){result(0);return;}
                seasoned=1;age=0;banner(2);
            }
            return;
        }
        uint8_t stride=level==4?3:2;
        uint8_t travel=(age*stride)%224u;
        needle=16+(travel>112?224-travel:travel);
        actor(0,CORN,needle,72);
        if(key&(J_A|J_B)){
            uint8_t expected=level==4&&!half?J_B:J_A;
            if(!(key&expected)||needle+7<zone||needle>zone+12){result(0);return;}
            if(level==4&&!half){half=1;age=0;erase(zone/8,9);zone=zone<72?96:40;stamp(zone/8,9,TARGET);banner(12);tone(1);}
            else result(1);
        }
    }else if(job==CATCH){
        if((key&J_LEFT)&&player)player--;
        if((key&J_RIGHT)&&player<3)player++;
        fallen=47+age/(level==1?3:2);
        actor(0,RABBIT,sx[player]-8,85);actor(1,kind,sx[lane]-8,fallen);
        if(fallen>=84){
            uint8_t catch_it=level==10?kind==STAR:kind!=BAD;
            result((player==lane)==catch_it);
        }
    }else if(job==MEMORY){
        if(preview){
            if(age>70+length*12){
                preview=0;
                for(uint8_t i=0;i<length;i++)erase(4+i*3,8);
                banner(10);
            }
            return;
        }
        for(uint8_t i=0;i<4;i++)if(key&dirs[i]){
            uint8_t index=level==6?length-1-step:step;
            if(i!=pattern[index]){result(0);return;}
            stamp(4+step*3,8,LEFT+i);step++;tone(1);
            if(step==length)result(1);
            return;
        }
    }else if(job==DELIVERY){
        uint8_t next=player;
        if((key&J_LEFT)&&player%5)next--;
        else if((key&J_RIGHT)&&player%5<4)next++;
        else if((key&J_UP)&&player>=5)next-=5;
        else if((key&J_DOWN)&&player<10)next+=5;
        if(next!=player&&!wall(next)){
            player=next;
            if(player==keypos){has_key=1;erase(map_x(keypos),map_y(keypos));tone(1);banner(18);}
            actor(0,RABBIT,map_x(player)*8,map_y(player)*8);
            if(player==goal&&(has_key||keypos==EMPTY))result(1);
        }
    }else{
        uint8_t delay=level==9?(orders%3)*8:0;
        needle=16+(age>delay?(age-delay)*(level==9?3:2):0);
        actor(0,beat?B_NOTE:A_NOTE,needle,72);
        if(key&(J_A|J_B))result(needle>=97&&needle<=115&&(key&(beat?J_B:J_A)));
        else if(needle>124)result(0);
    }
}
void position_runner(uint8_t tick){
    uint8_t x=4+tick;
    uint8_t y=62+((tick/5)&1)*2;
    for(uint8_t i=0;i<20;i++)move_sprite(i,x+8+(i%4)*8,y+16+(i/4)*8);
}
void handoff(uint8_t key){
    if(key&J_B){stage_card();return;}
    age++;
    if(phase==CELEBRATE){
        if(age>=120 || (key&J_A)){phase=DISPATCH;age=0;load_scene(16,0);banner(22);}
    }else if(phase==DISPATCH){
        if(age>=240 || (key&J_A)){
            level=1;phase=RUN_IN;age=0;load_scene(3,2);banner(23);
            set_sprite_data(64,20,tray_runner);
            set_sprite_palette(0,1,palettes[0]);
            for(uint8_t i=0;i<20;i++)set_sprite_tile(i,64+i);
            position_runner(0);
        }
    }else if(age>=96 || (key&J_A)){
        orders=0;hearts=3;wages=0;start_order();
    }else position_runner((uint8_t)age);
}
void intro_page(uint8_t page){
    phase=INTRO;load_scene(17+page,0);
}
void main(void){
    SPRITES_8x8;BGP_REG=0xe4;OBP0_REG=0xe4;
    DISPLAY_OFF;set_sprite_data(0,64,icons);DISPLAY_ON;
    load_scene(1,0);banner(0);
    for(;;){
        vsync();uint8_t raw=joypad(),key=raw&~prev;prev=raw;
        if(phase==TITLE){seed+=3;if(key&J_B)stage_card();else if(key&J_A){level=0;intro_page(0);}}
        else if(phase==SELECT){
            if(key&J_B){phase=TITLE;load_scene(1,0);banner(0);}
            else if(key&J_LEFT){level=level?level-1:11;stage_card();}
            else if(key&J_RIGHT){level=(level+1)%12;stage_card();}
            else if(key&J_A){orders=0;hearts=3;wages=0;start_order();}
        }else if(phase==PLAY){
            if(key&pause_key()){phase=PAUSED;banner(8);}
            else update(key);
        }else if(phase==PAUSED){
            if(key&J_A){phase=PLAY;banner(last_play_banner);}
            if(key&J_B)stage_card();
        }else if(phase==INTRO){
            if(key&J_B)stage_card();
            else if(key&J_A){
                if(scene_bank==19)stage_card();
                else intro_page(scene_bank-16);
            }
        }else if(phase>=CELEBRATE){handoff(key);}
        else if(phase==CROWN){
            if(key&J_B)stage_card();
            else if(key&J_A){level=0;stage_card();}
        }else if(key&J_B)stage_card();
        else if(key&J_A){
            if(phase==CLEARED){
                if(level==11){phase=CROWN;load_scene(14,0);banner(7);}
                else{level++;stage_card();}
            }else if(phase==FAILED){orders=0;hearts=3;wages=0;start_order();}
            else start_order();
        }
    }
}
