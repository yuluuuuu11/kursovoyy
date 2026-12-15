#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "telemetry.h"

int main(void) {
    struct Series series[COMPONENT_COUNT];
    int i;
    int status;
    float q_prev;
    float q_last;
    int q_count;
    int state;

    setlocale(LC_ALL, "rus");

    printf("Программа контроля облачной инфраструктуры (вариант 5)\n");
    printf("Назначение: чтение телеметрии из файла, расчёт Q и выявление инцидентов\n\n");

    init_series(series, COMPONENT_COUNT);

    status = read_telemetry("telemetry.txt", series, COMPONENT_COUNT);
    if (status <= 0) {
        return 1;
    }

    for (i = 0; i < COMPONENT_COUNT; ++i) {
        if (!validate_series(series[i].x, series[i].count)) {
            printf("Компонент %s: некорректный ряд или недостаточно данных (n = %d).\n\n",
                   series[i].code, series[i].count);
            continue;
        }

        q_prev = 0.0f;
        q_last = 0.0f;
        q_count = evaluate_component(series[i].x, series[i].count, &q_prev, &q_last);

        if (q_count >= 2) {
            state = check_state(q_prev, q_last);
        } else {
            state = -1;
        }

        print_component_report(series[i].code, q_prev, q_last, q_count, state);
    }

    return 0;
}
