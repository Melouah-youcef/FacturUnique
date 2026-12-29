/* ============================================================
 * bill.c : the code of the FactureUnique library
 *
 *   1. Services                names and availability
 *   2. Calculations            one block per team member
 *   3. Helpers                 rounding, VAT, one invoice row
 *   4. Validated input         numbers, names, dates, yes/no
 *   5. History file            last index of each account
 *   6. Invoice display         the formatted tables
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "bill.h"

/* ================================================================== */
/*  1. Services                                                       */
/* ================================================================== */
static char NAMES[SVC_COUNT][20] = {
    "Electricity", "Gas", "Water", "Internet/Phone", "Home goods", "Children", "Ind. waste"
};

void service_name(int svc, char text[]) {
    strcpy(text, NAMES[svc]);
}

int service_available(int svc, int profile) {
    if (profile == PROFILE_HOME)
        return svc != SVC_WASTE;                       /* a household has no industrial waste */
    /* a factory has only electricity, gas and industrial waste */
    return svc == SVC_ELEC || svc == SVC_GAS || svc == SVC_WASTE;
}

int is_metered(int svc) {
    return svc == SVC_ELEC || svc == SVC_GAS || svc == SVC_WATER;
}

/* ================================================================== */
/*  2. Calculations (amount BEFORE VAT, fixed fees included)          */
/* ================================================================== */

/* ---------- ELECTRICITY - written by Firas ---------- */
/* Input  : kwh_elec = consumption in kWh (current - previous index)
 * Output : amount before tax (progressive tariff + fixed fee)       */
double electricity_amount(double kwh_elec)
{
    double cost_elec;   /* will store the consumption cost */

    if (kwh_elec <= TIER_1_LIMIT_ELEC)
    {
        /* Case 1: 0 to 100 kWh -> everything at 2 DA */
        cost_elec = kwh_elec * PRICE_TIER_1_ELEC;
    }
    else if (kwh_elec <= TIER_2_LIMIT_ELEC)
    {
        /* Case 2: 101 to 300 kWh
         * first 100 kWh at 2 DA + the rest at 4 DA */
        cost_elec = TIER_1_LIMIT_ELEC * PRICE_TIER_1_ELEC
                  + (kwh_elec - TIER_1_LIMIT_ELEC) * PRICE_TIER_2_ELEC;
    }
    else
    {
        /* Case 3: above 300 kWh
         * first 100 at 2 DA + next 200 at 4 DA + the rest at 6 DA */
        cost_elec = TIER_1_LIMIT_ELEC * PRICE_TIER_1_ELEC
                  + (TIER_2_LIMIT_ELEC - TIER_1_LIMIT_ELEC) * PRICE_TIER_2_ELEC
                  + (kwh_elec - TIER_2_LIMIT_ELEC) * PRICE_TIER_3_ELEC;
    }

    /* Add the fixed fee and send the result back */
    return cost_elec + FIXED_FEE_ELEC;
}

/* ---------- GAS - written by Sarina ---------- */
/* Computes the gas amount before tax (HT) with the 3 tiers. */
double gas_amount(double consumption) {
    double amount = 0.0;

    if (consumption <= GAS_MAX_T1) {
        /* Case 1: 0 to 100 m3 */
        amount = consumption * GAS_PRICE_T1;
    }
    else if (consumption <= GAS_MAX_T2) {
        /* Case 2: 101 to 300 m3 */
        amount = (GAS_MAX_T1 * GAS_PRICE_T1) +
                 ((consumption - GAS_MAX_T1) * GAS_PRICE_T2);
    }
    else {
        /* Case 3: above 300 m3 */
        amount = (GAS_MAX_T1 * GAS_PRICE_T1) +
                 ((GAS_MAX_T2 - GAS_MAX_T1) * GAS_PRICE_T2) +
                 ((consumption - GAS_MAX_T2) * GAS_PRICE_T3);
    }
    return amount + GAS_FIXED_FEE;
}

