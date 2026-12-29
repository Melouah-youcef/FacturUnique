/* ============================================================
 * facture_gui.c : FactureUnique, window version (GTK3)
 *
 * It uses the same functions as the terminal program (bill.c).
 * Four pages: 1) profile  2) invoices  3) details  4) result.
 * (GTK widgets are always written GtkWidget *, this is the way
 *  the library works: we only call its functions.)
 *
 * Build:
 *   gcc facture_gui.c bill.c -o facture_gui $(pkg-config --cflags --libs gtk+-3.0) -lm
 * ============================================================ */
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bill.h"

#define MAXKIDS 6
#define MAXENTRY 64

/* ---------- texts of the services ---------- */
char BADGE[SVC_COUNT][2] = { "E", "G", "W", "N", "H", "C", "I" };
char DESC[SVC_COUNT][60] = { "Usage in kWh", "Usage in m3", "Usage in m3 plus sewage",
    "Connection, speed and phone minutes", "Food, hygiene, cleaning", "School fees, supplies, activities",
    "Collection and treatment" };
char STEP[5][12] = { "Profile", "Customer", "Invoices", "Details", "Result" };
char TITLE[5][30] = { "Welcome", "Customer details", "Choose your invoices", "Enter your details", "Your unified invoice" };
char SUBTITLE[5][70] = { "Pick a profile to show the invoices that apply to you.",
    "Who is this invoice for, and for which period?",
    "Tick one or more invoices to combine into a single bill.",
    "Fill in the selected services only.",
    "Totals, each invoice on its own, and what is left of your income." };
char FACTORY_LABEL[10][30] = { "Dial 1 (night) - old index", "Dial 1 (night) - new index", "Dial 2 - old index",
    "Dial 2 - new index", "Dial 3 - old index", "Dial 3 - new index", "Reactive - old index",
    "Reactive - new index", "Subscribed power (kW)", "Power reached (kW)" };
char GAS_LABEL[6][40] = { "Gas - old index (m3)", "Gas - new index (m3)", "Altitude coefficient (bill: 0.880)",
    "Pressure/temperature coef. (bill: 1.069)", "PCS (bill: 9.45)", "DMD, maximum flow (bill: 2500)" };
char KID_LABEL[3][30] = { "School fees (DA)", "Supplies (DA)", "Activities and health (DA)" };

/* ---------- the style ---------- */
char *CSS =
    "window, scrolledwindow, viewport { background-color: #f3f2fa; }"
    ".rail { background-image: linear-gradient(180deg, #2a1a7a, #1b1250); padding: 24px 18px; }"
    ".logo { background-color: #5a3df0; color: #fff; border-radius: 12px; font-weight: bold; padding: 8px 10px; }"
    ".brand { color: #fff; font-weight: bold; font-size: 16px; }"
    ".brand-sub { color: #bdb6f5; font-size: 12px; }"
    ".step { color: #bdb6f5; padding: 10px 12px; border-radius: 12px; }"
    ".step-on { background-color: rgba(255,255,255,0.14); color: #fff; font-weight: bold; }"
    ".kicker { color: #5a3df0; font-size: 12px; font-weight: bold; letter-spacing: 2px; }"
    ".title { color: #1b1740; font-size: 26px; font-weight: bold; }"
    ".txt { color: #1b1740; }"
    ".bold { color: #1b1740; font-weight: bold; }"
    ".hint { color: #6a6791; font-size: 13px; }"
    ".head { color: #6a6791; font-size: 11px; font-weight: bold; padding: 10px 12px; background-color: #f3f2fa; }"
    ".tc { padding: 12px 12px; border-bottom: 1px solid #eeeaf8; }"
    ".tot { padding: 12px 12px; background-color: #f3f2fa; }"
    ".big { color: #5a3df0; font-size: 20px; font-weight: bold; }"
    ".err { color: #cf3f58; font-weight: bold; }"
    ".card { background-color: #fff; border: 1px solid #e3e0f3; border-radius: 16px; padding: 18px 20px; }"
    ".card-title { color: #1b1740; font-size: 16px; font-weight: bold; }"
    "button.profile { background-image: none; background-color: #fff; border: 2px solid #e3e0f3;"
    "                 border-radius: 20px; padding: 30px 24px; }"
    "button.profile:hover { border-color: #5a3df0; }"
    ".p-icon { background-color: #ebe7ff; color: #5a3df0; border-radius: 18px; font-size: 28px; padding: 12px 20px; }"
    ".p-name { color: #1b1740; font-size: 22px; font-weight: bold; }"
    ".p-go { color: #5a3df0; font-weight: bold; }"
    "checkbutton label { color: #1b1740; font-weight: bold; }"
    ".badge { color: #fff; border-radius: 12px; font-weight: bold; font-size: 16px; padding: 10px 14px; }"
    ".badge0 { background-color: #5a3df0; } .badge1 { background-color: #e0603c; }"
    ".badge2 { background-color: #2f7de1; } .badge3 { background-color: #0f9b78; }"
    ".badge4 { background-color: #d99a00; } .badge5 { background-color: #d6457f; }"
    ".badge6 { background-color: #6b7a99; }"
    "entry { background-image: none; background-color: #f8f7ff; color: #1b1740; border: 1.5px solid #e3e0f3;"
    "        border-radius: 10px; padding: 8px 12px; min-height: 22px; }"
    "entry:focus { border-color: #5a3df0; }"
    "entry.bad { border-color: #cf3f58; background-color: #fff3f5; }"
    "combobox button { background-image: none; background-color: #f8f7ff; color: #1b1740;"
    "                  border: 1.5px solid #e3e0f3; border-radius: 10px; padding: 8px 12px; }"
    "button.main { background-image: linear-gradient(135deg, #7a5cff, #5a3df0); color: #fff; border: none;"
    "              border-radius: 12px; padding: 11px 24px; font-weight: bold; }"
    "button.ghost { background-image: none; background-color: #fff; color: #1b1740; border: 1.5px solid #e3e0f3;"
    "               border-radius: 12px; padding: 11px 22px; font-weight: bold; }"
    "button.mini { background-image: none; background-color: transparent; color: #5a3df0;"
    "              border: 1.5px solid #5a3df0; border-radius: 10px; padding: 4px 12px; font-size: 12px; }"
    ".left { background-color: #fff; border: 1px solid #e3e0f3; border-radius: 16px; padding: 18px 22px; }"
    ".on-dark { color: #fff; font-weight: bold; }"
    ".left-val { color: #0f9b78; font-size: 24px; font-weight: bold; } .left-bad { color: #cf3f58; }"
    ".seg0 { background-color: #5a3df0; } .seg1 { background-color: #e0603c; } .seg2 { background-color: #2f7de1; }"
    ".seg3 { background-color: #0f9b78; } .seg4 { background-color: #d99a00; } .seg5 { background-color: #d6457f; }"
    ".seg6 { background-color: #6b7a99; }"
    ".fill-bar { background-color: #0f9b78; border-radius: 6px; } .fill-bad { background-color: #cf3f58; border-radius: 6px; }"
    ".rest-bar { background-color: #e3e0f3; border-radius: 6px; } .warn { color: #cf3f58; font-weight: bold; }";

