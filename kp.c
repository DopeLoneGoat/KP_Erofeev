#include <stdio.h>
#include <locale.h>
#include <math.h>

#define X_MIN    48.0
#define X_50     50.0
#define X_80     80.0
#define Q_NOM    48.0
#define TOLERANCE 0.10
#define STATE_OK  1
#define STATE_ERR 0

double calc_mean(const double* arr, int n);
double calc_std(const double* arr, int n);
double calc_min(const double* arr, int n);
double calc_max(const double* arr, int n);
int    read_temperature(double* x);
double calc_quality(double X);
int    classify_state(double q);
int    process_state(int s1, int s2);

int main(void) {
    double X1, X2, q1, q2, tol;
    int s1, s2;

    setlocale(LC_ALL, "RUS");

    printf("Программа мониторинга температуры катализатора\n");
    printf("Преобразует X в показатель качества Q и контролирует состояние процесса\n\n");
    printf("Введите два последовательных показания через пробел: X1 X2 = ");

    if (read_temperature(&X1) != 1 || read_temperature(&X2) != 1) {
        printf("Ошибка ввода данных\n");
        return 1;
    }

    if (X1 <= X_MIN || X2 <= X_MIN) {
        printf("Ошибка: температура должна быть больше %.0f °C\n", X_MIN);
        return 1;
    }

    q1 = calc_quality(X1);
    q2 = calc_quality(X2);

    printf("\nQ(%.2lf) = %.4lf\n", X1, q1);
    printf("Q(%.2lf) = %.4lf\n", X2, q2);

    tol = Q_NOM * TOLERANCE;
    printf("Допустимый диапазон Q: [%.2lf; %.2lf]\n", Q_NOM - tol, Q_NOM + tol);

    s1 = classify_state(q1);
    s2 = classify_state(q2);

    process_state(s1, s2);

    return 0;
}

int read_temperature(double* x) {
    return scanf("%lf", x);
}

double calc_quality(double X) {
    if (X < X_50) {
        return 3.0 * log(X - X_MIN) + 10.0;
    }
    else if (X <= X_80) {
        return 2.0 * (X - 65.0) + 48.0;
    }
    else {
        return 5.0 * sqrt(X - X_80 + 1.0) + 58.0;
    }
}

int classify_state(double q) {
    double tol = Q_NOM * TOLERANCE;
    if (q >= Q_NOM - tol && q <= Q_NOM + tol) {
        return STATE_OK;
    }
    return STATE_ERR;
}

int process_state(int s1, int s2) {
    if (s1 == STATE_ERR && s2 == STATE_ERR) {
        printf("Состояние: Отклонение\n");
    }
    else {
        printf("Состояние: Норма\n");
    }
    return 0;
}

double calc_mean(const double* arr, int n) {
    (void)arr; (void)n;
    return 0.0;
}

double calc_std(const double* arr, int n) {
    (void)arr; (void)n;
    return 0.0;
}

double calc_min(const double* arr, int n) {
    (void)arr; (void)n;
    return 0.0;
}

double calc_max(const double* arr, int n) {
    (void)arr; (void)n;
    return 0.0;
}
