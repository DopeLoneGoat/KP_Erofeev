#include <stdio.h>
#include <locale.h>
#include <math.h>
#include "obyavl.h"

double calc_quality(double X) {
    if (X < X_50) {
        return 3.0 * log(X - 48.0) + 10.0;
    }
    else if (X <= X_80) {
        return 2.0 * (X - 65.0) + 48.0;
    }
    else {
        return 5.0 * sqrt(X - 79.0) + 58.0;
    }
}

State classify_state(double q) {
    double tol_low = Q_NOM * (1.0 - TOLERANCE);
    double tol_high = Q_NOM * (1.0 + TOLERANCE);

    if (q >= tol_low && q <= tol_high) {
        return STATE_OK;
    }
    return STATE_WARNING;
}

State process_sequence(State s1, State s2) {
    if (s1 == STATE_WARNING && s2 == STATE_WARNING) {
        return STATE_ALARM;
    }
    if (s1 == STATE_WARNING || s2 == STATE_WARNING) {
        return STATE_WARNING;
    }
    return STATE_OK;
}

const char* state_to_string(State s) {
    switch (s) {
    case STATE_OK:
        return "НОРМА";
    case STATE_WARNING:
        return "ПРЕДУПРЕЖДЕНИЕ";
    case STATE_ALARM:
        return "ТРЕВОГА";
    default:
        return "НЕИЗВЕСТНО";
    }
}