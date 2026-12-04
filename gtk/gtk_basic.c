/* GTK+3 기본 위젯 연습: 창, 레이블, 입력칸, 버튼, 시그널 연결
 * 빌드: gcc gtk_basic.c -o gtk_basic $(pkg-config --cflags --libs gtk+-3.0) */
#include <gtk/gtk.h>

static int clicks = 0;

struct widgets {
    GtkWidget *entry;
    GtkWidget *label;
};

/* "인사" 버튼: 입력칸의 이름을 읽어 레이블에 보여 준다 */
static void on_hello(GtkWidget *button, gpointer data)
{
    struct widgets *w = data;
    const char *name = gtk_entry_get_text(GTK_ENTRY(w->entry));
    char msg[256];

    (void)button;
    clicks++;
    if (name[0] == '\0')
        name = "이름 없음";
    g_snprintf(msg, sizeof(msg), "안녕하세요, %s 님 (버튼 %d번 누름)", name, clicks);
    gtk_label_set_text(GTK_LABEL(w->label), msg);
}

int main(int argc, char *argv[])
{
    GtkWidget *win, *box, *button, *quit;
    struct widgets w;

    gtk_init(&argc, &argv);

    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "GTK 기본 위젯");
    gtk_window_set_default_size(GTK_WINDOW(win), 360, 160);
    gtk_container_set_border_width(GTK_CONTAINER(win), 10);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_add(GTK_CONTAINER(win), box);

    w.entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(w.entry), "이름을 입력하세요");
    w.label = gtk_label_new("버튼을 눌러 보세요");
    button = gtk_button_new_with_label("인사");
    quit = gtk_button_new_with_label("종료");

    gtk_box_pack_start(GTK_BOX(box), w.entry, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), button, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), w.label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), quit, FALSE, FALSE, 0);

    g_signal_connect(button, "clicked", G_CALLBACK(on_hello), &w);
    g_signal_connect(w.entry, "activate", G_CALLBACK(on_hello), &w);   /* 엔터 */
    g_signal_connect_swapped(quit, "clicked", G_CALLBACK(gtk_widget_destroy), win);

    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