/* ---------- WATER - written by the water member ---------- */
/* Water amount before tax: progressive tiers + sanitation + fixed fee. */
double water_amount(double consumption) {
    double waterCost, sanitationFee;

    if (consumption <= WATER_MAX_T1) {
        waterCost = consumption * WATER_PRICE_T1;
    }
    else if (consumption <= WATER_MAX_T2) {
        waterCost = (WATER_MAX_T1 * WATER_PRICE_T1) +
                    ((consumption - WATER_MAX_T1) * WATER_PRICE_T2);
    }
    else {
        waterCost = (WATER_MAX_T1 * WATER_PRICE_T1) +
                    ((WATER_MAX_T2 - WATER_MAX_T1) * WATER_PRICE_T2) +
                    ((consumption - WATER_MAX_T2) * WATER_PRICE_T3);
    }
    sanitationFee = waterCost * WATER_SANITATION;
    return waterCost + sanitationFee + WATER_FIXED_FEE;
}

/* ---------- INTERNET + PHONE ---------- */
/* Telephone: the subscription includes the free minutes, then each extra minute. */
double phone_amount(int minutes) {
    if (minutes <= PHONE_FREE_MIN)
        return PHONE_SUB;
    return PHONE_SUB + (minutes - PHONE_FREE_MIN) * PHONE_PER_MIN;
}

/* Internet. ADSL: speed 1 to 3 = 4, 8, 20 Mbps (Annex A).
 * Fibre: speed 1 to 7 = 60, 120, 240, 480, 600 Mbps, 1 Gbps, 1.5 Gbps. */
double internet_amount(int type, int speed) {
    double adsl[3] = { INET_4MBPS, INET_8MBPS, INET_20MBPS };
    double fibre[7] = { FIBRE_60MBPS, FIBRE_120MBPS, FIBRE_240MBPS, FIBRE_480MBPS, FIBRE_600MBPS,
                        FIBRE_1GBPS, FIBRE_1_5GBPS };

    if (speed < 1 || speed > net_speed_count(type))
        return 0.0;                                  /* never happens: the input is checked */
    if (type == NET_FIBRE)
        return fibre[speed - 1];
    return adsl[speed - 1];
}

double net_amount(int type, int speed, int minutes) {
    return phone_amount(minutes) + internet_amount(type, speed);
}

int net_speed_count(int type) {
    if (type == NET_FIBRE)
        return 7;
    return 3;
}

/* Writes the speed in text[]: "8 Mbps", "1 Gbps". */
void net_speed_text(int type, int speed, char text[]) {
    int adsl[3] = { 4, 8, 20 };
    int fibre[5] = { 60, 120, 240, 480, 600 };

    if (type == NET_ADSL)
        sprintf(text, "%d Mbps", adsl[speed - 1]);
    else if (speed <= 5)
        sprintf(text, "%d Mbps", fibre[speed - 1]);
    else if (speed == 6)
        strcpy(text, "1 Gbps");
    else
        strcpy(text, "1.5 Gbps");
}

/* Writes a text such as "Fibre 120 Mbps" in text[]. */
void net_label(int type, int speed, char text[]) {
    char mbps[20];

    net_speed_text(type, speed, mbps);
    sprintf(text, "%s %s", type == NET_FIBRE ? "Fibre" : "ADSL", mbps);
}

/* ---------- INDUSTRIAL WASTE (extra service) ---------- */
double waste_amount(double kg, int pickups) {
    return kg * WASTE_PER_KG + pickups * WASTE_PER_PICKUP;
}

/* ---------- FACTORY ELECTRICITY (real Sonelgaz bill, Tariff 43) ----------
 * old_idx[] and new_idx[] hold the indexes of: dial 1 (night), dial 2, dial 3, reactive. */

/* Active energy of the night (dial 1) = reading + line losses + no-load losses */
static double night_kwh(double old_idx[], double new_idx[], int days) {
    double d1 = new_idx[0] - old_idx[0];
    return round2(d1 + round2(d1 * PEC_ACTIVE) + round2(PAV_ACTIVE_KW * HOURS_DIAL_1 * days));
}

/* Active energy of the day (dials 2 and 3) */
static double day_kwh(double old_idx[], double new_idx[], int days) {
    double d2 = new_idx[1] - old_idx[1];
    double d3 = new_idx[2] - old_idx[2];
    return round2(d2 + round2(d2 * PEC_ACTIVE) + round2(PAV_ACTIVE_KW * HOURS_DIAL_2 * days)
                + d3 + round2(d3 * PEC_ACTIVE) + round2(PAV_ACTIVE_KW * HOURS_DIAL_3 * days));
}

double factory_active_kwh(double old_idx[], double new_idx[], int days) {
    return night_kwh(old_idx, new_idx, days) + day_kwh(old_idx, new_idx, days);
}