/* ---------- the data of the program (global variables) ---------- */
double table[SVC_COUNT][NCOLS];        /* the invoice: one row per service */
char details[SVC_COUNT][80];
char client[64], account[16], date_from[16], date_to[16];
double salary_value, number;           /* number = the last number read by get_number */
int profile = PROFILE_HOME, page = 0, kids_n = 1, period_days = 30, entry_count = 0;
char message[200];

/* ---------- the widgets ---------- */
GtkWidget *window, *stack, *kicker, *title, *subtitle, *error_label, *result_box, *count_label;
GtkWidget *step_label[5], *history_button, *back_button, *next_button, *exit_button;
GtkWidget *save_button, *print_button;
GtkWidget *check[SVC_COUNT], *tick_card[SVC_COUNT], *card[SVC_COUNT];   /* tick_card: page 2, card: page 3 */
GtkWidget *box[SVC_COUNT][3];                                           /* the entries of each service */
GtkWidget *meter_wrap[3], *factory_box[10], *factory_wrap[10];       /* household meter / factory fields */
GtkWidget *desc_label[SVC_COUNT], *gas_meter_wrap[3], *gas_box[6], *gas_wrap[6], *tariff_box, *tariff_wrap;   /* factory gas, tariff choice */
GtkWidget *net_type, *net_speed, *kid_row[MAXKIDS], *kid_box[MAXKIDS][3];
GtkWidget *name_box, *account_box, *from_box, *to_box, *salary_box, *salary_label, *all_entries[MAXENTRY];

/* ---------- small helpers ---------- */
void add_class(GtkWidget *w, char name[]) { gtk_style_context_add_class(gtk_widget_get_style_context(w), name); }
void remove_class(GtkWidget *w, char name[]) { gtk_style_context_remove_class(gtk_widget_get_style_context(w), name); }
void pack(GtkWidget *container, GtkWidget *w) { gtk_box_pack_start(GTK_BOX(container), w, FALSE, FALSE, 0); }
GtkWidget *new_badge(int svc);                       /* defined further down */

GtkWidget *new_label(char text[], char style[], int right) {      /* a text with a style */
    GtkWidget *l = gtk_label_new(text);
    gtk_widget_set_halign(l, right ? GTK_ALIGN_END : GTK_ALIGN_START);
    add_class(l, style);
    return l;
}

GtkWidget *new_box(int gap, char style[]) {                       /* a vertical box */
    GtkWidget *b = gtk_box_new(GTK_ORIENTATION_VERTICAL, gap);
    if (style[0] != '\0') add_class(b, style);
    return b;
}

GtkWidget *new_button(char text[], char style[], GCallback function, gpointer data) {
    GtkWidget *b = gtk_button_new_with_label(text);
    add_class(b, style);
    g_signal_connect(b, "clicked", function, data);
    return b;
}

GtkWidget *scrolled(GtkWidget *content) {
    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sw), content);
    return sw;
}

/* A scrolled window for the result table: it keeps the height of the table. */
GtkWidget *table_scrolled(GtkWidget *content) {
    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(sw), TRUE);
    gtk_container_add(GTK_CONTAINER(sw), content);
    return sw;
}

void on_entry_changed(GtkWidget *entry, gpointer data) { remove_class(entry, "bad"); }

GtkWidget *new_entry(void) {
    GtkWidget *e = gtk_entry_new();
    gtk_widget_set_hexpand(e, TRUE);
    g_signal_connect(e, "changed", G_CALLBACK(on_entry_changed), NULL);
    all_entries[entry_count] = e;
    entry_count++;
    return e;
}

/* An entry with its label above it, placed in a row of three. Returns the whole field. */
GtkWidget *add_field(GtkWidget *body, GtkWidget **row, int *position, char text[], GtkWidget *w) {
    GtkWidget *field = new_box(5, "");
    pack(field, new_label(text, "hint", 0));
    pack(field, w);
    if (*position % 3 == 0) {
        *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
        gtk_box_set_homogeneous(GTK_BOX(*row), TRUE);
        pack(body, *row);
    }
    gtk_box_pack_start(GTK_BOX(*row), field, TRUE, TRUE, 0);
    *position = *position + 1;
    return field;
}

int is_selected(int svc) {
    return service_available(svc, profile) && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(check[svc]));
}

void clear_error(void) {
    int i;
    gtk_label_set_text(GTK_LABEL(error_label), "");
    for (i = 0; i < entry_count; i++) remove_class(all_entries[i], "bad");
}

/* Shows the text in `message`, marks the entry in red and returns 0. */
int fail(GtkWidget *entry) {
    gtk_label_set_text(GTK_LABEL(error_label), message);
    if (entry != NULL) {
        add_class(entry, "bad");
        gtk_widget_grab_focus(entry);
    }
    return 0;
}

/* ---------- reading the form ---------- */
/* Reads a number from an entry (0 to max). The number goes in the variable `number`. */
int get_number(GtkWidget *entry, char what[], double max, int whole) {
    char text[100], extra;
    double value;

    g_strlcpy(text, gtk_entry_get_text(GTK_ENTRY(entry)), 100);
    g_strstrip(text);
    if (text[0] == '\0') {
        sprintf(message, "%s is required.", what);
        return fail(entry);
    }
    if (sscanf(text, "%lf %c", &value, &extra) != 1) {
        sprintf(message, "%s must be a number (digits only, no letters).", what);
        return fail(entry);
    }
    if (value < 0 || value > max) {
        sprintf(message, "%s must be between 0 and %.0f.", what, max);
        return fail(entry);
    }
    if (whole && value != (int)value) {
        sprintf(message, "%s must be a whole number.", what);
        return fail(entry);
    }
    number = value;
    return 1;
}

/* Electricity, gas, water: previous index, previous usage, current index. */
int read_metered(int svc) {
    char what[100], name[20];
    double previous, current;

    service_name(svc, name);
    sprintf(what, "%s: previous index", name);
    if (!get_number(box[svc][0], what, 1e9, 0)) return 0;
    previous = number;
    sprintf(what, "%s: previous usage", name);
    if (!get_number(box[svc][1], what, 1e9, 0)) return 0;
    table[svc][COL_PREV_USAGE] = number;
    sprintf(what, "%s: current index", name);
    if (!get_number(box[svc][2], what, 1e9, 0)) return 0;
    current = number;
    if (current < previous) {
        sprintf(message, "%s: current index cannot be lower than the previous index (%.0f).", name, previous);
        return fail(box[svc][2]);
    }
    table[svc][COL_PREV_INDEX] = previous;
    table[svc][COL_CURR_INDEX] = current;
    table[svc][COL_USAGE] = current - previous;
    return 1;
}

