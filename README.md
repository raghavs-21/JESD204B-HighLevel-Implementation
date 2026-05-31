# JESD204b High-Level Modeling Implementation

## Overview

This project provides a complete end-to-end high-level modeling implementation of the **JESD204b** (JESD = JEDEC Serdes) serial interface protocol. JESD204b is a high-speed serial link standard used in analog-to-digital converters (ADCs) and digital-to-analog converters (DACs) for data acquisition and signal processing applications.

The implementation covers the entire signal processing pipeline from ADC sample generation through encoding, transmission simulation, decoding, and recovery.

## What is JESD204b?

JESD204b is a serial data link interface standard that provides:
- **High-speed serial communication** between analog front-end devices (ADCs/DACs) and digital processors
- **Multiple lanes** for parallel data transmission to achieve high throughput
- **8b10b encoding** for transition density and error detection
- **Frame-based structure** with control/framing characters (K-characters)
- **Deterministic latency** suitable for real-time applications

## Project Structure

```
complete_end_to_end.cpp
├── Encoding Functions
│   ├── 5b6b Encoding (encode5b6b)
│   ├── 3b4b Encoding (encode3b4b)
│   └── 8b10b Combined Encoding
├── ADC Converter
│   └── Random sample generation with configurable resolution
├── Transport Layer
│   └── Sample-to-octet conversion and lane distribution
├── Link Layer Encoding
│   └── 8b10b encoding with K-character insertion
├── Decoding Functions
│   ├── 6b5b Decoding (decode6b5b)
│   ├── 4b3b Decoding (decode4b3b)
│   └── 8b10b Combined Decoding
├── Link Layer Decoding
│   └── 10b8b decoding and K-character removal
├── Lane Merging
│   └── Combine multi-lane data back to single stream
├── Bitstream Reconstruction
│   └── Assemble octets into continuous bitstream
└── Sample Recovery
    └── Extract original ADC samples from bitstream
```

## Key Components

### 1. ADC Converter (`ADC_Converter`)
Generates random analog-to-digital conversion samples.
- **Input**: Number of samples, ADC resolution in bits
- **Output**: Vector of binary strings representing ADC samples

### 2. Transport Layer (`transportLayer`)
Transforms raw ADC samples into octets and distributes across multiple lanes.
- **Input**: ADC samples, number of lanes
- **Output**: 2D vector representing data on each lane

### 3. Link Layer Encoding (`linkLayer`)
Applies 8b10b encoding to octets and inserts K-characters (control symbols) for frame synchronization.
- **Input**: Lane data, frame size (F - octets per frame)
- **Output**: Encoded symbols with K-characters interspersed

### 4. 8b10b Encoding (`encode8b10b`)
Converts 8-bit data into 10-bit encoded symbols.
- Increases data width by 25% but ensures better signal integrity
- Provides embedded clock information and DC-free transmission

### 5. Link Layer Decoding (`decodeLinkLayer`)
Decodes 10-bit symbols back to 8-bit octets and removes K-characters.
- **Input**: Encoded lanes
- **Output**: 2D vector of decoded octets

### 6. Lane Merging (`mergeLanes`)
Combines data from multiple lanes back into a sequential stream, maintaining the interleaving order.

### 7. Sample Recovery (`recoverADCSamples`)
Extracts original ADC sample values from the reconstructed bitstream based on sample bit-width.

## Input Parameters

When running the program, you'll be prompted for:

1. **Number of Samples**: How many ADC samples to generate (e.g., 100, 1000)
2. **ADC Resolution (bits)**: Bit width of each ADC sample (e.g., 10, 12, 14, 16)
3. **Number of Lanes**: Parallel transmission paths (e.g., 2, 4, 8)
4. **Octets per Frame (F)**: How many 8-bit words between K-characters (e.g., 1-254)

## Output

The program provides comprehensive output at each processing stage:
- Generated ADC samples in binary format
- Transport layer data distribution across lanes
- Link layer encoded output (8b10b symbols)
- Link layer decoded output (octets recovered)
- Recovered ADC samples for verification

## Data Flow Diagram

```
ADC Samples (n-bit)
       ↓
[Transport Layer] → Lane-distributed octets
       ↓
[Link Layer Encoding] → 8b10b encoded symbols + K-chars
       ↓
[Transmission/Channel Simulation]
       ↓
[Link Layer Decoding] → Recovered octets
       ↓
[Lane Merging] → Sequential octet stream
       ↓
[Bitstream Reconstruction] → Raw bit sequence
       ↓
[Sample Recovery] → Original ADC values
       ↓
Verification
```

## 8b10b Encoding Details

### Why 8b10b?
- **Transition Density**: Ensures regular clock transitions for clock recovery
- **Balanced**: Roughly equal number of ones and zeros (DC-free)
- **Unique Codewords**: 1024 possible 10-bit patterns for 256 8-bit values allows special K-characters
- **Error Detection**: Parity and disparity checking capabilities

### K-Characters
Control symbols inserted at regular intervals (every F octets):
- Used for frame boundary detection and synchronization
- Enable receiver to maintain lock with transmitter timing

## Compilation and Running

### Prerequisites
- C++ compiler (g++, clang, MSVC, or equivalent)
- C++11 or later

### Compile
```bash
g++ -std=c++11 -o complete_end_to_end complete_end_to_end.cpp
```

### Run
```bash
./complete_end_to_end
```

Then respond to the interactive prompts.

## Example Usage Session

```
Enter number of samples: 10
Enter ADC resolution (bits): 8
Enter number of lanes: 2
Enter octets per frame (F): 2

Generated ADC Samples
Sample 0 : 11010110
Sample 1 : 01100101
...

--- Transport Layer Output (Before Encoding) ---
Lane 0 : 11010110 10011001 ...
Lane 1 : 01100101 11110000 ...

--- Link Layer Encoding (8b → 10b) ---
Lane 0 : 0111010101 KCHAR 1101001011 KCHAR ...
Lane 1 : 1001011010 KCHAR 0101100001 KCHAR ...

--- Link Layer Decoding (10b → 8b) ---
Lane 0 : 11010110 10011001 ...
Lane 1 : 01100101 11110000 ...

--- Recovered ADC Samples ---
Sample 0 : 11010110
Sample 1 : 01100101
...
```

## Verification

The design verifies that:
1. ✓ ADC samples are correctly generated
2. ✓ Transport layer properly distributes data across lanes
3. ✓ 8b10b encoding/decoding is reversible
4. ✓ Recovered samples match original samples (end-to-end verification)

## Notes

- This is a **high-level simulation** without real physical layer concerns (clock recovery, synchronization fine-tuning, etc.)
- Random number generation for ADC samples provides realistic test data
- JESD204b can operate in different modes (subclass 0, 1, etc.) - this implements a basic variant
- For production use, consider additional features like error detection/correction, scrambling, and link training

## Future Enhancements

- Add error injection simulation
- Implement clock recovery algorithms
- Add scrambler/descrambler for data privacy
- Extend to JESD204C standard
- Performance optimization for large datasets
- Multi-mode configuration support

## References

- JESD204 Standard Documentation
- 8b10b Encoding Reference (IEEE 802.3)
- Serial Data Interface Best Practices
