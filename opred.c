#include <stdio.h>
#include <math.h>
#include <string.h>
#include "obyavl.h"

/* Открывает файл или выбирает стандартный ввод. */
static FILE* open_input(const char* input_file) {
    if (input_file == NULL || strcmp(input_file, "-") == 0) {
        return stdin;
    }
    return fopen(input_file, "r");
}

/* Выбирает экран или создаёт файл отчёта. */
static FILE* open_output(const char* output_file) {
    if (output_file == NULL) {
        return stdout;
    }
    return fopen(output_file, "w");
}

/* Печатает одну шапку на каждую обработку данных. */
static void print_header(FILE* out, FILE* fin, const char* input_file) {
    fprintf(out, "=== МОНИТОРИНГ РЕАКТОРА ===\n");
    fprintf(out, "Параметр: Температура катализатора (X)\n");
    if (fin == stdin) {
        fprintf(out, "Источник данных: stdin\n");
    }
    else {
        fprintf(out, "Файл: %s\n", input_file);
    }

    fprintf(out, "Q0 = %.2f, допуск +/- %.0f%%\n", Q_NOM, TOLERANCE * 100);
    fprintf(out, "Допустимый диапазон Q: [%.2f; %.2f]\n\n",
        Q_NOM * (1.0 - TOLERANCE), Q_NOM * (1.0 + TOLERANCE));
    fprintf(out, "  №  |    X     |     Q      | Состояние\n");
    fprintf(out, "--------------------------------------------\n");
}

/* Записывает температуру по адресу X. Возвращает 1 при успехе, иначе 0. */
static int parse_measurement(const char* line, int line_num, double* X) {
    if (sscanf(line, "%lf", X) != 1) {
        fprintf(stderr, "%4d | ???      | ???        | НЕКОРРЕКТНАЯ ЗАПИСЬ\n", line_num);
        return 0;
    }
    if (*X < X_MIN_RANGE || *X > X_MAX_RANGE) {
        fprintf(stderr, "%4d | %8.2f | ???        | ВНЕ ДИАПАЗОНА\n", line_num, *X);
        return 0;
    }
    return 1;
}

/* Печатает итоговую статистику на экране. */
static void print_summary(int line_num, int errors, int alarms) {
    printf("\n--- Итог ---\n");
    if (line_num == 0) {
        fprintf(stderr, "Файл пуст.\n");
        return;
    }
    printf("Всего строк: %d\n", line_num);
    printf("Ошибок: %d\n", errors);
    printf("Тревог (2 подряд): %d\n", alarms);
}

/* Читает строки, вычисляет Q и считает ошибки и тревоги. */
static int process_measurements(FILE* fin, FILE* out) {
    char line[MAX_LINE];
    State prev_state = STATE_OK;
    int line_num = 0, errors = 0, alarms = 0;

    while (fgets(line, sizeof(line), fin) != NULL) {
        double X;
        line_num++;

        if (!parse_measurement(line, line_num, &X)) {
            errors++;
            continue;
        }

        double q = calc_quality(X);
        State curr_state = classify_state(q);
        State final_state = process_sequence(prev_state, curr_state);
        if (final_state == STATE_ALARM) alarms++;

        fprintf(out, "%4d | %8.2f | %10.4f | %s\n",
            line_num, X, q, state_to_string(final_state));

        prev_state = curr_state;
    }

    if (ferror(fin)) {
        fprintf(stderr, "Ошибка чтения данных.\n");
        return -1;
    }
    print_summary(line_num, errors, alarms);
    return line_num;
}

/* Организует обработку и закрывает только открытые файлы. */
int process_file(const char* input_file, const char* output_file) {
    FILE* fin = open_input(input_file);
    if (fin == NULL) {
        fprintf(stderr, "Ошибка: не удалось открыть файл %s\n", input_file);
        return 1;
    }

    FILE* out = open_output(output_file);
    if (out == NULL) {
        fprintf(stderr, "Ошибка: не удалось создать файл \"%s\"\n", output_file);
        if (fin != stdin) {
            fclose(fin);
        }
        return 1;
    }

    print_header(out, fin, input_file);
    int count = process_measurements(fin, out);
    int failed = (count < 0);

    if (fin != stdin && fclose(fin) != 0) {
        fprintf(stderr, "Ошибка: не удалось закрыть входной файл\n");
        failed = 1;
    }

    int write_error = ferror(out);
    if (out != stdout && fclose(out) != 0) {
        write_error = 1;
    }
    if (write_error) {
        fprintf(stderr, "Ошибка записи результатов.\n");
        failed = 1;
    }

    if (!failed && count > 0 && output_file != NULL) {
        printf("Подробный отчёт сохранён в: %s\n", output_file);
    }
    return failed;
}

/*
 * Вычисляет показатель качества Q по температуре X по данной формуле в моем варианте:
 * X < 50: Q = 3*ln(X-48) + 10
 * 50 <= X <= 80: Q = 2*(X-65) + 48
 * X > 80: Q = 5*sqrt(X-79) + 58
 * @param X температура катализатора
 * @return значение показателя Q
 */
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

/*
 * Классифицирует одно измерение по значению Q.
 * Допустимый диапазон = [43.2; 52.8].
 * @param q значение показателя качества
 * @return норма или отклонение
 */
State classify_state(double q) {
    double tol_low = Q_NOM * (1.0 - TOLERANCE);
    double tol_high = Q_NOM * (1.0 + TOLERANCE);
    if (q >= tol_low && q <= tol_high)
        return STATE_OK;
    return STATE_WARNING;
}

/*
 * Определяет итоговое состояние по двум последовательным отклонениям
 * @param prev состояние предыдущего измерения
 * @param curr состояние текущего измерения
 * @return STATE_ALARM, STATE_WARNING или STATE_OK
 */
State process_sequence(State prev, State curr) {
    if (prev == STATE_WARNING && curr == STATE_WARNING)
        return STATE_ALARM;
    if (curr == STATE_WARNING)
        return STATE_WARNING;
    return STATE_OK;
}

/*
 * Переводит код состояния в строку для вывода.
 * @param s код состояния
 * @return понятное название состояния
 */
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
/**
 * Интерактивный режим работы программы с меню.
 * Цикл повторяется, пока пользователь не выберет выход.
 */
void run_interactive_mode(void) {
    int choice;

    while (1) {
        printf("========= МЕНЮ ПРОГРАММЫ =========\n");
        printf("1 - Обработать файл - вывод на экран\n");
        printf("2 - Обработать файл - вывод в отчёт\n");
        printf("3 - Выход\n");
        printf("==================================\n");
        printf("Ваш выбор: ");

        int read_result = scanf("%d", &choice);
        if (read_result == EOF) {
            return;
        }
        if (read_result != 1) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
                /* Пропускаем ошибочный ввод. */
            }
            fprintf(stderr, "\nОшибка ввода. Попробуйте снова.\n");
            continue;
        }

        switch (choice) {
        case 1:
            printf("\n--- Вывод на экран ---\n");
            process_file(DEFAULT_INPUT, NULL);
            break;
        case 2:
            printf("\n--- Вывод в файл ---\n");
            process_file(DEFAULT_INPUT, DEFAULT_OUTPUT);
            break;
        case 3:
            printf("\nПрограмма завершена.\n");
            return;
        default:
            fprintf(stderr, "\nНеверный выбор. Попробуйте снова.\n");
            break;
        }
    }
}
