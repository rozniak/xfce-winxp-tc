#include <glib.h>
#include <gtk/gtk.h>
#include <math.h>
#include <wintc/comgtk.h>

#include "webclip.h"

//
// The clipper hosts the item list of a task pane group and animates
// collapsing/expanding it the way Windows XP's DirectUI task pane does it
// (rectanglev | alpha, s-curve): the visible height and the opacity follow
// the same sine-shaped curve, and the content stays anchored to the bottom
// edge so it slides up underneath the group header
//
// The structure follows GtkRevealer - an outer window that clips and an
// inner window holding the child at its full size - so that the hidden part
// of the child can neither be seen nor receive input
//

//
// PRIVATE CONSTANTS
//
#define ANIMATION_DURATION_US 310000

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
struct _WinTCExpWebClipClass
{
    GtkBinClass __parent__;
};

struct _WinTCExpWebClip
{
    GtkBin __parent__;

    GdkWindow* view_window;
    GdkWindow* bin_window;

    gdouble current_pos;
    gdouble source_pos;
    gdouble target_pos;

    gint64 start_time;
    gint64 duration;
    guint  tick_id;

    guint   height_tick_id;
    gint    previous_height;
    gint64  height_start_time;
    gdouble height_progress;
};

//
// FORWARD DECLARATIONS
//
static void wintc_exp_web_clip_dispose(
    GObject* object
);

static gboolean wintc_exp_web_clip_draw(
    GtkWidget* widget,
    cairo_t*   cr
);
static void wintc_exp_web_clip_get_preferred_height(
    GtkWidget* widget,
    gint*      minimum_height,
    gint*      natural_height
);
static void wintc_exp_web_clip_get_preferred_height_for_width(
    GtkWidget* widget,
    gint       width,
    gint*      minimum_height,
    gint*      natural_height
);
static GtkSizeRequestMode wintc_exp_web_clip_get_request_mode(
    GtkWidget* widget
);
static void wintc_exp_web_clip_realize(
    GtkWidget* widget
);
static void wintc_exp_web_clip_size_allocate(
    GtkWidget*     widget,
    GtkAllocation* allocation
);
static void wintc_exp_web_clip_unrealize(
    GtkWidget* widget
);

static void wintc_exp_web_clip_add(
    GtkContainer* container,
    GtkWidget*    child
);

static void wintc_exp_web_clip_get_child_allocation(
    WinTCExpWebClip* clip,
    GtkAllocation*   allocation,
    GtkAllocation*   child_allocation
);
static void wintc_exp_web_clip_set_position(
    WinTCExpWebClip* clip,
    gdouble          pos
);
static void wintc_exp_web_clip_stop_animation(
    WinTCExpWebClip* clip
);

static gboolean wintc_exp_web_clip_animate_step(
    GtkWidget*     widget,
    GdkFrameClock* frame_clock,
    gpointer       user_data
);

static void wintc_exp_web_clip_stop_height_animation(
    WinTCExpWebClip* clip
);
static gint wintc_exp_web_clip_request_height(
    WinTCExpWebClip* clip,
    gint             child_height
);
static gboolean wintc_exp_web_clip_animate_height_step(
    GtkWidget*     widget,
    GdkFrameClock* frame_clock,
    gpointer       user_data
);

//
// GTK TYPE DEFINITION & CTORS
//
G_DEFINE_TYPE(
    WinTCExpWebClip,
    wintc_exp_web_clip,
    GTK_TYPE_BIN
)

static void wintc_exp_web_clip_class_init(
    WinTCExpWebClipClass* klass
)
{
    GObjectClass*      object_class    = G_OBJECT_CLASS(klass);
    GtkContainerClass* container_class = GTK_CONTAINER_CLASS(klass);
    GtkWidgetClass*    widget_class    = GTK_WIDGET_CLASS(klass);

    object_class->dispose = wintc_exp_web_clip_dispose;

    widget_class->draw                           =
        wintc_exp_web_clip_draw;
    widget_class->get_preferred_height           =
        wintc_exp_web_clip_get_preferred_height;
    widget_class->get_preferred_height_for_width =
        wintc_exp_web_clip_get_preferred_height_for_width;
    widget_class->get_request_mode               =
        wintc_exp_web_clip_get_request_mode;
    widget_class->realize                        =
        wintc_exp_web_clip_realize;
    widget_class->size_allocate                  =
        wintc_exp_web_clip_size_allocate;
    widget_class->unrealize                      =
        wintc_exp_web_clip_unrealize;

    container_class->add = wintc_exp_web_clip_add;
}

static void wintc_exp_web_clip_init(
    WinTCExpWebClip* self
)
{
    gtk_widget_set_has_window(GTK_WIDGET(self), TRUE);

    self->current_pos = 1.0;
    self->source_pos  = 1.0;
    self->target_pos  = 1.0;
}

