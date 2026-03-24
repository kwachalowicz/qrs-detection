# QRS Complex Detection in ECG Signals

A C++ implementation of a QRS complex detector for ECG signals, evaluated against reference annotations from the MIT-BIH Arrhythmia Database.

---

## What is a QRS Complex?

An ECG (electrocardiogram) measures the electrical activity of the heart over time. Each heartbeat produces a characteristic wave pattern in the signal. The most prominent part of this pattern is called the **QRS complex** — a sharp spike that corresponds to the moment the heart's ventricles contract and pump blood.

Detecting QRS complexes automatically is important because it allows us to:
- Count the heart rate
- Identify arrhythmias (irregular heartbeats)
- Analyze heart health without manual review of thousands of samples

This program reads a raw ECG signal, finds all QRS peaks automatically, and checks how accurate the detection is by comparing it against expert annotations.

---

## How It Works

The detection pipeline has four stages:

### Stage 1 — Signal Processing

Raw ECG signals contain noise (electrical interference, movement artifacts) that makes it hard to find peaks reliably. Before detection, the signal is transformed in three steps:

**Step 1: Differentiation** — Each sample is subtracted from the sample 7 positions ahead: `x[i] - x[i+7]`. This highlights rapid changes in the signal (like the steep rise of a QRS spike) and suppresses slow, gradual changes (like baseline drift).

**Step 2: Moving average** — The signal is smoothed by averaging every 8 consecutive samples. This reduces high-frequency noise while keeping the shape of the peaks intact.

**Step 3: Squaring** — Every sample is multiplied by itself. This amplifies large values (real peaks) and suppresses small values (residual noise), making peaks much easier to find.

### Stage 2 — QRS Detection (State Machine)

After processing, the program scans the signal using a **3-state machine** with an adaptive threshold:

- **State 3 — Waiting**: The program watches the signal and slowly lowers a threshold over time (multiplied by 0.98165 each sample). As soon as the signal exceeds this threshold, a potential peak is found and the machine moves to State 1.

- **State 1 — Peak search**: Once a threshold crossing is detected, the program searches the next 94 samples for the highest point — the actual top of the QRS spike. After 94 samples, that maximum is recorded as a detected QRS peak.

- **State 2 — Refractory period**: After detecting a peak, the program ignores the next 72 samples entirely. This mimics the biological refractory period of the heart — a real heartbeat cannot follow immediately after another one, so any signal in this window is just the tail of the previous beat.

The threshold adapts automatically: after each detected peak it is reset to the peak's amplitude, then slowly decays again. This allows the detector to handle signals where peak amplitudes change over time.

### Stage 3 — Reading Reference Annotations

The MIT-BIH database provides expert-labeled positions of every real QRS complex in the recording. These are loaded from a text file and used as the ground truth to evaluate detection accuracy.

### Stage 4 — Evaluation

Each detected peak is matched to the nearest reference annotation. A match is accepted if the two positions differ by at most **50 samples** (the tolerance window). This produces three metrics:

- **True Positive (TP)** — a detected peak that matches a real QRS
- **False Positive (FP)** — a detected peak with no matching annotation (false alarm)
- **False Negative (FN)** — a real QRS that was not detected (missed beat)

---

## Dataset

This project uses recording **112** from the **[MIT-BIH Arrhythmia Database](https://physionet.org/content/mitdb/1.0.0/)**.

- **650,000 samples** of ECG signal
- **~2,550 reference annotations** (manually labeled QRS positions)
- Freely available via [PhysioNet](https://physionet.org/)

---

## Requirements

- C++11 or newer
- Standard library only (no external dependencies)

---

## Building & Running

### Linux / Mac

```bash
g++ -std=c++11 -O2 -o qrs_detection main.cpp
./qrs_detection samples_112.csv annotations_112m.txt
```

### Windows (MinGW)

```bash
g++ -std=c++11 -O2 -o qrs_detection.exe main.cpp
qrs_detection.exe samples_112.csv annotations_112m.txt
```

### Windows (MSVC)

```bash
cl /EHsc /O2 main.cpp /Fe:qrs_detection.exe
qrs_detection.exe samples_112.csv annotations_112m.txt
```

Optionally, you can specify the number of samples and annotations:

```bash
./qrs_detection samples_112.csv annotations_112m.txt 650000 2550
```

---

## Input Files

Place the following files in the same directory as the executable:

| File | Description |
|------|-------------|
| `samples_112.csv` | Raw ECG samples (650,000 rows, 2 columns) |
| `annotations_112m.txt` | Reference QRS positions (comma-separated) |

---

## Output

```
Znalezionych QRS: 2539
Adnotacji: 2550
True Positive:  2530
False Positive: 9
False Negative: 20
```

---

## Project Structure

```
.
├── main.cpp               # Main source file
├── samples_112.csv        # ECG signal data (not included)
├── annotations_112m.txt   # Reference annotations (not included)
└── README.md
```

---

## License

MIT
