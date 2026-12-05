// #include "gui.h"
#include "json.h"
#include "simulation.h"
#include "spike_gen.h"
#include <fstream>
#include <stdexcept>
#include <stdio.h>
#include <stdlib.h>

#define INPUT_SIM_FILENAME "simulation_params.json"

int main(int argc, char **argv) {
  std::ifstream sim_param_buf(INPUT_SIM_FILENAME);
  if (!sim_param_buf)
    throw std::runtime_error("cannot open file");
  json sim_params = json::parse(sim_param_buf);
  sim_param_buf.close();

  init_rng();

  struct simulation model_sim;
  init_simulation(model_sim, sim_params);
  run_simulation(model_sim);
  save_sim_measurements(model_sim);

  return 0;
}
