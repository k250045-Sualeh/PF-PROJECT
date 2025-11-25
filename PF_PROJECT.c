#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include <ctype.h>
#include <math.h>

#define ROWS 5
#define COLS 10
#define PLATE_LEN 32
#define ACTIVE_FILE "active.dat"
#define HISTORY_FILE "history.txt"
#define SUMMARY_FILE "summary.dat"

#define RATE_TWO_WHEELER 20
#define RATE_FOUR_WHEELER 40
#define RATE_HEAVY 100

typedef enum
{
    TWO_WHEELER = 1,
    FOUR_WHEELER = 2,
    HEAVY = 3
} VehicleType;

typedef struct
{
    int occupied;
    int slot_no;
    char plate[PLATE_LEN];
    VehicleType type;
    time_t entry_time;
} Slot;

typedef struct
{
    long total_exited;
    double total_revenue;
} Summary;

Slot parked[ROWS][COLS];
Summary summary = {0, 0.0};

/* Prototypes */
void animate(char str[], int length);
void fillArea();
void adminLogin();
void adminMenu();
void createParkingArea();
void displayParkingArea();
void displayParkedVehiclesList();
void displayBanner();
void searchVehicle();
void viewHistory();
int extra_services(int total);
void userMenu();
void parkVehicle();
void unparkVehicle();
void header();
void exitProgram();
void loadVehicles();
void saveVehicles();
void notify(const char *message);
void generateAdminReport();
void setColor(int color);
void resetColor();

double calculate_fee(VehicleType type, time_t entry, time_t exit_time);
const char *type_to_string(VehicleType t);
void format_time(time_t t, char *buf, size_t n);
void save_history_log(const char *plate, VehicleType type, time_t entry, time_t exit_time, double fee);


/* ---------------------- Time Formatting ----------------------- */

void format_time(time_t t, char *buf, size_t n)
{
    if (t == 0)
    {
        strncpy(buf, "-", n - 1);
        buf[n - 1] = '\0';
        return;
    }
    struct tm timeinfo;
    struct tm *ptr = localtime(&t);
    if (ptr)
        timeinfo = *ptr;
    else
    {
        strncpy(buf, "-", n - 1);
        buf[n - 1] = '\0';
        return;
    }
    strftime(buf, n, "%Y-%m-%d %H:%M:%S", &timeinfo);
}

/* ---------------------- Colour text ----------------------- */
void setColor(int color) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(h, color);
}

void resetColor() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(h, 7); 
}

/* ---------------------- Fee Calculation ----------------------- */

double calculate_fee(VehicleType type, time_t entry, time_t exit_time)
{
    double seconds = difftime(exit_time, entry);
    double hours = seconds / 3600.0;
    double bill_hours = ceil(hours);

    double rate;

    if (type == TWO_WHEELER) {
        rate = RATE_TWO_WHEELER;
    }
    else if (type == FOUR_WHEELER) {
        rate = RATE_FOUR_WHEELER;
    }
    else {
        rate = RATE_HEAVY;
    }

    return rate * bill_hours;
}

const char *type_to_string(VehicleType t)
{
    switch (t)
    {
    case TWO_WHEELER:
        return "Two";
    case FOUR_WHEELER:
        return "Four";
    case HEAVY:
        return "Heavy";
    default:
        return "Unknown";
    }
}

void save_history_log(const char *plate, VehicleType type, time_t entry, time_t exit_time, double fee)
{
    FILE *f = fopen(HISTORY_FILE, "a");
    if (!f)
        return;
    char e[32], x[32];
    format_time(entry, e, 32);
    format_time(exit_time, x, 32);
    fprintf(f, "%s | %s\nEntry time: %s\nExit time: %s\nFee: %.2f\n",
            plate, type_to_string(type), e, x, fee);
    fclose(f);
}

/* ---------------------- UI ----------------------- */
void animate(char str[], int length)
{
    for (int i = 0; i < length && str[i]; i++)
    {
        putchar(str[i]);
        Sleep(25);
    }
    putchar('\n');
}

void fillArea()
{
    setColor(8); 
    for (int i = 0; i < 50; i++)
        putchar('-');
    putchar('\n');
    resetColor();
}


void displayBanner()
{
    setColor(11); // bright cyan
    puts("======================================");
    puts("          Parking System App          ");
    puts("======================================");
    resetColor();
}

void header()
{
    system("cls");
    displayBanner();
}

