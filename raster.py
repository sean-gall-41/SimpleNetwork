#!/usr/bin/env python3
"""
File: raster.py
Author: Sean Gallogly
Original Author: Joe Whitley Casto
Description:

       This file generates plots of per-cell rasters and PSTHs.
       The PSTHs are computed as the time-point average over
       rasters across all trials for that cell. The file takes in
       one argument, which is the binary file name (without path)
       that contains the cell-type's raster data.

Usage:

    ./raster.py allGORaster.bin

Addtl Notes:

    total cell numbers are determined via a dictionary in which the
    keys are the file's basename. If you use a different naming convention
    for your files, make sure you reflect those changes in the cell_nums
    dict below.

    The plots are saved to the ./output/imgs folder.

CHANGELOG:

    (09/10/2022) - altered to take in a bit-packed file where spikes are packed into uint8s
"""

import json
import sys
import numpy as np
import scipy.stats as sts
import matplotlib.pyplot as plt
import argparse
from pathlib import Path


USAGE_STR = """
    Takes the outputs from the simple network and displays the rasters for each layer.
    Command line options are pretty obvious imo. They are mutually exclusive tho.
"""

# parameters for smoothing via convolution with a Gaussian
FR_SMOOTH_MIN = -80
FR_SMOOTH_MAX = 80
FR_SMOOTH_MU = 0
FR_SMOOTH_SIGMA = 10


def calc_inst_fire_rates(spike_train):
    """
    Description:

        calculates the instantaneous firing rates at
        the time points t_i for each i in the range [0, N),
        where N is the number of time steps in the input.

        The function first determines the inst firing rates
        for the isis (here interspike intervals :)), and then
        re-aligns these rates with the indices of the spikes
        in the input spike train. The output array of
        firing rates if padded left and right with zeroes if
        necessary.

    """

    run_time = spike_train.size
    spk_times = np.nonzero(spike_train)[0]
    aligned_inst_fire_rates = []

    if spk_times.size == 0:
        return np.zeros(run_time)
    else:
        isi = np.diff(spk_times)
        inst_fire_rates = 1 / isi * 1000
        spike_train_proxy = spike_train[spk_times[0] + 1 : spk_times[-1]]
        count = 0
        for i in np.arange(spike_train_proxy.size):
            aligned_inst_fire_rates.append(inst_fire_rates[count])
            if spike_train_proxy[i] == 1:
                count += 1
        aligned_inst_fire_rates = np.array(aligned_inst_fire_rates)
        prepend = np.zeros(spk_times[0])
        aligned_inst_fire_rates = np.concatenate((prepend, aligned_inst_fire_rates))
        append = np.zeros(run_time - aligned_inst_fire_rates.size)
        aligned_inst_fire_rates = np.concatenate((aligned_inst_fire_rates, append))
        return aligned_inst_fire_rates


if __name__ == "__main__":
    layer_rast_filenames = [
        "input_layer_rasters.bin",
        "hidden_layer_5_rasters.bin",
        "output_layer_rasters.bin",
    ]

    parser = argparse.ArgumentParser(description=USAGE_STR)

    group = parser.add_mutually_exclusive_group()
    group.add_argument("--show", action="store_true", help="display the rasters")
    group.add_argument("--save", action="store_true", help="save the rasters")

    parser.add_argument(
        "--input",
        type=Path,
        required=True,
        metavar="FILE",
        help="path to the input file",
    )
    args = parser.parse_args()
    if not args.input.is_file():
        parser.error(f"input file not found: {args.input}")
    if not (args.show or args.save):
        parser.print_help()
        exit(0)
    elif args.show and args.save:
        print(
            "[ERROR]: Got both '--show' and '--save' on the command line. One or the other buddy."
        )
        print("[ERROR]: Exiting...")
        exit(1)

    with open(args.input, encoding="utf-8") as f:
        params = json.load(f)
    # dictionary of file basenames with corresponding cell nums
    cell_nums = {
        # TODO: FIXME: this is v bad do NOT hardcode the layer ids
        "input_layer_rasters.bin": params["layers"][0]["num_cells"],
        "hidden_layer_5_rasters.bin": params["layers"][5]["num_cells"],
        "output_layer_rasters.bin": params["layers"][6]["num_cells"],
    }
    num_ts = params["num_ts"]

    for file in layer_rast_filenames:
        layer_num_cells = cell_nums[file]
        raw_data = None
        try:
            with open(file, "rb") as raster_fd:
                raw_data = np.fromfile(raster_fd, np.ubyte)
                raster_fd.close()
        except FileNotFoundError:
            print(f"[ERROR] '{file}' could not be opened.")
            print("[ERROR]: Exiting...")
            sys.exit(3)

        # compute the gaussian which will be convolved with the PSTH to smooth it
        smooth_range = np.arange(FR_SMOOTH_MIN, FR_SMOOTH_MAX + 1, 1)
        smooth_gaussian = sts.norm.pdf(smooth_range, FR_SMOOTH_MU, FR_SMOOTH_SIGMA)

        raw_data = raw_data.reshape((num_ts, layer_num_cells))
        rasters = raw_data.transpose()

        rates = np.apply_along_axis(
            calc_inst_fire_rates,
            axis=1,
            arr=rasters,
        )
        smooth_rates = np.apply_along_axis(
            lambda row: np.convolve(row, smooth_gaussian, mode="same"),
            axis=1,
            arr=rates,
        )
        print(np.mean(np.mean(smooth_rates[:, 200:1000], axis=1)))

        rast_trials_x = np.zeros((layer_num_cells, num_ts))
        rast_trials_y = np.ones((layer_num_cells, num_ts))

        # prep the raster data for plotting
        for i in np.arange(layer_num_cells):
            rast_trials_y[i, :] *= i
            for j in np.arange(num_ts):
                rast_trials_x[i, j] = rasters[i, j] * j

        rast_trials_x = rast_trials_x.reshape((layer_num_cells * num_ts))
        rast_trials_y = rast_trials_y.reshape((layer_num_cells * num_ts))

        rast_trials_x[rast_trials_x == 0] = np.nan

        # plot the PSTH for this cell
        fig = plt.figure()
        # now do the raster
        ax_1 = plt.subplot(111)
        plt.scatter(rast_trials_x, rast_trials_y, 0.5, "k")
        plt.xlim((-1, num_ts + 1))
        plt.ylim((-1, layer_num_cells + 1))
        ax_1.set_xlabel("ts (ms)", fontsize=12)
        ax_1.set_ylabel("cell number", fontsize=12)

        if args.show:
            plt.show()
            plt.close(fig)
        elif args.save:
            file_base_name = file.removesuffix(".bin")
            file_name = f"{file_base_name}.png"
            out_img_file_name = "./" + file_name
            print(f"[INFO]: Saving {file_name} to file...")
            plt.savefig(out_img_file_name, format="png", bbox_inches="tight")
