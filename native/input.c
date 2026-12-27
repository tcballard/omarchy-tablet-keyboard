// SPDX-License-Identifier: GPL-2.0-or-later
#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <time.h>
#include <linux/input-event-codes.h>
#include <xkbcommon/xkbcommon.h>
#include "virtual-keyboard-unstable-v1.h"
#include "wlr-virtual-pointer-unstable-v1.h"

// One connection and one virtual seat pair for this explicit sharing session.
static struct wl_display *display;
static struct wl_seat *seat;
static struct zwp_virtual_keyboard_manager_v1 *km;
static struct zwlr_virtual_pointer_manager_v1 *pm;
static struct zwp_virtual_keyboard_v1 *kbd;
static struct zwlr_virtual_pointer_v1 *pad;
static struct xkb_state *state;
static int seats;
static unsigned char held[128], buttons[2];

static void global(void *p, struct wl_registry *r, unsigned id, const char *name, unsigned v) {
    (void)p; (void)v;
    if (!strcmp(name,"wl_seat")) {
        seats++;
        if (!seat) seat = wl_registry_bind(r,id,&wl_seat_interface,1);
    } else if (!strcmp(name,zwp_virtual_keyboard_manager_v1_interface.name))
        km = wl_registry_bind(r,id,&zwp_virtual_keyboard_manager_v1_interface,1);
    else if (!strcmp(name,zwlr_virtual_pointer_manager_v1_interface.name))
        pm = wl_registry_bind(r,id,&zwlr_virtual_pointer_manager_v1_interface,1);
}
static void removed(void *p, struct wl_registry *r, unsigned id) {
    (void)p; (void)r; (void)id;
}
static const struct wl_registry_listener listener = {global,removed};
static unsigned now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec * 1000u + t.tv_nsec/1000000;
}

int input_open(void) {
    display = wl_display_connect(NULL);
    if (!display) return -1;
    struct wl_registry *r = wl_display_get_registry(display);
    wl_registry_add_listener(r,&listener,NULL);
    if (wl_display_roundtrip(display)<0 || seats!=1 || !km || !pm) return -1;
    wl_registry_destroy(r);
    kbd = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard(km,seat);
    pad = zwlr_virtual_pointer_manager_v1_create_virtual_pointer(pm,seat);
    struct xkb_context *ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (!ctx || !pad || !kbd) return -1;
    struct xkb_rule_names layout = {.rules="evdev",.model="pc105",.layout="gb",.variant="",.options=""};
    struct xkb_keymap *map=xkb_keymap_new_from_names(ctx,&layout,XKB_KEYMAP_COMPILE_NO_FLAGS);
    xkb_context_unref(ctx);
    if (!map) return -1;
    state=xkb_state_new(map);
    char *s=xkb_keymap_get_as_string(map,XKB_KEYMAP_FORMAT_TEXT_V1);
    xkb_keymap_unref(map);
    if (!state || !s) return -1;
    int fd=memfd_create("Omarchy Keyboard UK",MFD_CLOEXEC);
    ssize_t len=strlen(s)+1;
    int ok=fd>=0 && write(fd,s,len)==len;
    free(s);
    if (ok) zwp_virtual_keyboard_v1_keymap(kbd,WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1,fd,len);
    if (fd>=0) close(fd);
    if (!ok || wl_display_roundtrip(display)<0) return -1;
    return wl_display_get_fd(display);
}

int input_poll(void) { return wl_display_dispatch(display); }
int input_held(void) {
    for (int i=0;i<128;i++) if (held[i]) return 1;
    return buttons[0] || buttons[1];
}
static int flush(void) { return wl_display_flush(display)>=0; }
static int allowed(int k) {
    return (k>=1 && k<=68) || (k>=86 && k<=88) || k==97 || k==100 ||
        (k>=102 && k<=111) || k==125;
}
int input_event_send(char op,int a,int b) {
    uint32_t stamp=now();
    switch (op) {
    case 'k':
        if (!allowed(a) || (b!=0 && b!=1) || held[a]==b) return 0;
        held[a]=b;
        zwp_virtual_keyboard_v1_key(kbd,stamp,a,b);
        if (xkb_state_update_key(state,a+8,b?XKB_KEY_DOWN:XKB_KEY_UP))
            zwp_virtual_keyboard_v1_modifiers(kbd,
                xkb_state_serialize_mods(state,XKB_STATE_MODS_DEPRESSED),
                xkb_state_serialize_mods(state,XKB_STATE_MODS_LATCHED),
                xkb_state_serialize_mods(state,XKB_STATE_MODS_LOCKED),0);
        break;
    case 'b':
        if (a<0 || a>1 || (b!=0 && b!=1) || buttons[a]==b) return 0;
        buttons[a]=b;
        zwlr_virtual_pointer_v1_button(pad,stamp,a?BTN_RIGHT:BTN_LEFT,b);
        zwlr_virtual_pointer_v1_frame(pad);
        break;
    case 'm':
    case 's':
        if (a < -2048 || a > 2048 || b < -2048 || b > 2048) return 0;
        if (op=='m') zwlr_virtual_pointer_v1_motion(pad,stamp,wl_fixed_from_int(a),wl_fixed_from_int(b));
        else {
            // wlroots keeps per-axis state. Send a complete frame per axis,
            // including source and stop, so diagonals never mix sources.
            for(int axis=0;axis<2;axis++) {
                int value=axis?a:b;
                if(!value && (a||b)) continue;
                if(value) zwlr_virtual_pointer_v1_axis(pad,stamp,axis,wl_fixed_from_int(value));
                else zwlr_virtual_pointer_v1_axis_stop(pad,stamp,axis);
                zwlr_virtual_pointer_v1_axis_source(pad,WL_POINTER_AXIS_SOURCE_FINGER);
                zwlr_virtual_pointer_v1_frame(pad);
            }
            return flush();
        }
        zwlr_virtual_pointer_v1_frame(pad);
        break;
    default: return 0;
    }
    return flush();
}

void input_clear(void) {
    if (!state || !pad || !kbd) return;
    for (int i=0;i<2;i++) if (buttons[i]) input_event_send('b',i,0);
    for (int i=1;i<128;i++) if (held[i]) input_event_send('k',i,0);
    xkb_state_update_mask(state,0,0,0,0,0,0);
    zwp_virtual_keyboard_v1_modifiers(kbd,0,0,0,0);
    flush();
}
void input_close(void) {
    input_clear();
    if (kbd) zwp_virtual_keyboard_v1_destroy(kbd);
    if (pad) zwlr_virtual_pointer_v1_destroy(pad);
    if (seat) wl_seat_destroy(seat);
    if (km) zwp_virtual_keyboard_manager_v1_destroy(km);
    if (pm) zwlr_virtual_pointer_manager_v1_destroy(pm);
    if (state) xkb_state_unref(state);
    if (display) { flush(); wl_display_disconnect(display); }
    kbd=NULL; pad=NULL; state=NULL; display=NULL; seat=NULL; km=NULL; pm=NULL; seats=0;
}