/* tg(phi) = reactive energy / active energy */
double factory_tg(double old_idx[], double new_idx[], int days) {
    double react = new_idx[3] - old_idx[3];
    double reactive = round2(react + react * PEC_REACTIVE + PAV_REACT_KVAR * 24.0 * days);
    double active = factory_active_kwh(old_idx, new_idx, days);

    if (active <= 0)
        return 0.0;
    return reactive / active;
}

/* Amount before VAT: energy + power factor penalty + powers + fixed premium */
double factory_elec_amount(double old_idx[], double new_idx[], double power_sub_kw,
                           double power_max_kw, int days) {
    double active = factory_active_kwh(old_idx, new_idx, days);
    double tg = factory_tg(old_idx, new_idx, days);
    double penalty_kwh = 0.0;

    if (tg > PF_LIMIT)                                  /* bad power factor: penalty */
        penalty_kwh = round2(active * (tg - PF_LIMIT));

    return round2(round2(night_kwh(old_idx, new_idx, days) * PRICE_NIGHT)
                + round2(day_kwh(old_idx, new_idx, days) * PRICE_DAY)
                + round2(penalty_kwh * PF_PRICE)
                + round2(power_sub_kw * POWER_SUB_RATE)
                + round2(power_max_kw * POWER_MAX_RATE)
                + FIXED_PREMIUM);
}

/* Taxes that are not part of the VAT base: housing tax + energy tax */
double factory_other_taxes(double active_kwh) {
    return round2(HOUSING_TAX + round2(active_kwh * ENERGY_TAX));
}

/* ---------- FACTORY ELECTRICITY, Tariff 41 ----------
 * Same arrays: dial 1, dial 2, dial 3, reactive. Each dial has its own price.
 * Bonus (or penalty) = (0.5 x active - reactive) x price: positive = bonus, subtracted. */
double factory41_amount(double old_idx[], double new_idx[], double power_sub_kw, double power_max_kw) {
    double d1 = new_idx[0] - old_idx[0];
    double d2 = new_idx[1] - old_idx[1];
    double d3 = new_idx[2] - old_idx[2];
    double react = new_idx[3] - old_idx[3];
    double active = d1 + d2 + d3;
    double bonus = round2((PF_LIMIT * active - react) * PF41_PRICE);

    return round2(round2(d1 * PRICE41_DIAL_1) + round2(d2 * PRICE41_DIAL_2) + round2(d3 * PRICE41_DIAL_3)
                - bonus
                + round2(power_sub_kw * POWER41_SUB_RATE)
                + round2(power_max_kw * POWER41_MAX_RATE)
                + FIXED_PREMIUM_41);
}

/* ---------- FACTORY GAS, Tariff 22 ---------- */
/* Energy in thermies = volume x altitude coefficient x pressure coefficient x PCS */
double factory_gas_th(double volume, double coef_alt, double coef_press, double pcs) {
    return round2(volume * coef_alt * coef_press * pcs);
}

/* Amount before VAT = energy + DMD + fixed fees */
double factory_gas_amount(double volume, double coef_alt, double coef_press, double pcs, double dmd) {
    return round2(round2(factory_gas_th(volume, coef_alt, coef_press, pcs) * GAS22_PRICE_TH)
                + round2(dmd * GAS22_DMD_RATE) + GAS22_FIXED);
}

/* ================================================================== */
/*  3. Helpers                                                        */
/* ================================================================== */

/* Rounds an amount to the nearest centime. */
double round2(double x) {
    return floor(x * 100.0 + 0.5) / 100.0;
}

/* VAT of an amount before tax; the rate is a decimal (0.09 = 9 %). */
double compute_vat(double amount, double rate) {
    return round2(amount * rate);
}

/* VAT rate of each service. Home goods and children: no VAT. */
double vat_rate(int svc, int profile) {
    if (svc == SVC_ELEC) {
        if (profile == PROFILE_FACTORY)
            return VAT_FACTORY_ELEC;
        return VAT_RATE_ELEC;
    }
    if (svc == SVC_GAS) {
        if (profile == PROFILE_FACTORY)
            return GAS22_VAT_RATE;
        return GAS_VAT_RATE;
    }
    if (svc == SVC_WATER) return WATER_VAT_RATE;
    if (svc == SVC_NET)   return NET_VAT_RATE;
    if (svc == SVC_WASTE) return WASTE_VAT_RATE;
    return 0.0;
}

