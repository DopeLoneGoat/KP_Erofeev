#include <stdio.h>
#include <locale.h>
#include <math.h>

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

int main() {
    double X1, X2, q1, q2;
    State s1, s2, final_state;
    double tol_low, tol_high;

    setlocale(LC_ALL, "RUS");

    printf("МОНИТОРИНГ РЕАКТОРА\n");
    printf("Параметр: Температура катализатора (X)\n");
    printf("Базовое значение Q0 = %.2f, Допуск +/- %.0f%%\n\n", Q_NOM, TOLERANCE * 100);
    printf("Введите два последовательных показания температуры (X1 X2): ");
    if (scanf("%lf %lf", &X1, &X2) != 2) {
        printf("Ошибка: Неверный формат ввода\n");
        return 1;
    }

    if (X1 < X_MIN_RANGE || X1 > X_MAX_RANGE || X2 < X_MIN_RANGE || X2 > X_MAX_RANGE) {
        printf("Ошибка: Значения должны быть в диапазоне [%.0f; %.0f]\n", X_MIN_RANGE, X_MAX_RANGE);
        return 1;
    }

    q1 = calc_quality(X1);
    q2 = calc_quality(X2);

    tol_low = Q_NOM * (1.0 - TOLERANCE);
    tol_high = Q_NOM * (1.0 + TOLERANCE);

    printf("\n--- Результаты расчёта ---\n");
    printf("Допустимый диапазон Q: [%.2f; %.2f]\n", tol_low, tol_high);

    s1 = classify_state(q1);
    printf("Измерение 1: X=%.2f -> Q=%.4f [%s]\n", X1, q1, state_to_string(s1));
    s2 = classify_state(q2);
    printf("Измерение 2: X=%.2f -> Q=%.4f [%s]\n", X2, q2, state_to_string(s2));
    final_state = process_sequence(s1, s2);

    printf("\n ИТОГОВОЕ СОСТОЯНИЕ ПРОЦЕССА: %s \n", state_to_string(final_state));

    return 0;
}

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
