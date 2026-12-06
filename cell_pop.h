#ifndef CELL_POP_H_
#define CELL_POP_H_

#include "cell.h"
#include <stdint.h>
#include <string>

struct LayerParams {
  std::string name;
  uint32_t num_cells;
  uint32_t max_num_input;
  uint32_t max_num_output;
  float prob_input; /* probability that any given cell gets input from previous
                       layer*/
  float prob_output;
  float init_weight_min;
  float init_weight_max;

  float e_thresh_dec;
  CellParams cell_params;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(LayerParams, name, num_cells, max_num_input,
                                   max_num_output, prob_input, prob_output,
                                   init_weight_min, init_weight_max)
struct CellPopulation {
  LayerParams layer_params;
  std::vector<uint32_t> inputs;     /* input connectivity array */
  std::vector<uint32_t> outputs;    /* output connectivity array */
  std::vector<float> input_weights; // for now we test weights on binary input

  std::vector<float> voltages;
  std::vector<float> threshes;
  std::vector<uint32_t> t_since_lasts;
  std::vector<uint8_t> spikes;
};

void init_cell_pop(struct CellPopulation &cp, const LayerParams &lp);

void calc_cell_pop_poiss_step(struct CellPopulation &input_pop,
                              const struct SpikeGen &spike_gen, uint32_t ts);
void calc_cell_pop_act_step(struct CellPopulation &in_cell_pop,
                            struct CellPopulation &curr_cell_pop, uint32_t ts);
void calc_cell_pop_weight_updates(struct CellPopulation &in_cell_pop,
                                  struct CellPopulation &curr_cell_pop);

void print_inputs(struct CellPopulation &model_cell_pop);

#endif /* CELL_POP_H_ */
