#include <stdio.h>
#include <locale.h>
#include <math.h>
#include <string.h>
#include <windows.h>

#define X_MIN_RANGE 20.0
#define X_MAX_RANGE 120.0
#define X_50 50.0
#define X_80 80.0
#define Q_NOM 48.0
#define TOLERANCE 0.10
#define MAX_LINE 256

#define DEFAULT_INPUT  "temp.txt"
#define DEFAULT_OUTPUT "report.txt"

typedef enum {
    STATE_OK = 0,
    STATE_WARNING = 1,
    STATE_ALARM = 2
} State;

double calc_quality(double X);
State classify_state(double q);
State process_sequence(State prev, State curr);
const char* state_to_string(State s);
int process_file(const char* input_file, const char* output_file);
void show_menu();
void run_interactive_mode();
