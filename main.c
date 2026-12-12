#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>

#define K 2
#define MAX_LEN 32
#define COMPONENT_COUNT 3
#define INCIDENT_THRESHOLD 0.95f

int read_series(FILE *file, char name[], float arr[], int *n);
int validate_series(const float arr[], int n);
float compute_q(float x_curr, float x_prev);
int check_state(float q_previous, float q_last);
int evaluate_component(const float arr[], int n,
                       float *q_prev, float *q_last);
void print_component_report(const char name[], float q_prev, float q_last,
                            int q_count, int state);

int main(void) {
    FILE *file;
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
    printf("Назначение: чтение телеметрии из файла, расчёт Q и выявление инцидентов\n\n");

    file = fopen("telemetry.txt", "r");
    if (file == NULL) {
        printf("Ошибка: не удалось открыть файл telemetry.txt\n");
        return 1;
    }

    for (idx = 0; idx < COMPONENT_COUNT; ++idx) {
        n = 0;
        comp_name[0] = '\0';

        if (!read_series(file, comp_name, data, &n)) {
            printf("Компонент %s: ошибка чтения или некорректные входные данные.\n\n",
                   (comp_name[0] != '\0') ? comp_name : "UNKNOWN");
            continue;
        }

        q_prev = 0.0f;
        q_last = 0.0f;
        q_count = evaluate_component(data, n, &q_prev, &q_last);

        if (q_count >= 2) {
            state = check_state(q_prev, q_last);
        } else {
            state = -1;
        }

        print_component_report(comp_name, q_prev, q_last, q_count, state);
    }

    fclose(file);
    return 0;
}

int read_series(FILE *file, char name[], float arr[], int *n) {
    int i;

    if (fscanf(file, "%15s %d", name, n) != 2) {
        return 0;
    }

    if (*n < K + 2 || *n > MAX_LEN) {
        return 0;
    }

    for (i = 0; i < *n; ++i) {
        if (fscanf(file, "%f", &arr[i]) != 1) {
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
    if (q_last < q_previous || q_last < INCIDENT_THRESHOLD) {
        return 1;
    }

    return 0;
}

int evaluate_component(const float arr[], int n,
                       float *q_prev, float *q_last) {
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

void print_component_report(const char name[], float q_prev, float q_last,
                            int q_count, int state) {
    printf("Компонент: %s\n", name);

    if (q_count >= 2 && state != -1) {
        printf("Предпоследнее значение Q = %.5f\n", q_prev);
        printf("Последнее значение Q = %.5f\n", q_last);
        printf("Состояние: %s\n\n", (state == 1) ? "ИНЦИДЕНТ" : "НОРМА");
    } else {
        printf("Недостаточно значений Q для контроля.\n\n");
    }
}
