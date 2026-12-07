/**
 * @file controls.c
 * @brief Adapter connecting Zenonia 2 port to shared menu-extras-vita (vita_menu).
 */
#include "controls.h"
#include "vita_menu.h"
#include <stddef.h>

extern void set_virtual_buttons_visible(int visible);
extern void set_fps_mode(int original);
extern void set_text_language(const char *old, const char *dir);
extern void apply_viewport(void);
extern GLuint g_engine_fb_tex;

volatile int g_vbuttons_visible = 0;
int g_fps_original = 0;
int g_aspect = 0;
int g_smooth = 1;
int g_msaa = 0;
int g_fxaa = 0;
int g_show_fps = 0;
int g_stick_dpad = 1;
int g_stick_deadzone = 25;
int g_rear_touch = 1;
int g_power_profile = 1;

static int cur_lang = 0;
static const char *const lang_dirs[3] = {NULL, "spa", "por"};

static const int act_hal[ACT_COUNT] = {-1, -2, -3, -4, -5, -16, 35, -6, -10};
static const vita_menu_action_t zen2_actions[ACT_COUNT] = {
    {"Mover: Arriba",          SCE_CTRL_UP,       ACT_UP},
    {"Mover: Abajo",           SCE_CTRL_DOWN,     ACT_DOWN},
    {"Mover: Izquierda",       SCE_CTRL_LEFT,     ACT_LEFT},
    {"Mover: Derecha",         SCE_CTRL_RIGHT,    ACT_RIGHT},
    {"Atacar / Aceptar",       SCE_CTRL_CROSS,    ACT_OK},
    {"Menu / Atras",           SCE_CTRL_CIRCLE,   ACT_BACK},
    {"Acceso rapido / Saltar", SCE_CTRL_TRIANGLE, ACT_SKIP},
    {"Mapa",                   SCE_CTRL_SQUARE,   ACT_MAP},
    {"Guardar",                SCE_CTRL_LTRIGGER, ACT_SAVE},
};

static void sync_from_cfg(const vita_menu_config_t *cfg, void *ctx) {
    (void)ctx;
    if (g_vbuttons_visible != cfg->vbuttons_visible)
        set_virtual_buttons_visible(cfg->vbuttons_visible);
    g_vbuttons_visible = cfg->vbuttons_visible;

    int want_orig = (cfg->fps_limit == 0);
    if (g_fps_original != want_orig)
        set_fps_mode(want_orig);
    g_fps_original = want_orig;

    if (g_aspect != cfg->aspect_original) {
        g_aspect = cfg->aspect_original;
        apply_viewport();
    }

    int want_smooth = !cfg->filter_nearest;
    if (g_smooth != want_smooth) {
        g_smooth = want_smooth;
        if (g_engine_fb_tex) {
            glBindTexture(GL_TEXTURE_2D, g_engine_fb_tex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, g_smooth ? GL_LINEAR : GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, g_smooth ? GL_LINEAR : GL_NEAREST);
        }
    }

    g_msaa = cfg->msaa;
    g_fxaa = 0; /* Replaced by safe CRT/LCD/Sharpen overlays in vita_menu */
    g_show_fps = (cfg->fps_counter > 0);
    g_stick_dpad = cfg->stick_dpad;
    g_stick_deadzone = cfg->stick_deadzone;
    g_rear_touch = cfg->rear_touch;
    g_power_profile = cfg->power_profile;

    if (cur_lang != cfg->lang && cfg->lang >= 0 && cfg->lang < 3) {
        const char *old_dir = lang_dirs[cur_lang];
        cur_lang = cfg->lang;
        set_text_language(old_dir, lang_dirs[cur_lang]);
    }
}

void controls_init(void) {
    vita_menu_desc_t desc = {
        .game_title = "ZENONIA 2",
        .data_slug = "zenonia-2",
        .app_version = "1.0.0",
        .github_repo = "MetalSyntax/Zenonia2-psvita-port",
        .base_w = 400,
        .base_h = 240,
        .capabilities = VITA_CAP_VBUTTONS | VITA_CAP_STICK_DPAD | VITA_CAP_DEADZONE |
                        VITA_CAP_REAR_TOUCH | VITA_CAP_ASPECT | VITA_CAP_FILTER |
                        VITA_CAP_MSAA | VITA_CAP_SHADER | VITA_CAP_FPS_LIMIT |
                        VITA_CAP_FPS_COUNTER | VITA_CAP_POWER_PROFILE | VITA_CAP_LANG |
                        VITA_CAP_GITHUB_UPDATE | VITA_CAP_GITHUB_ISSUE,
        .actions = zen2_actions,
        .num_actions = ACT_COUNT,
        .on_apply = sync_from_cfg,
        .user_ctx = NULL,
    };
    vita_menu_init(&desc);
    const vita_menu_config_t *cfg = vita_menu_get_config();
    g_vbuttons_visible = cfg->vbuttons_visible;
    g_fps_original = (cfg->fps_limit == 0);
    g_aspect = cfg->aspect_original;
    g_smooth = !cfg->filter_nearest;
    g_msaa = cfg->msaa;
    g_show_fps = (cfg->fps_counter > 0);
    g_stick_dpad = cfg->stick_dpad;
    g_stick_deadzone = cfg->stick_deadzone;
    g_rear_touch = cfg->rear_touch;
    g_power_profile = cfg->power_profile;
    cur_lang = (cfg->lang >= 0 && cfg->lang < 3) ? cfg->lang : 0;
}

void controls_save(void) { vita_menu_save(); }
void controls_apply_power_profile(int profile) { (void)profile; }
uint32_t controls_read(const SceCtrlData *pad) { return vita_menu_read_pad(pad); }
uint32_t controls_binding(int action) {
    if (action < 0 || action >= ACT_COUNT) return 0;
    return vita_menu_get_config()->bindings[action];
}
int controls_action_hal(int action) {
    if (action < 0 || action >= ACT_COUNT) return 0;
    return act_hal[action];
}
const char *controls_lang_dir(void) { return lang_dirs[cur_lang]; }
int controls_menu_active(void) { return vita_menu_active(); }
int controls_menu_previewing(void) { return vita_menu_previewing(); }
void controls_menu_open(void) { vita_menu_open(); }
int controls_menu_update(uint32_t held, uint32_t pressed, const SceTouchData *touch) {
    return vita_menu_update(held, pressed, touch);
}
void controls_menu_render(void) { vita_menu_render(); }
void controls_menu_mark_stable(void) { vita_menu_mark_stable(); }
SceGxmMultisampleMode controls_msaa_mode(void) { return vita_menu_msaa_mode(); }
