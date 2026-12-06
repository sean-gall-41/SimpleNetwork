#ifndef SPIKE_GEN_H_
#define SPIKE_GEN_H_

#include "json.h"
#include <stdint.h>

using json = nlohmann::json;

#define RATE_IN_S 0.0625
#define RATE_IN_MS 50.0
#define RATE_STD_DEV 2.5

struct SpikeGen {
  float rate_mu;
  float rate_sigma;
  std::vector<float> rates;
};

void init_spike_gen(struct SpikeGen &spike_gen, json &sim_params,
                    const struct LayerParams &input_layer);

int rand_int(int min, int max);
float rand_float(float min, float max);

int spiked(const struct SpikeGen &spike_gen, std::size_t i, float thresh = 0.0);
void reset_sim_arrs(float times[], uint8_t spikes[], uint32_t num_ts);
void print_spikes(uint8_t spikes[], uint32_t num_ts);

#endif /* SPIKE_GEN_H_ */