/* Factory electricity (Tariff 41 or 43): 4 pairs of indexes and 2 powers. */
int read_factory(void) {
    double value[10], old_idx[4], new_idx[4];
    char what[100];
    int i, tariff = 41;

    if (gtk_combo_box_get_active(GTK_COMBO_BOX(tariff_box)) == 1) tariff = 43;

    for (i = 0; i < 10; i++) {
        sprintf(what, "Electricity: %s", FACTORY_LABEL[i]);
        if (!get_number(factory_box[i], what, i < 8 ? 1e9 : 100000, 0)) return 0;
        value[i] = number;
    }
    for (i = 0; i < 4; i++) {
        old_idx[i] = value[2 * i];
        new_idx[i] = value[2 * i + 1];
        if (new_idx[i] < old_idx[i]) {
            sprintf(message, "Electricity: %s cannot be lower than the old index (%.0f).",
                    FACTORY_LABEL[2 * i + 1], old_idx[i]);
            return fail(factory_box[2 * i + 1]);
        }
    }
    fill_factory_line(table, details, tariff, old_idx, new_idx, value[8], value[9], period_days);
    return 1;
}

/* Factory gas (Tariff 22): 2 indexes, 2 coefficients, PCS and DMD. */
int read_factory_gas(void) {
    double value[6];
    char what[100];
    int i;

    for (i = 0; i < 6; i++) {
        sprintf(what, "Gas: %s", GAS_LABEL[i]);
        if (!get_number(gas_box[i], what, i < 2 || i == 5 ? 1e9 : 100, 0)) return 0;
        value[i] = number;
    }
    if (value[1] < value[0]) {
        sprintf(message, "Gas: the new index cannot be lower than the old index (%.0f).", value[0]);
        return fail(gas_box[1]);
    }
    if (value[2] == 0 || value[3] == 0 || value[4] == 0) {
        sprintf(message, "Gas: the coefficients and the PCS must be greater than 0.");
        return fail(gas_box[value[2] == 0 ? 2 : (value[3] == 0 ? 3 : 4)]);
    }
    fill_factory_gas(table, details, value[0], value[1], value[2], value[3], value[4], value[5]);
    return 1;
}

int read_service(int svc) {
    double a, b, c;

    if (svc == SVC_GAS && profile == PROFILE_FACTORY)
        return read_factory_gas();

    if (svc == SVC_ELEC && profile == PROFILE_FACTORY)
        return read_factory();

    if (svc == SVC_ELEC || svc == SVC_GAS || svc == SVC_WATER) {
        if (!read_metered(svc)) return 0;
        if (svc == SVC_ELEC)  finish_line(table, svc, electricity_amount(table[svc][COL_USAGE]), vat_rate(svc, profile));
        if (svc == SVC_GAS)   finish_line(table, svc, gas_amount(table[svc][COL_USAGE]), vat_rate(svc, profile));
        if (svc == SVC_WATER) finish_line(table, svc, water_amount(table[svc][COL_USAGE]), vat_rate(svc, profile));
    }
    else if (svc == SVC_NET) {
        int type = gtk_combo_box_get_active(GTK_COMBO_BOX(net_type)) + 1;
        int speed = gtk_combo_box_get_active(GTK_COMBO_BOX(net_speed)) + 1;
        char label[30];

        if (!get_number(box[svc][0], "Internet/Phone: call minutes", 100000, 1)) return 0;
        finish_line(table, svc, net_amount(type, speed, (int)number), vat_rate(svc, profile));
        net_label(type, speed, label);
        sprintf(details[svc], "%s, %d call minutes", label, (int)number);
    }
    else if (svc == SVC_GOODS) {
        if (!get_number(box[svc][0], "Home goods: food", 1e9, 0)) return 0;
        a = number;
        if (!get_number(box[svc][1], "Home goods: hygiene and cleaning", 1e9, 0)) return 0;
        b = number;
        if (!get_number(box[svc][2], "Home goods: other purchases", 1e9, 0)) return 0;
        c = number;
        finish_line(table, svc, a + b + c, vat_rate(svc, profile));
    }
    else if (svc == SVC_KIDS) {
        int i, k;
        char what[100];
        double total = 0;

        for (i = 0; i < kids_n; i++) {
            for (k = 0; k < 3; k++) {
                sprintf(what, "Child %d: %s", i + 1, KID_LABEL[k]);
                if (!get_number(kid_box[i][k], what, 1e9, 0)) return 0;
                total = total + number;
            }
        }
        finish_line(table, svc, total, vat_rate(svc, profile));
    }
    else if (svc == SVC_WASTE) {
        if (!get_number(box[svc][0], "Industrial waste: weight collected", 1e9, 0)) return 0;
        a = number;
        if (!get_number(box[svc][1], "Industrial waste: number of pickups", 1000, 1)) return 0;
        finish_line(table, svc, waste_amount(a, (int)number), vat_rate(svc, profile));
    }
    return 1;
}

/* Reads and checks the customer page: name, account, period. */
int read_customer(void) {
    char text[100];

    g_strlcpy(text, gtk_entry_get_text(GTK_ENTRY(name_box)), 100);
    g_strstrip(text);
    if (!valid_name(text)) {
        sprintf(message, "Customer name: 2 to 40 letters (spaces, hyphens and apostrophes allowed).");
        return fail(name_box);
    }
    strcpy(client, text);

    g_strlcpy(text, gtk_entry_get_text(GTK_ENTRY(account_box)), 100);
    g_strstrip(text);
    if (!valid_account(text)) {
        sprintf(message, "Account number: 6 to 12 digits, no spaces or letters.");
        return fail(account_box);
    }
    strcpy(account, text);

    g_strlcpy(text, gtk_entry_get_text(GTK_ENTRY(from_box)), 100);
    g_strstrip(text);
    if (!valid_date(text)) {
        sprintf(message, "Period start: use DD/MM/YYYY with a real date (e.g. 01/10/2026).");
        return fail(from_box);
    }
    fix_date(text);
    strcpy(date_from, text);

    g_strlcpy(text, gtk_entry_get_text(GTK_ENTRY(to_box)), 100);
    g_strstrip(text);
    if (!valid_date(text)) {
        sprintf(message, "Period end: use DD/MM/YYYY with a real date (e.g. 31/10/2026).");
        return fail(to_box);
    }
    fix_date(text);
    strcpy(date_to, text);
    if (date_key(date_to) < date_key(date_from)) {
        sprintf(message, "The end of the period must not be before the start.");
        return fail(to_box);
    }
    period_days = days_between(date_from, date_to);
    return 1;
}

