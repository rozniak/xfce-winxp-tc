#include <glib.h>
#include <wintc/comctl.h>
#include <wintc/comgtk.h>
#include <wintc/shlang.h>

#include "../public/fsop.h"

#define K_TIMEOUT_SHOW_UI 1

//
// PRIVATE ENUMS
//
enum
{
    PROP_LIST_FILES = 1,
    PROP_DESTINATION,
    PROP_OPERATION
};

enum
{
    SIGNAL_DONE = 0,
    N_SIGNALS
};

//
// FORWARD DECLARATIONS
//
static void wintc_sh_fs_operation_constructed(
    GObject* object
);
static void wintc_sh_fs_operation_dispose(
    GObject* object
);
static void wintc_sh_fs_operation_finalize(
    GObject* object
);
static void wintc_sh_fs_operation_get_property(
    GObject*    object,
    guint       prop_id,
    GValue*     value,
    GParamSpec* pspec
);
static void wintc_sh_fs_operation_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
);

static void wintc_sh_fs_operation_recurse_collect_entries(
    WinTCShFSOperation* fs_operation,
    GList*              iter_cur
);
static GList* wintc_sh_fs_operation_recurse_collect_entries_for_copy(
    WinTCShFSOperation* fs_operation,
    GList*              iter_cur,
    GFile*              target
);
static void wintc_sh_fs_operation_step(
    WinTCShFSOperation* fs_operation
);
static void wintc_sh_fs_operation_update_progress_text(
    WinTCShFSOperation* fs_operation
);
static gboolean wintc_sh_fs_operation_check_destination(
    WinTCShFSOperation* fs_operation,
    GError**            error
);
static void wintc_sh_fs_operation_display_error_and_clear(
    WinTCShFSOperation* fs_operation,
    GError**            error
);
static GFile* wintc_sh_fs_operation_get_step_target(
    WinTCShFSOperation* fs_operation
);
static WinTCResponseType wintc_sh_fs_operation_confirm_replace(
    WinTCShFSOperation* fs_operation,
    GFile*              target,
    gboolean            is_dir
);

static gchar* describe_file_for_replace(
    GFile* file
);

static GFile* get_g_file_for_copymove(
    const gchar* src_path,
    const gchar* dest_path
);
static GFile* get_g_file_for_target(
    const gchar* target
);
static GFile* get_g_file_target_for_copy(
    const gchar* src_path,
    const gchar* dest_path
);
static gboolean is_g_file_dir(
    GFile* file
);

static void cb_async_file_op(
    GObject*      source_object,
    GAsyncResult* res,
    gpointer      data
);
static void cb_file_progress_update_ui(
    goffset  current_num_bytes,
    goffset  total_num_bytes,
    gpointer user_data
);
static gboolean cb_timeout_show_ui(
    gpointer user_data
);

static void on_button_cancel_clicked(
    GtkButton* self,
    gpointer   user_data
);

//
// STATIC DATA
//
static gint wintc_sh_fs_operation_signals[N_SIGNALS] = { 0 };

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
typedef struct _WinTCShFSOperation
{
    GObject __parent__;

    // Operation details
    //
    GCancellable*          cancellable;
    gchar*                 dest;
    GFile*                 dest_file;
    gboolean               done;
    guint                  id_timeout_show_ui;
    GList*                 iter_op;
    GList*                 list_files;
    GHashTable*            map_targets;
    GSList*                list_merge_dirs;
    gint                   num_done;
    gint                   num_files;
    WinTCShFSOperationKind operation_kind;
    gboolean               step_is_mkdir;
    gboolean               step_overwrite;

    // UI
    //
    GtkWidget* wnd_progress;
    GtkWidget* button_cancel;
    GtkWidget* label_eta;
    GtkWidget* label_filename;
    GtkWidget* label_locations;
    GtkWidget* prg_copymove;

    // Track the current top most window, either the owner window (eg.
    // explorer) or the progress window, if it's visible
    //
    GtkWidget* wnd_topmost;
} WinTCShFSOperation;

//
// GTK TYPE DEFINITIONS & CTORS
//
G_DEFINE_TYPE(
    WinTCShFSOperation,
    wintc_sh_fs_operation,
    G_TYPE_OBJECT
)

static void wintc_sh_fs_operation_class_init(
    WinTCShFSOperationClass* klass
)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);

    object_class->constructed  = wintc_sh_fs_operation_constructed;
    object_class->dispose      = wintc_sh_fs_operation_dispose;
    object_class->finalize     = wintc_sh_fs_operation_finalize;
    object_class->get_property = wintc_sh_fs_operation_get_property;
    object_class->set_property = wintc_sh_fs_operation_set_property;

    g_object_class_install_property(
        object_class,
        PROP_LIST_FILES,
        g_param_spec_pointer(
            "list-files",
            "ListFiles",
            "The list of files to operate on.",
            G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY
        )
    );
    g_object_class_install_property(
        object_class,
        PROP_DESTINATION,
        g_param_spec_string(
            "destination",
            "Destination",
            "The destination for the files.",
            NULL,
            G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY
        )
    );
    g_object_class_install_property(
        object_class,
        PROP_OPERATION,
        g_param_spec_int(
            "operation",
            "Operation",
            "The operation to perform.",
            WINTC_SH_FS_OPERATION_INVALID,
            WINTC_SH_FS_OPERATION_DELETE,
            WINTC_SH_FS_OPERATION_INVALID,
            G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY
        )
    );

    wintc_sh_fs_operation_signals[SIGNAL_DONE] =
        g_signal_new(
            "done",
            G_TYPE_FROM_CLASS(object_class),
            G_SIGNAL_RUN_FIRST,
            0,
            NULL,
            NULL,
            g_cclosure_marshal_VOID__VOID,
            G_TYPE_NONE,
            0
        );
}

