/* ============================================================
 * main.c : the terminal program (questions, calls, display)
 * Build:  gcc -Wall -Wextra main.c bill.c -o billing -lm
 *
 * The invoice is a table:  table[service][column]
 * (the columns are named in bill.h: COL_HT, COL_VAT ...)
 * ============================================================ */
#include <stdio.h>
#include <string.h>
#include "bill.h"

/* Asks the indexes of a metered service (electricity, gas, water).
 * The previous index and usage can come from the history file. */
void ask_metered(double table[][NCOLS], char account[], int svc) {
    char prompt[100], unit[10];
    int position = history_find(account, svc);
    int use_history = 0;

    if (svc == SVC_ELEC)
        strcpy(unit, "kWh");
    else
        strcpy(unit, "m3");

    table[svc][COL_USED] = 1;
    if (position >= 0) {
        printf("  History: previous index = %.2f %s, previous usage = %.2f %s\n",
               history_index(position), unit, history_usage(position), unit);
        use_history = read_yes_no("  Use these values? (y/n)");
    }
    if (use_history == 1) {
        table[svc][COL_PREV_INDEX] = history_index(position);
        table[svc][COL_PREV_USAGE] = history_usage(position);
    } else {
        sprintf(prompt, "  Previous index (%s)", unit);
        table[svc][COL_PREV_INDEX] = read_double(prompt, 0, 1e9);
        sprintf(prompt, "  Usage in the previous period (%s)", unit);
        table[svc][COL_PREV_USAGE] = read_double(prompt, 0, 1e9);
    }
    sprintf(prompt, "  Current index (%s)", unit);
    /* the current index can never be lower than the previous one */
    table[svc][COL_CURR_INDEX] = read_double(prompt, table[svc][COL_PREV_INDEX], 1e9);
    table[svc][COL_USAGE] = table[svc][COL_CURR_INDEX] - table[svc][COL_PREV_INDEX];
}

/* Factory electricity: 3 dials + the reactive meter (old and new index). */
void ask_factory_elec(double table[][NCOLS], char details[][80], char account[], int days) {
    char names[4][20] = { "Dial 1 (night)", "Dial 2", "Dial 3", "Reactive" };
    char prompt[100];
    double old_idx[4], new_idx[4], power_sub, power_max;
    int i, position, tariff;

    tariff = 41;
    if (read_int("  Tariff (1 = Tariff 41, 2 = Tariff 43)", 1, 2) == 2)
        tariff = 43;

    for (i = 0; i < 4; i++) {
        sprintf(prompt, "  %s - OLD index", names[i]);
        old_idx[i] = read_double(prompt, 0, 1e9);
        sprintf(prompt, "  %s - NEW index", names[i]);
        new_idx[i] = read_double(prompt, old_idx[i], 1e9);
    }
    power_sub = read_double("  Subscribed power (kW)", 0, 100000);
    power_max = read_double("  Power reached (kW)", 0, 100000);
    fill_factory_line(table, details, tariff, old_idx, new_idx, power_sub, power_max, days);

    position = history_find(account, SVC_ELEC);
    if (position >= 0)
        table[SVC_ELEC][COL_PREV_USAGE] = history_usage(position);
}

/* Factory gas (Tariff 22): old and new index, coefficients, PCS and DMD. */
void ask_factory_gas(double table[][NCOLS], char details[][80], char account[]) {
    double old_index, new_index, coef_alt, coef_press, pcs, dmd;
    int position;

    old_index = read_double("  Gas OLD index (m3)", 0, 1e9);
    new_index = read_double("  Gas NEW index (m3)", old_index, 1e9);
    coef_alt = read_double("  Altitude coefficient (bill: 0.880)", 0.1, 5);
    coef_press = read_double("  Pressure/temperature coefficient (bill: 1.069)", 0.1, 5);
    pcs = read_double("  PCS (bill: 9.45)", 0.1, 100);
    dmd = read_double("  DMD, maximum flow (bill: 2500)", 0, 1e7);
    fill_factory_gas(table, details, old_index, new_index, coef_alt, coef_press, pcs, dmd);

    position = history_find(account, SVC_GAS);
    if (position >= 0)
        table[SVC_GAS][COL_PREV_USAGE] = history_usage(position);
}

/* After the unified invoice, the user may print one service on its own. */
void offer_separate(int profile, char client[], char account[], char from[], char to[],
                    double table[][NCOLS], char details[][80]) {
    int list[SVC_COUNT];
    int s, count, choice;
    char name[20];

    while (read_yes_no("\nPrint a separate invoice for one service? (y/n)") == 1) {
        count = 0;
        printf("Services on this invoice:\n");
        for (s = 0; s < SVC_COUNT; s++) {
            if (table[s][COL_USED] == 1) {
                list[count] = s;
                count++;
                service_name(s, name);
                printf("  %d. %s\n", count, name);
            }
        }
        choice = read_int("Service number (0 to cancel)", 0, count);
        if (choice > 0)
            print_service_invoice(profile, client, account, from, to, list[choice - 1], table, details);
    }
}

