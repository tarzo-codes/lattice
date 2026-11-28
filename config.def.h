/* Taken from https://github.com/djpohly/dwl/issues/466 */
#define COLOR(hex)    { ((hex >> 24) & 0xFF) / 255.0f, \
                        ((hex >> 16) & 0xFF) / 255.0f, \
                        ((hex >> 8) & 0xFF) / 255.0f, \
                        (hex & 0xFF) / 255.0f }
/* appearance */
/* lattice-settings:begin appearance */
static const int sloppyfocus = 1;
static const unsigned int borderpx = 2;
static const float rootcolor[] = COLOR(0x090c13ff);
static const float bordercolor[] = COLOR(0x2b3448ff);
static const float focuscolor[] = COLOR(0x3ddbb5ff);
static const float urgentcolor[] = COLOR(0xff6b8bff);
/* lattice-settings:end appearance */
static const int bypass_surface_visibility = 0;  /* 1 means idle inhibitors will disable idle tracking even if it's surface isn't visible  */
static const unsigned int snap             = 32; /* snap pixel */
/* This conforms to the xdg-protocol. Set the alpha to zero to restore the old behavior */
static const float fullscreen_bg[]         = {0.0f, 0.0f, 0.0f, 1.0f}; /* You can also use glsl colors */

/* tagging - TAGCOUNT must be no greater than 31 */
#define TAGCOUNT (9)

/* logging */
static int log_level = WLR_ERROR;

static const Rule rules[] = {
	/* app_id             title       tags mask     isfloating   monitor */
	{ "Gimp_EXAMPLE",     NULL,       0,            1,           -1 }, /* Start on currently visible tags floating, not tiled */
	{ "firefox_EXAMPLE",  NULL,       1 << 8,       0,           -1 }, /* Start on ONLY tag "9" */
    /* default/example rule: can be changed but cannot be eliminated; at least one rule must exist */
};

/* layout(s) */
static const Layout layouts[] = {
	/* symbol     arrange function */
	{ "[]=",      tile },
	{ "><>",      NULL },    /* no layout function means floating behavior */
	{ "[M]",      monocle },
};

/* monitors */
/* (x=-1, y=-1) is reserved as an "autoconfigure" monitor position indicator
 * WARNING: negative values other than (-1, -1) cause problems with Xwayland clients due to
 * https://gitlab.freedesktop.org/xorg/xserver/-/issues/899 */
static const MonitorRule monrules[] = {
   /* name        mfact  nmaster scale layout       rotate/reflect                x    y
    * example of a HiDPI laptop monitor:
    { "eDP-1",    0.5f,  1,      2,    &layouts[0], WL_OUTPUT_TRANSFORM_NORMAL,   -1,  -1 }, */
	{ NULL,       0.55f, 1,      1,    &layouts[0], WL_OUTPUT_TRANSFORM_NORMAL,   -1,  -1 },
	/* default monitor rule: can be changed but cannot be eliminated; at least one monitor rule must exist */
};

/* keyboard */
/* lattice-settings:begin input */
static const struct xkb_rule_names xkb_rules = { .layout = "us", .options = NULL };
static const int repeat_rate = 25;
static const int repeat_delay = 600;
static const int tap_to_click = 1;
static const int tap_and_drag = 1;
static const int natural_scrolling = 1;
static const int disable_while_typing = 1;
static const enum libinput_config_click_method click_method = LIBINPUT_CONFIG_CLICK_METHOD_BUTTON_AREAS;
static const double accel_speed = 0.00;
/* lattice-settings:end input */


/* Trackpad */
static const int drag_lock = 1;
static const int left_handed = 0;
static const int middle_button_emulation = 0;
/* You can choose between:
LIBINPUT_CONFIG_SCROLL_NO_SCROLL
LIBINPUT_CONFIG_SCROLL_2FG
LIBINPUT_CONFIG_SCROLL_EDGE
LIBINPUT_CONFIG_SCROLL_ON_BUTTON_DOWN
*/
static const enum libinput_config_scroll_method scroll_method = LIBINPUT_CONFIG_SCROLL_2FG;

/* You can choose between:
LIBINPUT_CONFIG_SEND_EVENTS_ENABLED
LIBINPUT_CONFIG_SEND_EVENTS_DISABLED
LIBINPUT_CONFIG_SEND_EVENTS_DISABLED_ON_EXTERNAL_MOUSE
*/
static const uint32_t send_events_mode = LIBINPUT_CONFIG_SEND_EVENTS_ENABLED;

/* You can choose between:
LIBINPUT_CONFIG_ACCEL_PROFILE_FLAT
LIBINPUT_CONFIG_ACCEL_PROFILE_ADAPTIVE
*/
static const enum libinput_config_accel_profile accel_profile = LIBINPUT_CONFIG_ACCEL_PROFILE_ADAPTIVE;

