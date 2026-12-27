#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <math.h>
#include "telemetry.h"

#define FILENAME_LEN 128

#ifndef MAX_POINTS
#define MAX_POINTS 32
#endif

#define MENU_LOAD_FILE  1
#define MENU_MANUAL     2
#define MENU_SHOW_DATA  3
#define MENU_ANALYZE    4
#define MENU_EXIT       0

static void clear_input(void);
static void show_data(struct Series series[]);
static void analyze(struct Series series[]);

int main(void) {
    struct Series series[COMPONENT_COUNT];
    char filename[FILENAME_LEN];
    int choice, i, n, status;
    int has_data = 0, is_calculated = 0;
    float value;

    system("chcp 1251 > nul");
    init_series(series, COMPONENT_COUNT);

    printf("=======================================================\n");
    printf(" Программа контроля облачной инфраструктуры (вариант 5)\n");
    printf(" Назначение: чтение телеметрии из файла, расчёт Q\n");
    printf(" и выявление инцидентов\n");
    printf("=======================================================\n\n");

    do {
        printf("Текущее состояние: данные %s\n",
            has_data ? "загружены" : "не загружены");
        printf("Меню режима работы:\n");
        printf("1 - Загрузить телеметрию из файла\n");
        printf("2 - Ввести данные вручную\n");
        printf("3 - Показать загруженные данные\n");
        printf("4 - Выполнить расчёт Q и контроль состояния\n");
        printf("0 - Выход\n");
        printf("Ваш выбор: ");

        if (scanf("%d", &choice) != 1) {
            clear_input();
            choice = -1;
        }

        switch (choice) {
        case MENU_LOAD_FILE:
            printf("\nВведите имя файла телеметрии (например, telemetry.txt): ");
            if (scanf("%127s", filename) != 1) {
                clear_input();
                printf("Ошибка ввода имени файла.\n\n");
                break;
            }
            clear_input();

            init_series(series, COMPONENT_COUNT);
            status = read_telemetry(filename, series, COMPONENT_COUNT);
            if (status <= 0) {
                has_data = 0;
                is_calculated = 0;
                printf("Ошибка: файл \"%s\" не найден или не читается.\n", filename);
                printf("Он должен лежать в папке проекта (рядом с .vcxproj).\n\n");
            }
            else {
                has_data = 1;
                is_calculated = 0;
                printf("\nЗагружено из файла \"%s\": записей %d.\n\n", filename, status);
                show_data(series);
            }
            break;

        case MENU_MANUAL:
            i = 0;
            while (i < COMPONENT_COUNT) {
                printf("\nКомпонент %s. Введите количество значений X (от 1 до %d): ",
                    series[i].code, MAX_POINTS);
                if (scanf("%d", &n) != 1 || n < 1 || n > MAX_POINTS) {
                    clear_input();
                    printf("Ошибка: количество значений должно быть от 1 до %d.\n", MAX_POINTS);
                    continue;
                }
                series[i].count = 0;
                while (series[i].count < n) {
                    printf("X[%d] = ", series[i].count + 1);
                    if (scanf("%f", &value) != 1 || !isfinite(value)) {
                        clear_input();
                        printf("Ошибка ввода. Введите конечное число.\n");
                        continue;
                    }
                    series[i].x[series[i].count] = value;
                    series[i].count++;
                }
                i++;
            }
            clear_input();
            has_data = 1;
            is_calculated = 0;
            printf("\nВведено вручную %d компонентов.\n\n", COMPONENT_COUNT);
            show_data(series);
            break;

        case MENU_SHOW_DATA:
            if (!has_data) {
                printf("\nДанные не загружены. Выберите пункт 1 или 2.\n\n");
                break;
            }
            printf("\n");
            show_data(series);
            break;

        case MENU_ANALYZE:
            if (!has_data) {
                printf("\nДанные телеметрии не загружены. Выберите пункт 1 или 2.\n\n");
                break;
            }
            printf("\n");
            analyze(series);
            is_calculated = 1;
            printf("\n");
            break;

        case MENU_EXIT:
            printf("Завершение работы программы.\n");
            break;

        default:
            printf("\nНеверный пункт меню. Повторите выбор.\n\n");
            break;
        }
    } while (choice != MENU_EXIT);

    return 0;
}

static void clear_input(void) {
    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF);
}

static void show_data(struct Series series[]) {
    int i, j;

    for (i = 0; i < COMPONENT_COUNT; ++i) {
        printf("Компонент %s (значений: %d):\n", series[i].code, series[i].count);
        if (series[i].count == 0) {
            printf("  нет данных\n");
            continue;
        }
        for (j = 0; j < series[i].count; ++j) {
            printf("  X[%d] = %.2f\n", j + 1, series[i].x[j]);
        }
    }
}

static void analyze(struct Series series[]) {
    int i, q_count, state, incidents = 0;
    float q_prev, q_last;

    for (i = 0; i < COMPONENT_COUNT; ++i) {
        printf("-------------------------------------------------------\n");
        if (!validate_series(series[i].x, series[i].count)) {
            printf("Компонент %s: некорректный ряд или недостаточно данных (n = %d).\n",
                series[i].code, series[i].count);
            continue;
        }

        q_prev = 0.0f;
        q_last = 0.0f;
        q_count = evaluate_component(series[i].x, series[i].count,
            &q_prev, &q_last);
        state = check_state(q_prev, q_last);

        printf("Компонент: %s (измерений в ряду: %d)\n",
            series[i].code, series[i].count);
        printf("Предпоследнее значение Q = %.5f\n", q_prev);
        printf("Последнее значение Q     = %.5f\n", q_last);
        printf("Состояние: %s\n", (state != 0) ? "ИНЦИДЕНТ" : "НОРМА");
        if (q_count >= 2) {
            printf("Вычислено значений Q: %d (сравнена пара Q_prev и Q_last).\n", q_count);
        }
        if (state != 0) {
            incidents++;
        }
    }
    printf("-------------------------------------------------------\n");
    printf("Итого инцидентов: %d из %d компонентов.\n", incidents, COMPONENT_COUNT);
}
