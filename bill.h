/* ============================================================
 * bill.h : header of the FactureUnique library
 *   - constants (tariffs of Annex A)
 *   - the list of the functions written in bill.c
 * Every calculation function returns the amount BEFORE VAT
 * (fixed fees included).
 * ============================================================ */
#ifndef BILL_H
#define BILL_H

/* ---------- ELECTRICITY (Firas) ---------- */
#define TIER_1_LIMIT_ELEC   100     /* tier 1: 0 to 100 kWh   */
#define TIER_2_LIMIT_ELEC   300     /* tier 2: 101 to 300 kWh */
#define PRICE_TIER_1_ELEC   2.00    /* DA per kWh             */
#define PRICE_TIER_2_ELEC   4.00
#define PRICE_TIER_3_ELEC   6.00    /* above 300 kWh          */
#define FIXED_FEE_ELEC      100.0
#define VAT_RATE_ELEC       0.09

/* ---------- GAS (Sarina) ---------- */
#define GAS_MAX_T1          100.0   /* m3 */
#define GAS_MAX_T2          300.0
#define GAS_PRICE_T1        1.50    /* DA per m3 */
#define GAS_PRICE_T2        3.00
#define GAS_PRICE_T3        4.50
#define GAS_FIXED_FEE       50.0
#define GAS_VAT_RATE        0.09

/* ---------- WATER (water member) ---------- */
#define WATER_MAX_T1        20.0    /* m3 */
#define WATER_MAX_T2        40.0
#define WATER_PRICE_T1      6.00    /* DA per m3 */
#define WATER_PRICE_T2      20.00
#define WATER_PRICE_T3      40.00
#define WATER_SANITATION    0.10    /* 10 % of the water amount */
#define WATER_FIXED_FEE     100.0
#define WATER_VAT_RATE      0.09

/* ---------- INTERNET + PHONE ---------- */
#define PHONE_SUB           600.0   /* subscription, includes the free minutes */
#define PHONE_FREE_MIN      100
#define PHONE_PER_MIN       3.00    /* each extra minute */
#define INET_4MBPS          1000.0  /* price of ADSL */
#define INET_8MBPS          1500.0
#define INET_20MBPS         2500.0
/* Fibre (Algerie Telecom, Idoom Fibre): price per month */
#define FIBRE_60MBPS        2200.0
#define FIBRE_120MBPS       2400.0
#define FIBRE_240MBPS       2600.0
#define FIBRE_480MBPS       2800.0
#define FIBRE_600MBPS       3000.0
#define FIBRE_1GBPS         3600.0   /* 1 Gbps and 1.5 Gbps depend on the line eligibility */
#define FIBRE_1_5GBPS       4200.0
#define NET_VAT_RATE        0.19
#define NET_ADSL            1
#define NET_FIBRE           2

/* ---------- FACTORY ELECTRICITY (real bill, Tariff 43) ---------- */
#define PEC_ACTIVE          0.016   /* line losses: 1.6 % of each dial   */
#define PEC_REACTIVE        0.04    /* line losses of the reactive: 4 %  */
#define PAV_ACTIVE_KW       0.79    /* no-load losses, kWh per hour      */
#define PAV_REACT_KVAR      3.4     /* no-load losses, kvarh per hour    */
#define HOURS_DIAL_1        7.5     /* hours per day of dial 1 (night)   */
#define HOURS_DIAL_2        4.0
#define HOURS_DIAL_3        12.5
#define PRICE_NIGHT         1.0240  /* DA per kWh (102.40 cDA)           */
#define PRICE_DAY           4.2830  /* DA per kWh (428.30 cDA)           */
#define PF_LIMIT            0.5     /* tg(phi) above this is penalised   */
#define PF_PRICE            0.4553  /* DA per penalty kWh (45.53 cDA)    */
#define POWER_SUB_RATE      38.70   /* DA per subscribed kW              */
#define POWER_MAX_RATE      154.56  /* DA per kW reached                 */
#define FIXED_PREMIUM       515.65  /* "Primes fixes" of the bill        */
#define HOUSING_TAX         266.67  /* taxe d'habitation of the bill     */
#define ENERGY_TAX          0.03    /* DA per kWh                        */
#define VAT_FACTORY_ELEC    0.19

/* ---------- FACTORY ELECTRICITY, Tariff 41 (real bill): no losses, no energy tax ---------- */
#define PRICE41_DIAL_1      1.0240  /* DA per kWh, dial 1 */
#define PRICE41_DIAL_2      8.7202  /* DA per kWh, dial 2 */
#define PRICE41_DIAL_3      1.9376  /* DA per kWh, dial 3 */
#define PF41_PRICE          0.0911  /* DA per kWh of bonus / penalty (cos phi) */
#define POWER41_SUB_RATE    25.85   /* DA per subscribed kW */
#define POWER41_MAX_RATE    116.15  /* DA per kW reached */
#define FIXED_PREMIUM_41    38673.35

/* ---------- FACTORY GAS, Tariff 22 (real bill) ---------- */
#define GAS22_PRICE_TH      0.4263  /* DA per thermie */
#define GAS22_DMD_RATE      3.02    /* DA per m3/h of the maximum flow (DMD) */
#define GAS22_FIXED         788.23  /* fixed fees of the bill */
#define GAS22_VAT_RATE      0.19

/* ---------- EXTRA SERVICE: industrial waste ---------- */
#define WASTE_PER_KG        12.0
#define WASTE_PER_PICKUP    500.0
#define WASTE_VAT_RATE      0.19

