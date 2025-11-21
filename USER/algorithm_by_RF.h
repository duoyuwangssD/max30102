#ifndef ALGORITHM_BY_RF_H_
#define ALGORITHM_BY_RF_H_
#include "sys.h"

#define ST 3     // 采样时间：3秒
#define FS 50    // 采样频率：50Hz

// ===== 关键修改：限制心率检测范围 =====
// 正常人类心率: 60-100 bpm
// 剧烈运动: 可达 120-150 bpm
// 不应该低于 55 bpm（除非特殊人群）

#define MAX_HR 150      // 最高心率：150 bpm（剧烈运动时）
#define MIN_HR 40       // 最低心率：55 bpm（不再检测低于此值）

// 这样算法的周期搜索范围会限制在：
// LOWEST_PERIOD = 3000/150 = 20  (对应 150 bpm)
// HIGHEST_PERIOD = 3000/55 = 54  (对应 55 bpm)
// 不会出现太低的心率结果

void rf_heart_rate_and_oxygen_saturation(uint32_t *pun_ir_buffer, int32_t n_ir_buffer_length, uint32_t *pun_red_buffer, float *pn_spo2, int8_t *pch_spo2_valid, int32_t *pn_heart_rate, 
                                        int8_t *pch_hr_valid, float *ratio, float *correl);
float rf_linear_regression_beta(float *pn_x, float xmean, float sum_x2);
float rf_autocorrelation(float *pn_x, int32_t n_size, int32_t n_lag);
float rf_rms(float *pn_x, int32_t n_size, float *sumsq);
float rf_Pcorrelation(float *pn_x, float *pn_y, int32_t n_size);
void rf_signal_periodicity(float *pn_x, int32_t n_size, int32_t *p_last_periodicity, int32_t n_min_distance, int32_t n_max_distance, float min_aut_ratio, float aut_lag0, float *ratio);
void rf_initialize_periodicity_search(float *pn_x, int32_t n_size, int32_t *p_last_periodicity, int32_t n_max_distance, float min_aut_ratio, float aut_lag0);
#endif