/* Fills the amounts of one row of the invoice table from the amount before VAT. */
void finish_line(double table[][NCOLS], int svc, double ht, double rate) {
    table[svc][COL_USED]  = 1;
    table[svc][COL_HT]    = round2(ht);
    table[svc][COL_VAT]   = compute_vat(table[svc][COL_HT], rate);
    table[svc][COL_EXTRA] = 0.0;
    table[svc][COL_TTC]   = table[svc][COL_HT] + table[svc][COL_VAT];
}

/* Fills the electricity row of a factory (tariff 41 or 43). */
void fill_factory_line(double table[][NCOLS], char details[][80], int tariff, double old_idx[],
                       double new_idx[], double power_sub_kw, double power_max_kw, int days) {
    double active, tg, react;

    if (tariff == 41) {
        active = (new_idx[0] - old_idx[0]) + (new_idx[1] - old_idx[1]) + (new_idx[2] - old_idx[2]);
        react = new_idx[3] - old_idx[3];
        finish_line(table, SVC_ELEC, factory41_amount(old_idx, new_idx, power_sub_kw, power_max_kw),
                    VAT_FACTORY_ELEC);
        table[SVC_ELEC][COL_EXTRA] = HOUSING_TAX;               /* only the housing tax */
        tg = 0.0;
        if (active > 0) tg = react / active;
        sprintf(details[SVC_ELEC], "Tariff 41, active %.0f kWh, tg phi %.2f%%", active, tg * 100);
    }
    else {
        active = factory_active_kwh(old_idx, new_idx, days);
        tg = factory_tg(old_idx, new_idx, days);
        finish_line(table, SVC_ELEC, factory_elec_amount(old_idx, new_idx, power_sub_kw, power_max_kw, days),
                    VAT_FACTORY_ELEC);
        table[SVC_ELEC][COL_EXTRA] = factory_other_taxes(active);
        sprintf(details[SVC_ELEC], "Tariff 43, %d days, active %.2f kWh, tg phi %.2f%%", days, active, tg * 100);
    }
    table[SVC_ELEC][COL_PREV_INDEX] = old_idx[0] + old_idx[1] + old_idx[2];
    table[SVC_ELEC][COL_CURR_INDEX] = new_idx[0] + new_idx[1] + new_idx[2];
    table[SVC_ELEC][COL_USAGE] = table[SVC_ELEC][COL_CURR_INDEX] - table[SVC_ELEC][COL_PREV_INDEX];
    table[SVC_ELEC][COL_TTC] = round2(table[SVC_ELEC][COL_HT] + table[SVC_ELEC][COL_VAT]
                                      + table[SVC_ELEC][COL_EXTRA]);
}

/* Fills the gas row of a factory (Tariff 22). */
void fill_factory_gas(double table[][NCOLS], char details[][80], double old_index, double new_index,
                      double coef_alt, double coef_press, double pcs, double dmd) {
    double volume = new_index - old_index;

    finish_line(table, SVC_GAS, factory_gas_amount(volume, coef_alt, coef_press, pcs, dmd), GAS22_VAT_RATE);
    table[SVC_GAS][COL_PREV_INDEX] = old_index;
    table[SVC_GAS][COL_CURR_INDEX] = new_index;
    table[SVC_GAS][COL_USAGE] = volume;
    sprintf(details[SVC_GAS], "Tariff 22, %.2f th, DMD %.0f", factory_gas_th(volume, coef_alt, coef_press, pcs), dmd);
}

/* ================================================================== */
/*  4. Validated input                                                */
/* ================================================================== */

/* Reads one line of text. At the end of the input the program stops. */
void read_line(char line[], int size) {
    int i, c;

    if (fgets(line, size, stdin) == NULL) {
        printf("\nEnd of input. Goodbye.\n");
        exit(0);
    }
    for (i = 0; line[i] != '\0'; i++) {
        if (line[i] == '\n' || line[i] == '\r') {
            line[i] = '\0';
            return;
        }
    }
    /* no end of line found: the text was too long, throw the rest away */
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

/* Removes the spaces at the start and at the end of a text. */
static void trim(char text[]) {
    int start = 0, end, i;

    while (text[start] == ' ' || text[start] == '\t')
        start++;
    for (i = 0; text[start + i] != '\0'; i++)
        text[i] = text[start + i];
    text[i] = '\0';
    end = strlen(text) - 1;
    while (end >= 0 && (text[end] == ' ' || text[end] == '\t')) {
        text[end] = '\0';
        end--;
    }
}

/* A whole number between min and max; asks again until it is correct. */
int read_int(char prompt[], int min, int max) {
    char line[100], extra;
    int value;

    while (1) {
        printf("%s: ", prompt);
        read_line(line, 100);
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max)
            return value;
        printf("  Invalid value: enter a whole number between %d and %d.\n", min, max);
    }
}