static void wintc_sh_fs_operation_init(
    WINTC_UNUSED(WinTCShFSOperation* self)
) {}

//
// CLASS VIRTUAL METHODS
//
static void wintc_sh_fs_operation_constructed(
    GObject* object
)
{
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(object);

    // There must always be files to work on
    //
    if (!(fs_operation->list_files))
    {
        fs_operation->operation_kind = WINTC_SH_FS_OPERATION_INVALID;
    }

    // Copying/moving requires a destination
    //
    if (
        !(fs_operation->dest) &&
        (
            fs_operation->operation_kind == WINTC_SH_FS_OPERATION_COPY ||
            fs_operation->operation_kind == WINTC_SH_FS_OPERATION_MOVE
        )
    )
    {
        fs_operation->operation_kind = WINTC_SH_FS_OPERATION_INVALID;
    }

    // Copying to trash is invalid
    //
    // FIXME: scheme check probs needs to be case insensitive?
    //
    if (
        fs_operation->operation_kind == WINTC_SH_FS_OPERATION_COPY &&
        g_str_has_prefix(fs_operation->dest, "trash://")
    )
    {
        fs_operation->operation_kind = WINTC_SH_FS_OPERATION_INVALID;
    }

    // Moving to trash is just trashing
    //
    // FIXME: Ditto
    //
    if (
        fs_operation->operation_kind == WINTC_SH_FS_OPERATION_MOVE &&
        g_str_has_prefix(fs_operation->dest, "trash://")
    )
    {
        fs_operation->operation_kind = WINTC_SH_FS_OPERATION_TRASH;

        g_clear_pointer(
            &(fs_operation->dest),
            (GDestroyNotify) g_free
        );
    }

    //
    // FIXME: Handle situation when trashing is not possible - upgrade to
    //        deletion
    //

    // If the operation is a copy, work out the target of every file up front
    // - GIO cannot copy directories, so they must be expanded to be created
    // and then have their contents copied into them
    //
    if (fs_operation->operation_kind == WINTC_SH_FS_OPERATION_COPY)
    {
        gboolean dest_is_dir = is_g_file_dir(fs_operation->dest_file);
        GList*   iter        = fs_operation->list_files;

        fs_operation->map_targets =
            g_hash_table_new_full(
                g_direct_hash,
                g_direct_equal,
                NULL,
                (GDestroyNotify) g_object_unref
            );

        while (iter)
        {
            GList* iter_next = iter->next;
            GFile* target;

            if (dest_is_dir)
            {
                target =
                    get_g_file_target_for_copy(
                        (gchar*) iter->data,
                        fs_operation->dest
                    );
            }
            else
            {
                target = g_object_ref(fs_operation->dest_file);
            }

            g_hash_table_insert(
                fs_operation->map_targets,
                iter->data,
                target
            );

            wintc_sh_fs_operation_recurse_collect_entries_for_copy(
                fs_operation,
                iter,
                target
            );

            iter = iter_next;
        }
    }

    // If the operation is a permanent delete, any dirs must be expanded
    //
    if (fs_operation->operation_kind == WINTC_SH_FS_OPERATION_DELETE)
    {
        for (GList* iter = fs_operation->list_files; iter; iter = iter->next)
        {
            wintc_sh_fs_operation_recurse_collect_entries(
                fs_operation,
                iter
            );
        }
    }

    // Expanding dirs may have changed the number of items
    //
    fs_operation->num_files = g_list_length(fs_operation->list_files);

    (G_OBJECT_CLASS(wintc_sh_fs_operation_parent_class))
        ->constructed(object);
}

static void wintc_sh_fs_operation_dispose(
    GObject* object
)
{
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(object);

    g_clear_object(&(fs_operation->cancellable));
    g_clear_object(&(fs_operation->dest_file));

    if (fs_operation->wnd_progress)
    {
        gtk_widget_destroy(fs_operation->wnd_progress);
        fs_operation->wnd_progress = NULL;
    }

    (G_OBJECT_CLASS(wintc_sh_fs_operation_parent_class))->dispose(object);
}

static void wintc_sh_fs_operation_finalize(
    GObject* object
)
{
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(object);

    g_free(fs_operation->dest);
    g_clear_pointer(&(fs_operation->map_targets), g_hash_table_unref);
    g_slist_free_full(
        g_steal_pointer(&(fs_operation->list_merge_dirs)),
        (GDestroyNotify) g_object_unref
    );
    g_list_free_full(fs_operation->list_files, (GDestroyNotify) g_free);

    (G_OBJECT_CLASS(wintc_sh_fs_operation_parent_class))->finalize(object);
}

