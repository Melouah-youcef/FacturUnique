# make        -> terminal version  (./billing)
# make gui    -> GTK3 window       (./facture_gui)   needs libgtk-3-dev
# make clean  -> remove the programs

CFLAGS = -Wall -Wextra

billing: main.c bill.c bill.h
	gcc $(CFLAGS) main.c bill.c -o billing -lm

gui: facture_gui.c bill.c bill.h
	gcc facture_gui.c bill.c -o facture_gui $$(pkg-config --cflags --libs gtk+-3.0) -lm

clean:
	rm -f billing facture_gui