//
// CLASS VIRTUAL METHODS
//
static void wintc_exp_web_clip_dispose(
    GObject* object
)
{
    wintc_exp_web_clip_stop_animation(WINTC_EXP_WEB_CLIP(object));
    wintc_exp_web_clip_stop_height_animation(WINTC_EXP_WEB_CLIP(object));

    (G_OBJECT_CLASS(wintc_exp_web_clip_parent_class))->dispose(object);
}

static gboolean wintc_exp_web_clip_draw(
    GtkWidget* widget,
    cairo_t*   cr
)
{
    WinTCExpWebClip* clip = WINTC_EXP_WEB_CLIP(widget);

    if (gtk_cairo_should_draw_window(cr, clip->bin_window))
    {
        (GTK_WIDGET_CLASS(wintc_exp_web_clip_parent_class))
            ->draw(widget, cr);
    }

    return FALSE;
}

static void wintc_exp_web_clip_get_preferred_height(
    GtkWidget* widget,
    gint*      minimum_height,
    gint*      natural_height
)
{
    WinTCExpWebClip* clip  = WINTC_EXP_WEB_CLIP(widget);
    GtkWidget*       child = gtk_bin_get_child(GTK_BIN(widget));

    gint min = 0;
    gint nat = 0;

    if (child && gtk_widget_get_visible(child))
    {
        gtk_widget_get_preferred_height(child, &min, &nat);
    }

    *minimum_height = wintc_exp_web_clip_request_height(clip, min);
    *natural_height = wintc_exp_web_clip_request_height(clip, nat);
}

static void wintc_exp_web_clip_get_preferred_height_for_width(
    GtkWidget* widget,
    gint       width,
    gint*      minimum_height,
    gint*      natural_height
)
{
    WinTCExpWebClip* clip  = WINTC_EXP_WEB_CLIP(widget);
    GtkWidget*       child = gtk_bin_get_child(GTK_BIN(widget));

    gint min = 0;
    gint nat = 0;

    if (child && gtk_widget_get_visible(child))
    {
        gtk_widget_get_preferred_height_for_width(child, width, &min, &nat);
    }

    *minimum_height = wintc_exp_web_clip_request_height(clip, min);
    *natural_height = wintc_exp_web_clip_request_height(clip, nat);
}

