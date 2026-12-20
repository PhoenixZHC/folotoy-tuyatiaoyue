#pragma once
#include <stdint.h>
#include <stdbool.h>

enum { W=240, H=320, ROWS=32, ZONES=12, ROUTES=60, SLOTS=26, Q=16 };
enum Page { HOME, SELECT, GUIDE, OPTIONS, PLAY, PAUSE, LOST, WON, CLUB, WARDROBE, ALBUM, RANK, AWARDS, CHALLENGES, PRACTICE };
enum { NORMAL, RUSH, DUEL, SPRINT, LAVA, HARD, CENTER, PARTY, MODES };
enum Pad { MOSS, DRIFT, SPRING, CRACK, BREEZE, DOCK, FADE, FUSE, LIFT, PORTAL, ICE, TRAMP, PLANT, WIND, BELT, FLIP, LEVER, CHARGE, LINK, VEIL, POLAR, SHELL };
enum Pickup { EMPTY, LETTER, BUBBLE, WINGS, STORM, ROCKET, ROTOR, BOOTS, SLOW, STAR, CHUTE, RARE, COIN_DROP };
enum Enemy { CLEAR, JELLY, IMP, VORTEX, HOLE, BIRD };
enum Sfx { NONE, NAV, HOP, BOING, COIN, POWER, HIT, SUCCESS, FALL, CRUMBLE, LAUNCH, STOMP, WARP, CHIME, GLIDE, THROW, WARNING, BREAKER, NOTE1, NOTE2, NOTE3, NOTE4, NOTE5, NOTE6, NOTE7, NOTE8, POP, IMPACT, ARMOR, TICK };
enum { EFFECTS=5, LIFE=28, CENTER_RADIUS=9, ARENA_AIM=30, MAGNET_TICKS=300, SLOW_TICKS=360, CRACK_DELAY=6 };
typedef struct { int x,y,screen,kind,life; uint16_t reward; uint8_t item; bool attracted; } Burst;
enum Key { RELEASED, UP, DOWN, OK };
typedef struct {
    uint32_t magic, best;
    uint8_t stars[ROUTES], unlocked, music, sound, tilt, sensitivity;
    uint8_t english;
    uint16_t chain_best;
} Save;
_Static_assert(sizeof(Save)==76,"Preserve the 1.2 NVS layout");
enum { STYLES=7, PARTS=5, TOP=5, GUIDE_PAGES=13, BOOK_ID=0x42504f32 };
typedef struct { uint32_t points,height,chain,stamps,kills; } Result;
typedef struct {
    uint32_t magic,total,kills,gold,deliveries,album;
    uint8_t style[PARTS];
    // The last three bytes before top were alignment padding in releases <=2.5.
    uint8_t mix_tag,master,channels;
    Result top[TOP];
} Book;
enum { MAIN_VOL, MUSIC_VOL, SFX_VOL, VOLUMES };
enum { SILENCE, TITLE, DAWN, GUARD=DAWN+ZONES, FINALE, TRACKS };
enum { OPT_MASTER=4, OPT_MUSIC, OPT_FX, OPT_PREVIEW, OPT_BACK };
int volume(const Book*,int channel);
void set_volume(Book*,int channel,int level);
typedef struct {
    int x, base, y, w, type, item, phase, id;
    int base_y,timer,foe,foe_x,foe_y,life,charge;
    bool active;
} Platform;
enum { PLANES=6, SPRINT_GOAL=1800, SPRINT_TICKS=3600, PROFILE_ID=0x31504346 };
typedef struct {uint32_t rush,duel[ZONES],points[MODES-SPRINT];} Records;
typedef struct {uint32_t magic;Save save;Book book;Records records;} Profile;
_Static_assert(sizeof(Profile)==284,"profile format v1");
typedef struct {int x,y,vx,life,power;} Plane;
typedef struct {int hp,max,x,y,age,phase,aim,flash,round,second,locked,weak,defeated;} Boss;
typedef struct {
    Save save;
    enum Page page;
    int choice, route, goal, zone, ticks, age, key, held, pagekey;
    int x, y, vx, vy, camera, high, stamps, shield, flying, invuln, hits, face;
    int generated, lastx, lasty, clock, sound, award;
    int lives, changes, mark, jumps, lastpad;
    int dock_x, recoil, next_burst, wings;
    int chain, longest, highest_pad, magnet, perfect;
    Burst burst[EFFECTS];
    uint32_t rng, seed;
    bool ready, manual, dropped, record, store_error, audio_error;
    Platform pads[SLOTS];
    Book book;
    int slow,star,rocket,rotor,boots,chute,ice,world,wind,portal;
    int gold,kills,milestone,bonus,section,highest_id,rank,slot;
    int grace,grace_id,grace_y,record_flash;
    uint32_t points,old_best;
    bool banked;
    Boss boss;
    Plane planes[PLANES];
    int reload,spread,shots,plane_kills,landing_slow,fall_save;
    int edge,stomps,stomp_chain,stomp_time,charge,bonus_time,rainbow,frenzy,impact;
    int mode,round_wait,cleared,elapsed,lava;
    Records records;
    int battery,aim_dir,loaded,shield_fx,heart_fx,boot_fx;
    int editing,preview;
    unsigned cues;
    uint8_t tilt_losses;
    bool tilt_settings,used_keys,used_tilt;
} Game;
static inline bool tilt_hint(const Game *g){
    return g->page==LOST&&g->tilt_losses>=2;
}
typedef struct {int x,radius,top,bottom;} Strike;
Strike strike(const Game*,int);
Strike forecast(const Game*,int);
bool aimed(const Game*);
uint32_t trial_best(const Game*,int mode,int zone);
bool valid_profile(const Profile*);
bool arena(const Game*);
bool rush_open(const Game*);
void challenge(Game*,int,int);
typedef struct { int center, sum, n, lo, hi, age, axis; bool ready; } Tilt;
typedef struct { int key, candidate, count; } Keys;
int keys_sample(Keys*,int mv);
void tilt_sample(Tilt*,int x,int y,int z);
void tilt_age(Tilt*,int ms);
int wrap(int x);
int distance_x(int a,int b);
enum { DEFLECT=TICK+1 };
bool valid_book(const Book*);
bool unlocked(const Game*,int);
int boss_lane(const Game*,int);
int boss_width(const Game*);
int boss_count(const Game*);
bool flipped(const Game*,const Platform*);
int multiplier(const Game*);
int gravity(const Game*);
int hazard_phase(const Game*,const Platform*);
int target(int route);
int quota(int route);
int item_y(const Platform*,int clock);
int item_x(const Platform*,int clock);
int stars_total(const Save*);
bool valid_save(const Save*);
void game_init(Game*,const Save*,uint32_t);
void game_tick(Game*,int key,const Tilt*);
void start_game(Game*,int route);
void render(const Game*,int top,uint16_t *buf);
typedef struct {int id,pos;} Voice;
typedef struct {
    unsigned phase[5],rate[5];
    int track,step,tick,span,gain[5],decay[5],age[5],master,bgm,fx,duck;
    int fade,last,tail,fx_tail,release;
    int echo_at;
    int16_t echo[4800];
    Voice kit[2],effect[3];
} Synth;
typedef struct {uint8_t track,master,bgm,fx;} Mix;
Mix mix_for(const Game*,bool dim);
void music(Synth*,Mix,unsigned cues,int16_t*,int count);
#define CUE(id) (1u<<(id))