/* A number between min and max (letters and symbols are refused). */
double read_double(char prompt[], double min, double max) {
    char line[100], extra;
    double value;

    while (1) {
        printf("%s: ", prompt);
        read_line(line, 100);
        if (sscanf(line, "%lf %c", &value, &extra) == 1 && value >= min && value <= max)
            return value;
        if (max >= 1e8)
            printf("  Invalid value: enter a number greater than or equal to %.2f.\n", min);
        else
            printf("  Invalid value: enter a number between %.2f and %.2f.\n", min, max);
    }
}

/* A name: 2 to 40 characters, letters, spaces, hyphens and apostrophes only. */
int valid_name(char name[]) {
    int i, letters = 0, n = strlen(name);

    if (n < 2 || n > 40)
        return 0;
    for (i = 0; i < n; i++) {
        unsigned char c = name[i];
        if (isalpha(c) || c >= 128)                     /* accented letters too */
            letters++;
        else if (c != ' ' && c != '-' && c != '\'')
            return 0;
    }
    return letters >= 2;
}

void read_name(char prompt[], char name[]) {
    char line[100];

    while (1) {
        printf("%s: ", prompt);
        read_line(line, 100);
        trim(line);
        if (valid_name(line)) {
            strcpy(name, line);
            return;
        }
        printf("  Invalid name: 2 to 40 letters (spaces, hyphens and apostrophes allowed).\n");
    }
}

/* An account number: 6 to 12 digits. */
int valid_account(char account[]) {
    int i, n = strlen(account);

    if (n < 6 || n > 12)
        return 0;
    for (i = 0; i < n; i++)
        if (!isdigit((unsigned char)account[i]))
            return 0;
    return 1;
}

void read_account(char prompt[], char account[]) {
    char line[100];

    while (1) {
        printf("%s: ", prompt);
        read_line(line, 100);
        trim(line);
        if (valid_account(line)) {
            strcpy(account, line);
            return;
        }
        printf("  Invalid account number: 6 to 12 digits, no spaces.\n");
    }
}

/* ---------- dates (written DD/MM/YYYY) ---------- */
static int is_leap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int days_in_month(int month, int year) {
    int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month == 2 && is_leap(year))
        return 29;
    return days[month - 1];
}

int valid_date(char date[]) {
    int d, m, y;
    char extra;

    if (sscanf(date, "%d/%d/%d %c", &d, &m, &y, &extra) != 3)
        return 0;
    if (y < 2000 || y > 2100 || m < 1 || m > 12)
        return 0;
    return d >= 1 && d <= days_in_month(m, y);
}

int date_key(char date[]) {
    int d, m, y;
    sscanf(date, "%d/%d/%d", &d, &m, &y);
    return y * 10000 + m * 100 + d;
}

/* Rewrites a valid date in the same form: 1/2/2026 becomes 01/02/2026. */
void fix_date(char date[]) {
    int d, m, y;
    sscanf(date, "%d/%d/%d", &d, &m, &y);
    sprintf(date, "%02d/%02d/%04d", d, m, y);
}

void read_date(char prompt[], char date[]) {
    char line[100];

    while (1) {
        printf("%s: ", prompt);
        read_line(line, 100);
        if (valid_date(line)) {
            fix_date(line);
            strcpy(date, line);
            return;
        }
        printf("  Invalid date: use DD/MM/YYYY with a real date (e.g. 31/10/2026).\n");
    }
}

/* Number of days between two valid dates, the first and the last day included. */
static long day_number(int d, int m, int y) {
    long n = 0;
    int year, month;

    for (year = 2000; year < y; year++)
        n = n + (is_leap(year) ? 366 : 365);
    for (month = 1; month < m; month++)
        n = n + days_in_month(month, y);
    return n + d;
}

int days_between(char from[], char to[]) {
    int d1, m1, y1, d2, m2, y2;

    sscanf(from, "%d/%d/%d", &d1, &m1, &y1);
    sscanf(to, "%d/%d/%d", &d2, &m2, &y2);
    return (int)(day_number(d2, m2, y2) - day_number(d1, m1, y1)) + 1;
}

