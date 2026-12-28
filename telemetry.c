#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "telemetry.h"

void init_series(struct Series series[], int comp_count) {
    const char* names[COMPONENT_COUNT] = { "LAT", "PWR", "QRY" };
    int i;

    for (i = 0; i < comp_count; ++i) {
        if (i < COMPONENT_COUNT) {
            strcpy(series[i].code, names[i]);
        }
        else {
            series[i].code[0] = '\0';
        }
        series[i].count = 0;
    }
}

int find_component(const struct Series series[], int comp_count, const char code[]) {
    int i;

    for (i = 0; i < comp_count; ++i) {
        if (strcmp(series[i].code, code) == 0) {
            return i;
        }
    }

    return -1;
}

int read_telemetry(const char filename[], struct Series series[], int comp_count) {
    FILE* file;
    char code[CODE_LEN];
    float t_val;
    float x_val;
    int ch;
    int record_no = 0;
    int total_ok = 0;
    int idx;
    int parsed;
    int read_error = 0;
    int close_error = 0;

    file = fopen(filename, "r");
    if (file == NULL) {
        printf("Ошибка: не удалось открыть файл %s\n", filename);
        return -1;
    }

    while ((parsed = fscanf(file, " %7s %f %f", code, &t_val, &x_val)) != EOF) {
        ++record_no;

        if (parsed != 3) {
            printf("Запись %d: некорректные данные, остаток строки пропущен.\n", record_no);
            while ((ch = fgetc(file)) != '\n' && ch != EOF) {
            }
            if (ch == EOF) {
                break;
            }
            continue;
        }

        if (!isfinite(t_val) || !isfinite(x_val)) {
            printf("Запись %d: нечисловое значение (NaN/Inf), пропущена.\n", record_no);
            continue;
        }

        idx = find_component(series, comp_count, code);
        if (idx == -1) {
            printf("Запись %d: неизвестный код компонента '%s', пропущена.\n",
                record_no, code);
            continue;
        }

        if (series[idx].count >= MAX_LEN) {
            printf("Запись %d: переполнение массива для компонента '%s' (макс. %d), пропущена.\n",
                record_no, series[idx].code, MAX_LEN);
            continue;
        }

        series[idx].t[series[idx].count] = t_val;
        series[idx].x[series[idx].count] = x_val;
        series[idx].count++;
        total_ok++;
    }

    if (ferror(file)) {
        printf("Ошибка чтения из файла %s.\n", filename);
        read_error = 1;
    }

    if (fclose(file) != 0) {
        printf("Ошибка закрытия файла %s.\n", filename);
        close_error = 1;
    }

    if (read_error || close_error) {
        return -1;
    }

    if (total_ok == 0) {
        printf("Файл %s пуст или не содержит корректных записей.\n", filename);
        return 0;
    }

    return total_ok;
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