static void wintc_sh_fs_operation_get_property(
    GObject*    object,
    guint       prop_id,
    GValue*     value,
    GParamSpec* pspec
)
{
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(object);

    switch (prop_id)
    {
        case PROP_LIST_FILES:
            g_value_set_pointer(value, fs_operation->list_files);
            break;

        case PROP_DESTINATION:
            g_value_set_string(value, fs_operation->dest);
            break;

        case PROP_OPERATION:
            g_value_set_int(value, fs_operation->operation_kind);
            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

static void wintc_sh_fs_operation_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
)
{
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(object);

    switch (prop_id)
    {
        case PROP_LIST_FILES:
            fs_operation->list_files = g_list_copy_deep(
                                           g_value_get_pointer(value),
                                           (GCopyFunc) wintc_copyfunc_strdup,
                                           NULL
                                       );
            fs_operation->num_files  = g_list_length(fs_operation->list_files);

            break;

        case PROP_DESTINATION:
            fs_operation->dest      = g_value_dup_string(value);

            if (fs_operation->dest)
            {
                fs_operation->dest_file =
                    get_g_file_for_target(
                        fs_operation->dest
                    );
            }

            break;

        case PROP_OPERATION:
            fs_operation->operation_kind = g_value_get_int(value);
            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

//
// PUBLIC FUNCTIONS
//
WinTCShFSOperation* wintc_sh_fs_operation_new(
    GList*                 files,
    const gchar*           dest,
    WinTCShFSOperationKind operation_kind
)
{
    return WINTC_SH_FS_OPERATION(
        g_object_new(
            WINTC_TYPE_SH_FS_OPERATION,
            "list-files",  files,
            "destination", dest,
            "operation",   operation_kind,
            NULL
        )
    );
}

void wintc_sh_fs_operation_do(
    WinTCShFSOperation* fs_operation,
    GtkWindow*          wnd
)
{
    if (fs_operation->operation_kind == WINTC_SH_FS_OPERATION_INVALID)
    {
        g_critical("%s", "shell: fs op: invalid operation");
        return;
    }

    if (fs_operation->iter_op)
    {
        g_critical("%s", "shell fs op: operation already in progress");
        return;
    }

    if (fs_operation->done)
    {
        g_critical("%s", "shell: fs op: operation already complete");
        return;
    }

    fs_operation->wnd_topmost = GTK_WIDGET(wnd);

    // Don't even start if the destination is invalid
    //
    GError* error = NULL;

    if (!wintc_sh_fs_operation_check_destination(fs_operation, &error))
    {
        wintc_sh_fs_operation_display_error_and_clear(fs_operation, &error);

        fs_operation->done = TRUE;

        g_signal_emit(
            fs_operation,
            wintc_sh_fs_operation_signals[SIGNAL_DONE],
            0
        );

        return;
    }

    // Create new cancellable for this op
    //
    fs_operation->cancellable = g_cancellable_new();

    // Spawn timeout for UI
    //
    fs_operation->id_timeout_show_ui =
        g_timeout_add_seconds(
            K_TIMEOUT_SHOW_UI,
            (GSourceFunc) cb_timeout_show_ui,
            fs_operation
        );

    // Set up the operation for stepping
    //
    fs_operation->iter_op = fs_operation->list_files;

    wintc_sh_fs_operation_step(fs_operation);
}

//
// PRIVATE FUNCTIONS
//
static void wintc_sh_fs_operation_recurse_collect_entries(
    WinTCShFSOperation* fs_operation,
    GList*              iter_cur
)
{
    const gchar* path = (gchar*) iter_cur->data;

    // No need to expand if it's not a dir
    //
    if (!g_file_test(path, G_FILE_TEST_IS_DIR))
    {
        return;
    }

    // Enum over the directory, and then recursively operate on its entries
    //
    GError*          error = NULL;
    GFile*           file;
    GFileEnumerator* fs_enum;
    GFileInfo*       info;

    file = get_g_file_for_target(path);

    fs_enum =
        g_file_enumerate_children(
            file,
            G_FILE_ATTRIBUTE_STANDARD_NAME "," G_FILE_ATTRIBUTE_STANDARD_TYPE,
            G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS,
            NULL,
            &error
        );

    if (!fs_enum)
    {
        wintc_log_error_and_clear(&error);

        fs_operation->operation_kind = WINTC_SH_FS_OPERATION_INVALID;

        return;
    }

    for (
        info = g_file_enumerator_next_file(fs_enum, NULL, NULL);
        info;
        info = g_file_enumerator_next_file(fs_enum, NULL, NULL)
    )
    {
        fs_operation->list_files =
            g_list_insert_before(
                fs_operation->list_files,
                iter_cur,
                g_strdup_printf(
                    "%s/%s",
                    path,
                    g_file_info_get_name(info)
                )
            );

        // Recurse
        //
        wintc_sh_fs_operation_recurse_collect_entries(
            fs_operation,
            iter_cur->prev // The item we just added
        );

        g_object_unref(info);
    }

    g_file_enumerator_close(fs_enum, NULL, NULL);
    g_object_unref(fs_enum);
    g_object_unref(file);
}

static GList* wintc_sh_fs_operation_recurse_collect_entries_for_copy(
    WinTCShFSOperation* fs_operation,
    GList*              iter_cur,
    GFile*              target
)
{
    GList* iter_last = iter_cur;

    // No need to expand if it's not a dir
    //
    GFile* file = get_g_file_for_target((gchar*) iter_cur->data);

    if (!is_g_file_dir(file))
    {
        g_object_unref(file);
        return iter_last;
    }

    // Enum over the directory, the entries are added straight after the dir
    // itself so that it is created before they are copied into it
    //
    GError*          error = NULL;
    GFileEnumerator* fs_enum;
    GFileInfo*       info;

    fs_enum =
        g_file_enumerate_children(
            file,
            G_FILE_ATTRIBUTE_STANDARD_NAME,
            G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS,
            NULL,
            &error
        );

    if (!fs_enum)
    {
        //
        // FIXME: Ought to let the user know - for now, just the dir itself
        //        will be created
        //
        wintc_log_error_and_clear(&error);

        g_object_unref(file);
        return iter_last;
    }

    for (
        info = g_file_enumerator_next_file(fs_enum, NULL, NULL);
        info;
        info = g_file_enumerator_next_file(fs_enum, NULL, NULL)
    )
    {
        const gchar* name  = g_file_info_get_name(info);
        GFile*       child = g_file_get_child(file, name);
        gchar*       child_path;

        child_path = g_file_get_path(child);

        if (!child_path)
        {
            child_path = g_file_get_uri(child);
        }

        fs_operation->list_files =
            g_list_insert_before(
                fs_operation->list_files,
                iter_last->next,
                child_path
            );

        iter_last = iter_last->next; // The item we just added

        g_hash_table_insert(
            fs_operation->map_targets,
            child_path,
            g_file_get_child(target, name)
        );

        // Recurse
        //
        iter_last =
            wintc_sh_fs_operation_recurse_collect_entries_for_copy(
                fs_operation,
                iter_last,
                g_hash_table_lookup(
                    fs_operation->map_targets,
                    child_path
                )
            );

        g_object_unref(child);
        g_object_unref(info);
    }

    g_file_enumerator_close(fs_enum, NULL, NULL);
    g_object_unref(fs_enum);
    g_object_unref(file);

    return iter_last;
}

static void wintc_sh_fs_operation_step(
    WinTCShFSOperation* fs_operation
)
{
    // Update UI if needed
    //
    if (fs_operation->wnd_progress)
    {
        wintc_sh_fs_operation_update_progress_text(fs_operation);
    }

    // Spawn the file operation
    //
    const gchar* src_path  = (gchar*) fs_operation->iter_op->data;
    GFile*       src_file  = get_g_file_for_target(src_path);
    GFile*       dest_file =
        wintc_sh_fs_operation_get_step_target(fs_operation);

    GFileCopyFlags flags_overwrite =
        fs_operation->step_overwrite ?
            G_FILE_COPY_OVERWRITE :
            G_FILE_COPY_NONE;

    switch (fs_operation->operation_kind)
    {
        case WINTC_SH_FS_OPERATION_COPY:
            WINTC_LOG_DEBUG(
                "shell: fsop - copy %s to %s",
                (gchar*) fs_operation->iter_op->data,
                fs_operation->dest
            );

            // Directories are just created, their contents follow them in the
            // list
            //
            if (is_g_file_dir(src_file))
            {
                fs_operation->step_is_mkdir = TRUE;

                g_object_unref(src_file);

                g_file_make_directory_async(
                    g_object_ref(dest_file),
                    G_PRIORITY_DEFAULT,
                    fs_operation->cancellable,
                    (GAsyncReadyCallback) cb_async_file_op,
                    fs_operation
                );

                break;
            }

            g_file_copy_async(
                src_file,
                dest_file,
                G_FILE_COPY_NOFOLLOW_SYMLINKS | flags_overwrite,
                G_PRIORITY_DEFAULT,
                fs_operation->cancellable,
                cb_file_progress_update_ui,
                fs_operation,
                (GAsyncReadyCallback) cb_async_file_op,
                fs_operation
            );

            break;

        case WINTC_SH_FS_OPERATION_MOVE:
            WINTC_LOG_DEBUG(
                "shell: fsop - move %s to %s",
                (gchar*) fs_operation->iter_op->data,
                fs_operation->dest
            );

            g_file_move_async(
                src_file,
                dest_file,
                flags_overwrite,
                G_PRIORITY_DEFAULT,
                fs_operation->cancellable,
                cb_file_progress_update_ui,
                fs_operation,
                (GAsyncReadyCallback) cb_async_file_op,
                fs_operation
            );

            break;

        case WINTC_SH_FS_OPERATION_TRASH:
            WINTC_LOG_DEBUG(
                "shell: fsop - trash %s",
                (gchar*) fs_operation->iter_op->data
            );

            g_file_trash_async(
                src_file,
                G_PRIORITY_DEFAULT,
                fs_operation->cancellable,
                (GAsyncReadyCallback) cb_async_file_op,
                fs_operation
            );

            break;

        case WINTC_SH_FS_OPERATION_DELETE:
            WINTC_LOG_DEBUG(
                "shell: fsop - delete %s",
                (gchar*) fs_operation->iter_op->data
            );

            g_file_delete_async(
                src_file,
                G_PRIORITY_DEFAULT,
                fs_operation->cancellable,
                (GAsyncReadyCallback) cb_async_file_op,
                fs_operation
            );

            break;

        default:
            g_critical("%s", "shell: fs op - cannot step, unknown op");
            break;
    }

    g_clear_object(&dest_file);
}

static void wintc_sh_fs_operation_update_progress_text(
    WinTCShFSOperation* fs_operation
)
{
    const gchar* src_path = fs_operation->iter_op->data;

    gchar* dst_dir  = g_path_get_basename(fs_operation->dest);
    gchar* src_dir  = g_path_get_dirname(src_path);
    gchar* src_file = g_path_get_basename(src_path);

    // FIXME: Localise
    gchar* fmt_locations =
        g_strdup_printf("From '%s' to '%s'", src_dir, dst_dir);

    gtk_label_set_text(
        GTK_LABEL(fs_operation->label_filename),
        src_file
    );
    gtk_label_set_text(
        GTK_LABEL(fs_operation->label_locations),
        fmt_locations
    );

    g_free(dst_dir);
    g_free(src_dir);
    g_free(src_file);
    g_free(fmt_locations);
}

static gboolean wintc_sh_fs_operation_check_destination(
    WinTCShFSOperation* fs_operation,
    GError**            error
)
{
    // Only applies when copying or moving into a directory
    //
    if (
        (
            fs_operation->operation_kind != WINTC_SH_FS_OPERATION_COPY &&
            fs_operation->operation_kind != WINTC_SH_FS_OPERATION_MOVE
        ) ||
        !is_g_file_dir(fs_operation->dest_file)
    )
    {
        return TRUE;
    }

    // Can't copy or move a directory into itself, or anywhere beneath it
    //
    for (GList* iter = fs_operation->list_files; iter; iter = iter->next)
    {
        GFile*       src_file = get_g_file_for_target((gchar*) iter->data);
        const gchar* problem  = NULL;

        // FIXME: Localise
        //
        if (g_file_equal(fs_operation->dest_file, src_file))
        {
            problem =
                "The destination folder is the same as the source folder.";
        }
        else if (g_file_has_prefix(fs_operation->dest_file, src_file))
        {
            problem =
                "The destination folder is a subfolder of the source folder.";
        }

        if (problem)
        {
            gchar* name = g_file_get_basename(src_file);

            g_set_error(
                error,
                G_IO_ERROR,
                G_IO_ERROR_INVALID_ARGUMENT,
                "Cannot %s %s: %s",
                fs_operation->operation_kind == WINTC_SH_FS_OPERATION_COPY ?
                    "copy" : "move",
                name,
                problem
            );

            g_free(name);
            g_object_unref(src_file);

            return FALSE;
        }

        g_object_unref(src_file);
    }

    return TRUE;
}

static void wintc_sh_fs_operation_display_error_and_clear(
    WinTCShFSOperation* fs_operation,
    GError**            error
)
{
    // FIXME: Localise
    //
    const gchar* caption;

    switch (fs_operation->operation_kind)
    {
        case WINTC_SH_FS_OPERATION_COPY:
            caption = "Error Copying File or Folder";
            break;

        case WINTC_SH_FS_OPERATION_MOVE:
            caption = "Error Moving File or Folder";
            break;

        case WINTC_SH_FS_OPERATION_TRASH:
        case WINTC_SH_FS_OPERATION_DELETE:
            caption = "Error Deleting File or Folder";
            break;

        default:
            caption = "";
            break;
    }

    wintc_messagebox_show(
        GTK_WINDOW(fs_operation->wnd_topmost),
        (*error)->message,
        caption,
        WINTC_BUTTONS_OK,
        WINTC_MESSAGE_ERROR
    );

    g_clear_error(error);
}

static GFile* wintc_sh_fs_operation_get_step_target(
    WinTCShFSOperation* fs_operation
)
{
    const gchar* src_path = (gchar*) fs_operation->iter_op->data;

    // Copies have their targets worked out already
    //
    if (fs_operation->map_targets)
    {
        return g_object_ref(
            g_hash_table_lookup(
                fs_operation->map_targets,
                src_path
            )
        );
    }

    // If the target of a move is a directory, then the file goes inside it
    //
    if (
        (
            fs_operation->operation_kind == WINTC_SH_FS_OPERATION_COPY ||
            fs_operation->operation_kind == WINTC_SH_FS_OPERATION_MOVE
        ) &&
        g_file_test(
            fs_operation->dest,
            G_FILE_TEST_IS_DIR
        )
    )
    {
        return get_g_file_for_copymove(
            src_path,
            fs_operation->dest
        );
    }

    return fs_operation->dest_file ?
        g_object_ref(fs_operation->dest_file) :
        NULL;
}

static WinTCResponseType wintc_sh_fs_operation_confirm_replace(
    WinTCShFSOperation* fs_operation,
    GFile*              target,
    gboolean            is_dir
)
{
    // If the user already agreed to merge a dir this lives in, then they
    // were told that anything in the way would be replaced
    //
    for (
        GSList* iter = fs_operation->list_merge_dirs;
        iter;
        iter = iter->next
    )
    {
        if (g_file_has_prefix(target, G_FILE(iter->data)))
        {
            return WINTC_RESPONSE_YES;
        }
    }

    // Ask the user, same wording as Windows
    //
    // FIXME: Localise
    //
    // FIXME: Windows also offers 'Yes to All' when there's more than one item
    //        - the message box doesn't have that button
    //
    const gchar*      caption;
    gchar*            name = g_file_get_basename(target);
    WinTCResponseType response;
    gchar*            text;

    if (is_dir)
    {
        caption = "Confirm Folder Replace";
        text    =
            g_strdup_printf(
                "This folder already contains a folder named '%s'.\n\n"
                "If the files in the existing folder have the same name as "
                "files in the folder you are moving or copying, they will be "
                "replaced.  Do you still want to move or copy the folder?",
                name
            );
    }
    else
    {
        GFile* src_file =
            get_g_file_for_target((gchar*) fs_operation->iter_op->data);

        gchar* desc_existing = describe_file_for_replace(target);
        gchar* desc_new      = describe_file_for_replace(src_file);

        caption = "Confirm File Replace";
        text    =
            g_strdup_printf(
                "This folder already contains a file named '%s'.\n\n"
                "Would you like to replace the existing file\n\n"
                "%s\n\n"
                "with this one?\n\n"
                "%s",
                name,
                desc_existing,
                desc_new
            );

        g_free(desc_existing);
        g_free(desc_new);
        g_object_unref(src_file);
    }

    response =
        wintc_messagebox_show(
            GTK_WINDOW(fs_operation->wnd_topmost),
            text,
            caption,
            fs_operation->num_files > 1 ?
                WINTC_BUTTONS_YES_NO_CANCEL :
                WINTC_BUTTONS_YES_NO,
            WINTC_MESSAGE_QUESTION
        );

    if (is_dir && response == WINTC_RESPONSE_YES)
    {
        fs_operation->list_merge_dirs =
            g_slist_prepend(
                fs_operation->list_merge_dirs,
                g_object_ref(target)
            );
    }

    g_free(name);
    g_free(text);

    return response;
}

static GFile* get_g_file_for_copymove(
    const gchar* src_path,
    const gchar* dest_path
)
{
    GFile* ret;

    // Retrieve the filename
    //
    gchar* filename = g_path_get_basename(src_path);

    if (strchr(src_path, G_DIR_SEPARATOR) != src_path)
    {
        gchar* tmp = g_uri_unescape_string(filename, NULL);

        wintc_strsteal(&filename, &tmp);
    }

    // Set up the target file
    //
    gchar* new_dest = g_build_path(
                          G_DIR_SEPARATOR_S,
                          dest_path,
                          filename,
                          NULL
                      );

    ret = get_g_file_for_target(new_dest);

    g_free(filename);
    g_free(new_dest);

    return ret;
}

static GFile* get_g_file_for_target(
    const gchar* target
)
{
    // If the string starts with / it's a local path, otherwise treat it like
    // a URI
    //
    if (strchr(target, G_DIR_SEPARATOR) == target)
    {
        return g_file_new_for_path(target);
    }
    else
    {
        return g_file_new_for_uri(target);
    }
}

static GFile* get_g_file_target_for_copy(
    const gchar* src_path,
    const gchar* dest_path
)
{
    GFile* src_file = get_g_file_for_target(src_path);
    GFile* target   = get_g_file_for_copymove(src_path, dest_path);

    // If the item is being copied into the folder it is already in, then it
    // needs a new name - same as Windows, "Copy of X", "Copy (2) of X" etc.
    //
    if (g_file_equal(src_file, target))
    {
        GFile* parent = g_file_get_parent(target);
        gchar* name   = g_file_get_basename(src_file);

        g_clear_object(&target);

        for (gint i = 1; !target; i++)
        {
            // FIXME: Localise
            //
            gchar* new_name =
                i == 1 ?
                    g_strdup_printf("Copy of %s", name) :
                    g_strdup_printf("Copy (%d) of %s", i, name);

            target = g_file_get_child(parent, new_name);

            if (g_file_query_exists(target, NULL))
            {
                g_clear_object(&target);
            }

            g_free(new_name);
        }

        g_object_unref(parent);
        g_free(name);
    }

    g_object_unref(src_file);

    return target;
}

static gchar* describe_file_for_replace(
    GFile* file
)
{
    GFileInfo* info =
        g_file_query_info(
            file,
            G_FILE_ATTRIBUTE_STANDARD_SIZE ","
            G_FILE_ATTRIBUTE_TIME_MODIFIED,
            G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS,
            NULL,
            NULL
        );

    if (!info)
    {
        return g_strdup("");
    }

    GDateTime* modified = g_file_info_get_modification_date_time(info);
    gchar*     size     = g_format_size(g_file_info_get_size(info));
    gchar*     str_modified;
    gchar*     ret;

    if (modified)
    {
        GDateTime* modified_local = g_date_time_to_local(modified);

        // FIXME: Localise
        //
        str_modified =
            g_date_time_format(
                modified_local,
                "%A, %B %-d, %Y, %-I:%M:%S %p"
            );

        g_date_time_unref(modified_local);
        g_date_time_unref(modified);
    }
    else
    {
        str_modified = g_strdup("");
    }

    ret =
        g_strdup_printf(
            "    %s\n    modified: %s",
            size,
            str_modified
        );

    g_free(size);
    g_free(str_modified);
    g_object_unref(info);

    return ret;
}

static gboolean is_g_file_dir(
    GFile* file
)
{
    return
        g_file_query_file_type(
            file,
            G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS,
            NULL
        ) == G_FILE_TYPE_DIRECTORY;
}

//
// CALLBACKS
//
static void cb_async_file_op(
    GObject*      source_object,
    GAsyncResult* res,
    gpointer      data
)
{
    GFile*              file         = (GFile*) source_object;
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(data);

    // Finish up this op
    //
    GError*           error         = NULL;
    gboolean          proceed       = TRUE;
    WinTCResponseType response      = WINTC_RESPONSE_NONE;
    gboolean          was_mkdir     = fs_operation->step_is_mkdir;
    gboolean          was_overwrite = fs_operation->step_overwrite;
    gboolean          success;

    fs_operation->step_is_mkdir  = FALSE;
    fs_operation->step_overwrite = FALSE;

    switch (fs_operation->operation_kind)
    {
        case WINTC_SH_FS_OPERATION_COPY:
            if (was_mkdir)
            {
                success = g_file_make_directory_finish(file, res, &error);
            }
            else
            {
                success = g_file_copy_finish(file, res, &error);
            }

            break;

        case WINTC_SH_FS_OPERATION_MOVE:
            success = g_file_move_finish(file, res, &error);
            break;

        case WINTC_SH_FS_OPERATION_TRASH:
            success = g_file_trash_finish(file, res, &error);
            break;

        case WINTC_SH_FS_OPERATION_DELETE:
            success = g_file_delete_finish(file, res, &error);
            break;

        default:
            g_critical("%s", "shell: fs op - impossible finish situation?");
            return;
    }

    g_object_unref(file);

    if (!success)
    {
        //
        // FIXME: Handle properly, depending on what the error is it could be
        //        possible to request user action for things like:
        //
        //        - overwrite file when moving/copying?
        //        - trashing impossible on file system, delete instead?
        //        - merge directories?
        //
        //        etc. - see copy/move/trash GLib documentation for what needs
        //        to be handled
        //

        if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
        {
            proceed = FALSE;
        }
        else
        {
            if (fs_operation->id_timeout_show_ui)
            {
                g_source_remove(fs_operation->id_timeout_show_ui);
            }

            // If something is in the way, ask the user whether to replace
            // it - dirs are merged, files are overwritten
            //
            // FIXME: Moving a dir onto an existing dir would need to merge
            //        them, which isn't handled - so that's still an error
            //
            GFile* target = NULL;

            if (
                g_error_matches(error, G_IO_ERROR, G_IO_ERROR_EXISTS) &&
                !was_overwrite &&
                (
                    fs_operation->operation_kind ==
                        WINTC_SH_FS_OPERATION_COPY ||
                    fs_operation->operation_kind ==
                        WINTC_SH_FS_OPERATION_MOVE
                )
            )
            {
                target = wintc_sh_fs_operation_get_step_target(fs_operation);

                if (!was_mkdir && is_g_file_dir(target))
                {
                    g_clear_object(&target);
                }
            }

            if (target)
            {
                g_clear_error(&error);

                response =
                    wintc_sh_fs_operation_confirm_replace(
                        fs_operation,
                        target,
                        was_mkdir
                    );

                g_object_unref(target);
            }
            else
            {
                wintc_sh_fs_operation_display_error_and_clear(
                    fs_operation,
                    &error
                );
            }

            fs_operation->id_timeout_show_ui =
                g_timeout_add_seconds(
                    K_TIMEOUT_SHOW_UI,
                    (GSourceFunc) cb_timeout_show_ui,
                    fs_operation
                );
        }
    }

    // Act on the answer if the user was asked to replace something
    //
    switch (response)
    {
        case WINTC_RESPONSE_NONE:
        case WINTC_RESPONSE_NO:
            break;

        case WINTC_RESPONSE_YES:
            // Dirs just get merged, files must be tried again
            //
            if (was_mkdir)
            {
                success = TRUE;
                break;
            }

            fs_operation->step_overwrite = TRUE;

            wintc_sh_fs_operation_step(fs_operation);
            return;

        default:
            proceed = FALSE;
            break;
    }

    // Proceed to next op?
    //
    if (proceed)
    {
        // If a dir couldn't be created, then skip over its contents
        //
        if (!success && was_mkdir)
        {
            GFile* dir =
                g_hash_table_lookup(
                    fs_operation->map_targets,
                    fs_operation->iter_op->data
                );

            while (
                fs_operation->iter_op->next &&
                g_file_has_prefix(
                    g_hash_table_lookup(
                        fs_operation->map_targets,
                        fs_operation->iter_op->next->data
                    ),
                    dir
                )
            )
            {
                fs_operation->iter_op = fs_operation->iter_op->next;
                fs_operation->num_done++;
            }
        }

        fs_operation->iter_op = fs_operation->iter_op->next;
        fs_operation->num_done++;
    }
    else
    {
        fs_operation->iter_op = NULL;
    }

    if (!(fs_operation->iter_op))
    {
        fs_operation->done = TRUE;

        if (fs_operation->id_timeout_show_ui)
        {
            g_source_remove(fs_operation->id_timeout_show_ui);
            fs_operation->id_timeout_show_ui = 0;
        }

        if (fs_operation->wnd_progress)
        {
            gtk_widget_hide(fs_operation->wnd_progress);
        }

        g_signal_emit(
            fs_operation,
            wintc_sh_fs_operation_signals[SIGNAL_DONE],
            0
        );

        return;
    }

    wintc_sh_fs_operation_step(fs_operation);
}

static void cb_file_progress_update_ui(
    goffset  current_num_bytes,
    goffset  total_num_bytes,
    gpointer user_data
)
{
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(user_data);

    // Skip if no window to update
    //
    if (!(fs_operation->wnd_progress))
    {
        return;
    }

    // Update progress percentage
    //
    gdouble pct_file   = (gdouble) current_num_bytes / total_num_bytes;
    gdouble pct_single = 1.0f / fs_operation->num_files;
    gdouble pct_items  = pct_single * fs_operation->num_done;
    gdouble pct_total  = pct_items + (pct_single * pct_file);

    gtk_progress_bar_set_fraction(
        GTK_PROGRESS_BAR(fs_operation->prg_copymove),
        pct_total
    );
}

static gboolean cb_timeout_show_ui(
    gpointer user_data
)
{
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(user_data);

    GtkBuilder* builder =
        gtk_builder_new_from_resource(
            "/uk/oddmatics/wintc/shell/dlgfsop.ui"
        );

    wintc_ctl_install_default_styles();
    wintc_lc_builder_preprocess_widget_text(builder);

    wintc_builder_get_objects(
        builder,
        "main-wnd",        &(fs_operation->wnd_progress),
        "button-cancel",   &(fs_operation->button_cancel),
        "label-eta",       &(fs_operation->label_eta),
        "label-filename",  &(fs_operation->label_filename),
        "label-locations", &(fs_operation->label_locations),
        "prg-copymove",    &(fs_operation->prg_copymove),
        NULL
    );

    g_object_ref(fs_operation->wnd_progress);

    g_object_unref(builder);

    // Connect signals
    //
    g_signal_connect(
        fs_operation->button_cancel,
        "clicked",
        G_CALLBACK(on_button_cancel_clicked),
        fs_operation
    );

    // Set up window
    //
    GApplication* app = g_application_get_default();

    if (app)
    {
        gtk_window_set_application(
            GTK_WINDOW(fs_operation->wnd_progress),
            GTK_APPLICATION(app)
        );
    }

    switch (fs_operation->operation_kind)
    {
        case WINTC_SH_FS_OPERATION_COPY:
            gtk_window_set_title(
                GTK_WINDOW(fs_operation->wnd_progress),
                "Copying..."
            );
            break;

        case WINTC_SH_FS_OPERATION_MOVE:
            gtk_window_set_title(
                GTK_WINDOW(fs_operation->wnd_progress),
                "Moving..."
            );
            break;

        case WINTC_SH_FS_OPERATION_TRASH:
        case WINTC_SH_FS_OPERATION_DELETE:
            gtk_window_set_title(
                GTK_WINDOW(fs_operation->wnd_progress),
                "Deleting..."
            );
            break;

        default:
            g_warning("%s", "shell: fsop - don't know op for progress");
            break;
    }

    gtk_window_set_modal(
        GTK_WINDOW(fs_operation->wnd_progress),
        TRUE
    );
    gtk_window_set_transient_for(
        GTK_WINDOW(fs_operation->wnd_progress),
        GTK_WINDOW(fs_operation->wnd_topmost)
    );

    wintc_sh_fs_operation_update_progress_text(fs_operation);

    gtk_widget_show_all(
        fs_operation->wnd_progress
    );

    fs_operation->id_timeout_show_ui = 0;
    fs_operation->wnd_topmost        = fs_operation->wnd_progress;

    return G_SOURCE_REMOVE;
}

static void on_button_cancel_clicked(
    WINTC_UNUSED(GtkButton* self),
    gpointer user_data
)
{
    WinTCShFSOperation* fs_operation = WINTC_SH_FS_OPERATION(user_data);

    g_cancellable_cancel(fs_operation->cancellable);
}
