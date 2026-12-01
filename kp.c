/*
 *   МОНИТОРИНГ РЕАКТОРА: температура катализатора
 *   Читает измерения X из файла, вычисляет показатель качества
 *   Q по формуле, определяет состояние процесса по двум последовательным отклонениям.
 *   Результаты выводятся или на экран или в файл отчёта.
 */

#include <stdio.h>
#include <locale.h>
#include <math.h>
#include <string.h>
#include <windows.h>

#define X_MIN_RANGE 20.0
#define X_MAX_RANGE 120.0
#define X_50        50.0
#define X_80        80.0
#define Q_NOM       48.0
#define TOLERANCE   0.10
#define MAX_LINE    256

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

/*
 * Автоматический режим, если передано имя файла или с меню.
 * @param argc количество символов в одной строке
 * @param argv массив строк
 * @return 0 при успехе
 */
int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "RUS");
    int choice;

    printf("=== МОНИТОРИНГ РЕАКТОРА ===\n");
    printf("Параметр: Температура катализатора (X)\n");
    printf("Q0 = %.2f, допуск +/- %.0f%%\n\n", Q_NOM, TOLERANCE * 100);

    /* Автоматический режим, имя файла если есть */
    if (argc >= 2) {
        printf("Автоматический режим: файл %s\n", argv[1]);
        return process_file(argv[1], NULL);
    }

    /* Режим с меню */
    while (1) {
        show_menu();

        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            printf("\nОшибка ввода. Попробуйте снова.\n");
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
            return 0;
        default:
            printf("\nНеверный выбор. Попробуйте снова.\n");
            break;
        }
    }

    return 0;
}

/*
 * Выводит меню программы на экран.
 */
void show_menu() {
    printf("========= МЕНЮ ПРОГРАММЫ =========\n");
    printf("1 - Обработать файл - вывод на экран\n");
    printf("2 - Обработать файл - вывод в отчёт\n");
    printf("3 - Выход\n");
    printf("==================================\n");
    printf("Ваш выбор: ");
}

/*
 * Обрабатывает файл измерений температуры.
 * Для каждой строки X, Q, состояние, вывод.
 * Тревога, толко если два последовательных отклонения
 * @param input_file имя входного файла
 * @param output_file имя файла отчёта
 * @return 0 при успехе, 1 при ошибке открытия
 */
int process_file(const char* input_file, const char* output_file) {
    FILE* fin = fopen(input_file, "r");
    if (fin == NULL) {
        printf("Ошибка: не удалось открыть файл %s\n", input_file);
        return 1;
    }

    FILE* fout = NULL;
    if (output_file != NULL) {
        fout = fopen(output_file, "w");
        if (fout == NULL) {
            printf("Ошибка: не удалось создать файл \"%s\"\n", output_file);
            fclose(fin);
            return 1;
        }
    }

    /* Выбираем куда выводить в файл отчёта или экран */
    FILE* out;
    if (fout != NULL) {
        out = fout;
    }
    else {
        out = stdout;
    }

    double X, q;
    State curr_state, prev_state = STATE_OK;
    int line_num = 0, errors = 0, alarms = 0;

    fprintf(out, "=== МОНИТОРИНГ РЕАКТОРА ===\n");
    fprintf(out, "Файл: %s\n", input_file);
    fprintf(out, "Q0 = %.2f, допуск +/- %.0f%%\n", Q_NOM, TOLERANCE * 100);
    fprintf(out, "Допустимый диапазон Q: [%.2f; %.2f]\n\n",
        Q_NOM * (1.0 - TOLERANCE), Q_NOM * (1.0 + TOLERANCE));
    fprintf(out, "  №  |    X     |     Q      | Состояние\n");
    fprintf(out, "--------------------------------------------\n");

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), fin) != NULL) {
        line_num++;

        if (sscanf(line, "%lf", &X) != 1) {
            fprintf(out, "%4d | ???      | ???        | НЕКОРРЕКТНАЯ ЗАПИСЬ\n", line_num);
            errors++;
            continue;
        }

        if (X < X_MIN_RANGE || X > X_MAX_RANGE) {
            fprintf(out, "%4d | %8.2f | ???        | ВНЕ ДИАПАЗОНА\n", line_num, X);
            errors++;
            continue;
        }

        q = calc_quality(X);
        curr_state = classify_state(q);
        State final_state = process_sequence(prev_state, curr_state);
        if (final_state == STATE_ALARM) alarms++;

        fprintf(out, "%4d | %8.2f | %10.4f | %s\n",
            line_num, X, q, state_to_string(final_state));

        prev_state = curr_state;
    }

    if (fclose(fin) != 0) {
        printf("Ошибка: не удалось закрыть входной файл\n");
    }
    if (fout != NULL && fclose(fout) != 0) {
        printf("Ошибка: не удалось закрыть выходной файл\n");
    }

    printf("\n--- Итог ---\n");
    if (line_num == 0) {
        printf("Файл пуст.\n");
    }
    else {
        printf("Всего строк: %d\n", line_num);
        printf("Ошибок: %d\n", errors);
        printf("Тревог (2 подряд): %d\n", alarms);
        if (output_file != NULL) {
            printf("Подробный отчёт сохранён в: %s\n", output_file);
        }
    }
    return 0;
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
 * Определяет итоговое состояние по двум последоватеьным отклонениям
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
