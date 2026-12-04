CC = gcc
CFLAGS = -Wall -g
GTKFLAGS = $(shell pkg-config --cflags --libs gtk+-3.0)

PROGS = thread/thread_basic bounded_buffer/bounded_buffer hello_turn/hello_turn         socket/echo_server socket/echo_client chat/chat_server chat/chat_client         webserver/web_server webserver/cgi-bin/form.cgi
GUI = gtk/gtk_basic gtk/gtk_editor

all: $(PROGS)

gui: $(GUI)

thread/thread_basic: thread/thread_basic.c
	$(CC) $(CFLAGS) -o $@ $< -pthread

bounded_buffer/bounded_buffer: bounded_buffer/bounded_buffer.c
	$(CC) $(CFLAGS) -o $@ $< -pthread

hello_turn/hello_turn: hello_turn/hello_turn.c
	$(CC) $(CFLAGS) -o $@ $< -pthread

socket/%: socket/%.c
	$(CC) $(CFLAGS) -o $@ $<

chat/%: chat/%.c
	$(CC) $(CFLAGS) -o $@ $<

webserver/web_server: webserver/web_server.c
	$(CC) $(CFLAGS) -o $@ $<

webserver/cgi-bin/form.cgi: webserver/form.c
	mkdir -p webserver/cgi-bin
	$(CC) $(CFLAGS) -o $@ $<

gtk/%: gtk/%.c
	$(CC) $(CFLAGS) -o $@ $< $(GTKFLAGS)

clean:
	rm -f $(PROGS) $(GUI)

.PHONY: all gui clean