/* Reads and checks the whole form. Returns 1 if everything is correct. */
int collect(void) {
    char text[100];
    int s, c, position;

    for (s = 0; s < SVC_COUNT; s++) {                    /* empty invoice */
        for (c = 0; c < NCOLS; c++) table[s][c] = 0;
        details[s][0] = '\0';
    }
    salary_value = 0;

    if (!read_customer()) return 0;

    for (s = 0; s < SVC_COUNT; s++) {
        if (!is_selected(s)) continue;
        if (!read_service(s)) return 0;
        if ((s == SVC_ELEC || s == SVC_GAS) && profile == PROFILE_FACTORY) {      /* usage of the previous period */
            position = history_find(account, s);
            if (position >= 0) table[s][COL_PREV_USAGE] = history_usage(position);
        }
    }

    g_strlcpy(text, gtk_entry_get_text(GTK_ENTRY(salary_box)), 100);
    g_strstrip(text);
    if (text[0] != '\0') {                              /* the income is optional */
        if (!get_number(salary_box, profile == PROFILE_HOME ? "Monthly salary" : "Monthly budget", 1e10, 0))
            return 0;
        salary_value = number;
    }
    return 1;
}

/* Typing a known account number fills the previous index and usage. */
void on_account_changed(GtkWidget *entry, gpointer data) {
    char text[100], value[40];
    int s, position;

    g_strlcpy(text, gtk_entry_get_text(GTK_ENTRY(entry)), 100);
    g_strstrip(text);
    if (!valid_account(text)) return;
    for (s = 0; s < 3; s++) {                           /* electricity, gas, water */
        position = history_find(text, s);
        if (position < 0) continue;
        sprintf(value, "%.10g", history_index(position));
        gtk_entry_set_text(GTK_ENTRY(box[s][0]), value);
        sprintf(value, "%.10g", history_usage(position));
        gtk_entry_set_text(GTK_ENTRY(box[s][1]), value);
    }
}

/* ---------- the result page ---------- */
void destroy_child(GtkWidget *w, gpointer data) { gtk_widget_destroy(w); }

/* One service on its own, in a small window. */
void on_service_invoice(GtkWidget *button, gpointer data) {
    int svc = GPOINTER_TO_INT(data);
    char name[20], text[700], line[120], unit[10];
    double rate = vat_rate(svc, profile);
    GtkWidget *dialog;

    service_name(svc, name);
    strcpy(unit, svc == SVC_ELEC ? "kWh" : "m3");
    sprintf(text, "Customer: %s\nAccount: %s\nPeriod: %s to %s\n", client, account, date_from, date_to);
    if (details[svc][0] != '\0') {
        sprintf(line, "Details: %s\n", details[svc]);
        strcat(text, line);
    }
    if (is_metered(svc)) {
        sprintf(line, "\nPrevious index: %.2f %s\nCurrent index: %.2f %s\n", table[svc][COL_PREV_INDEX], unit,
                table[svc][COL_CURR_INDEX], unit);
        strcat(text, line);
        sprintf(line, "Current usage: %.2f %s\nPrevious usage: %.2f %s\n", table[svc][COL_USAGE], unit,
                table[svc][COL_PREV_USAGE], unit);
        strcat(text, line);
    }
    sprintf(line, "\nAmount excl. VAT: %.2f DA\n", table[svc][COL_HT]);
    strcat(text, line);
    if (rate > 0) sprintf(line, "VAT %.0f%%: %.2f DA\n", rate * 100, table[svc][COL_VAT]);
    else          sprintf(line, "VAT: not applicable\n");
    strcat(text, line);
    if (table[svc][COL_EXTRA] > 0) {
        sprintf(line, "Other taxes: %.2f DA\n", table[svc][COL_EXTRA]);
        strcat(text, line);
    }
    sprintf(line, "Amount incl. VAT: %.2f DA", table[svc][COL_TTC]);
    strcat(text, line);

    dialog = gtk_message_dialog_new(GTK_WINDOW(window), GTK_DIALOG_MODAL, GTK_MESSAGE_INFO,
                                    GTK_BUTTONS_CLOSE, "Invoice: %s", name);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s", text);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* A line with a text on the left and a value on the right. */
void pair(GtkWidget *parent, char left[], char right[], char style[]) {
    GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(line), new_label(left, style, 0), TRUE, TRUE, 0);
    pack(line, new_label(right, style, 1));
    pack(parent, line);
}

/* A coloured block: part of the bar, or the dot of the legend. */
GtkWidget *block(char style[], int width) {
    GtkWidget *b = new_box(0, style);
    gtk_widget_set_size_request(b, width, 14);
    gtk_widget_set_valign(b, GTK_ALIGN_CENTER);
    return b;
}

/* One cell of a table. */
void cell(GtkWidget *grid, int column, int row, char text[], char style[]) {
    GtkWidget *l = new_label(text, style, column > 0);
    if (strcmp(style, "head") != 0) add_class(l, row < 0 ? "tot" : "tc");
    gtk_grid_attach(GTK_GRID(grid), l, column, row < 0 ? -row : row, 1, 1);
}

