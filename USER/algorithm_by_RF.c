#include "algorithm_by_RF.h"
#include <math.h>
#include "sys.h"
#include "usart.h"

// ===== 关键常量定义 =====
const double sum_X2 = 281237.5;

// ===== 调整阈值以提高检测灵敏度 =====
const float min_autocorrelation_ratio = 0.15;  // 降低阈值，提高检测灵敏度
const float min_pearson_correlation = 0.7;     // 降低相关系数阈值

const int32_t BUFFER_SIZE = FS*ST;
const int32_t FS60 = FS*60;
const int32_t LOWEST_PERIOD = FS60/MAX_HR;
const int32_t HIGHEST_PERIOD = FS60/MIN_HR;
const float mean_X = (float)(BUFFER_SIZE-1)/2.0;

typedef enum {false = 0, true = 1} bool;

// ===== 修改：移除心率跳变限制 =====
// 允许自由跳变，只做基本验证
int32_t validate_heart_rate(int32_t current_hr, int32_t last_hr) {
    // 如果没有上一次的有效心率，直接返回
    if(last_hr <= 0) {
        return current_hr;
    }
    
    // 如果当前心率有效且在合理范围内，直接返回
    if(current_hr >= 40 && current_hr <= 180) {
        return current_hr;
    }
    
    // 如果当前心率不在合理范围，返回上次值
    return last_hr;
}


// ===== 新增：快速周期检测函数 =====
// 使用更简单的方法快速检测心率周期
int32_t fast_period_detection(float *pn_x, int32_t n_size, float *ratio) {
    int32_t best_lag = 0;
    float best_correlation = 0.0;
    float aut_lag0 = rf_autocorrelation(pn_x, n_size, 0);
    
    // 在合理的心率范围内搜索（40-180 bpm对应的周期）
    for(int32_t lag = LOWEST_PERIOD; lag <= HIGHEST_PERIOD; lag += 2) {
        float corr = rf_autocorrelation(pn_x, n_size, lag);
        float normalized_corr = corr / aut_lag0;
        
        if(normalized_corr > best_correlation && normalized_corr > min_autocorrelation_ratio) {
            best_correlation = normalized_corr;
            best_lag = lag;
        }
    }
    
    *ratio = best_correlation;
    return best_lag;
}

void rf_heart_rate_and_oxygen_saturation(uint32_t *pun_ir_buffer, int32_t n_ir_buffer_length, uint32_t *pun_red_buffer, float *pn_spo2, int8_t *pch_spo2_valid, 
                int32_t *pn_heart_rate, int8_t *pch_hr_valid, float *ratio, float *correl)
{
  int32_t k;  
  static int32_t n_last_peak_interval = LOWEST_PERIOD;
  static int32_t n_last_valid_hr = 0;
  float f_ir_mean, f_red_mean, f_ir_sumsq, f_red_sumsq;
  float f_y_ac, f_x_ac, xy_ratio;
  float beta_ir, beta_red, x;
  float an_x[BUFFER_SIZE], *ptr_x;
  float an_y[BUFFER_SIZE], *ptr_y;

  // ===== 快速均值计算 =====
  f_ir_mean = 0.0; 
  f_red_mean = 0.0;
  for (k=0; k<n_ir_buffer_length; ++k) {
    f_ir_mean += pun_ir_buffer[k];
    f_red_mean += pun_red_buffer[k];
  }
  f_ir_mean = f_ir_mean/n_ir_buffer_length;
  f_red_mean = f_red_mean/n_ir_buffer_length;
  
  // ===== 去趋势处理 =====
  for (k=0, ptr_x=an_x, ptr_y=an_y; k<n_ir_buffer_length; ++k, ++ptr_x, ++ptr_y) {
    *ptr_x = pun_ir_buffer[k] - f_ir_mean;
    *ptr_y = pun_red_buffer[k] - f_red_mean;
  }

  beta_ir = rf_linear_regression_beta(an_x, mean_X, sum_X2);
  beta_red = rf_linear_regression_beta(an_y, mean_X, sum_X2);
  for(k=0, x=-mean_X, ptr_x=an_x, ptr_y=an_y; k<n_ir_buffer_length; ++k, ++x, ++ptr_x, ++ptr_y) {
    *ptr_x -= beta_ir*x;
    *ptr_y -= beta_red*x;
  }
  
  f_y_ac = rf_rms(an_y, n_ir_buffer_length, &f_red_sumsq);
  f_x_ac = rf_rms(an_x, n_ir_buffer_length, &f_ir_sumsq);

  *correl = rf_Pcorrelation(an_x, an_y, n_ir_buffer_length)/sqrt(f_red_sumsq*f_ir_sumsq);
  
  // ===== 修改：使用快速周期检测 =====
  if(*correl >= min_pearson_correlation) {
    // 尝试快速周期检测
    n_last_peak_interval = fast_period_detection(an_x, BUFFER_SIZE, ratio);
    
    // 如果快速检测失败，使用原有方法
    if(n_last_peak_interval == 0) {
      if(LOWEST_PERIOD == n_last_peak_interval) 
        rf_initialize_periodicity_search(an_x, BUFFER_SIZE, &n_last_peak_interval, HIGHEST_PERIOD, min_autocorrelation_ratio, f_ir_sumsq);
      
      if(n_last_peak_interval != 0)
        rf_signal_periodicity(an_x, BUFFER_SIZE, &n_last_peak_interval, LOWEST_PERIOD, HIGHEST_PERIOD, min_autocorrelation_ratio, f_ir_sumsq, ratio);
    }
  } else {
    n_last_peak_interval = 0;
  }

  if(n_last_peak_interval != 0) {
    *pn_heart_rate = (int32_t)(FS60/n_last_peak_interval);
    
    // ===== 应用心率跳变控制 =====
    *pn_heart_rate = validate_heart_rate(*pn_heart_rate, n_last_valid_hr);
    
    // 保存这次的有效心率
    n_last_valid_hr = *pn_heart_rate;
    *pch_hr_valid = 1;
  } else {
    n_last_peak_interval = LOWEST_PERIOD;
    *pn_heart_rate = -999;
    *pch_hr_valid = 0;
    *pn_spo2 = -999;
    *pch_spo2_valid = 0; 
    return;
  }

  // ===== 血氧计算（保持不变） =====
  xy_ratio = (f_y_ac*f_ir_mean)/(f_x_ac*f_red_mean);
  if(xy_ratio > 0.02 && xy_ratio < 1.84) {
    *pn_spo2 = (-45.060*xy_ratio + 30.354)*xy_ratio + 94.845;
    *pch_spo2_valid = 1;
  } else {
    *pn_spo2 = -999;
    *pch_spo2_valid = 0; 
  }
}

