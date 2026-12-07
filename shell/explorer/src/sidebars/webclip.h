#ifndef __WEBCLIP_H__
#define __WEBCLIP_H__

#include <glib.h>
#include <gtk/gtk.h>

//
// GTK OOP BOILERPLATE
//
typedef struct _WinTCExpWebClipClass WinTCExpWebClipClass;
typedef struct _WinTCExpWebClip      WinTCExpWebClip;

#define WINTC_TYPE_EXP_WEB_CLIP            (wintc_exp_web_clip_get_type())
#define WINTC_EXP_WEB_CLIP(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), WINTC_TYPE_EXP_WEB_CLIP, WinTCExpWebClip))
#define WINTC_EXP_WEB_CLIP_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), WINTC_TYPE_EXP_WEB_CLIP, WinTCExpWebClipClass))
#define IS_WINTC_EXP_WEB_CLIP(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), WINTC_TYPE_EXP_WEB_CLIP))
#define IS_WINTC_EXP_WEB_CLIP_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), WINTC_TYPE_EXP_WEB_CLIP))
#define WINTC_EXP_WEB_CLIP_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), WINTC_TYPE_EXP_WEB_CLIP, WinTCExpWebClip))

GType wintc_exp_web_clip_get_type(void) G_GNUC_CONST;

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_exp_web_clip_new(void);

gboolean wintc_exp_web_clip_get_expanded(
    WinTCExpWebClip* clip
);
void wintc_exp_web_clip_set_expanded(
    WinTCExpWebClip* clip,
    gboolean         expanded,
    gboolean         animate
);

void wintc_exp_web_clip_animate_height(
    WinTCExpWebClip* clip,
    gint            previous_height
);

#endif
