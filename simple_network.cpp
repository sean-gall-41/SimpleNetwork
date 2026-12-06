#include "simple_network.h"
#include "cell_pop.h"
#include "set.h"
#include "spike_gen.h"
#include "util.h"
#include <cmath>
#include <limits.h>

void init_network_layers(struct network &model_network, json &sim_params) {
  const json &global_cell = sim_params.at("cell");
  for (const json &jl : sim_params.at("layers")) {
    LayerParams lp = jl.get<LayerParams>();
    json cell = global_cell;
    if (jl.contains("cell"))
      cell.merge_patch(jl["cell"]);
    lp.cell_params = cell.get<CellParams>();
    struct CellPopulation cp;
    init_cell_pop(cp, lp);
    // TODO: find a better place to put this rando assignment
    // ALSO: if i put this assignment before init_cell_pop
    // the e_thresh_dec var gets 0...something something ownership
    cp.layer_params.e_thresh_dec =
        1 - std::exp(-1.0 / lp.cell_params.e_thresh_dec_tau);
    model_network.layers.push_back(cp);
  }
}

static void init_cell_pop_input_connections(struct CellPopulation &pre_layer,
                                            struct CellPopulation &curr_layer) {
  SimpleSet pre_ids;
  set_init(&pre_ids);
  for (uint32_t i = 0; i < curr_layer.layer_params.num_cells; i++) {
    // by re-adding to set of possible inputs, we leave
    // (for now) the number of outputs un-constrained
    for (uint32_t j = 0; j < pre_layer.layer_params.num_cells; j++) {
      set_add(&pre_ids, j);
    }

    for (uint32_t j = 0; j < curr_layer.layer_params.max_num_input; j++) {
      float rng = rand_float(0.0, 1.0);
      // are we eligible to make a connection? from this input number (j) at
      // this cell (i)?
      if (rng < curr_layer.layer_params.prob_input &&
          curr_layer.inputs[i * curr_layer.layer_params.max_num_input + j] ==
              UINT_MAX) {
        while (1) {
          uint32_t candidate_id = rand_int(0, pre_layer.layer_params.num_cells);
          if (set_contains(&pre_ids, candidate_id) == SET_TRUE) {
            curr_layer.inputs[i * curr_layer.layer_params.max_num_input + j] =
                candidate_id;
            set_remove(&pre_ids, candidate_id);
            break;
          }
        }
      }
    }
  }
  set_destroy(&pre_ids);
}

void init_network_connections(struct network &model_network) {
  for (std::size_t i = 1; i < model_network.layers.size(); ++i) {
    init_cell_pop_input_connections(model_network.layers[i - 1],
                                    model_network.layers[i]);
  }
}

/*
 * Plan for the algorithm
 *     2) pre-compute the poisson spikes
 *     1) for every time step, for every cell, integrate inputs, update
 * conductances, then the voltage, determine spikes
 */
void calc_net_act_step(struct network &model_network,
                       const struct SpikeGen &spike_gen, uint32_t ts) {
  calc_cell_pop_poiss_step(model_network.layers[0], spike_gen, ts);

  for (std::size_t i = 1; i < model_network.layers.size(); ++i) {
    calc_cell_pop_act_step(model_network.layers[i - 1], model_network.layers[i],
                           ts);
  }
}
