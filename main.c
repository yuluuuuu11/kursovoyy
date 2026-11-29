#include <stdio.h>
#include <locale.h>

#define K 2
#define MAX_LEN 32
#define COMPONENT_COUNT 3

int read_data(float arr[], int n_arr[]);
float compute_q(float x_curr, float x_prev);
int check_state(float q_previous, float q_last);
void set_name(char name[], char c0, char c1, char c2);
void fill_sample_data(int index, char name[], float arr[], int n_arr[]);
void print_component_report(const char name[], const float arr[], int n);

int main(void) {
    char comp_name[16];
    float data[MAX_LEN];
    int n_box[1];
    int idx;

    setlocale(LC_ALL, "");

    printf("Программа контроля облачной инфраструктуры (вариант 5)\n");
    printf("Назначение: расчёт показателей Q и оценка состояния компонентов\n");

    for (idx = 0; idx < COMPONENT_COUNT; ++idx) {
        n_box[0] = 0;
        fill_sample_data(idx, comp_name, data, n_box);
        if (read_data(data, n_box)) {
            print_component_report(comp_name, data, n_box[0]);
        } else {
            printf("Компонент %s: ошибка входных данных или длины ряда.\n\n", comp_name);
        }
    }

    return 0;
}

int read_data(float arr[], int n_arr[]) {
    int i;
    int n;

    n = n_arr[0];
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

void set_name(char name[], char c0, char c1, char c2) {
    name[0] = c0;
    name[1] = c1;
    name[2] = c2;
    name[3] = '\0';
}

void fill_sample_data(int index, char name[], float arr[], int n_arr[]) {
    float lat[4] = {53.8f, 55.2f, 53.2f, 51.2f};
    float pwr[5] = {43.7f, 44.2f, 44.7f, 51.1f};
    float qry[6] = {32.0f, 31.3f, 30.6f, 35.2f, 34.5f};
    int i;

    if (index == 0) {
        set_name(name, 'L', 'A', 'T');
        n_arr[0] = 4;
        for (i = 0; i < n_arr[0]; ++i) {
            arr[i] = lat[i];
        }
    } else if (index == 1) {
        set_name(name, 'P', 'W', 'R');
        n_arr[0] = 5;
        for (i = 0; i < n_arr[0]; ++i) {
            arr[i] = pwr[i];
        }
    } else {
        set_name(name, 'Q', 'R', 'Y');
        n_arr[0] = 6;
        for (i = 0; i < n_arr[0]; ++i) {
            arr[i] = qry[i];
        }
    }
}

void print_component_report(const char name[], const float arr[], int n) {
    int i;
    int q_count;
    float q_curr;
    float q_previous;
    float q_last;
    int state;

    q_count = 0;
    q_previous = 0.0f;
    q_last = 0.0f;

    printf("Компонент: %s\n", name);
    for (i = K; i < n; ++i) {
        q_curr = compute_q(arr[i], arr[i - K]);
        ++q_count;
        printf("Q%d = %.5f\n", q_count, q_curr);
        if (q_count >= 2) {
            q_previous = q_last;
        }
        q_last = q_curr;
    }

    if (q_count >= 2) {
        state = check_state(q_previous, q_last);
        printf("Состояние: %s\n\n", (state == 1) ? "УСТОЙЧИВЫЙ РОСТ" : "НОРМА");
    } else {
        printf("Недостаточно значений Q для контроля.\n\n");
    }
}
