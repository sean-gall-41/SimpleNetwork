#include "cell_pop.h"
#include "cell.h"
#include "spike_gen.h"
#include "util.h"
#include <algorithm>
#include <cstddef>
#include <limits.h>

void init_cell_pop(struct CellPopulation &cp, const LayerParams &lp) {
  cp.inputs.resize(lp.max_num_input * lp.num_cells);
  cp.outputs.resize(lp.max_num_output * lp.num_cells);
  cp.input_weights.resize(lp.max_num_input * lp.num_cells);
  cp.voltages.resize(lp.num_cells);
  cp.threshes.resize(lp.num_cells);
  cp.t_since_lasts.resize(lp.num_cells);
  cp.spikes.resize(lp.num_cells);
  std::fill(cp.inputs.begin(), cp.inputs.end(), UINT_MAX);
  std::fill(cp.outputs.begin(), cp.outputs.end(), UINT_MAX);
  std::fill(cp.voltages.begin(), cp.voltages.end(), lp.cell_params.e_leak);
  std::fill(cp.threshes.begin(), cp.threshes.end(),
            lp.cell_params.e_thresh_base);
  // TODO: check that init t_since_last should be 0
  std::fill(cp.t_since_lasts.begin(), cp.t_since_lasts.end(), 0);
  std::fill(cp.spikes.begin(), cp.spikes.end(), '\000');
  std::generate(cp.input_weights.begin(), cp.input_weights.end(), [&lp] {
    return rand_float(lp.init_weight_min, lp.init_weight_max);
  });
  cp.layer_params = std::move(lp);
}

void calc_cell_pop_poiss_step(struct CellPopulation &input_pop,
                              const struct SpikeGen &spike_gen, uint32_t ts) {
  for (std::size_t i = 0; i < input_pop.layer_params.num_cells; ++i) {
    input_pop.threshes[i] += (input_pop.layer_params.cell_params.e_thresh_base -
                              input_pop.threshes[i]) *
                             input_pop.layer_params.e_thresh_dec;
    if (input_pop.t_since_lasts[i] >
        input_pop.layer_params.cell_params.absolute_refract) {
      input_pop.spikes[i] =
          spiked(spike_gen, i,
                 (input_pop.threshes[i] -
                  input_pop.layer_params.cell_params.e_thresh_base) /
                     (input_pop.layer_params.cell_params.e_thresh_max -
                      input_pop.layer_params.cell_params.e_thresh_base));
      input_pop.t_since_lasts[i] =
          (input_pop.spikes[i]) ? 0 : input_pop.t_since_lasts[i];
    } else
      input_pop.spikes[i] = '\000';
    input_pop.threshes[i] =
        input_pop.spikes[i] * input_pop.layer_params.cell_params.e_thresh_max +
        (1 - input_pop.spikes[i]) * input_pop.threshes[i];
    input_pop.t_since_lasts[i]++;
  }
}

float conductance_sum(float total_input, float prev_ts, float prev_v,
                      struct CellParams &cp) {
  float i_leak = -(prev_v - cp.e_leak) / cp.tau_m;
  float i_syn = -cp.g_syn_max * cp.p_syn_max * prev_ts *
                exp(1 - (prev_ts / cp.tau_s)) * (prev_v - cp.e_syn) /
                (cp.g_leak * cp.tau_m * cp.tau_s);
  return i_leak + total_input * i_syn;
}

// COOL because we can overload and apply whatever scheme we want.
// current scheme is RK4
void apply_integrate_scheme(std::size_t id, float total_input, float prev_ts,
                            float step_size, struct CellPopulation &cp) {
  float k_1, k_2, k_3, k_4;
  k_1 = conductance_sum(total_input, /*prev_ts + */ 0.0, cp.voltages[id],
                        cp.layer_params.cell_params);
  k_2 = conductance_sum(total_input, /*prev_ts + */ (step_size / 2),
                        cp.voltages[id] + step_size * (k_1 / 2),
                        cp.layer_params.cell_params);
  k_3 = conductance_sum(total_input, /*prev_ts + */ (step_size / 2),
                        cp.voltages[id] + step_size * (k_2 / 2),
                        cp.layer_params.cell_params);
  k_4 = conductance_sum(total_input, /*prev_ts + */ step_size,
                        cp.voltages[id] + step_size * k_3,
                        cp.layer_params.cell_params);

  cp.threshes[id] +=
      (cp.layer_params.cell_params.e_thresh_base - cp.threshes[id]) *
      cp.layer_params.e_thresh_dec;
  cp.voltages[id] += (k_1 + 2 * k_2 + 2 * k_3 + k_4) * (step_size / 6);
  cp.voltages[id] = (cp.voltages[id] > cp.layer_params.cell_params.e_thresh_max)
                        ? cp.layer_params.cell_params.e_thresh_max
                        : cp.voltages[id];
  if (cp.t_since_lasts[id] > cp.layer_params.cell_params.absolute_refract) {
    cp.spikes[id] = (cp.voltages[id] > cp.threshes[id]) ? '\001' : '\000';
    cp.t_since_lasts[id] = (cp.spikes[id]) ? 0 : cp.t_since_lasts[id];
  } else
    cp.spikes[id] = '\000';
  cp.threshes[id] = cp.spikes[id] * cp.layer_params.cell_params.e_thresh_max +
                    (1 - cp.spikes[id]) * cp.threshes[id];
  cp.t_since_lasts[id]++;
}

/*
 * Plan for the algorithm
 *     2) pre-compute the poisson spikes
 *     1) for every time step, for every cell, integrate inputs, update
 * conductances, then the voltage, determine spikes
 */
void calc_cell_pop_act_step(struct CellPopulation &in_cell_pop,
                            struct CellPopulation &curr_cell_pop, uint32_t ts) {
  for (uint32_t i = 0; i < curr_cell_pop.layer_params.num_cells; i++) {
    float total_input = 0;
    for (uint32_t j = 0; j < curr_cell_pop.layer_params.max_num_input; j++) {
      uint32_t in_id =
          curr_cell_pop
              .inputs[i * curr_cell_pop.layer_params.max_num_input + j];
      float in_weight =
          curr_cell_pop
              .input_weights[i * curr_cell_pop.layer_params.max_num_input + j];
      if (in_id != UINT_MAX) {
        total_input += in_cell_pop.spikes[in_id] * in_weight;
      }
    }
    apply_integrate_scheme(i, total_input, (float)(ts - 1), 1.0, curr_cell_pop);
  }
}

void calc_cell_pop_weight_updates(struct CellPopulation &in_cell_pop,
                                  struct CellPopulation &curr_cell_pop) {
  // for (uint32_t i = 0; i < curr_cell_pop->num_cells; i++) {
  //   for (uint32_t j = 0; j < curr_cell_pop->max_num_input; j++) {
  //     uint32_t in_id =
  //         curr_cell_pop->inputs[i * curr_cell_pop->max_num_input + j];
  //     uint8_t in_spike = in_cell_pop->cells[in_id].spike;
  //     uint8_t out_spike = curr_cell_pop->cells[i].spike;
  //     curr_cell_pop->input_weights[i * curr_cell_pop->max_num_input + j] +=
  //         0.01 * in_spike * out_spike; // Hebb Rule
  //   }
  // }
}

void print_inputs(struct CellPopulation &model_cell_pop) {
  // for (uint32_t i = 0;
  //      i < model_cell_pop->max_num_input * model_cell_pop->num_cells; i++) {
  //   printf("input id: %d, input val: %d\n", i, model_cell_pop->inputs[i]);
  // }
}