/* One complete invoice: questions, calculations, display. */
void run_invoice(void) {
    double table[SVC_COUNT][NCOLS];       /* the invoice */
    char details[SVC_COUNT][80];          /* a short text for some services */
    int chosen[SVC_COUNT];
    char client[64], account[16], from[16], to[16], name[20], question[100];
    int profile, days, s, c;
    double salary;

    /* start with an empty invoice */
    for (s = 0; s < SVC_COUNT; s++) {
        for (c = 0; c < NCOLS; c++)
            table[s][c] = 0;
        details[s][0] = '\0';
        chosen[s] = 0;
    }

    printf("\n=== NEW INVOICE ===\n");
    profile = read_int("Profile (1 = Household, 2 = Factory)", 1, 2);
    read_name("Customer name", client);
    read_account("Account number (6 to 12 digits)", account);
    read_date("Period start (DD/MM/YYYY)", from);
    read_date("Period end   (DD/MM/YYYY)", to);
    while (date_key(to) < date_key(from)) {
        printf("  The end of the period must not be before the start.\n");
        read_date("Period end   (DD/MM/YYYY)", to);
    }
    days = days_between(from, to);

    /* which invoices? one question per available service */
    printf("\nWhich invoices do you want?\n");
    c = 0;
    for (s = 0; s < SVC_COUNT; s++) {
        if (service_available(s, profile) == 1) {
            service_name(s, name);
            sprintf(question, "  %s? (y/n)", name);
            chosen[s] = read_yes_no(question);
            c = c + chosen[s];
        }
    }
    if (c == 0) {
        printf("No invoice selected.\n");
        return;
    }

    for (s = 0; s < SVC_COUNT; s++) {
        if (chosen[s] == 0)
            continue;
        service_name(s, name);
        printf("\n--- %s ---\n", name);

        if (s == SVC_ELEC && profile == PROFILE_FACTORY) {
            ask_factory_elec(table, details, account, days);
        }
        else if (s == SVC_ELEC) {
            ask_metered(table, account, s);
            finish_line(table, s, electricity_amount(table[s][COL_USAGE]), vat_rate(s, profile));
        }
        else if (s == SVC_GAS && profile == PROFILE_FACTORY) {
            ask_factory_gas(table, details, account);
        }
        else if (s == SVC_GAS) {
            ask_metered(table, account, s);
            finish_line(table, s, gas_amount(table[s][COL_USAGE]), vat_rate(s, profile));
        }
        else if (s == SVC_WATER) {
            ask_metered(table, account, s);
            finish_line(table, s, water_amount(table[s][COL_USAGE]), vat_rate(s, profile));
        }
        else if (s == SVC_NET) {
            int type = read_int("  Connection (1 = ADSL, 2 = Fibre)", 1, 2);
            int speed, k, minutes;
            char label[30], text[20];

            for (k = 1; k <= net_speed_count(type); k++) {         /* the speeds of this connection */
                net_speed_text(type, k, text);
                printf("    %d = %s\n", k, text);
            }
            speed = read_int("  Speed", 1, net_speed_count(type));
            minutes = read_int("  Call minutes in the period", 0, 100000);

            finish_line(table, s, net_amount(type, speed, minutes), vat_rate(s, profile));
            net_label(type, speed, label);
            sprintf(details[s], "%s, %d call minutes", label, minutes);
        }
        else if (s == SVC_GOODS) {
            double food = read_double("  Food (DA)", 0, 1e9);
            double hygiene = read_double("  Hygiene and cleaning (DA)", 0, 1e9);
            double other = read_double("  Other purchases (DA)", 0, 1e9);

            finish_line(table, s, food + hygiene + other, vat_rate(s, profile));
        }
        else if (s == SVC_KIDS) {
            int kids = read_int("  Number of children", 0, 20);
            double total = 0;
            int i;

            for (i = 1; i <= kids; i++) {
                printf("  Child %d\n", i);
                total = total + read_double("    School fees (DA)", 0, 1e9);
                total = total + read_double("    Supplies (DA)", 0, 1e9);
                total = total + read_double("    Activities and health (DA)", 0, 1e9);
            }
            finish_line(table, s, total, vat_rate(s, profile));
        }
        else if (s == SVC_WASTE) {
            double kg = read_double("  Weight collected (kg)", 0, 1e9);
            int pickups = read_int("  Number of pickups", 0, 1000);

            finish_line(table, s, waste_amount(kg, pickups), vat_rate(s, profile));
        }
    }

    if (profile == PROFILE_HOME)
        salary = read_double("\nMonthly salary in DA (0 to skip)", 0, 1e10);
    else
        salary = read_double("\nMonthly budget in DA (0 to skip)", 0, 1e10);

    print_invoice(profile, client, account, from, to, table, details, salary);
    save_invoice(profile, client, account, from, to, table);
    printf("Invoice saved in %s\n", INVOICE_FILE);

    /* keep the last index and usage of this account for the next invoice */
    for (s = 0; s < SVC_COUNT; s++)
        if (table[s][COL_USED] == 1 && is_metered(s))
            history_set(account, s, table[s][COL_CURR_INDEX], table[s][COL_USAGE]);
    save_history();
    printf("Account history saved.\n");

    offer_separate(profile, client, account, from, to, table, details);
}

/* The saved invoices, as a table. */
void show_history(void) {
    char cells[MAX_ROWS][HIST_COLS][30], text[20];
    int rows = load_invoices(cells, MAX_ROWS), r, c;

    if (rows == 0) {
        printf("No saved invoice yet.\n");
        return;
    }
    printf("\n");
    for (c = 0; c < HIST_COLS; c++) {
        history_head(c, text);
        printf("%-14.14s ", text);
    }
    printf("\n");
    for (r = rows - 1; r >= 0; r--) {                      /* the newest first */
        for (c = 0; c < HIST_COLS; c++)
            printf("%-14.14s ", cells[r][c]);
        printf("\n");
    }
}

int main(void) {
    int choice;

    load_history();
    printf("====== FACTUREUNIQUE ======\n");
    do {
        printf("\n1. New invoice\n");
        printf("2. Invoice history\n");
        printf("0. Exit\n");
        choice = read_int("Your choice", 0, 2);
        if (choice == 1)
            run_invoice();
        if (choice == 2)
            show_history();
    } while (choice != 0);
    printf("Goodbye.\n");
    return 0;
}