int read_yes_no(char prompt[]) {
    char line[100];

    while (1) {
        printf("%s: ", prompt);
        read_line(line, 100);
        trim(line);
        if (line[0] == 'y' || line[0] == 'Y')
            return 1;
        if (line[0] == 'n' || line[0] == 'N')
            return 0;
        printf("  Answer y (yes) or n (no).\n");
    }
}

/* ================================================================== */
/*  5. History file: last index and last usage of each account        */
/* ================================================================== */
static char   hist_account[MAX_HIST][16];
static int    hist_service[MAX_HIST];
static double hist_index[MAX_HIST];
static double hist_usage[MAX_HIST];
static int    hist_count = 0;

void load_history(void) {
    FILE *file = fopen(HISTORY_FILE, "r");

    if (file == NULL)                       /* no file yet: first use */
        return;
    while (hist_count < MAX_HIST &&
           fscanf(file, "%15s %d %lf %lf", hist_account[hist_count], &hist_service[hist_count],
                  &hist_index[hist_count], &hist_usage[hist_count]) == 4) {
        if (hist_service[hist_count] >= 0 && hist_service[hist_count] < SVC_COUNT)
            hist_count++;
    }
    fclose(file);
}

void save_history(void) {
    int i;
    FILE *file = fopen(HISTORY_FILE, "w");

    if (file == NULL) {
        printf("Warning: cannot write %s.\n", HISTORY_FILE);
        return;
    }
    for (i = 0; i < hist_count; i++)
        fprintf(file, "%s %d %.2f %.2f\n", hist_account[i], hist_service[i], hist_index[i], hist_usage[i]);
    fclose(file);
}

/* Position of an account + service in the history, or -1. */
int history_find(char account[], int svc) {
    int i;

    for (i = 0; i < hist_count; i++)
        if (hist_service[i] == svc && strcmp(hist_account[i], account) == 0)
            return i;
    return -1;
}

double history_index(int position) { return hist_index[position]; }
double history_usage(int position) { return hist_usage[position]; }

void history_set(char account[], int svc, double index, double usage) {
    int i = history_find(account, svc);

    if (i < 0) {                            /* new account or service: add a row */
        if (hist_count >= MAX_HIST)
            return;
        i = hist_count;
        hist_count++;
        strcpy(hist_account[i], account);
        hist_service[i] = svc;
    }
    hist_index[i] = index;
    hist_usage[i] = usage;
}

/* ================================================================== */
/*  6. Invoice display                                                */
/* ================================================================== */
static void print_line(FILE *out) {
    fprintf(out, "+----------------+-----------+-----------+-----------+-----------+"
                 "------------+-----------+------------+\n");
}

