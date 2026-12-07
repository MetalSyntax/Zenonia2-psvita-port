/**
 * @file controls.h
 * @brief Standardized PS Vita Extras Menu (Start+Select) + remappable controls.
 *        Supports both D-Pad/Stick and Front Touchscreen navigation, 4 categories
 *        (CONTROLES, GRÁFICOS, RENDIMIENTO, SISTEMA), monochrome palette with
 *        colored PlayStation face buttons, and full persistence in controls.txt.
 */
#ifndef ZEN2_CONTROLS_H
#define ZEN2_CONTROLS_H

#include <stdint.h>
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <vitaGL.h>

/** Game actions, each sent to the engine as one HAL keycode. */
enum {
  ACT_UP, ACT_DOWN, ACT_LEFT, ACT_RIGHT,
  ACT_OK, ACT_BACK, ACT_SKIP, ACT_MAP, ACT_SAVE,
  ACT_COUNT
};

extern volatile int g_vbuttons_visible; /**< touch D-pad/buttons shown (L+R) */
extern int g_fps_original; /**< 0 = 30 FPS cap, 1 = engine's own speed (Select+R) */
extern int g_aspect;       /**< 1 = original 5:3 picture (906x544, side bars) */
extern int g_smooth;       /**< 1 = smooth (bilinear), 0 = sharp (nearest) */
extern int g_msaa;         /**< 0 = OFF, 1 = 2X, 2 = 4X (applied on boot) */
extern int g_fxaa;         /**< 0 = OFF, 1 = ON (live FXAA shader) */
extern int g_show_fps;     /**< FPS counter top-left */
extern int g_stick_dpad;   /**< 1 = left analog stick mapped to D-pad */
extern int g_stick_deadzone; /**< 10..45 (%) */
extern int g_rear_touch;   /**< 1 = rear touch quadrants enabled */
extern int g_power_profile; /**< 0 = Standard (333/166), 1 = Balanced (444/166), 2 = Max (444/222) */

void controls_init(void);                  /**< load controls.txt or defaults */
void controls_save(void);                  /**< write controls.txt */
void controls_apply_power_profile(int profile); /**< apply scePower clocks */
uint32_t controls_read(const SceCtrlData *pad); /**< buttons + stick + rear touch */
uint32_t controls_binding(int action);     /**< SCE_CTRL_* mask bound to action */
int controls_action_hal(int action);       /**< HAL keycode of action */
/** data/ subdir replacing data/eng/ ("spa"/"por"), NULL = English. */
const char *controls_lang_dir(void);

int controls_menu_active(void);
int controls_menu_previewing(void);
void controls_menu_open(void);
/** Feeds this frame's buttons + front touch to the open menu; returns 1 the frame it closes. */
int controls_menu_update(uint32_t held, uint32_t pressed, const SceTouchData *touch);
void controls_menu_render(void);
void controls_menu_mark_stable(void);
SceGxmMultisampleMode controls_msaa_mode(void);

#endif
