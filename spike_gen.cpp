#include "spike_gen.h"
#include "cell_pop.h"
#include <random>
#include <stdexcept>
#include <stdio.h>
#include <string.h>

static std::random_device dev;
static std::mt19937 rng(dev());
static std::uniform_int_distribution<std::mt19937::result_type>
    int_dist(std::mt19937::min(), std::mt19937::max());

void init_spike_gen(struct SpikeGen &spike_gen, json &sim_params,
                    const struct LayerParams &input_layer) {
  if (!(sim_params.contains("poiss_rate_mu") &&
        sim_params.contains("poiss_rate_sigma")))
    throw std::runtime_error(
        "could not find 'poiss_rate_mu' or 'poiss_rate_sigma' in params file");
  // for both divide by 1000 as assume given in Hz
  // TODO: add ms_per_ts var so we can mult by it
  spike_gen.rate_mu =
      static_cast<float>(sim_params.at("poiss_rate_mu")) / 1000.0;
  spike_gen.rate_sigma =
      static_cast<float>(sim_params.at("poiss_rate_sigma")) / 1000.0;
  spike_gen.rates.resize(input_layer.num_cells);

  std::random_device rates_dev;
  std::mt19937 rates_rng(rates_dev());
  std::normal_distribution<float> rates_dist(spike_gen.rate_mu,
                                             spike_gen.rate_sigma);
  std::generate(spike_gen.rates.begin(), spike_gen.rates.end(),
                [&] { return rates_dist(rates_rng); });
}

int rand_int(int min, int max) { return int_dist(rng) % (max - min) + min; }

float rand_float(float min, float max) {
  return ((float)int_dist(rng) / std::mt19937::max()) * (max - min) + min;
}

int spiked(const struct SpikeGen &spike_gen, std::size_t i, float thresh) {
  return (rand_float(0.0, 1.0) < spike_gen.rates[i]) ? 1 : 0;
}

void reset_spikes(uint8_t spikes[], uint32_t num_ts) {
  memset(spikes, '\000', num_ts * sizeof(uint8_t));
}

void print_spikes(uint8_t spikes[], uint32_t num_ts) {
  for (int i = 0; i < num_ts; i++) {
    if (spikes[i])
      printf("spiked at time: %d\n", i);
  }
}
