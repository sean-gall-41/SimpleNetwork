#ifndef CELL_H_
#define CELL_H_

#include "json.h"
#include <stdint.h>

using json = nlohmann::json;

struct CellParams {
  float tau_m;
  float e_thresh_base;
  float e_thresh_dec_tau;
  float e_thresh_max;
  float e_leak;
  float g_leak;
  float e_syn;
  float g_syn_max;
  float p_syn_max;
  float tau_s;
  uint32_t absolute_refract;
  uint32_t num_inputs;
  uint32_t num_outputs;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CellParams, tau_m, e_thresh_base,
                                   e_thresh_dec_tau, e_thresh_max, e_leak,
                                   g_leak, e_syn, g_syn_max, p_syn_max, tau_s,
                                   absolute_refract, num_inputs, num_outputs)
#endif /* CELL_H_ */
