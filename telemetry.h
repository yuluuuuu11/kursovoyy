#ifndef TELEMETRY_H
#define TELEMETRY_H

#define K 2
#define MAX_LEN 32
#define COMPONENT_COUNT 3
#define CODE_LEN 8
#define LINE_LEN 256
#define INCIDENT_THRESHOLD 0.95f

struct Series {
    char code[CODE_LEN];
    float t[MAX_LEN];
    float x[MAX_LEN];
    int count;
};

void init_series(struct Series series[], int comp_count);
int find_component(const struct Series series[], int comp_count, const char code[]);
int read_telemetry(const char filename[], struct Series series[], int comp_count);
int validate_series(const float arr[], int n);
float compute_q(float x_curr, float x_prev);
int check_state(float q_previous, float q_last);
int evaluate_component(const float arr[], int n,
                       float *q_prev, float *q_last);
void print_component_report(const char name[], float q_prev, float q_last,
                            int q_count, int state);

#endif
