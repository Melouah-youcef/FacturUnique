# FactureUnique

One program that builds a **single unified bill** from several services, in Algerian dinars (DA).
Written in plain C as a school project (ESTIN, Algorithms and Data Structures), with a terminal version and a GTK3 window.

> Educational project. The amounts are estimates computed from the tariffs listed below, not official bills,
> and the project is not affiliated with any utility company.

## What it does

Two customer profiles:

- **Household:** electricity, gas, water, telephone and internet, home goods, children's expenses.
- **Factory:** electricity (Tariff 41 or 43), gas (Tariff 22), waste collection.

The unified invoice has one row per service (previous and current index, usage, amount excluding VAT, VAT, other taxes, total, share) and a TOTAL row.

### Features

- Validated input: ranges, whole numbers, current index never below the previous one, real dates (DD/MM/YYYY, leap years), account and name checks. A wrong entry is asked again.
- History: the last index and usage of each account are saved and fill in on the next invoice.
- Invoice log (`invoices.txt`) with a History view, newest first.
- Analysis: share of each service, share of the income, warnings (usage above the previous period, bill above 30% of the income), amount left after payment.
- One service invoice on its own (View invoice).
- GTK window: five steps (profile, customer, invoices, details, result), calendar for dates, **Save as .txt** and **Print** on the result page.

## Tariffs implemented

| Service | Rule | VAT |
| --- | --- | --- |
| Electricity | 100 / 300 kWh tiers at 2, 4, 6 DA, + 100 DA fixed | 9% |
| Gas | 100 / 300 m3 tiers at 1.5, 3, 4.5 DA, + 50 DA fixed | 9% |
| Water | 20 / 40 m3 tiers at 6, 20, 40 DA, + 10% sanitation, + 100 DA fixed | 9% |
| Telephone | 600 DA with 100 free minutes, then 3 DA per minute | 19% |
| ADSL | 4 / 8 / 20 Mbps at 1000 / 1500 / 2500 DA | 19% |
| Fibre | 60 to 600 Mbps at 2200 to 3000 DA, 1 Gbps at 3600, 1.5 Gbps at 4200 | 19% |
| Factory electricity, T43 and T41 | Energy, power charges, penalties and taxes (see `bill.h`) | 19% |
| Factory gas, T22 | Thermies from volume and coefficients, price + DMD + fixed fees | 19% |

Every amount is rounded to two decimals as soon as it is computed, so the result matches a paper bill line by line.

## Build and run

Terminal version (gcc and the math library):

```bash
make
./billing
```

Graphical version (Ubuntu / Debian):

```bash
sudo apt install build-essential libgtk-3-dev pkg-config
make gui
./facture_gui
```

Without `make`:

```bash
gcc -Wall -Wextra main.c bill.c -o billing -lm
gcc facture_gui.c bill.c -o facture_gui $(pkg-config --cflags --libs gtk+-3.0) -lm
```

The programs create `history.txt` and `invoices.txt` in the folder where they run. Delete them to reset the history.

## Project structure

| File | Role |
| --- | --- |
| `bill.h` | Constants (tariffs, VAT rates, column numbers) and prototypes |
| `bill.c` | Calculations, input checks, history, display, analysis |
| `main.c` | Terminal interface |
| `facture_gui.c` | GTK3 interface |

Both interfaces only ask and display; every tariff is written once, in `bill.c`.
The invoice is a two-dimensional array `table[service][column]`.

## Programming constraints

Beginner-level C: conditions, loops, functions and arrays. No structures, enumerations or `malloc`.
The only pointer syntax is what the standard library and GTK require (`FILE *`, `&` in `sscanf` / `fscanf`, `GtkWidget *`).

## Known limits

- Some values are assumptions: the waste collection rates (12 DA/kg and 500 DA per pickup), the name of the gas pressure coefficient, and the 30% income warning.
- Fibre 1 Gbps and 1.5 Gbps depend on line eligibility, which is not checked.
- The history keeps one line per account and service.

## Authors

Youcef Melouah ,ESTIN, Algeria ,2026.

## License

MIT, see `LICENSE`.