/* The result page: the unified invoice as a table, the shares and the analysis, what is left. */
void fill_result(void) {
    char head[10][20] = { "Service", "Previous\nindex", "Current\nindex", "Current\nusage", "Previous\nusage",
                          "Amount\nexcl. VAT", "VAT", "Other\ntaxes", "Amount\nincl. VAT", "Share" };
    char text[1500], name[20], style[12];
    double total_ht = 0, total_vat = 0, total_extra = 0, total_ttc = 0, share;
    int s, c, row = 1;
    GtkWidget *info, *grid, *table_card, *two, *shares, *bar, *line, *after, *value, *note;

    gtk_container_foreach(GTK_CONTAINER(result_box), destroy_child, NULL);
    for (s = 0; s < SVC_COUNT; s++) {
        if (table[s][COL_USED] == 0) continue;
        total_ht = total_ht + table[s][COL_HT];
        total_vat = total_vat + table[s][COL_VAT];
        total_extra = total_extra + table[s][COL_EXTRA];
        total_ttc = total_ttc + table[s][COL_TTC];
    }
    if (total_ttc <= 0) total_ttc = 1;

    sprintf(text, "Customer: %s      Account: %s\nPeriod: %s to %s      Profile: %s", client, account,
            date_from, date_to, profile == PROFILE_HOME ? "Household" : "Factory");
    info = new_box(0, "card");
    pack(info, new_label(text, "txt", 0));
    pack(result_box, info);

    grid = gtk_grid_new();                                   /* the table */
    gtk_grid_set_column_spacing(GTK_GRID(grid), 0);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 0);
    for (c = 0; c < 10; c++) cell(grid, c, 0, head[c], "head");
    for (s = 0; s < SVC_COUNT; s++) {
        if (table[s][COL_USED] == 0) continue;
        service_name(s, name);
        sprintf(style, "seg%d", s);
        line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);   /* coloured dot + name */
        add_class(line, "tc");
        pack(line, block(style, 12));
        pack(line, new_label(name, "bold", 0));
        gtk_grid_attach(GTK_GRID(grid), line, 0, row, 1, 1);
        for (c = 1; c <= 4; c++) {
            if (is_metered(s)) sprintf(text, "%.0f", table[s][c]);
            else               strcpy(text, "-");
            cell(grid, c, row, text, "txt");
        }
        sprintf(text, "%.2f", table[s][COL_HT]);  cell(grid, 5, row, text, "txt");
        sprintf(text, "%.2f", table[s][COL_VAT]); cell(grid, 6, row, text, "txt");
        if (table[s][COL_EXTRA] > 0) sprintf(text, "%.2f", table[s][COL_EXTRA]);
        else                         strcpy(text, "-");
        cell(grid, 7, row, text, "txt");
        sprintf(text, "%.2f", table[s][COL_TTC]); cell(grid, 8, row, text, "bold");
        sprintf(text, "%.1f%%", table[s][COL_TTC] * 100 / total_ttc); cell(grid, 9, row, text, "txt");
        line = new_button("View invoice", "mini", G_CALLBACK(on_service_invoice), GINT_TO_POINTER(s));
        gtk_widget_set_valign(line, GTK_ALIGN_CENTER);
        gtk_grid_attach(GTK_GRID(grid), line, 10, row, 1, 1);
        row++;
    }
    cell(grid, 0, -row, "TOTAL", "bold");
    sprintf(text, "%.2f", total_ht);  cell(grid, 5, -row, text, "bold");
    sprintf(text, "%.2f", total_vat); cell(grid, 6, -row, text, "bold");
    sprintf(text, "%.2f", total_extra); cell(grid, 7, -row, text, "bold");
    sprintf(text, "%.2f", total_ttc); cell(grid, 8, -row, text, "big");
    cell(grid, 9, -row, "100%", "bold");

    for (c = 1; c <= 4; c++) cell(grid, c, -row, "", "txt");
    cell(grid, 10, -row, "", "txt");
    table_card = new_box(10, "card");
    pack(table_card, new_label("Unified invoice", "card-title", 0));
    gtk_box_pack_start(GTK_BOX(table_card), table_scrolled(grid), FALSE, FALSE, 0);
    pack(result_box, table_card);

    two = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    shares = new_box(10, "card");                            /* left: bar, legend, analysis */
    pack(shares, new_label("Share of each invoice", "card-title", 0));
    bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    for (s = 0; s < SVC_COUNT; s++) {
        if (table[s][COL_USED] == 0) continue;
        sprintf(style, "seg%d", s);
        pack(bar, block(style, (int)(table[s][COL_TTC] * 420 / total_ttc) + 2));
    }
    pack(shares, bar);
    for (s = 0; s < SVC_COUNT; s++) {                        /* the legend */
        if (table[s][COL_USED] == 0) continue;
        service_name(s, name);
        sprintf(style, "seg%d", s);
        sprintf(text, "%s  %.1f%%", name, table[s][COL_TTC] * 100 / total_ttc);
        line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        pack(line, block(style, 12));
        pack(line, new_label(text, "hint", 0));
        pack(shares, line);
    }
    analysis(table, salary_value, text);                     /* percentages and warnings, line by line */
    pack(shares, new_label("Analysis", "card-title", 0));
    for (c = 0, s = 0; text[s] != '\0'; s++) {              /* one label per line of the analysis */
        if (text[s] == '\n') {
            char one[200];
            strncpy(one, text + c, s - c);
            one[s - c] = '\0';
            note = new_label(one, strncmp(one, "WARNING", 7) == 0 ? "warn" : "txt", 0);
            gtk_label_set_line_wrap(GTK_LABEL(note), TRUE);
            pack(shares, note);
            c = s + 1;
        }
    }
    gtk_box_pack_start(GTK_BOX(two), shares, TRUE, TRUE, 0);

    if (salary_value > 0) {                                  /* right: what is left of the income */
        after = new_box(6, "left");
        gtk_widget_set_size_request(after, 340, -1);
        share = total_ttc * 100 / salary_value;
        pack(after, new_label("AFTER PAYMENT", "hint", 0));
        if (salary_value >= total_ttc) sprintf(text, "%.2f DA left", salary_value - total_ttc);
        else                           sprintf(text, "%.2f DA over budget", total_ttc - salary_value);
        value = new_label(text, "left-val", 0);
        if (salary_value < total_ttc) add_class(value, "left-bad");
        pack(after, value);
        line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);   /* the part of the income taken by the invoices */
        pack(line, block(salary_value < total_ttc ? "fill-bad" : "fill-bar", (int)(share > 100 ? 300 : share * 3) + 1));
        pack(line, block("rest-bar", (int)(share > 100 ? 1 : (100 - share) * 3) + 1));
        pack(after, line);
        sprintf(text, "%.2f DA", salary_value);
        pair(after, profile == PROFILE_HOME ? "Monthly salary" : "Monthly budget", text, "txt");
        sprintf(text, "%.2f DA", total_ttc);
        pair(after, "Total to pay", text, "txt");
        sprintf(text, "%.1f%%", share);
        pair(after, "Share of your income", text, "txt");
        pack(two, after);
    }
    pack(result_box, two);

    strcpy(text, "Amounts in DA. VAT: 9% electricity, gas, water; 19% phone, internet, waste and factory "
                 "electricity and gas. Home goods and children: no VAT.");
    for (s = 0; s < SVC_COUNT; s++) {
        if (table[s][COL_USED] == 1 && details[s][0] != '\0') {
            service_name(s, name);
            strcat(text, "\n");
            strcat(text, name);
            strcat(text, ": ");
            strcat(text, details[s]);
        }
    }
    note = new_label(text, "hint", 0);
    gtk_label_set_line_wrap(GTK_LABEL(note), TRUE);
    pack(result_box, note);
    gtk_widget_show_all(result_box);
}

