#include <stdio.h>
#include <locale.h>

#define _CRT_SECURE_NO_WARNINGS
#define K 2
#define MAX_LEN 32
#define COMPONENT_COUNT 3

int read_series(float arr[], int* n);
int validate_series(const float arr[], int n);
float compute_q(float x_curr, float x_prev);
int check_state(float q_previous, float q_last);
int evaluate_component(const float arr[], int n,
    float* q_prev, float* q_last);
void fill_sample_data(int index, char name[], float arr[], int* n);
void print_component_report(const char name[],
    float q_prev, float q_last, int q_count);

int main(void) {
    char comp_name[16];
    float data[MAX_LEN];
    int n;
    int idx;
    float q_prev;
    float q_last;
    int q_count;
    int state;

    setlocale(LC_ALL, "rus");

    printf("Программа контроля облачной инфраструктуры (вариант 5)\n");
    printf("Назначение: расчёт показателей Q и оценка состояния компонентов\n");

    for (idx = 0; idx < COMPONENT_COUNT; ++idx) {
        n = 0;

        fill_sample_data(idx, comp_name, data, &n);

        if (!validate_series(data, n)) {
            printf("Компонент %s: ошибка входных данных или длины ряда.\n\n",
                comp_name);
            continue;
        }

        q_prev = 0.0f;
        q_last = 0.0f;

        q_count = evaluate_component(data, n, &q_prev, &q_last);

        if (q_count >= 2) {
            state = check_state(q_prev, q_last);
        }
        else {
            state = -1;
        }

        print_component_report(comp_name, q_prev, q_last, q_count);
    }

    return 0;
}

int read_series(float arr[], int* n) {
    int i;

    if (scanf("%d", n) != 1) {
        return 0;
    }

    if (*n < K + 2 || *n > MAX_LEN) {
        return 0;
    }

    for (i = 0; i < *n; ++i) {
        if (scanf("%f", &arr[i]) != 1) {
            return 0;
        }
    }

    return validate_series(arr, *n);
}

int validate_series(const float arr[], int n) {
    int i;

    if (n < K + 2 || n > MAX_LEN) {
        return 0;
    }

    for (i = K; i < n; ++i) {
        if (arr[i - K] == 0.0f) {
            return 0;
        }
    }

    return 1;
}

float compute_q(float x_curr, float x_prev) {
    if (x_prev == 0.0f) {
        return 0.0f;
    }

    return x_curr / x_prev;
}

int check_state(float q_previous, float q_last) {
    return (q_last > q_previous) ? 1 : 0;
}

int evaluate_component(const float arr[], int n,
    float* q_prev, float* q_last) {
    int i;
    int q_count;
    float q_curr;

    q_count = 0;
    *q_prev = 0.0f;
    *q_last = 0.0f;

    for (i = K; i < n; ++i) {
        q_curr = compute_q(arr[i], arr[i - K]);

        if (q_count >= 1) {
            *q_prev = *q_last;
        }

        *q_last = q_curr;
        ++q_count;
    }

    return q_count;
}

void fill_sample_data(int index, char name[], float arr[], int* n) {
    float lat[4] = { 53.8f, 55.2f, 53.2f, 51.2f };
    float pwr[4] = { 43.7f, 44.2f, 44.7f, 51.1f };
    float qry[5] = { 32.0f, 31.3f, 30.6f, 35.2f, 34.5f };
    int i;

    if (index == 0) {
        snprintf(name, 16, "%s", "LAT");
        *n = 4;
        for (i = 0; i < *n; ++i) {
            arr[i] = lat[i];
        }
    }
    else if (index == 1) {
        snprintf(name, 16, "%s", "PWR");
        *n = 4;
        for (i = 0; i < *n; ++i) {
            arr[i] = pwr[i];
        }
    }
    else {
        snprintf(name, 16, "%s", "QRY");
        *n = 5;
        for (i = 0; i < *n; ++i) {
            arr[i] = qry[i];
        }
    }
}

void print_component_report(const char name[],
    float q_prev, float q_last, int q_count) {
    printf("Компонент: %s\n", name);

    if (q_count >= 2) {
        printf("Предпоследнее значение Q = %.5f\n", q_prev);
        printf("Последнее значение Q = %.5f\n", q_last);
        printf("Состояние: %s\n\n",
            (check_state(q_prev, q_last) == 1)
            ? "УСТОЙЧИВЫЙ РОСТ" : "НОРМА");
    }
    else {
        printf("Недостаточно значений Q для контроля.\n\n");
    }
}
