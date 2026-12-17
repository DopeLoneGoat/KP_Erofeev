#include <stdio.h>

#define X_MIN_RANGE  20.0
#define X_MAX_RANGE  120.0
#define X_50         50.0
#define X_80         80.0
#define Q_NOM        48.0
#define TOLERANCE    0.10

typedef enum {
    STATE_OK = 0,
    STATE_WARNING = 1,
    STATE_ALARM = 2
} State;

double calc_quality(double X);
State classify_state(double q);
State process_sequence(State s1, State s2);
const char* state_to_string(State s);