void notify(const char *msg)
{
    setColor(14); 
    printf("\n*** %s ***\n", msg);
    resetColor();
    Sleep(700);
}


/* ---------------------- Parking Logic ----------------------- */

void createParkingArea()
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
        {
            parked[r][c].occupied = 0;
            parked[r][c].slot_no = r * COLS + c + 1;
            parked[r][c].plate[0] = '\0';
            parked[r][c].entry_time = 0;
            parked[r][c].type = FOUR_WHEELER;
        }
    summary.total_exited = 0;
    summary.total_revenue = 0;
    saveVehicles();
    FILE *h = fopen(HISTORY_FILE, "w");
    if (h)
        fclose(h);
    notify("Parking reset");
}

void displayParkingArea()
{
    header();
    printf("Parking Status (Rows x Columns):\n");
    fillArea();

    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            char symbol;

            if (parked[r][c].occupied)
                symbol = 'X';
            else
                symbol = ' ';

            printf("[%c] ", symbol);
        }

        printf("  Row %d\n", r + 1);
    }

    fillArea();
    getchar();
    getchar();
}

void displayParkedVehiclesList()
{
    header();
    fillArea();
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            if (parked[r][c].occupied)
            {
                char buf[32];
                format_time(parked[r][c].entry_time, buf, 32);
                printf("Slot %2d | %-10s | %s\n",parked[r][c].slot_no,parked[r][c].plate,buf);
            }
        }
    }
    fillArea();
    getchar();
    getchar();
}

void parkVehicle()
{
    int row, col, t;
    char plate[PLATE_LEN];
    header();

    /* Ask plate number */
    printf("Plate: ");
    scanf("%31s", plate);

    /* --- Duplicate Plate Check --- */
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            if (parked[r][c].occupied &&
                stricmp(parked[r][c].plate, plate) == 0)
            {
                notify("This plate is already parked!");
                return;
            }
        }
    }
    /* --- End Check --- */

    printf("----Type of vehicles----\n1=Two wheelers\n2=Four wheelers\n3=Heavy\nEnter your type: ");
    scanf("%d", &t);

    displayParkingArea();
    printf("Choose row (1-%d): ", ROWS);
    scanf("%d", &row);
    printf("Choose column (1-%d): ", COLS);
    scanf("%d", &col);

    row--;
    col--;

    if (row < 0 || row >= ROWS || col < 0 || col >= COLS)
    {
        notify("Invalid position");
        return;
    }
    if (parked[row][col].occupied)
    {
        notify("Slot already occupied");
        return;
    }

    parked[row][col].occupied = 1;
    parked[row][col].type = (VehicleType)t;
    parked[row][col].entry_time = time(NULL);
    strncpy(parked[row][col].plate, plate, PLATE_LEN);

    saveVehicles();
    notify("Vehicle parked");
}

void unparkVehicle()
{
    char plate[PLATE_LEN];
    int found_r = -1, found_c = -1;
    header();
    printf("Plate to unpark: ");
    scanf("%31s", plate);

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (parked[r][c].occupied &&
                stricmp(plate, parked[r][c].plate) == 0)
            {
                found_r = r;
                found_c = c;
                break;
            }

    if (found_r == -1)
    {
        notify("Not found");
        return;
    }

    time_t now = time(NULL);
    double fee = calculate_fee(
        parked[found_r][found_c].type,
        parked[found_r][found_c].entry_time,
        now);

    fee += extra_services((int)fee);

    save_history_log(
        parked[found_r][found_c].plate,
        parked[found_r][found_c].type,
        parked[found_r][found_c].entry_time,
        now,
        fee);

    printf("\n\n--- BILLING INFORMATION ---\n");
    printf("Total Parking Fee (including services): $%.2f\n", fee);
    printf("---------------------------\n\n");
    Sleep(2000);

    summary.total_exited++;
    summary.total_revenue += fee;
    parked[found_r][found_c].occupied = 0;
    saveVehicles();
    notify("Vehicle unparked");
}

/* ---------------------- Extras ----------------------- */

int extra_services(int total)
{
    int ch;
    int extra = 0;    

    header();

    printf("1. None\n2. Clean (10)\n3. Tyre Change (50)\n4.Exit\nchoice: ");
    scanf("%d", &ch);

    if (ch == 2)
        extra = 10;
    else if (ch == 3)
        extra = 50;
    else
        extra = 0;

    return extra;   
}


