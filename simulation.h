#ifndef SIMULATION_H_
#define SIMULATION_H_
#include "json.h"
#include "simple_network.h"
#include "spike_gen.h"
#include <stdint.h>
#include <utility>

struct Measurements {
  std::vector<std::pair<std::size_t, std::vector<uint8_t>>> rasters;
};

struct simulation {
  uint32_t num_ts;
  struct SpikeGen spike_gen;
  struct network simulated_network;
  struct Measurements measurements;
};

void init_simulation(struct simulation &sim, json &sim_params);
void run_simulation(struct simulation &sim);

void init_sim_measurements(struct simulation &sim, json &sim_params);
void collect_sim_measurements(struct simulation &sim);
void save_sim_measurements(struct simulation &sim);
void save_rasters(uint8_t &raster, uint32_t num_elem,
                  std::string out_rast_name);

#endif /* SIMULATION_H_ */
