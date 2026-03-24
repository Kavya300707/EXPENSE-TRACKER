#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <emscripten/emscripten.h>

#define EXP_FILE "/data/expenses.dat"
#define BUDGET_FILE "/data/budget.dat"

struct Expense {
    int id;
    char date[20];
    char category[20];
    float amount;
    char note[100];
};

#ifdef __cplusplus
extern "C" {
#endif

void initFS() {
    EM_ASM(
        if (!FS.analyzePath('/data').exists) {
            FS.mkdir('/data');
        }
        try {
            FS.mount(IDBFS, {}, '/data');
        } catch (e) {}
        FS.syncfs(true, function (err) {
            if (err) console.error(err);
        });
    );
}

void syncFS() {
    EM_ASM(
        FS.syncfs(false, function (err) {
            if (err) console.error(err);
        });
    );
}

int getNextId() {
    FILE *fp = fopen(EXP_FILE, "rb");
    struct Expense e;
    int maxId = 0;

    if (fp == NULL) {
        return 1;
    }

    while (fread(&e, sizeof(struct Expense), 1, fp) == 1) {
        if (e.id > maxId) {
            maxId = e.id;
        }
    }

    fclose(fp);
    return maxId + 1;
}

EMSCRIPTEN_KEEPALIVE
void addExpense(const char* date, const char* category, float amount, const char* note) {
    struct Expense e;
    FILE *fp = fopen(EXP_FILE, "ab");

    if (fp == NULL) {
        printf("Error opening expense file\n");
        return;
    }

    e.id = getNextId();

    strncpy(e.date, date, sizeof(e.date) - 1);
    e.date[sizeof(e.date) - 1] = '\0';

    strncpy(e.category, category, sizeof(e.category) - 1);
    e.category[sizeof(e.category) - 1] = '\0';

    e.amount = amount;

    strncpy(e.note, note, sizeof(e.note) - 1);
    e.note[sizeof(e.note) - 1] = '\0';

    fwrite(&e, sizeof(struct Expense), 1, fp);
    fclose(fp);

    syncFS();

    printf("Expense Added ID=%d\n", e.id);
}

EMSCRIPTEN_KEEPALIVE
void setBudget(float value) {
    FILE *fp = fopen(BUDGET_FILE, "wb");

    if (fp == NULL) {
        printf("Error opening budget file\n");
        return;
    }

    fwrite(&value, sizeof(float), 1, fp);
    fclose(fp);

    syncFS();

    printf("Budget saved: %.2f\n", value);
}

float readBudgetValue() {
    float budget = 0;
    FILE *fp = fopen(BUDGET_FILE, "rb");

    if (fp == NULL) {
        return 0;
    }

    fread(&budget, sizeof(float), 1, fp);
    fclose(fp);

    return budget;
}

EMSCRIPTEN_KEEPALIVE
void checkBudget() {
    FILE *fp = fopen(EXP_FILE, "rb");
    struct Expense e;
    float total = 0;
    float budget = readBudgetValue();

    if (fp != NULL) {
        while (fread(&e, sizeof(struct Expense), 1, fp) == 1) {
            total += e.amount;
        }
        fclose(fp);
    }

    printf("Spent = %.2f\n", total);
    printf("Budget = %.2f\n", budget);

    if (total > budget) {
        printf("Budget exceeded!\n");
    } else {
        printf("Within budget\n");
    }
}

EMSCRIPTEN_KEEPALIVE
void monthlyTotal(const char* month) {
    FILE *fp = fopen(EXP_FILE, "rb");
    struct Expense e;
    float total = 0;

    if (fp == NULL) {
        printf("No expense records found\n");
        return;
    }

    while (fread(&e, sizeof(struct Expense), 1, fp) == 1) {
        char fileMonth[8];
        strncpy(fileMonth, e.date + 3, 7);
        fileMonth[7] = '\0';

        if (strcmp(fileMonth, month) == 0) {
            total += e.amount;
        }
    }

    fclose(fp);

    printf("Total for %s = %.2f\n", month, total);
}

EMSCRIPTEN_KEEPALIVE
void categoryTotal(const char* category) {
    FILE *fp = fopen(EXP_FILE, "rb");
    struct Expense e;
    float total = 0;

    if (fp == NULL) {
        printf("No expense records found\n");
        return;
    }

    while (fread(&e, sizeof(struct Expense), 1, fp) == 1) {
        if (strcmp(e.category, category) == 0) {
            total += e.amount;
        }
    }

    fclose(fp);

    printf("Total for %s = %.2f\n", category, total);
}

EMSCRIPTEN_KEEPALIVE
void searchExpense(const char* category) {
    FILE *fp = fopen(EXP_FILE, "rb");
    struct Expense e;
    int found = 0;

    if (fp == NULL) {
        printf("No expense records found\n");
        return;
    }

    while (fread(&e, sizeof(struct Expense), 1, fp) == 1) {
        if (strcmp(e.category, category) == 0) {
            printf("%d %s %s %.2f %s\n",
                e.id,
                e.date,
                e.category,
                e.amount,
                e.note);
            found++;
        }
    }

    fclose(fp);

    if (!found) {
        printf("No records found\n");
    }
}

EMSCRIPTEN_KEEPALIVE
void processInput(const char* input) {
    if (strcmp(input, "help") == 0) {
        printf("Available commands: help, ping, check\n");
    } else if (strcmp(input, "ping") == 0) {
        printf("Backend connected successfully\n");
    } else if (strcmp(input, "check") == 0) {
        checkBudget();
    } else {
        printf("Received input: %s\n", input);
    }
}

int main() {
    initFS();
    printf("Expense Tracker backend initialized\n");
    return 0;
}

#ifdef __cplusplus
}
#endif