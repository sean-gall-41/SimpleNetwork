#include "simulation.h"
#include <fstream>
#include <stdexcept>

#define INPUT_SIM_FILENAME "simulation_params.json"

int main(int argc, char **argv) {
  std::ifstream sim_param_buf(INPUT_SIM_FILENAME);
  if (!sim_param_buf)
    throw std::runtime_error("cannot open file");
  json sim_params = json::parse(sim_param_buf);
  sim_param_buf.close();

  struct simulation model_sim;
  init_simulation(model_sim, sim_params);
  run_simulation(model_sim);
  save_sim_measurements(model_sim);

  return 0;
}