/* ---------------------- Search & History ----------------------- */

void searchVehicle()
{
    char plate[PLATE_LEN];
    header();
    printf("Plate: ");
    scanf("%31s", plate);

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (parked[r][c].occupied &&
                stricmp(parked[r][c].plate, plate) == 0)
            {
                char buf[32];
                format_time(parked[r][c].entry_time, buf, 32);

                 printf("Found at Row %d, Column %d | %s | %s\n", r + 1, c + 1, parked[r][c].plate, buf);
                getchar();
                getchar();
                return;
            }

    printf("Not found.\n");
    getchar();
    getchar();
}

void viewHistory()
{
    header();
    FILE *f = fopen(HISTORY_FILE, "r");
    if (!f)
    {
        printf("No history.\n");
        getchar();
        getchar();
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), f))
        fputs(line, stdout);

    fclose(f);
    getchar();
    getchar();
}

/* ---------------------- Admin ----------------------- */

void adminLogin()
{
    char u[32], p[32];
    header();
    printf("Admin Login\nUsername: ");
    scanf("%31s", u);
    printf("Password: ");
    scanf("%31s", p);

    if ((strcmp(u, "admin") == 0 || strcmp(u, "ADMIN") == 0) &&
        (strcmp(p, "1234") == 0))
    {
        notify("Login successful");
        adminMenu();
    }
    else
    {
        notify("Invalid login");
    }
}

void adminMenu()
{
    int ch;
    while (1)
    {
        header();
        setColor(9);          
        printf("ADMIN MENU\n");
        resetColor();        

        printf("1.Reset parking\n2.Show area\n3.Parked list\n4.History\n5.Report\n6.Back\nChoice: ");
        scanf("%d", &ch);

        switch (ch)
        {
        case 1:
            createParkingArea();
            break;
        case 2:
            displayParkingArea();
            break;
        case 3:
            displayParkedVehiclesList();
            break;
        case 4:
            viewHistory();
            break;
        case 5:
            generateAdminReport();
            break;
        case 6:
            return;
        default:
            printf("Invalid\n");
        }
    }
}

void generateAdminReport()
{
    header();
    printf("Report:\nExited: %ld\nRevenue: %.2f\n",
           summary.total_exited,
           summary.total_revenue);
    getchar();
    getchar();
}

/* ---------------------- User Menu ----------------------- */

void userMenu()
{
    int ch;
    while (1)
    {
        header();

        setColor(9);               
        printf("User Menu\n");
        resetColor();

        printf("1.Park\n2.Unpark\n3.Search\n4.Status\n5.Back\nChoice: ");
        scanf("%d", &ch);

        switch (ch)
        {
            case 1: parkVehicle(); break;
            case 2: unparkVehicle(); break;
            case 3: searchVehicle(); break;
            case 4: displayParkingArea(); break;
            case 5: return;
        }
    }
}


/* ---------------------- Save / Load ----------------------- */

void loadVehicles()
{
    FILE *f = fopen(ACTIVE_FILE, "rb");
    if (f)
    {
        fread(parked, sizeof(Slot), ROWS * COLS, f);
        fclose(f);
    }

    FILE *s = fopen(SUMMARY_FILE, "rb");
    if (s)
    {
        fread(&summary, sizeof(Summary), 1, s);
        fclose(s);
    }
}

void saveVehicles()
{
    FILE *f = fopen(ACTIVE_FILE, "wb");
    if (f)
    {
        fwrite(parked, sizeof(Slot), ROWS * COLS, f);
        fclose(f);
    }

    FILE *s = fopen(SUMMARY_FILE, "wb");
    if (s)
    {
        fwrite(&summary, sizeof(Summary), 1, s);
        fclose(s);
    }
}

/*  Exit */

void exitProgram()
{
    saveVehicles();
    FILE *f = fopen(HISTORY_FILE, "w");
    if (f)
        fclose(f);
    exit(0);
}

/* ---------------------- Main ----------------------- */

int main()
{
    loadVehicles();
    int ch;

    while (1)
    {
        header();
        printf("\t\t1.User\n");
        printf("\t\t2.Admin\n");
        printf("\t\t3.Exit\n");
        printf("\t\tChoice: ");
        scanf("%d", &ch);

        switch (ch)
        {
        case 1:
            userMenu();
            break;
        case 2:
            adminLogin();
            break;
        case 3:
            exitProgram();
        }
    }
    return 0;
}