/* You can choose between:
LIBINPUT_CONFIG_TAP_MAP_LRM -- 1/2/3 finger tap maps to left/right/middle
LIBINPUT_CONFIG_TAP_MAP_LMR -- 1/2/3 finger tap maps to left/middle/right
*/
static const enum libinput_config_tap_button_map button_map = LIBINPUT_CONFIG_TAP_MAP_LRM;

/* If you want to use the windows key for MODKEY, use WLR_MODIFIER_LOGO */
#define MODKEY WLR_MODIFIER_LOGO

/* helper for spawning shell commands in the pre dwm-5.0 fashion */
#define SHCMD(cmd) { .v = (const char*[]){ "/bin/sh", "-c", cmd, NULL } }

/* lattice-settings:begin apps */
#define APP_TERMINAL "foot"
#define APP_LAUNCHER "wmenu-run"
#define APP_FILEMANAGER "dolphin"
#define APP_BROWSER "firefox"
#define APP_SETTINGS "lattice-settings"
#define APP_LOCK "swaylock -f -c 090c13"
/* lattice-settings:end apps */

static void togglemonocle(const Arg *arg);

static const Key keys[] = {
/* lattice-settings:begin keys */
	{ MODKEY, XKB_KEY_Return, spawn, SHCMD(APP_TERMINAL) },
	{ MODKEY, XKB_KEY_t, spawn, SHCMD(APP_TERMINAL) },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_t, spawn, SHCMD(APP_TERMINAL) },
	{ MODKEY, XKB_KEY_space, spawn, SHCMD(APP_LAUNCHER) },
	{ MODKEY, XKB_KEY_e, spawn, SHCMD(APP_FILEMANAGER) },
	{ MODKEY, XKB_KEY_w, spawn, SHCMD(APP_BROWSER) },
	{ MODKEY, XKB_KEY_i, spawn, SHCMD(APP_SETTINGS) },
	{ MODKEY, XKB_KEY_q, killclient, {0} },
	{ MODKEY, XKB_KEY_Left, focusstack, {.i = -1} },
	{ MODKEY, XKB_KEY_Up, focusstack, {.i = -1} },
	{ MODKEY, XKB_KEY_Right, focusstack, {.i = +1} },
	{ MODKEY, XKB_KEY_Down, focusstack, {.i = +1} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Up, zoom, {0} },
	{ MODKEY, XKB_KEY_semicolon, setmfact, {.f = -0.05f} },
	{ MODKEY, XKB_KEY_apostrophe, setmfact, {.f = +0.05f} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Left, incnmaster, {.i = +1} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Right, incnmaster, {.i = -1} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_space, togglefloating, {0} },
	{ MODKEY, XKB_KEY_f, togglefullscreen, {0} },
	{ MODKEY, XKB_KEY_d, togglemonocle, {0} },
	{ MODKEY, XKB_KEY_comma, focusmon, {.i = WLR_DIRECTION_LEFT} },
	{ MODKEY, XKB_KEY_period, focusmon, {.i = WLR_DIRECTION_RIGHT} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_comma, tagmon, {.i = WLR_DIRECTION_LEFT} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_period, tagmon, {.i = WLR_DIRECTION_RIGHT} },
	{ MODKEY, XKB_KEY_l, spawn, SHCMD(APP_LOCK) },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_l, spawn, SHCMD("systemctl suspend") },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_Delete, quit, {0} },
	{ 0, XKB_KEY_XF86AudioRaiseVolume, spawn, SHCMD("wpctl set-volume -l 1.5 @DEFAULT_AUDIO_SINK@ 2%+") },
	{ 0, XKB_KEY_XF86AudioLowerVolume, spawn, SHCMD("wpctl set-volume @DEFAULT_AUDIO_SINK@ 2%-") },
	{ 0, XKB_KEY_XF86AudioMute, spawn, SHCMD("wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle") },
	{ 0, XKB_KEY_XF86AudioMicMute, spawn, SHCMD("wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle") },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_m, spawn, SHCMD("wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle") },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_m, spawn, SHCMD("wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle") },
	{ 0, XKB_KEY_XF86MonBrightnessUp, spawn, SHCMD("brightnessctl s 5%+") },
	{ 0, XKB_KEY_XF86MonBrightnessDown, spawn, SHCMD("brightnessctl s 5%-") },
	{ 0, XKB_KEY_XF86AudioNext, spawn, SHCMD("playerctl next") },
	{ 0, XKB_KEY_XF86AudioPrev, spawn, SHCMD("playerctl previous") },
	{ 0, XKB_KEY_XF86AudioPlay, spawn, SHCMD("playerctl play-pause") },
	{ 0, XKB_KEY_XF86AudioPause, spawn, SHCMD("playerctl play-pause") },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_n, spawn, SHCMD("playerctl next") },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_b, spawn, SHCMD("playerctl previous") },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_p, spawn, SHCMD("playerctl play-pause") },
	{ MODKEY, XKB_KEY_1, view, {.ui = 1 << 0} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_1, tag, {.ui = 1 << 0} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_1, toggleview, {.ui = 1 << 0} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_1, toggletag, {.ui = 1 << 0} },
	{ MODKEY, XKB_KEY_2, view, {.ui = 1 << 1} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_2, tag, {.ui = 1 << 1} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_2, toggleview, {.ui = 1 << 1} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_2, toggletag, {.ui = 1 << 1} },
	{ MODKEY, XKB_KEY_3, view, {.ui = 1 << 2} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_3, tag, {.ui = 1 << 2} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_3, toggleview, {.ui = 1 << 2} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_3, toggletag, {.ui = 1 << 2} },
	{ MODKEY, XKB_KEY_4, view, {.ui = 1 << 3} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_4, tag, {.ui = 1 << 3} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_4, toggleview, {.ui = 1 << 3} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_4, toggletag, {.ui = 1 << 3} },
	{ MODKEY, XKB_KEY_5, view, {.ui = 1 << 4} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_5, tag, {.ui = 1 << 4} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_5, toggleview, {.ui = 1 << 4} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_5, toggletag, {.ui = 1 << 4} },
	{ MODKEY, XKB_KEY_6, view, {.ui = 1 << 5} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_6, tag, {.ui = 1 << 5} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_6, toggleview, {.ui = 1 << 5} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_6, toggletag, {.ui = 1 << 5} },
	{ MODKEY, XKB_KEY_7, view, {.ui = 1 << 6} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_7, tag, {.ui = 1 << 6} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_7, toggleview, {.ui = 1 << 6} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_7, toggletag, {.ui = 1 << 6} },
	{ MODKEY, XKB_KEY_8, view, {.ui = 1 << 7} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_8, tag, {.ui = 1 << 7} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_8, toggleview, {.ui = 1 << 7} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_8, toggletag, {.ui = 1 << 7} },
	{ MODKEY, XKB_KEY_9, view, {.ui = 1 << 8} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_9, tag, {.ui = 1 << 8} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_9, toggleview, {.ui = 1 << 8} },
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, XKB_KEY_9, toggletag, {.ui = 1 << 8} },
	{ MODKEY, XKB_KEY_0, view, {.ui = ~0} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_0, tag, {.ui = ~0} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_Left, viewrel, {.i = -1} },
	{ MODKEY|WLR_MODIFIER_CTRL, XKB_KEY_Right, viewrel, {.i = +1} },
	{ MODKEY, XKB_KEY_Prior, viewrel, {.i = -1} },
	{ MODKEY, XKB_KEY_Next, viewrel, {.i = +1} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_Prior, tagrel, {.i = -1} },
	{ MODKEY|WLR_MODIFIER_ALT, XKB_KEY_Next, tagrel, {.i = +1} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F1, chvt, {.ui = 1} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F2, chvt, {.ui = 2} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F3, chvt, {.ui = 3} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F4, chvt, {.ui = 4} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F5, chvt, {.ui = 5} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F6, chvt, {.ui = 6} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F7, chvt, {.ui = 7} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F8, chvt, {.ui = 8} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F9, chvt, {.ui = 9} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F10, chvt, {.ui = 10} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F11, chvt, {.ui = 11} },
	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F12, chvt, {.ui = 12} },
