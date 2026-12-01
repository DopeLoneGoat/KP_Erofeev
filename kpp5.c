#include <stdio.h>
#include <locale.h>
#include <math.h>
#include <string.h>
#include <windows.h>
#include "obyavl.h"

/*
 *   МОНИТОРИНГ РЕАКТОРА: температура катализатора
 *   Читает измерения X из файла, вычисляет показатель качества
 *   Q по формуле, определяет состояние процесса по двум последовательным отклонениям.
 *   Результаты выводятся или на экран или в файл отчёта.
 */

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