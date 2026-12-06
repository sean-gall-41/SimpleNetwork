#include "simulation.h"
#include "spike_gen.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <ios>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

std::size_t layer_index(const struct network &net, const std::string &name) {
  auto it = std::find_if(net.layers.cbegin(), net.layers.cend(),
                         [&name](const struct CellPopulation &cp) {
                           return cp.layer_params.name == name;
                         });
  if (it == net.layers.end())
    throw std::runtime_error("raster requested for unknown layer: " + name);
  return static_cast<std::size_t>(std::distance(net.layers.begin(), it));
}

void init_sim_measurements(struct simulation &sim, json &sim_params) {
  const json &measurements_spec = sim_params.at("measurements");
  if (sim_params.contains("measurements") &&
      sim_params["measurements"].contains("rasters")) {
    for (const auto &name : sim_params["measurements"]["rasters"]
                                .get<std::vector<std::string>>()) {
      std::size_t id = layer_index(sim.simulated_network, name);
      // TODO: feature request: specify begin_ts and end_ts to collect data
      std::vector<uint8_t> rast(
          sim.simulated_network.layers[id].layer_params.num_cells * sim.num_ts);
      sim.measurements.rasters.emplace_back(id, rast);
    }
  }
}
void collect_sim_measurements(struct simulation &sim, uint32_t ts) {
  for (auto &pair : sim.measurements.rasters) {
    const auto &layer_id = pair.first;
    const std::size_t num_cells = static_cast<std::size_t>(
        sim.simulated_network.layers[layer_id].layer_params.num_cells);
    const std::size_t offset = static_cast<std::size_t>(ts) * num_cells;
    auto &layer_rast = pair.second;
    auto &layer_spikes = sim.simulated_network.layers[layer_id].spikes;
    assert(offset + num_cells <= layer_rast.size());
    std::copy(layer_spikes.begin(), layer_spikes.end(),
              layer_rast.begin() + offset);
  }
}
void save_sim_measurements(struct simulation &sim) {
  for (const auto &pair : sim.measurements.rasters) {
    const auto &layer_id = pair.first;
    const auto &layer_rast = pair.second;
    const std::string layer_name =
        sim.simulated_network.layers[layer_id].layer_params.name;
    const std::string out_filepath = layer_name + "_rasters.bin";
    std::ofstream out_buf(out_filepath, std::ios::binary);
    if (!out_buf)
      throw std::runtime_error("cannot open " + out_filepath);

    out_buf.write(reinterpret_cast<const char *>(layer_rast.data()),
                  static_cast<std::streamsize>(layer_rast.size()));
    if (!out_buf)
      throw std::runtime_error("write failed: " + out_filepath);
  }
}

void init_simulation(struct simulation &sim, json &sim_params) {
  if (!sim_params.contains("num_ts"))
    throw std::runtime_error("couldn't find param 'num_ts'");
  sim.num_ts = static_cast<uint32_t>(sim_params.at("num_ts"));
  init_network_layers(sim.simulated_network, sim_params);
  init_network_connections(sim.simulated_network);
  init_spike_gen(sim.spike_gen, sim_params,
                 sim.simulated_network.layers[0].layer_params);

  init_sim_measurements(sim, sim_params);
}

void run_simulation(struct simulation &sim) {
  for (uint32_t i = 1; i < sim.num_ts; i++) {
    if (i % 100 == 0)
      printf("[INFO]: ts %u\n", i);
    calc_net_act_step(sim.simulated_network, sim.spike_gen, i);
    collect_sim_measurements(sim, i);
  }
}