/* lattice-settings:end keys */
};

static const Button buttons[] = {
/* lattice-settings:begin buttons */
	{ MODKEY, BTN_LEFT, moveresize, {.ui = CurMove} },
	{ MODKEY, BTN_MIDDLE, togglefloating, {0} },
	{ MODKEY, BTN_RIGHT, moveresize, {.ui = CurResize} },
/* lattice-settings:end buttons */
};

/* touchpad gestures: fingers, direction, function, argument.
 * Finger counts listed here are handled by lattice; others go to apps. */
static const double gesture_swipe_threshold = 60;  /* swipe distance, touchpad units */
static const double gesture_pinch_threshold = 0.25; /* pinch scale change */
static const Gesture gestures[] = {
/* lattice-settings:begin gestures */
	{ 3, GestSwipeLeft, viewrel, {.i = +1} },
	{ 3, GestSwipeRight, viewrel, {.i = -1} },
	{ 3, GestSwipeUp, view, {.ui = ~0} },
	{ 3, GestSwipeDown, view, {.ui = 0} },
	{ 4, GestSwipeLeft, tagrel, {.i = +1} },
	{ 4, GestSwipeRight, tagrel, {.i = -1} },
	{ 3, GestPinchIn, togglemonocle, {0} },
	{ 3, GestPinchOut, togglemonocle, {0} },
/* lattice-settings:end gestures */
};

/* Super+D: switch between the tile and monocle layouts */
static void
togglemonocle(const Arg *arg)
{
	if (selmon && selmon->lt[selmon->sellt]->arrange == monocle)
		setlayout(&(Arg){.v = &layouts[0]});
	else
		setlayout(&(Arg){.v = &layouts[2]});
}

static const Axis axes[] = {
	{ MODKEY, AxisUp,   spawn, SHCMD("volume-up_EXAMPLE") },
	{ MODKEY, AxisDown, spawn, SHCMD("volume-down_EXAMPLE") },
};
