#ifndef NETWORK_H_
#define NETWORK_H_

#include "cell_pop.h"
#include <stdint.h>
#include <vector>

using json = nlohmann::json;

struct network {
  std::vector<struct CellPopulation> layers;
};

void init_network_layers(struct network &model_network, json &sim_params);
void init_network_connections(struct network &model_network);
void calc_net_act_step(struct network &model_network,
                       const struct SpikeGen &spike_gen, uint32_t ts);

#endif /* NETWORK_H_ */