/* The history button: the saved invoices in a table, the newest first. */
void on_history(GtkWidget *button, gpointer data) {
    char cells[MAX_ROWS][HIST_COLS][30], text[30];
    int rows = load_invoices(cells, MAX_ROWS), r, c;
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Invoice history", GTK_WINDOW(window), GTK_DIALOG_MODAL,
                                                    "Close", GTK_RESPONSE_CLOSE, NULL);
    GtkWidget *grid = gtk_grid_new(), *box_in_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));

    gtk_grid_set_column_spacing(GTK_GRID(grid), 18);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    for (c = 0; c < HIST_COLS; c++) {
        history_head(c, text);
        cell(grid, c, 0, text, "head");
    }
    for (r = 0; r < rows; r++)
        for (c = 0; c < HIST_COLS; c++)
            cell(grid, c, r + 1, cells[rows - 1 - r][c], c == HIST_COLS - 1 ? "bold" : "txt");
    if (rows == 0) cell(grid, 0, 1, "No saved invoice yet.", "hint");

    gtk_widget_set_size_request(dialog, 1100, 520);
    gtk_box_pack_start(GTK_BOX(box_in_dialog), scrolled(grid), TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* A small message window. */
void show_message(char heading[], char text[]) {
    GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(window), GTK_DIALOG_MODAL, GTK_MESSAGE_INFO,
                                               GTK_BUTTONS_CLOSE, "%s", heading);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s", text);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* Writes the unified invoice in a text file named after the account and the end date. 1 = saved. */
int write_invoice_file(char path[]) {
    invoice_file_name(account, date_to, path);
    return export_invoice(path, profile, client, account, date_from, date_to, table, details, salary_value);
}

/* Save button: the invoice goes in the program folder. */
void on_save(GtkWidget *button, gpointer data) {
    char path[80], text[200];

    if (write_invoice_file(path)) {
        sprintf(text, "The invoice was saved in the program folder as:\n%s", path);
        show_message("Invoice saved", text);
    }
    else
        show_message("Cannot save", "The file could not be created. Check that the folder can be written.");
}

/* Print button: saves the file, then opens it so that it can be printed (Ctrl+P). */
void on_print(GtkWidget *button, gpointer data) {
    char path[80], command[120], text[200];

    if (!write_invoice_file(path)) {
        show_message("Cannot print", "The file could not be created. Check that the folder can be written.");
        return;
    }
    sprintf(command, "xdg-open %s > /dev/null 2>&1", path);
    if (system(command) != 0) {
        sprintf(text, "The invoice was saved as %s, but no program could open it. Open it by hand and print it.", path);
        show_message("Cannot open the file", text);
    }
}

/* ---------- moving between the pages ---------- */
void update_count(void) {
    char text[60];
    int s, n = 0;

    for (s = 0; s < SVC_COUNT; s++)
        if (is_selected(s)) n++;
    if (n == 0)      strcpy(text, "No invoice selected");
    else if (n == 1) strcpy(text, "1 invoice selected");
    else             sprintf(text, "%d invoices selected", n);
    gtk_label_set_text(GTK_LABEL(count_label), text);
}

void go_page(int n) {
    char next_text[5][20] = { "", "Continue", "Continue", "Generate invoice", "New invoice" };
    char text[40];
    int i;

    page = n;
    sprintf(text, "p%d", n);
    gtk_stack_set_visible_child_name(GTK_STACK(stack), text);
    sprintf(text, "STEP %d OF 5", n + 1);
    gtk_label_set_text(GTK_LABEL(kicker), text);
    gtk_label_set_text(GTK_LABEL(title), TITLE[n]);
    gtk_label_set_text(GTK_LABEL(subtitle), SUBTITLE[n]);
    gtk_button_set_label(GTK_BUTTON(next_button), next_text[n]);
    gtk_button_set_label(GTK_BUTTON(back_button), n == 4 ? "Edit" : "Back");
    gtk_widget_set_visible(back_button, n > 0);
    gtk_widget_set_visible(next_button, n > 0);
    gtk_widget_set_visible(exit_button, n == 4);
    gtk_widget_set_visible(save_button, n == 4);
    gtk_widget_set_visible(print_button, n == 4);
    for (i = 0; i < 5; i++) {
        remove_class(step_label[i], "step-on");
        if (i == n) add_class(step_label[i], "step-on");
    }
    clear_error();

    if (n == 2) {
        for (i = 0; i < SVC_COUNT; i++)
            gtk_widget_set_visible(tick_card[i], service_available(i, profile));
        update_count();
    }
    else if (n == 3) {
        on_account_changed(account_box, NULL);                /* previous index and usage of a known account */
        for (i = 0; i < SVC_COUNT; i++) gtk_widget_set_visible(card[i], is_selected(i));
        for (i = 0; i < 10; i++) gtk_widget_set_visible(factory_wrap[i], profile == PROFILE_FACTORY);
        for (i = 0; i < 6; i++) gtk_widget_set_visible(gas_wrap[i], profile == PROFILE_FACTORY);
        gtk_widget_set_visible(tariff_wrap, profile == PROFILE_FACTORY);
        gtk_label_set_text(GTK_LABEL(desc_label[SVC_ELEC]), profile == PROFILE_FACTORY ? "Usage in kWh - Tariff 41 or 43" : DESC[SVC_ELEC]);
        gtk_label_set_text(GTK_LABEL(desc_label[SVC_GAS]), profile == PROFILE_FACTORY ? "Usage in m3 - Tariff 22" : DESC[SVC_GAS]);
        for (i = 0; i < 3; i++) {
            gtk_widget_set_visible(meter_wrap[i], profile == PROFILE_HOME);
            gtk_widget_set_visible(gas_meter_wrap[i], profile == PROFILE_HOME);
        }
        gtk_label_set_text(GTK_LABEL(salary_label), profile == PROFILE_HOME ? "Monthly salary (DA), optional"
                                                                            : "Monthly budget (DA), optional");
    }
    else if (n == 4) {
        fill_result();
    }
}

void on_profile(GtkWidget *button, gpointer data) {
    int s;
    profile = GPOINTER_TO_INT(data);
    for (s = 0; s < SVC_COUNT; s++)
        if (!service_available(s, profile)) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check[s]), FALSE);
    go_page(1);
}

void on_check_toggled(GtkWidget *button, gpointer data) { update_count(); }

void on_next(GtkWidget *button, gpointer data) {
    int s, i, n = 0;

    if (page == 1) {
        if (read_customer()) go_page(2);
    }
    else if (page == 2) {
        for (s = 0; s < SVC_COUNT; s++)
            if (is_selected(s)) n++;
        if (n == 0) gtk_label_set_text(GTK_LABEL(error_label), "Tick at least one invoice to continue.");
        else        go_page(3);
    }
    else if (page == 3) {
        if (!collect()) return;
        for (s = 0; s < SVC_COUNT; s++)                  /* keep index and usage for the next invoice */
            if (table[s][COL_USED] == 1 && is_metered(s))
                history_set(account, s, table[s][COL_CURR_INDEX], table[s][COL_USAGE]);
        save_history();
        save_invoice(profile, client, account, date_from, date_to, table);
        go_page(4);
    }
    else {                                               /* new invoice: clear everything */
        for (i = 0; i < entry_count; i++) gtk_entry_set_text(GTK_ENTRY(all_entries[i]), "");
        for (s = 0; s < SVC_COUNT; s++) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check[s]), FALSE);
        for (i = 1; i < MAXKIDS; i++) gtk_widget_set_visible(kid_row[i], FALSE);
        gtk_combo_box_set_active(GTK_COMBO_BOX(net_type), 0);
        gtk_combo_box_set_active(GTK_COMBO_BOX(net_speed), 0);
        gtk_combo_box_set_active(GTK_COMBO_BOX(tariff_box), 0);
        kids_n = 1;
        go_page(0);
    }
}

void on_back(GtkWidget *button, gpointer data) { go_page(page - 1); }
void on_quit(GtkWidget *button, gpointer data) { gtk_main_quit(); }

void on_add_kid(GtkWidget *button, gpointer data) {
    if (kids_n < MAXKIDS) {
        gtk_widget_set_visible(kid_row[kids_n], TRUE);
        kids_n++;
    }
}

