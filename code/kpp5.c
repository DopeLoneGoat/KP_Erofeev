#include <stdio.h>
#include <locale.h>
#include <string.h>
#include "obyavl.h"

/*
 *   МОНИТОРИНГ РЕАКТОРА: температура катализатора
 *   Читает измерения X из файла или stdin, вычисляет показатель качества
 *   Q по формуле, определяет состояние процесса по двум последовательным отклонениям.
 *   Результаты выводятся или на экран или в файл отчёта.
 */
 /*
  * Автоматический режим, чтение из stdin или режим с меню.
  * @param argc количество аргументов командной строки
  * @param argv массив строк аргументов командной строки
  * @return 0 при успехе
  */
int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "RUS");

    printf("=== МОНИТОРИНГ РЕАКТОРА ===\n");
    printf("Параметр: Температура катализатора (X)\n");
    printf("Q0 = %.2f, допуск +/- %.0f%%\n\n", Q_NOM, TOLERANCE * 100);

    if (argc >= 2) {
        if (strcmp(argv[1], "--menu") == 0) {
            run_interactive_mode();
            return 0;
        }
        return process_file(argv[1], NULL);
    }
    return process_file(NULL, NULL);
}
