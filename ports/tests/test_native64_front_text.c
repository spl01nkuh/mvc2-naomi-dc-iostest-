#include "player.h"

#include <assert.h>

extern void vs_msg_set(int no);
extern void vs_res_set(int no);
extern void bonus_screen_set(int two_p);
extern void ef12_disp(PLAYER_WORK* work);
extern void game_disp(void);

static int glyphs[64], glyph_count;
static int ghost_count, ghost_object;
Uint32 Rnd(void) { return 0; }
Sint32 flash_flag_get(void) { return 0; }
void flash_white_set(void) {}
void na_req(Uint8 no) { (void)no; }

void bonus_add(Uint32* hi, Uint32* lo) { *hi = 1; *lo = 0x23456789; }
void vital_bonus(Uint32* hi, Uint32* lo) { *hi = 0; *lo = 0x25000; }
void time_bonus(Uint32* hi, Uint32* lo) { vital_bonus(hi, lo); }
void no_ko_bonus(Uint32* hi, Uint32* lo) { vital_bonus(hi, lo); }

int nlPushMatrix(MATRIX* matrix) { (void)matrix; return 0; }
int nlPopMatrix(int count) { (void)count; return 0; }
MATRIX* nlGetMatrix(MATRIX* matrix) { return matrix; }
void nlLoadMatrix(MATRIX* matrix) { (void)matrix; }
void nlTranslateV(VEC3* vector) { (void)vector; }
void nlTranslate(Float x, Float y, Float z) { (void)x; (void)y; (void)z; }
void nlScaleV(VEC3* vector) { (void)vector; }
void nlUnitMatrix(void) {}
void scr_2d_matrix_set(void) {}
void nlSetScaleFactor(Float scale) { (void)scale; }
void nlObjPutSetFadeColor(Float r, Float g, Float b) { (void)r; (void)g; (void)b; }
void obj_col_set(int* object, int color) { (void)object; (void)color; }
void nlObjPut(int* object) { assert(glyph_count < 64); glyphs[glyph_count++] = *object; }
void nlObjPutTrnsl(int* object, Float alpha) {
    assert(*object == ghost_object && alpha > 0 && alpha <= .5f);
    ++ghost_count;
}
void nlObjPutUseViewMatrix(int* object) { (void)object; assert(0); }
void nlObjPutUseViewMatrixTrnsl(int* object, Float alpha) { (void)object; (void)alpha; assert(0); }
void nlObjPutCheapEnvMap(int* object) { (void)object; assert(0); }
void nlObjPutMvClosedVolumeUseViewMatrix(int* object) { (void)object; assert(0); }
void nlObjPutMvSetIntensity(int intensity) { (void)intensity; assert(0); }
void nlMultiMatrix(MATRIX* matrix) { (void)matrix; }
void nlRotateAX(Sint32 angle) { (void)angle; }
void nlRotateAY(Sint32 angle) { (void)angle; }
void nlRotateAZ(Sint32 angle) { (void)angle; }
Sint32 nlArcTan(Float value) { (void)value; return 0; }
void scr_matrix_set(void) {}
void scr_far_matrix_set(void) {}
void nlMakeModelViewProjectMatrix(Float width, Float height) { (void)width; (void)height; }
void nlScreenPoint(Float x, Float y, Float z, Float* sx, Float* sy, Float* sz) {
    (void)x; (void)y; (void)z; (void)sx; (void)sy; (void)sz; assert(0);
}
void spr_mark_disp(void) { assert(0); }
int sprite_disp(PLAYER_WORK* work) { (void)work; assert(0); return 0; }

static void draw_round_prompt(void) {
    glyph_count = ghost_count = 0;
    game_disp();
}

static void verify_round_prompts(void) {
    for (int message = 0; message < 3; ++message) {
        ghost_object = 0x2f + message;
        vs_msg_set(message);
        assert(work_top[W_SYS]->obj == obj_dm00->obj[ghost_object]);
        draw_round_prompt();
        assert(!glyph_count && !ghost_count);
        int frames = message == 0 ? 95 : 16;
        for (int i = 0; i < frames; ++i) work_list_move(W_SYS);
        draw_round_prompt();
        assert(glyph_count == 1 && glyphs[0] == ghost_object);
        assert(message == 2 ? ghost_count == 0 : ghost_count > 0);
        for (int i = 0; i < 100; ++i) work_list_move(W_SYS);
        draw_round_prompt();
        assert(!glyph_count && !ghost_count);
        assert(!work_top[W_SYS]);
    }
}

int main(void) {
    int objects[64];
    int* slots[64];
    OBJ_FILE model = { .cnt = 64, .obj = slots };
    for (int i = 0; i < 64; ++i) {
        objects[i] = i;
        slots[i] = &objects[i];
    }
    Sys = &sys_work;
    vs_sys_w = &vs_sys_work;
    stage_no = 8;
    for (int match = 0; match < 2; ++match) {
        work_init();
        Sys->play_mode = match ? 64 : 0;
        obj_dm00 = &model;
        vs_sys_work.winner_id = 0;
        verify_round_prompts();

        vs_res_set(0);
        work_list_move(W_FRONT);
        glyph_count = 0;
        ef12_disp(work_top[W_FRONT]);
        assert(glyph_count == 8 && glyphs[0] == 0xd && glyphs[7] == 0xe);

        work_list_kill(W_FRONT);
        bonus_screen_set(0);
        for (int frame = 0; frame < 12; ++frame) work_list_move(W_FRONT);
        PLAYER_WORK* total = work_end[W_FRONT];
        assert(total->disp_flag && !total->em_w && !total->hit_data_adrs);
        glyph_count = 0;
        ef12_disp(total);
        assert(glyph_count == 14 && glyphs[0] == 0x1d);
        for (int digit = 0; digit < 9; ++digit) assert(glyphs[5 + digit] == digit + 1);
        for (int frame = 0; frame < 120; ++frame) work_list_move(W_FRONT);
        assert(!work_top[W_FRONT] && !work_end[W_FRONT]);
    }
    /* A missing model still allows the original event to complete. */
    obj_dm00 = NULL;
    vs_msg_set(0);
    for (int i = 0; i < 95; ++i) work_list_move(W_SYS);
    draw_round_prompt();
    assert(!glyph_count && !ghost_count);
    work_list_kill(W_SYS);
}