#define HISTORY_FILE        "history.txt"
#define INVOICE_FILE "invoices.txt"   /* every saved invoice: one line, cells separated by ; */
#define HIST_COLS    13               /* customer, account, from, to, profile, 7 services, total */
#define MAX_ROWS     200
#define INCOME_LIMIT 30            /* warning when the invoices take more than 30 % of the income */
#define MAX_HIST            500

/* ---------- profiles and services ---------- */
#define PROFILE_HOME        1
#define PROFILE_FACTORY     2

#define SVC_ELEC            0
#define SVC_GAS             1
#define SVC_WATER           2
#define SVC_NET             3
#define SVC_GOODS           4
#define SVC_KIDS            5
#define SVC_WASTE           6
#define SVC_COUNT           7

/* ---------- the invoice is a table: one row per service, one column per value ---------- */
#define COL_USED            0       /* 1 if the service is on the invoice */
#define COL_PREV_INDEX      1
#define COL_CURR_INDEX      2
#define COL_USAGE           3       /* current usage  */
#define COL_PREV_USAGE      4       /* previous usage */
#define COL_HT              5       /* amount before VAT */
#define COL_VAT             6
#define COL_EXTRA           7       /* other taxes (factory electricity) */
#define COL_TTC             8       /* amount with VAT and taxes */
#define NCOLS               9

/* ---------- calculations: amount BEFORE VAT ---------- */
double electricity_amount(double kwh_elec);            /* Firas  */
double gas_amount(double consumption);                 /* Sarina */
double water_amount(double consumption);               /* water member */
double phone_amount(int minutes);
double internet_amount(int type, int speed);           /* type 1 ADSL (speed 1 to 3) / 2 Fibre (speed 1 to 7) */
int    net_speed_count(int type);                      /* how many speeds this connection has: 3 or 7 */
void   net_speed_text(int type, int speed, char text[]);   /* "8 Mbps", "1 Gbps" */
double net_amount(int type, int speed, int minutes);
double waste_amount(double kg, int pickups);

/* factory electricity: old_idx[] and new_idx[] = dial 1, dial 2, dial 3, reactive */
double factory_active_kwh(double old_idx[], double new_idx[], int days);
double factory_tg(double old_idx[], double new_idx[], int days);
double factory_elec_amount(double old_idx[], double new_idx[], double power_sub_kw,
                           double power_max_kw, int days);
double factory_other_taxes(double active_kwh);
/* Tariff 41 (3 dials + reactive, same arrays) */
double factory41_amount(double old_idx[], double new_idx[], double power_sub_kw, double power_max_kw);
/* Tariff 22 gas: volume in m3, altitude coefficient, pressure/temperature coefficient, PCS, DMD */
double factory_gas_th(double volume, double coef_alt, double coef_press, double pcs);
double factory_gas_amount(double volume, double coef_alt, double coef_press, double pcs, double dmd);

/* ---------- analysis, saved invoices ---------- */
void analysis(double table[][NCOLS], double salary, char text[]);   /* text: at least 1500 characters */
void save_invoice(int profile, char client[], char account[], char from[], char to[], double table[][NCOLS]);
int  load_invoices(char cells[][HIST_COLS][30], int max);   /* the saved invoices as a table; returns the rows */
void history_head(int col, char text[]);               /* title of a column of that table */

/* ---------- helpers ---------- */
double round2(double x);                               /* nearest centime */
double compute_vat(double amount, double rate);        /* rate 0.09 = 9 % */
double vat_rate(int svc, int profile);
void   finish_line(double table[][NCOLS], int svc, double ht, double rate);
void   fill_factory_line(double table[][NCOLS], char details[][80], int tariff, double old_idx[],
                         double new_idx[], double power_sub_kw, double power_max_kw, int days);
void   fill_factory_gas(double table[][NCOLS], char details[][80], double old_index, double new_index,
                        double coef_alt, double coef_press, double pcs, double dmd);
void   net_label(int type, int speed, char text[]);    /* "Fibre 8 Mbps" */
void   service_name(int svc, char text[]);
int    service_available(int svc, int profile);
int    is_metered(int svc);                            /* 1 for electricity, gas, water */
int    days_between(char from[], char to[]);           /* both days included */

/* ---------- validated input ---------- */
void   read_line(char line[], int size);
int    read_int(char prompt[], int min, int max);
double read_double(char prompt[], double min, double max);
void   read_name(char prompt[], char name[]);
void   read_account(char prompt[], char account[]);
void   read_date(char prompt[], char date[]);
int    read_yes_no(char prompt[]);

/* checks (also used by the window version) */
int    valid_name(char name[]);
int    valid_account(char account[]);
int    valid_date(char date[]);                        /* DD/MM/YYYY and a real date */
int    date_key(char date[]);                          /* YYYYMMDD, to compare two dates */
void   fix_date(char date[]);                          /* writes a valid date as DD/MM/YYYY */

/* ---------- history file ---------- */
void   load_history(void);
void   save_history(void);
int    history_find(char account[], int svc);          /* position, or -1 if unknown */
double history_index(int position);
double history_usage(int position);
void   history_set(char account[], int svc, double index, double usage);

/* ---------- display ---------- */
void print_invoice(int profile, char client[], char account[], char from[], char to[],
                   double table[][NCOLS], char details[][80], double salary);
void print_service_invoice(int profile, char client[], char account[], char from[], char to[],
                           int svc, double table[][NCOLS], char details[][80]);
void invoice_file_name(char account[], char to[], char path[]);   /* invoice_<account>_<date>.txt */
int  export_invoice(char path[], int profile, char client[], char account[], char from[], char to[],
                    double table[][NCOLS], char details[][80], double salary);   /* 1 = saved */

#endif