void on_remove_kid(GtkWidget *button, gpointer data) {
    int k;
    if (kids_n > 1) {
        kids_n--;
        for (k = 0; k < 3; k++) gtk_entry_set_text(GTK_ENTRY(kid_box[kids_n][k]), "");
        gtk_widget_set_visible(kid_row[kids_n], FALSE);
    }
}

/* ---------- building the pages ---------- */
GtkWidget *new_badge(int svc) {
    char style[10];
    GtkWidget *b = new_label(BADGE[svc], "badge", 0);
    sprintf(style, "badge%d", svc);
    add_class(b, style);
    gtk_widget_set_valign(b, GTK_ALIGN_CENTER);
    return b;
}

/* The list of speeds depends on the connection: ADSL has 3 speeds, Fibre has 7. */
void on_net_type_changed(GtkWidget *combo, gpointer data) {
    int type = gtk_combo_box_get_active(GTK_COMBO_BOX(net_type)) + 1, k;
    char text[20];

    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(net_speed));
    for (k = 1; k <= net_speed_count(type); k++) {
        net_speed_text(type, k, text);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(net_speed), text);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(net_speed), 0);
}

GtkWidget *build_profile_page(void) {
    char names[2][12] = { "Household", "Factory" };
    char icons[2][8] = { "\xF0\x9F\x8F\xA0", "\xF0\x9F\x8F\xAD" };                 /* house, factory */
    char lists[2][120] = {
        "\xE2\x80\xA2  Electricity, gas and water\n\xE2\x80\xA2  ADSL or Fibre internet\n"
        "\xE2\x80\xA2  Groceries and children's expenses",
        "\xE2\x80\xA2  Electricity: Tariff 41 or 43\n\xE2\x80\xA2  Gas: Tariff 22\n"
        "\xE2\x80\xA2  Industrial waste collection" };
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24), *button, *col;
    int p;

    gtk_box_set_homogeneous(GTK_BOX(row), TRUE);
    gtk_widget_set_valign(row, GTK_ALIGN_CENTER);
    for (p = 0; p < 2; p++) {
        button = gtk_button_new();
        col = new_box(12, "");
        add_class(button, "profile");
        pack(col, new_label(icons[p], "p-icon", 0));
        pack(col, new_label(names[p], "p-name", 0));
        pack(col, new_label(lists[p], "hint", 0));
        pack(col, new_label("Choose  \xE2\x86\x92", "p-go", 0));
        gtk_container_add(GTK_CONTAINER(button), col);
        g_signal_connect(button, "clicked", G_CALLBACK(on_profile), GINT_TO_POINTER(p + 1));
        gtk_box_pack_start(GTK_BOX(row), button, TRUE, TRUE, 0);
    }
    return scrolled(row);
}

GtkWidget *build_services_page(void) {
    GtkWidget *col = new_box(14, ""), *line, *text;
    char name[20];
    int s;

    count_label = new_label("", "hint", 0);
    pack(col, count_label);
    for (s = 0; s < SVC_COUNT; s++) {                    /* one white card per invoice, with a check box */
        service_name(s, name);
        line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
        add_class(line, "card");
        text = new_box(3, "");
        check[s] = gtk_check_button_new_with_label(name);
        g_signal_connect(check[s], "toggled", G_CALLBACK(on_check_toggled), NULL);
        pack(text, check[s]);
        pack(text, new_label(DESC[s], "hint", 0));
        pack(line, new_badge(s));
        pack(line, text);
        tick_card[s] = line;
        pack(col, line);
    }
    return scrolled(col);
}

/* The calendar button: pick a date and write it in the entry (DD/MM/YYYY). */
void on_calendar(GtkWidget *button, gpointer data) {
    GtkWidget *target = GPOINTER_TO_INT(data) == 0 ? from_box : to_box;
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Pick a date", GTK_WINDOW(window), GTK_DIALOG_MODAL,
                                                    "Cancel", GTK_RESPONSE_CANCEL, "OK", GTK_RESPONSE_OK, NULL);
    GtkWidget *calendar = gtk_calendar_new();
    guint year, month, day;
    char text[20];

    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), calendar, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK) {
        gtk_calendar_get_date(GTK_CALENDAR(calendar), &year, &month, &day);
        sprintf(text, "%02u/%02u/%04u", day, month + 1, year);
        gtk_entry_set_text(GTK_ENTRY(target), text);
    }
    gtk_widget_destroy(dialog);
}

/* An entry followed by the calendar button. */
GtkWidget *date_field(GtkWidget *entry, int which) {
    GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(line), entry, TRUE, TRUE, 0);
    pack(line, new_button("\xF0\x9F\x93\x85", "mini", G_CALLBACK(on_calendar), GINT_TO_POINTER(which)));
    return line;
}

GtkWidget *build_customer_page(void) {
    GtkWidget *col = new_box(14, ""), *customer = new_box(12, "card"), *row = NULL;
    int k = 0;

    pack(customer, new_label("Customer", "card-title", 0));
    name_box = new_entry();  account_box = new_entry();  from_box = new_entry();  to_box = new_entry();
    g_signal_connect(account_box, "changed", G_CALLBACK(on_account_changed), NULL);
    add_field(customer, &row, &k, "Customer name", name_box);
    add_field(customer, &row, &k, "Account number (6 to 12 digits)", account_box);
    k = 0;
    add_field(customer, &row, &k, "Period start (DD/MM/YYYY)", date_field(from_box, 0));
    add_field(customer, &row, &k, "Period end (DD/MM/YYYY)", date_field(to_box, 1));
    pack(customer, new_label("Previous index and usage fill in automatically when the account has a history.",
                             "hint", 0));
    pack(col, customer);
    return scrolled(col);
}