static GtkSizeRequestMode wintc_exp_web_clip_get_request_mode(
    WINTC_UNUSED(GtkWidget* widget)
)
{
    return GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void wintc_exp_web_clip_realize(
    GtkWidget* widget
)
{
    WinTCExpWebClip* clip = WINTC_EXP_WEB_CLIP(widget);

    GtkAllocation allocation;
    GtkAllocation child_allocation;

    gtk_widget_set_realized(widget, TRUE);
    gtk_widget_get_allocation(widget, &allocation);

    GdkWindowAttr attributes = { 0 };
    gint          attributes_mask;

    attributes.x           = allocation.x;
    attributes.y           = allocation.y;
    attributes.width       = allocation.width;
    attributes.height      = allocation.height;
    attributes.window_type = GDK_WINDOW_CHILD;
    attributes.wclass      = GDK_INPUT_OUTPUT;
    attributes.visual      = gtk_widget_get_visual(widget);
    attributes.event_mask  =
        gtk_widget_get_events(widget) | GDK_EXPOSURE_MASK;

    attributes_mask = GDK_WA_X | GDK_WA_Y | GDK_WA_VISUAL;

    clip->view_window =
        gdk_window_new(
            gtk_widget_get_parent_window(widget),
            &attributes,
            attributes_mask
        );

    gtk_widget_set_window(widget, clip->view_window);
    gtk_widget_register_window(widget, clip->view_window);

    // The child lives in the inner window at its full size
    //
    wintc_exp_web_clip_get_child_allocation(
        clip,
        &allocation,
        &child_allocation
    );

    attributes.x      = 0;
    attributes.y      = allocation.height - child_allocation.height;
    attributes.width  = child_allocation.width;
    attributes.height = child_allocation.height;

    clip->bin_window =
        gdk_window_new(
            clip->view_window,
            &attributes,
            attributes_mask
        );

    gtk_widget_register_window(widget, clip->bin_window);

    GtkWidget* child = gtk_bin_get_child(GTK_BIN(widget));

    if (child)
    {
        gtk_widget_set_parent_window(child, clip->bin_window);
    }

    gdk_window_show(clip->bin_window);
}

static void wintc_exp_web_clip_size_allocate(
    GtkWidget*     widget,
    GtkAllocation* allocation
)
{
    WinTCExpWebClip* clip  = WINTC_EXP_WEB_CLIP(widget);
    GtkWidget*       child = gtk_bin_get_child(GTK_BIN(widget));

    GtkAllocation child_allocation;

    gtk_widget_set_allocation(widget, allocation);

    wintc_exp_web_clip_get_child_allocation(
        clip,
        allocation,
        &child_allocation
    );

    if (child && gtk_widget_get_visible(child))
    {
        gtk_widget_size_allocate(child, &child_allocation);
    }

    if (gtk_widget_get_realized(widget))
    {
        gdk_window_move_resize(
            clip->view_window,
            allocation->x,
            allocation->y,
            allocation->width,
            allocation->height
        );

        // Anchor the content to the bottom edge, so it slides up under the
        // header when collapsing
        //
        gdk_window_move_resize(
            clip->bin_window,
            0,
            clip->height_tick_id ? 0 :
                allocation->height - child_allocation.height,
            child_allocation.width,
            child_allocation.height
        );
    }
}

static void wintc_exp_web_clip_unrealize(
    GtkWidget* widget
)
{
    WinTCExpWebClip* clip = WINTC_EXP_WEB_CLIP(widget);

    gtk_widget_unregister_window(widget, clip->bin_window);
    gdk_window_destroy(clip->bin_window);
    clip->bin_window  = NULL;
    clip->view_window = NULL;

    (GTK_WIDGET_CLASS(wintc_exp_web_clip_parent_class))
        ->unrealize(widget);
}

static void wintc_exp_web_clip_add(
    GtkContainer* container,
    GtkWidget*    child
)
{
    WinTCExpWebClip* clip = WINTC_EXP_WEB_CLIP(container);

    g_return_if_fail(child != NULL);

    gtk_widget_set_parent_window(child, clip->bin_window);
    gtk_widget_set_child_visible(child, clip->current_pos != 0.0);

    (GTK_CONTAINER_CLASS(wintc_exp_web_clip_parent_class))
        ->add(container, child);
}

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_exp_web_clip_new(void)
{
    return GTK_WIDGET(
        g_object_new(
            WINTC_TYPE_EXP_WEB_CLIP,
            NULL
        )
    );
}

gboolean wintc_exp_web_clip_get_expanded(
    WinTCExpWebClip* clip
)
{
    return clip->target_pos != 0.0;
}

void wintc_exp_web_clip_set_expanded(
    WinTCExpWebClip* clip,
    gboolean         expanded,
    gboolean         animate
)
{
    gdouble target = expanded ? 1.0 : 0.0;

    if (clip->target_pos == target && !clip->tick_id)
    {
        if (clip->current_pos != target)
        {
            wintc_exp_web_clip_set_position(clip, target);
        }

        return;
    }

    wintc_exp_web_clip_stop_animation(clip);
    wintc_exp_web_clip_stop_height_animation(clip);

    clip->target_pos = target;

    gboolean enable_animations = TRUE;

    g_object_get(
        gtk_widget_get_settings(GTK_WIDGET(clip)),
        "gtk-enable-animations", &enable_animations,
        NULL
    );

    if (
        !animate                                  ||
        !enable_animations                        ||
        !gtk_widget_get_mapped(GTK_WIDGET(clip))
    )
    {
        wintc_exp_web_clip_set_position(clip, target);
        return;
    }

    // Reversing half way through only takes the remaining distance
    //
    clip->source_pos = clip->current_pos;
    clip->start_time =
        gdk_frame_clock_get_frame_time(
            gtk_widget_get_frame_clock(GTK_WIDGET(clip))
        );
    clip->duration   =
        (gint64) (ANIMATION_DURATION_US * fabs(target - clip->source_pos));

    if (clip->duration <= 0)
    {
        wintc_exp_web_clip_set_position(clip, target);
        return;
    }

    clip->tick_id =
        gtk_widget_add_tick_callback(
            GTK_WIDGET(clip),
            wintc_exp_web_clip_animate_step,
            NULL,
            NULL
        );
}

void wintc_exp_web_clip_animate_height(
    WinTCExpWebClip* clip,
    gint             previous_height
)
{
    GtkWidget* widget = GTK_WIDGET(clip);
    GtkWidget* child  = gtk_bin_get_child(GTK_BIN(clip));
    gint       target = 0;
    gboolean   enable_animations = TRUE;

    wintc_exp_web_clip_stop_height_animation(clip);

    if (
        !child || !gtk_widget_get_mapped(widget) ||
        clip->tick_id || clip->current_pos != 1.0
    )
    {
        return;
    }

    g_object_get(
        gtk_widget_get_settings(widget),
        "gtk-enable-animations", &enable_animations,
        NULL
    );
    gtk_widget_get_preferred_height_for_width(
        child,
        gtk_widget_get_allocated_width(widget),
        NULL,
        &target
    );

    if (!enable_animations || target == previous_height)
    {
        return;
    }

    clip->previous_height   = previous_height;
    clip->height_progress   = 0.0;
    clip->height_start_time =
        gdk_frame_clock_get_frame_time(gtk_widget_get_frame_clock(widget));
    clip->height_tick_id = gtk_widget_add_tick_callback(
                               widget,
                               wintc_exp_web_clip_animate_height_step,
                               NULL,
                               NULL
                           );
    gtk_widget_queue_resize(widget);
}

//
// PRIVATE FUNCTIONS
//
static void wintc_exp_web_clip_get_child_allocation(
    WinTCExpWebClip* clip,
    GtkAllocation*   allocation,
    GtkAllocation*   child_allocation
)
{
    GtkWidget* child = gtk_bin_get_child(GTK_BIN(clip));

    child_allocation->x      = 0;
    child_allocation->y      = 0;
    child_allocation->width  = allocation->width;
    child_allocation->height = 0;

    if (child && gtk_widget_get_visible(child))
    {
        gint min = 0;
        gint nat = 0;

        gtk_widget_get_preferred_height_for_width(
            child,
            allocation->width,
            &min,
            &nat
        );

        child_allocation->height = MAX(min, allocation->height);

        // Full size once the animation has finished, otherwise the natural
        // size the child will end up with
        //
        if (clip->current_pos != 0.0)
        {
            child_allocation->height = MAX(child_allocation->height, nat);
        }
    }

    child_allocation->width  = MAX(1, child_allocation->width);
    child_allocation->height = MAX(1, child_allocation->height);
}

static void wintc_exp_web_clip_set_position(
    WinTCExpWebClip* clip,
    gdouble          pos
)
{
    GtkWidget* child = gtk_bin_get_child(GTK_BIN(clip));

    clip->current_pos = CLAMP(pos, 0.0, 1.0);

    if (child)
    {
        gtk_widget_set_child_visible(child, clip->current_pos != 0.0);
    }

    gtk_widget_set_opacity(GTK_WIDGET(clip), clip->current_pos);
    gtk_widget_queue_resize(GTK_WIDGET(clip));
}

static void wintc_exp_web_clip_stop_animation(
    WinTCExpWebClip* clip
)
{
    if (clip->tick_id)
    {
        gtk_widget_remove_tick_callback(GTK_WIDGET(clip), clip->tick_id);
        clip->tick_id = 0;
    }
}

static gint wintc_exp_web_clip_request_height(
    WinTCExpWebClip* clip,
    gint             child_height
)
{
    if (clip->height_tick_id)
    {
        return (gint) round(
            clip->previous_height +
            (child_height - clip->previous_height) * clip->height_progress
        );
    }

    return (gint) round(child_height * clip->current_pos);
}

static void wintc_exp_web_clip_stop_height_animation(
    WinTCExpWebClip* clip
)
{
    if (clip->height_tick_id)
    {
        gtk_widget_remove_tick_callback(GTK_WIDGET(clip), clip->height_tick_id);
        clip->height_tick_id = 0;
        gtk_widget_queue_resize(GTK_WIDGET(clip));
    }
}

//
// CALLBACKS
//
static gboolean wintc_exp_web_clip_animate_step(
    GtkWidget*     widget,
    GdkFrameClock* frame_clock,
    WINTC_UNUSED(gpointer user_data)
)
{
    WinTCExpWebClip* clip = WINTC_EXP_WEB_CLIP(widget);

    gint64  now = gdk_frame_clock_get_frame_time(frame_clock);
    gdouble t   = (gdouble) (now - clip->start_time) / clip->duration;

    t = CLAMP(t, 0.0, 1.0);

    // DirectUI 's' curve: sine ease-in-out
    //
    gdouble eased = 0.5 - 0.5 * cos(G_PI * t);

    wintc_exp_web_clip_set_position(
        clip,
        clip->source_pos + (clip->target_pos - clip->source_pos) * eased
    );

    if (t >= 1.0)
    {
        clip->tick_id = 0;
        return G_SOURCE_REMOVE;
    }

    return G_SOURCE_CONTINUE;
}

static gboolean wintc_exp_web_clip_animate_height_step(
    GtkWidget*     widget,
    GdkFrameClock* frame_clock,
    WINTC_UNUSED(gpointer user_data)
)
{
    WinTCExpWebClip* clip = WINTC_EXP_WEB_CLIP(widget);
    gdouble t = (gdouble) (
        gdk_frame_clock_get_frame_time(frame_clock) - clip->height_start_time
    ) / ANIMATION_DURATION_US;

    clip->height_progress = 0.5 - 0.5 * cos(G_PI * CLAMP(t, 0.0, 1.0));
    gtk_widget_queue_resize(widget);
    if (t >= 1.0)
    {
        clip->height_tick_id = 0;
        return G_SOURCE_REMOVE;
    }

    return G_SOURCE_CONTINUE;
}
