"""Plot and compare reference clip transfer curves at 50% SoftPro amount."""

from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np

from measure_softclassic_aliasing import db_to_amplitude

CLIP_DB = -6.0
PEAK_DB = -1.0
AMOUNT = 0.5
KNEE_WIDTH_DB = 24.0 * AMOUNT
KNEE_DB = CLIP_DB - KNEE_WIDTH_DB
LEVEL = db_to_amplitude(CLIP_DB)


def transfer_db(input_db):
    """Return positive-magnitude transfer curves in dBFS."""
    amplitude = db_to_amplitude(input_db)
    excess = np.maximum(input_db - KNEE_DB, 0)
    return {
        "HardClip": np.minimum(input_db, CLIP_DB),
        "SoftClassic": 20 * np.log10(LEVEL * np.tanh(amplitude / LEVEL) / np.tanh(1)),
        "SoftPro 50%": np.minimum(input_db - excess / 2, CLIP_DB),
    }


def main():
    input_db = np.linspace(-36, PEAK_DB, 701)
    fig, (transfer, gain) = plt.subplots(2, 1, sharex=True, figsize=(8, 7))
    transfer.plot(input_db, input_db, color="gray", linestyle=":", label="Unity")
    for name, output_db in transfer_db(input_db).items():
        transfer.plot(input_db, output_db, label=name)
        gain.plot(input_db, output_db - input_db, label=name)
    for axis in (transfer, gain):
        axis.axvspan(KNEE_DB, CLIP_DB, color="gray", alpha=0.13)
        axis.grid(alpha=0.25)
    transfer.set(title="Clip transfer curves", ylabel="Output (dBFS)")
    transfer.legend()
    gain.set(xlabel="Input magnitude (dBFS)", ylabel="Output − input (dB)")
    fig.tight_layout()
    fig.savefig(Path(__file__).with_name("clip_transfer_curves.png"), dpi=160)

    checkpoints = np.array([KNEE_DB, KNEE_DB + 3, KNEE_DB + 6,
                            KNEE_DB + 9, CLIP_DB, PEAK_DB])
    print("Mode               Gain at each input (dB)                   12 dB output span")
    print("Input (dBFS)     " + " ".join(f"{value:7.2f}" for value in checkpoints))
    for name, output_db in transfer_db(checkpoints).items():
        gains = " ".join(f"{value:+7.2f}" for value in output_db - checkpoints)
        print(f"{name:17s}{gains}   {output_db[-2] - output_db[0]:.2f} dB")


if __name__ == "__main__":
    main()
