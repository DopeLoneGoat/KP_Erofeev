#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <math.h>
#define X_MIN 48.0
#define X_50 50.0
#define X_80 80.0
#define Q_NOM 48.0
#define TOLERANCE 0.10
#define STATE_OK 1
#define STATE_ERR 0

double Q(double X);
int check_control(double q);
int read_val(double* x);

int main() {
    setlocale(LC_ALL, "RUS");
    printf(" Программа мониторинга температуры катализатора в химическом реакторе\n");
    printf("Преобразует X в показатель качества Q и контролирует состояние процесса\n\n");
    double X1, X2;
    printf("Введите два последовательных показания X1 и X2: ");

    if (read_val(&X1) != 0 || read_val(&X2) != 0) {
        printf("Ошибка ввода данных\n");
        return 1;
    }

    if (X1 <= X_MIN || X2 <= X_MIN) {
        printf("Ошибка: X должно быть больше 48\n");
        return 1;
    }

    double q1 = Q(X1);
    double q2 = Q(X2);
    printf("\nQ(%.2lf) = %.4lf\n", X1, q1);
    printf("Q(%.2lf) = %.4lf\n", X2, q2);
    double tol = Q_NOM * TOLERANCE;
    printf("Допустимый диапазон: [%.2lf; %.2lf]\n", Q_NOM - tol, Q_NOM + tol);

    int s1 = check_control(q1);
    int s2 = check_control(q2);

    if (s1 == STATE_ERR && s2 == STATE_ERR) {
        printf("Состояние: Отклонение\n");
    }
    else {
        printf("Состояние: Норма\n");
    }
    return 0;
}
int read_val(double* x) {
    if (scanf("%lf", x) != 1) {
        return -1;
    }
    return 0;
}
double Q(double X) {
    if (X < X_50) {
        return 3 * log(X - X_MIN) + 10;
    }
    else if (X <= X_80) {
        return 2 * (X - 65) + 48;
    }
    else {
        return 5 * sqrt(X - X_80 + 1) + 58;
    }
}
int check_control(double q) {
    double tol = Q_NOM * TOLERANCE;
    if (q >= Q_NOM - tol && q <= Q_NOM + tol) {
        return STATE_OK;
    }
    return STATE_ERR;
}