// 其余函数保持不变...
float rf_linear_regression_beta(float *pn_x, float xmean, float sum_x2)
{
  float x, beta, *pn_ptr;
  beta = 0.0;
  for(x=-xmean, pn_ptr=pn_x; x<=xmean; ++x, ++pn_ptr)
    beta += x*(*pn_ptr);
  return beta/sum_x2;
}

float rf_autocorrelation(float *pn_x, int32_t n_size, int32_t n_lag) 
{
  int16_t i, n_temp = n_size-n_lag;
  float sum = 0.0, *pn_ptr;
  if(n_temp <= 0) return sum;
  for (i=0, pn_ptr=pn_x; i<n_temp; ++i, ++pn_ptr) {
    sum += (*pn_ptr)*(*(pn_ptr+n_lag));
  }
  return sum/n_temp;
}

void rf_initialize_periodicity_search(float *pn_x, int32_t n_size, int32_t *p_last_periodicity, int32_t n_max_distance, float min_aut_ratio, float aut_lag0)
{
  int32_t n_lag;
  float aut, aut_right;
  n_lag = *p_last_periodicity;
  aut_right = aut = rf_autocorrelation(pn_x, n_size, n_lag);
  
  if(aut/aut_lag0 >= min_aut_ratio) {
    do {
      aut = aut_right;
      n_lag += 2;
      aut_right = rf_autocorrelation(pn_x, n_size, n_lag);
    } while(aut_right/aut_lag0 >= min_aut_ratio && aut_right<aut && n_lag<=n_max_distance);
    
    if(n_lag > n_max_distance) {
      *p_last_periodicity = 0;
      return;
    }
    aut = aut_right;
  }
  
  do {
    aut = aut_right;
    n_lag += 2;
    aut_right = rf_autocorrelation(pn_x, n_size, n_lag);
  } while(aut_right/aut_lag0 < min_aut_ratio && n_lag<=n_max_distance);
  
  if(n_lag > n_max_distance) {
    *p_last_periodicity = 0;
  } else
    *p_last_periodicity = n_lag;
}

void rf_signal_periodicity(float *pn_x, int32_t n_size, int32_t *p_last_periodicity, int32_t n_min_distance, int32_t n_max_distance, float min_aut_ratio, float aut_lag0, float *ratio)
{
  int32_t n_lag;
  float aut, aut_left, aut_right, aut_save;
  bool left_limit_reached = false;
  
  n_lag = *p_last_periodicity;
  aut_save = aut = rf_autocorrelation(pn_x, n_size, n_lag);
  
  aut_left = aut;
  do {
    aut = aut_left;
    n_lag--;
    aut_left = rf_autocorrelation(pn_x, n_size, n_lag);
  } while(aut_left>aut && n_lag>=n_min_distance);
  
  if(n_lag < n_min_distance) {
    left_limit_reached = true;
    n_lag = *p_last_periodicity;
    aut = aut_save;
  } else n_lag++;
  
  if(n_lag == *p_last_periodicity) {
    aut_right = aut;
    do {
      aut = aut_right;
      n_lag++;
      aut_right = rf_autocorrelation(pn_x, n_size, n_lag);
    } while(aut_right>aut && n_lag<=n_max_distance);
    
    if(n_lag > n_max_distance) n_lag = 0;
    else n_lag--;
    if(n_lag == *p_last_periodicity && left_limit_reached) n_lag = 0;
  }
  
  *ratio = aut/aut_lag0;
  if(*ratio < min_aut_ratio) n_lag = 0;
  *p_last_periodicity = n_lag;
}

float rf_rms(float *pn_x, int32_t n_size, float *sumsq) 
{
  int16_t i;
  float r, *pn_ptr;
  (*sumsq) = 0.0;
  for (i=0, pn_ptr=pn_x; i<n_size; ++i, ++pn_ptr) {
    r = (*pn_ptr);
    (*sumsq) += r*r;
  }
  (*sumsq) /= n_size;
  return sqrt(*sumsq);
}

float rf_Pcorrelation(float *pn_x, float *pn_y, int32_t n_size)
{
  int16_t i;
  float r, *x_ptr, *y_ptr;
  r = 0.0;
  for (i=0, x_ptr=pn_x, y_ptr=pn_y; i<n_size; ++i, ++x_ptr, ++y_ptr) {
    r += (*x_ptr)*(*y_ptr);
  }
  r /= n_size;
  return r;
}