static void write_invoice(FILE *out, int profile, char client[], char account[], char from[], char to[],
                          double table[][NCOLS], char details[][80], double salary) {
    double total_ht = 0, total_vat = 0, total_ttc = 0;
    int s, has_extra = 0;
    char name[20], text[1500];

    fprintf(out, "\n==================== UNIFIED INVOICE ====================\n");
    fprintf(out, "Customer : %s\n", client);
    fprintf(out, "Account  : %s\n", account);
    fprintf(out, "Period   : %s to %s\n", from, to);
    if (profile == PROFILE_HOME)
        fprintf(out, "Profile  : Household\n\n");
    else
        fprintf(out, "Profile  : Factory\n\n");

    print_line(out);
    fprintf(out, "| %-14s | %9s | %9s | %9s | %9s | %10s | %9s | %10s |\n",
                 "Service", "Previous", "Current", "Current", "Previous", "Amount", "VAT", "Amount");
    fprintf(out, "| %-14s | %9s | %9s | %9s | %9s | %10s | %9s | %10s |\n",
                 "", "index", "index", "usage", "usage", "excl. VAT", "", "incl. VAT");
    print_line(out);

    for (s = 0; s < SVC_COUNT; s++) {
        if (table[s][COL_USED] == 0)
            continue;
        service_name(s, name);
        if (is_metered(s))
            fprintf(out, "| %-14s | %9.0f | %9.0f | %9.0f | %9.0f | %10.2f | %9.2f | %10.2f |\n", name,
                         table[s][COL_PREV_INDEX], table[s][COL_CURR_INDEX], table[s][COL_USAGE],
                   table[s][COL_PREV_USAGE], table[s][COL_HT], table[s][COL_VAT], table[s][COL_TTC]);
        else
            fprintf(out, "| %-14s | %9s | %9s | %9s | %9s | %10.2f | %9.2f | %10.2f |\n", name,
                         "-", "-", "-", "-", table[s][COL_HT], table[s][COL_VAT], table[s][COL_TTC]);
        total_ht  = total_ht + table[s][COL_HT];
        total_vat = total_vat + table[s][COL_VAT];
        total_ttc = total_ttc + table[s][COL_TTC];
        if (table[s][COL_EXTRA] > 0)
            has_extra = 1;
    }
    print_line(out);
    fprintf(out, "| %-14s | %9s | %9s | %9s | %9s | %10.2f | %9.2f | %10.2f |\n",
                 "TOTAL", "", "", "", "", total_ht, total_vat, total_ttc);
    print_line(out);
    fprintf(out, "Indexes and usage: kWh (electricity), m3 (gas, water). Amounts in DA.\n");
    fprintf(out, "VAT: 9%% electricity, gas, water; 19%% phone, internet, waste, factory electricity and gas.\n");
    fprintf(out, "Home goods and children: no VAT.\n");
    if (has_extra)
        fprintf(out, "Factory electricity: the amount incl. VAT also contains the housing and energy taxes.\n");
    for (s = 0; s < SVC_COUNT; s++) {
        if (table[s][COL_USED] == 1 && details[s][0] != '\0') {
            service_name(s, name);
            fprintf(out, "  %s: %s\n", name, details[s]);
        }
    }

    analysis(table, salary, text);
    fprintf(out, "\n%s", text);
    if (salary > 0 && salary >= total_ttc)
        fprintf(out, "Amount left after payment: %.2f DA\n", salary - total_ttc);
    fprintf(out, "=========================================================\n");
}

void print_invoice(int profile, char client[], char account[], char from[], char to[],
                   double table[][NCOLS], char details[][80], double salary) {
    write_invoice(stdout, profile, client, account, from, to, table, details, salary);
}

/* Writes "invoice_<account>_<end date>.txt" in path[] ('/' of the date becomes '-'). */
void invoice_file_name(char account[], char to[], char path[]) {
    int i;

    sprintf(path, "invoice_%s_%s.txt", account, to);
    for (i = 0; path[i] != '\0'; i++)
        if (path[i] == '/')
            path[i] = '-';
}

/* Saves the unified invoice as a text file. Returns 1 if written, 0 if the file cannot be created. */
int export_invoice(char path[], int profile, char client[], char account[], char from[], char to[],
                   double table[][NCOLS], char details[][80], double salary) {
    FILE *file = fopen(path, "w");

    if (file == NULL)
        return 0;
    write_invoice(file, profile, client, account, from, to, table, details, salary);
    fclose(file);
    return 1;
}

/* Separate invoice for one service */
void print_service_invoice(int profile, char client[], char account[], char from[], char to[],
                           int svc, double table[][NCOLS], char details[][80]) {
    char name[20], unit[10];
    double rate = vat_rate(svc, profile);

    service_name(svc, name);
    if (svc == SVC_ELEC)
        strcpy(unit, "kWh");
    else
        strcpy(unit, "m3");

    printf("\n============ INVOICE: %s ============\n", name);
    printf("Customer : %s\n", client);
    printf("Account  : %s\n", account);
    printf("Period   : %s to %s\n", from, to);
    if (profile == PROFILE_HOME)
        printf("Profile  : Household\n");
    else
        printf("Profile  : Factory\n");
    if (details[svc][0] != '\0')
        printf("Details  : %s\n", details[svc]);
    printf("--------------------------------------------------\n");
    if (is_metered(svc)) {
        printf("Previous index   : %.2f %s\n", table[svc][COL_PREV_INDEX], unit);
        printf("Current index    : %.2f %s\n", table[svc][COL_CURR_INDEX], unit);
        printf("Current usage    : %.2f %s\n", table[svc][COL_USAGE], unit);
        printf("Previous usage   : %.2f %s\n", table[svc][COL_PREV_USAGE], unit);
        printf("--------------------------------------------------\n");
    }
    printf("Amount excl. VAT : %12.2f DA\n", table[svc][COL_HT]);
    if (rate > 0)
        printf("VAT %.0f%%          : %12.2f DA\n", rate * 100, table[svc][COL_VAT]);
    else
        printf("VAT              : %12s\n", "not applicable");
    if (table[svc][COL_EXTRA] > 0)
        printf("Other taxes      : %12.2f DA\n", table[svc][COL_EXTRA]);
    printf("Amount incl. VAT : %12.2f DA\n", table[svc][COL_TTC]);
    printf("==================================================\n");
}

