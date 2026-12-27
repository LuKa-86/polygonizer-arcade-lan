/* eng_ghost.h -- THE GHOST CAR (racing games, Esc menu > Controls > Ghost car): your best finished race on each course, driven again beside you by a
 * half-transparent car. Nothing in the game's own memory changes: the car's place is read once a frame, and its model's records are added to the display
 * list as it is walked (slave_list.c). The race is always recorded; the switch only draws. ghost_<course>.bin, beside the game's settings. */
#ifndef ENG_GHOST_H
#define ENG_GHOST_H
#include <stdint.h>
#include <stdbool.h>
typedef struct { int32_t x, y, z; uint16_t yaw, spare; } eng_ghost_pose;      /* yaw 0x10000 = a turn */
enum { EG_BODY, EG_FLAT, EG_FRONT, EG_REAR };          /* the car's slope; level (its shadow); a front wheel (its model faces back), rolling; the rear pair, rolling */
typedef struct { int code, kind, x, z, y, tilt; } eng_ghost_part;  /* a model of the car, its place on it, and its lean in degrees (a suspension arm) */
typedef struct {
    const eng_ghost_part *part; int nparts;
    int drop;             /* the car's models sit this far below the car's own height */
    int len, wid;         /* half its size: no ghost while the camera is inside it */
    float roll;           /* the wheels' radius */
} eng_ghost_car;
typedef struct { int code; int32_t m[3][3], t[3]; } eng_list_item;             /* a display-list object record of our own */
#define ENG_GHOST_CODE 0x40000000                      /* a quad's pick_code with this bit is the ghost's: quad_gl.c draws every other pixel */
extern int g_cfg_ghost;                                /* 0 off (as the arcade), 1 on */
/* once an emulated frame, after the game's: racing from the start signal to the finish; finished once, at the finish, with the laps driven */
void eng_ghost_frame(const eng_ghost_car *car, bool racing, bool finished, int course, int laps, eng_ghost_pose at, const int32_t cam[3]);
void eng_ghost_loaded(void);         /* a saved state was loaded: the race under way is not recorded and has no ghost */
int eng_ghost_items(eng_list_item *out, int max, bool plain);      /* the ghost for the list being walked: 0 = none, -1 = not in this view (plain: the view is not turned at all, as the dashboard's 3D pieces have it) */
#endif
