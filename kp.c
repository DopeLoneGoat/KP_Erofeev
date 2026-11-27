#include <stdio.h>
#include <locale.h>
#include <math.h>
#include <string.h>

#define X_MIN_RANGE  20.0
#define X_MAX_RANGE  120.0
#define X_50         50.0
#define X_80         80.0
#define Q_NOM        48.0
#define TOLERANCE    0.10
#define MAX_LINE     256

typedef enum {
    STATE_OK = 0,
    STATE_WARNING = 1,
    STATE_ALARM = 2
} State;

double calc_quality(double X);
State classify_state(double q);
State process_sequence(State prev, State curr);
const char* state_to_string(State s);

int main(int argc, char* argv[]) {
    double X, q;
    State curr_state, prev_state = STATE_OK;
    int line_num = 0, errors = 0, alarms = 0;

    setlocale(LC_ALL, "RUS");

    printf("=== МОНИТОРИНГ РЕАКТОРА ===\n");
    printf("Параметр: Температура катализатора (X)\n");
    printf("Q0 = %.2f, допуск +/- %.0f%%\n\n", Q_NOM, TOLERANCE * 100);
    if (argc < 2) {
        printf("Использование: %s <имя_файла>\n", argv[0]);
        return 1;
    }

    FILE* f = fopen(argv[1], "r");
    if (f == NULL) {
        printf("Ошибка: не удалось открыть файл \"%s\"\n", argv[1]);
        return 1;
    }

    printf("Файл: %s\n", argv[1]);
    printf("Допустимый диапазон Q: [%.2f; %.2f]\n\n",
        Q_NOM * (1.0 - TOLERANCE), Q_NOM * (1.0 + TOLERANCE));
    printf(" №  |   X    |    Q     | Состояние\n");
    printf("-------------------------------------\n");

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f) != NULL) {
        line_num++;

        if (sscanf(line, "%lf", &X) != 1) {
            printf("%3d | ???    | ???      | НЕКОРРЕКТНАЯ ЗАПИСЬ\n", line_num);
            errors++;
            continue;
        }

        if (X < X_MIN_RANGE || X > X_MAX_RANGE) {
            printf("%3d | %6.2f | ???      | ВНЕ ДИАПАЗОНА [%.0f;%.0f]\n",
                line_num, X, X_MIN_RANGE, X_MAX_RANGE);
            errors++;
            continue;
        }

        q = calc_quality(X);
        curr_state = classify_state(q);

        State final_state = process_sequence(prev_state, curr_state);
        if (final_state == STATE_ALARM) alarms++;

        printf("%3d | %6.2f | %8.4f | %s\n",
            line_num, X, q, state_to_string(final_state));

        prev_state = curr_state;
    }

    if (fclose(f) != 0) {
        printf("\nОшибка: не удалось закрыть файл\n");
    }

    printf("\n--- Итог ---\n");
    if (line_num == 0) {
        printf("Файл пуст.\n");
    }
    else {
        printf("Всего строк: %d\n", line_num);
        printf("Ошибок/пропусков: %d\n", errors);
        printf("Тревог (2 подряд): %d\n", alarms);
    }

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
    if (q >= tol_low && q <= tol_high) 
        return STATE_OK;
    return STATE_WARNING;
}

State process_sequence(State prev, State curr) {
    if (prev == STATE_WARNING && curr == STATE_WARNING) 
        return STATE_ALARM;
    if (curr == STATE_WARNING) 
        return STATE_WARNING;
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