GtkWidget *build_details_page(void) {
    char text[60], names[3][20] = { "Previous index", "Previous usage", "Current index" };
    GtkWidget *col = new_box(14, ""), *row = NULL;
    GtkWidget *head, *title_box, *body, *income, *buttons;
    int s, i, k;

    /* one card per service (shown only when the service is ticked) */
    for (s = 0; s < SVC_COUNT; s++) {
        char name[20], unit[10];
        GtkWidget *service_card = new_box(14, "card");

        service_name(s, name);
        head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
        title_box = new_box(2, "");
        pack(title_box, new_label(name, "card-title", 0));
        desc_label[s] = new_label(DESC[s], "hint", 0);
        pack(title_box, desc_label[s]);
        pack(head, new_badge(s));
        pack(head, title_box);
        body = new_box(12, "");
        pack(service_card, head);
        pack(service_card, body);
        k = 0;

        if (is_metered(s)) {                                         /* electricity, gas, water */
            strcpy(unit, s == SVC_ELEC ? "kWh" : "m3");
            for (i = 0; i < 3; i++) {
                sprintf(text, "%s (%s)", names[i], unit);
                box[s][i] = new_entry();
                GtkWidget *field = add_field(body, &row, &k, text, box[s][i]);
                if (s == SVC_ELEC) meter_wrap[i] = field;            /* household only */
                if (s == SVC_GAS) gas_meter_wrap[i] = field;
            }
        }
        if (s == SVC_GAS) {                                          /* factory: Tariff 22 */
            for (i = 0; i < 6; i++) {
                gas_box[i] = new_entry();
                gas_wrap[i] = add_field(body, &row, &k, GAS_LABEL[i], gas_box[i]);
            }
        }
        if (s == SVC_ELEC) {                                         /* factory: Tariff 41 or 43 */
            tariff_box = gtk_combo_box_text_new();
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(tariff_box), "Tariff 41");
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(tariff_box), "Tariff 43");
            gtk_combo_box_set_active(GTK_COMBO_BOX(tariff_box), 0);
            tariff_wrap = add_field(body, &row, &k, "Tariff", tariff_box);
            for (i = 0; i < 10; i++) {
                factory_box[i] = new_entry();
                factory_wrap[i] = add_field(body, &row, &k, FACTORY_LABEL[i], factory_box[i]);
            }
        }
        if (s == SVC_NET) {
            net_type = gtk_combo_box_text_new();
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(net_type), "ADSL");
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(net_type), "Fibre");
            gtk_combo_box_set_active(GTK_COMBO_BOX(net_type), 0);
            net_speed = gtk_combo_box_text_new();
            g_signal_connect(net_type, "changed", G_CALLBACK(on_net_type_changed), NULL);
            on_net_type_changed(net_type, NULL);                 /* fills the list of speeds */
            box[s][0] = new_entry();
            add_field(body, &row, &k, "Connection", net_type);
            add_field(body, &row, &k, "Speed", net_speed);
            add_field(body, &row, &k, "Call minutes", box[s][0]);
        }
        if (s == SVC_GOODS) {
            char goods[3][30] = { "Food (DA)", "Hygiene and cleaning (DA)", "Other purchases (DA)" };
            for (i = 0; i < 3; i++) {
                box[s][i] = new_entry();
                add_field(body, &row, &k, goods[i], box[s][i]);
            }
        }
        if (s == SVC_WASTE) {
            box[s][0] = new_entry();
            box[s][1] = new_entry();
            add_field(body, &row, &k, "Weight collected (kg)", box[s][0]);
            add_field(body, &row, &k, "Number of pickups", box[s][1]);
        }
        if (s == SVC_KIDS) {
            for (i = 0; i < MAXKIDS; i++) {                          /* one row of 3 boxes per child */
                int kk = 0;
                kid_row[i] = new_box(6, "");
                sprintf(text, "Child %d", i + 1);
                pack(kid_row[i], new_label(text, "hint", 0));
                for (k = 0; k < 3; k++) {
                    kid_box[i][k] = new_entry();
                    add_field(kid_row[i], &row, &kk, KID_LABEL[k], kid_box[i][k]);
                }
                pack(body, kid_row[i]);
            }
            buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
            pack(buttons, new_button("Add a child", "mini", G_CALLBACK(on_add_kid), NULL));
            pack(buttons, new_button("Remove last", "mini", G_CALLBACK(on_remove_kid), NULL));
            pack(body, buttons);
        }
        card[s] = service_card;
        pack(col, service_card);
    }

    /* income card */
    income = new_box(12, "card");
    pack(income, new_label("Your income", "card-title", 0));
    salary_label = new_label("", "hint", 0);
    salary_box = new_entry();
    pack(income, salary_label);
    pack(income, salary_box);
    pack(col, income);
    return scrolled(col);
}

int main(int argc, char *argv[]) {
    GtkWidget *root, *rail, *column, *bar, *page_widget[5];
    GtkCssProvider *provider;
    char text[40];
    int i;

    gtk_init(&argc, &argv);
    load_history();

    provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider, CSS, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "FactureUnique");
    gtk_window_set_default_size(GTK_WINDOW(window), 1180, 780);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(window), root);

    rail = new_box(10, "rail");                                      /* left bar */
    gtk_widget_set_size_request(rail, 250, -1);
    pack(rail, new_label("FU", "logo", 0));
    pack(rail, new_label("FactureUnique", "brand", 0));
    pack(rail, new_label("All your bills in one", "brand-sub", 0));
    for (i = 0; i < 5; i++) {
        sprintf(text, "%d   %s", i + 1, STEP[i]);
        step_label[i] = new_label(text, "step", 0);
        pack(rail, step_label[i]);
    }
    gtk_widget_set_margin_top(step_label[0], 24);
    gtk_box_pack_start(GTK_BOX(root), rail, FALSE, FALSE, 0);

    column = new_box(10, "");                                        /* main column */
    gtk_widget_set_margin_start(column, 28);
    gtk_widget_set_margin_end(column, 28);
    gtk_widget_set_margin_top(column, 22);
    gtk_box_pack_start(GTK_BOX(root), column, TRUE, TRUE, 0);
    kicker = new_label("", "kicker", 0);
    title = new_label("", "title", 0);
    subtitle = new_label("", "hint", 0);
    pack(column, kicker);
    pack(column, title);
    pack(column, subtitle);

    result_box = new_box(14, "");
    page_widget[0] = build_profile_page();
    page_widget[1] = build_customer_page();
    page_widget[2] = build_services_page();
    page_widget[3] = build_details_page();
    page_widget[4] = scrolled(result_box);
    stack = gtk_stack_new();
    for (i = 0; i < 5; i++) {
        sprintf(text, "p%d", i);
        gtk_stack_add_named(GTK_STACK(stack), page_widget[i], text);
    }
    gtk_box_pack_start(GTK_BOX(column), stack, TRUE, TRUE, 0);
    error_label = new_label("", "err", 0);
    gtk_label_set_line_wrap(GTK_LABEL(error_label), TRUE);
    pack(column, error_label);

    bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);               /* buttons */
    back_button = new_button("Back", "ghost", G_CALLBACK(on_back), NULL);
    exit_button = new_button("Exit", "ghost", G_CALLBACK(on_quit), NULL);
    history_button = new_button("History", "ghost", G_CALLBACK(on_history), NULL);
    save_button = new_button("Save as .txt", "ghost", G_CALLBACK(on_save), NULL);
    print_button = new_button("Print", "ghost", G_CALLBACK(on_print), NULL);
    next_button = new_button("Continue", "main", G_CALLBACK(on_next), NULL);
    pack(bar, back_button);
    gtk_box_pack_end(GTK_BOX(bar), next_button, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), exit_button, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), history_button, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), print_button, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), save_button, FALSE, FALSE, 0);
    pack(column, bar);

    gtk_widget_show_all(window);
    for (i = 1; i < MAXKIDS; i++) gtk_widget_set_visible(kid_row[i], FALSE);   /* after show_all */
    go_page(0);
    gtk_main();
    return 0;
}