/* ================================================================== */
/*  7. Analysis and saved invoices                                    */
/* ================================================================== */

/* Share of each invoice in the total, share of the income, and warnings. */
void analysis(double table[][NCOLS], double salary, char text[]) {
    char name[20], line[200];
    double total = 0;
    int s;

    text[0] = '\0';
    for (s = 0; s < SVC_COUNT; s++)
        if (table[s][COL_USED] == 1)
            total = total + table[s][COL_TTC];
    if (total <= 0)
        return;

    for (s = 0; s < SVC_COUNT; s++) {
        if (table[s][COL_USED] == 0)
            continue;
        service_name(s, name);
        sprintf(line, "%s: %.1f%% of the total invoice", name, table[s][COL_TTC] * 100 / total);
        strcat(text, line);
        if (salary > 0) {
            sprintf(line, ", %.1f%% of your income", table[s][COL_TTC] * 100 / salary);
            strcat(text, line);
        }
        strcat(text, "\n");
    }
    if (salary > 0) {
        sprintf(line, "TOTAL: %.1f%% of your income\n", total * 100 / salary);
        strcat(text, line);
        if (total * 100 / salary > INCOME_LIMIT) {
            sprintf(line, "WARNING: the invoices take more than %d%% of your income.\n", INCOME_LIMIT);
            strcat(text, line);
        }
    }
    for (s = 0; s < SVC_COUNT; s++) {                    /* more than the previous period? */
        if (is_metered(s) && table[s][COL_USED] == 1 && table[s][COL_USAGE] > table[s][COL_PREV_USAGE]
            && table[s][COL_PREV_USAGE] > 0) {
            service_name(s, name);
            sprintf(line, "WARNING: %s usage (%.0f %s) is higher than the previous period (%.0f), +%.1f%%.\n",
                    name, table[s][COL_USAGE], s == SVC_ELEC ? "kWh" : "m3", table[s][COL_PREV_USAGE],
                    (table[s][COL_USAGE] / table[s][COL_PREV_USAGE] - 1) * 100);
            strcat(text, line);
        }
    }
}

/* Adds the invoice at the end of the file: one line, the cells are separated by ";". */
void save_invoice(int profile, char client[], char account[], char from[], char to[], double table[][NCOLS]) {
    FILE *file = fopen(INVOICE_FILE, "a");
    double total = 0;
    int s;

    if (file == NULL)
        return;
    fprintf(file, "%s;%s;%s;%s;%s", client, account, from, to, profile == PROFILE_HOME ? "Household" : "Factory");
    for (s = 0; s < SVC_COUNT; s++) {
        if (table[s][COL_USED] == 1) {
            fprintf(file, ";%.2f", table[s][COL_TTC]);
            total = total + table[s][COL_TTC];
        }
        else
            fprintf(file, ";-");
    }
    fprintf(file, ";%.2f\n", total);
    fclose(file);
}

static char HEAD[HIST_COLS][20] = { "Customer", "Account", "From", "To", "Profile", "Electricity", "Gas", "Water",
                                    "Internet/Phone", "Home goods", "Children", "Ind. waste", "Total" };

void history_head(int col, char text[]) {
    strcpy(text, HEAD[col]);
}

/* Reads the file into a table: cells[row][column]. Returns the number of rows. */
int load_invoices(char cells[][HIST_COLS][30], int max) {
    FILE *file = fopen(INVOICE_FILE, "r");
    char line[300];
    int rows = 0, col, k, i;

    if (file == NULL)
        return 0;
    while (rows < max && fgets(line, 300, file) != NULL) {
        col = 0;
        k = 0;
        for (i = 0; line[i] != '\0' && line[i] != '\n'; i++) {
            if (line[i] == ';') {                         /* end of a cell */
                cells[rows][col][k] = '\0';
                col++;
                k = 0;
            }
            else if (k < 29 && col < HIST_COLS) {
                cells[rows][col][k] = line[i];
                k++;
            }
        }
        if (col == HIST_COLS - 1) {                       /* a complete line: 13 cells */
            cells[rows][col][k] = '\0';
            rows++;
        }
    }
    fclose(file);
    return rows;
}
