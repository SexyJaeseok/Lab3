/* GTK+3 파일 편집기: 새로 만들기, 열기, 저장, 다른 이름으로 저장
 * 빌드: gcc gtk_editor.c -o gtk_editor $(pkg-config --cflags --libs gtk+-3.0)
 * 실행: ./gtk_editor [파일] */
#include <gtk/gtk.h>

struct editor {
    GtkWidget *win;
    GtkTextBuffer *buf;
    GtkWidget *status;
    char *filename;            /* 아직 저장하지 않은 새 파일이면 NULL */
};

/* 제목 표시줄: 파일 이름과 수정 여부(*) */
static void update_title(struct editor *e)
{
    char title[512];
    char *base = e->filename ? g_path_get_basename(e->filename) : g_strdup("제목 없음");

    g_snprintf(title, sizeof(title), "%s%s - GTK 편집기",
               gtk_text_buffer_get_modified(e->buf) ? "*" : "", base);
    gtk_window_set_title(GTK_WINDOW(e->win), title);
    g_free(base);
}

static void set_status(struct editor *e, const char *msg)
{
    gtk_label_set_text(GTK_LABEL(e->status), msg);
}

/* 저장하지 않은 내용이 있으면 물어본다. 계속해도 되면 TRUE */
static gboolean confirm_discard(struct editor *e)
{
    GtkWidget *dlg;
    int r;

    if (!gtk_text_buffer_get_modified(e->buf))
        return TRUE;
    dlg = gtk_message_dialog_new(GTK_WINDOW(e->win), GTK_DIALOG_MODAL,
                                 GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
                                 "저장하지 않은 내용이 있습니다. 버리고 계속할까요?");
    r = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    return r == GTK_RESPONSE_YES;
}

static void load_file(struct editor *e, const char *path)
{
    char *text, msg[512];
    gsize len;
    GError *err = NULL;

    if (!g_file_get_contents(path, &text, &len, &err)) {
        g_snprintf(msg, sizeof(msg), "열기 실패: %s", err->message);
        set_status(e, msg);
        g_error_free(err);
        return;
    }
    gtk_text_buffer_set_text(e->buf, text, len);
    gtk_text_buffer_set_modified(e->buf, FALSE);
    g_free(text);
    g_free(e->filename);
    e->filename = g_strdup(path);
    g_snprintf(msg, sizeof(msg), "열었음: %s (%lu바이트)", path, (unsigned long)len);
    set_status(e, msg);
    update_title(e);
}

static void save_file(struct editor *e, const char *path)
{
    GtkTextIter s, t;
    char *text, msg[512];
    GError *err = NULL;

    gtk_text_buffer_get_bounds(e->buf, &s, &t);
    text = gtk_text_buffer_get_text(e->buf, &s, &t, FALSE);
    if (!g_file_set_contents(path, text, -1, &err)) {
        g_snprintf(msg, sizeof(msg), "저장 실패: %s", err->message);
        set_status(e, msg);
        g_error_free(err);
    } else {
        if (e->filename != path) {
            g_free(e->filename);
            e->filename = g_strdup(path);
        }
        gtk_text_buffer_set_modified(e->buf, FALSE);
        g_snprintf(msg, sizeof(msg), "저장했음: %s", path);
        set_status(e, msg);
        update_title(e);
    }
    g_free(text);
}

/* 파일 선택 대화상자. 고른 경로를 돌려주고 취소하면 NULL */
static char *choose_file(struct editor *e, GtkFileChooserAction act, const char *title)
{
    GtkWidget *dlg;
    char *path = NULL;

    dlg = gtk_file_chooser_dialog_new(title, GTK_WINDOW(e->win), act,
                                      "취소", GTK_RESPONSE_CANCEL,
                                      act == GTK_FILE_CHOOSER_ACTION_SAVE ? "저장" : "열기",
                                      GTK_RESPONSE_ACCEPT, NULL);
    if (act == GTK_FILE_CHOOSER_ACTION_SAVE)
        gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT)
        path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
    gtk_widget_destroy(dlg);
    return path;
}

static void on_new(GtkWidget *w, struct editor *e)
{
    (void)w;
    if (!confirm_discard(e))
        return;
    gtk_text_buffer_set_text(e->buf, "", -1);
    gtk_text_buffer_set_modified(e->buf, FALSE);
    g_free(e->filename);
    e->filename = NULL;
    set_status(e, "새 파일");
    update_title(e);
}

static void on_open(GtkWidget *w, struct editor *e)
{
    char *path;

    (void)w;
    if (!confirm_discard(e))
        return;
    path = choose_file(e, GTK_FILE_CHOOSER_ACTION_OPEN, "파일 열기");
    if (path) {
        load_file(e, path);
        g_free(path);
    }
}

static void on_save_as(GtkWidget *w, struct editor *e)
{
    char *path;

    (void)w;
    path = choose_file(e, GTK_FILE_CHOOSER_ACTION_SAVE, "다른 이름으로 저장");
    if (path) {
        save_file(e, path);
        g_free(path);
    }
}

static void on_save(GtkWidget *w, struct editor *e)
{
    if (e->filename == NULL)
        on_save_as(w, e);
    else
        save_file(e, e->filename);
}

static void on_changed(GtkTextBuffer *b, struct editor *e)
{
    (void)b;
    update_title(e);
}

static gboolean on_delete(GtkWidget *w, GdkEvent *ev, struct editor *e)
{
    (void)w;
    (void)ev;
    return !confirm_discard(e);      /* FALSE를 돌려주면 창이 닫힌다 */
}

static GtkWidget *add_button(GtkWidget *bar, const char *label, GCallback cb, struct editor *e)
{
    GtkWidget *b = gtk_button_new_with_label(label);

    g_signal_connect(b, "clicked", cb, e);
    gtk_box_pack_start(GTK_BOX(bar), b, FALSE, FALSE, 0);
    return b;
}

int main(int argc, char *argv[])
{
    struct editor e = { 0 };
    GtkWidget *vbox, *bar, *scroll, *view;
    GtkAccelGroup *acc;
    GtkWidget *b;

    gtk_init(&argc, &argv);

    e.win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(e.win), 640, 420);
    g_signal_connect(e.win, "delete-event", G_CALLBACK(on_delete), &e);
    g_signal_connect(e.win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    acc = gtk_accel_group_new();
    gtk_window_add_accel_group(GTK_WINDOW(e.win), acc);

    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_container_add(GTK_CONTAINER(e.win), vbox);

    bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_pack_start(GTK_BOX(vbox), bar, FALSE, FALSE, 0);
    add_button(bar, "새로 만들기", G_CALLBACK(on_new), &e);
    b = add_button(bar, "열기", G_CALLBACK(on_open), &e);
    gtk_widget_add_accelerator(b, "clicked", acc, GDK_KEY_o, GDK_CONTROL_MASK, 0);
    b = add_button(bar, "저장", G_CALLBACK(on_save), &e);
    gtk_widget_add_accelerator(b, "clicked", acc, GDK_KEY_s, GDK_CONTROL_MASK, 0);
    add_button(bar, "다른 이름으로 저장", G_CALLBACK(on_save_as), &e);

    scroll = gtk_scrolled_window_new(NULL, NULL);
    view = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(view), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), view);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    e.status = gtk_label_new("새 파일");
    gtk_label_set_xalign(GTK_LABEL(e.status), 0);
    gtk_box_pack_start(GTK_BOX(vbox), e.status, FALSE, FALSE, 0);

    e.buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    g_signal_connect(e.buf, "modified-changed", G_CALLBACK(on_changed), &e);

    if (argc > 1)
        load_file(&e, argv[1]);
    update_title(&e);

    gtk_widget_show_all(e.win);
    gtk_widget_grab_focus(view);      /* 시작하면 바로 입력할 수 있게 */
    gtk_main();
    g_free(e.filename);
    return 0;
}
