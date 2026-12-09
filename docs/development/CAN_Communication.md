# CAN bus communication: STM32F407 to BeagleBone Black

**Topic owner:** *(add your name)*  ·  **Last updated:** 9 Dec 2026

**Where CAN fits in our project**

The STM32F407 reads the sensors, runs the TinyML model and decides *Normal* or *Abnormal*.
The BeagleBone Black (BBB) logs the data and hosts the dashboard.
**CAN is the link between the two.**

```mermaid
flowchart LR
    S["STM32F407<br/>bxCAN controller"] --> T1["SN65HVD230<br/>transceiver"]
    T1 <-->|"CAN_H / CAN_L<br/>twisted pair, 120 ohm at each end"| T2["SN65HVD230<br/>transceiver"]
    T2 --> B["BeagleBone Black<br/>DCAN1 controller"]
    B --> L["SocketCAN can1<br/>logging, dashboard"]
```

**Contents**

1. Why CAN
2. Physical layer: the two wires
3. Controller vs transceiver
4. Messages, IDs and arbitration
5. Frame format
6. Bit stuffing
7. Errors and acknowledgement
8. Bit rate and bit timing
9. Our message design (proposal)
10. STM32F407 side (bxCAN)
11. BeagleBone Black side (SocketCAN)
12. Wiring STM32 to BeagleBone
13. Bring-up order and troubleshooting
14. Interview questions
15. Self-check

---

# 1. Why CAN

CAN (Controller Area Network) was designed by Bosch for cars: many controllers (engine, brakes, airbags) share **one 2-wire bus** instead of a wire between every pair.

| Property | What it means for us |
|---|---|
| **Differential signalling** | Motor noise hits both wires equally and cancels out |
| **Multi-master** | Any node may send when the bus is free; no central master |
| **Built-in error handling** | CRC, acknowledgement, automatic retransmission, fault confinement |
| **Priority by ID** | Important messages (faults) win over routine ones |
| **Long cables** | Tens to hundreds of metres depending on bit rate |
| **Scalable** | More sensor nodes can be added later without new wiring |

**CAN vs UART / SPI / I2C**

| | UART | SPI | I2C | CAN |
|---|---|---|---|---|
| Wires | 2 + GND | 4 + GND | 2 + GND | 2 (differential) + GND |
| Nodes | 2 | 1 master + slaves | many | many, all equal |
| Distance | short (RS-232 longer) | board level | board level | long |
| Noise immunity | low | low | low | high |
| Error checking | parity (optional) | none | ACK only | CRC + ACK + more |

SPI and I2C connect chips on a board. CAN connects **separate boards** in an electrically noisy place, which is exactly our case.

---

# 2. Physical layer: the two wires

## CAN_H and CAN_L

The data is the **voltage difference** between the two wires, not the voltage on either alone.

| Bus state | Logic | CAN_H | CAN_L | Difference |
|---|---|---|---|---|
| **Recessive** (idle) | **1** | about the middle (about 2.5 V on 5 V transceivers) | same as CAN_H | about 0 V |
| **Dominant** | **0** | driven up | driven down | about 2 V |

- A receiver reads **dominant** if the difference is above about **0.9 V**, and **recessive** if below about **0.5 V** (ISO 11898-2 thresholds).
- Exact voltages differ between transceivers (the SN65HVD230 is a 3.3 V part, so its levels are lower than a 5 V part). Check the datasheet; the difference is what matters.

**Why differential?** Noise couples into both wires of a twisted pair almost equally. The receiver subtracts one wire from the other, so the noise cancels and the data stays.

## Dominant wins

If two nodes drive the bus at the same moment, one sending 0 (dominant) and one sending 1 (recessive), **the bus shows 0**. It behaves like a wired-AND. This is what makes arbitration (section 4) possible.

## Bus topology: a line, not a star

```mermaid
flowchart LR
    R1["120 ohm"] --- N1["Node 1<br/>STM32"]
    N1 --- N2["Node 2<br/>(future sensor)"]
    N2 --- N3["Node 3<br/>BeagleBone"]
    N3 --- R2["120 ohm"]
```

- One twisted pair runs from end to end; nodes tap off it with **short stubs**.
- **A 120 ohm resistor at each physical end, and only at the two ends.**

## Termination

- A cable end reflects the signal, and reflections corrupt following bits. 120 ohm matches the cable's characteristic impedance and absorbs the signal.
- Two 120 ohm resistors in parallel: 120 ∥ 120 = **60 ohm**.
- **Check with a multimeter, power off, across CAN_H and CAN_L: about 60 ohm.** About 120 ohm means one terminator is missing; about 40 ohm means three are fitted; open circuit means none.
- Many SN65HVD230 breakout modules already have a 120 ohm resistor fitted (sometimes behind a jumper). Check before adding ours; for a two-node bus, each module's own resistor can be the termination.

## Bit rate vs bus length

Longer cables need slower bit rates (a bit must travel the bus and be sampled before the next one).

| Bit rate | Typical maximum length |
|---|---|
| 1 Mbit/s | about 40 m |
| 500 kbit/s | about 100 m |
| 250 kbit/s | about 250 m |
| 125 kbit/s | about 500 m |

Our prototype bus will be well under 2 m, so any rate works. **We start at 250 kbit/s** (the team's choice in `Hardware_detail.md`) and raise it only if needed.

## Ground

The SN65HVD230 is **not isolated**, so both boards must share **GND**. Without a common reference the differential levels can fall outside the transceiver's allowed range. (For a real factory with long cables, an isolated transceiver would be the upgrade.)

---

# 3. Controller vs transceiver

This is the most common confusion.

| Part | Job | Where it lives in our project |
|---|---|---|
| **CAN controller** | Builds and checks frames, arbitration, bit timing, CRC, ACK, error counters, filters | Inside the **STM32F407** (called **bxCAN**) and inside the **BeagleBone's AM3358** (called **DCAN**) |
| **CAN transceiver** | Converts the controller's 3.3 V logic TX/RX into the differential levels on CAN_H/CAN_L, and back | **TI SN65HVD230**, one per board (2 total) |

The controller cannot drive the bus directly, so the two always come as a pair.
Because both processors already have controllers, **we do not need an MCP2515** (an external controller chip over SPI). We only need the transceivers.

## SN65HVD230 pins

| Pin | Name | Connect to |
|---|---|---|
| 1 | **D** (TXD) | Controller **TX** pin |
| 2 | GND | GND |
| 3 | VCC | **3.3 V** (this is a 3.3 V part) |
| 4 | **R** (RXD) | Controller **RX** pin |
| 5 | Vref | Leave open |
| 6 | **CAN_L** | Bus CAN_L |
| 7 | **CAN_H** | Bus CAN_H |
| 8 | **Rs** | GND = full speed (normal use). Resistor to GND = slope control. High = standby |

On a breakout module the pins are usually labelled **3V3, GND, CTX (= D), CRX (= R), CANH, CANL**, with Rs already set for normal operation.

**TX goes to TX.** Unlike UART, there is no crossover: controller TX goes to the transceiver's TXD input, and the transceiver's RXD output goes to controller RX.

---

# 4. Messages, IDs and arbitration

## Broadcast, content-based addressing

CAN has **no node addresses**. A message carries an **identifier (ID)** that says **what the message is** (for example "motor telemetry"), not who it is for. Every node sees every frame, and each decides from the ID whether it cares (using hardware **filters**).

## Priority: the lower ID wins

The ID also sets priority: **the smaller the number, the higher the priority.**

## Arbitration: how a collision is resolved without losing data

Rules:
1. A node may start sending when the bus has been idle.
2. While sending the ID, **each node also reads the bus bit by bit**.
3. If a node sends a **1 (recessive)** but reads a **0 (dominant)**, someone with a higher priority is sending, so it **stops and becomes a receiver**. It will retry when the bus is free.
4. The winner never notices a collision, and no time or data is lost.

**Worked example**

Two nodes start at the same moment. Node A sends ID `0x100`, node B sends ID `0x200` (11-bit IDs, most significant bit first):

| Bit position | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| A = 0x100 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| B = 0x200 | 0 | **1** | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

- Bit 10: both send 0, so no difference.
- Bit 9: A sends 0 (dominant) and B sends 1 (recessive). The bus shows 0. **B sees a 0 where it sent a 1, so B loses** and falls silent.
- A carries on and its frame goes through intact. **0x100 wins because it is the smaller number.**

---

# 5. Frame format

## The four frame types

| Frame | Purpose |
|---|---|
| **Data frame** | Carries 0 to 8 bytes of data. **This is what we use.** |
| **Remote frame** | Requests a data frame with a given ID (rarely used) |
| **Error frame** | Sent by any node that detects an error, to abort the bad frame |
| **Overload frame** | Asks for extra delay between frames |

## Standard data frame (CAN 2.0A, 11-bit ID)

```
| SOF | Identifier | RTR | IDE | r0 | DLC |   Data    |   CRC    | CRC delim | ACK slot | ACK delim |  EOF  | IFS |
|  1  |    11      |  1  |  1  |  1 |  4  | 0-64 bits | 15 bits  |    1      |    1     |     1     |   7   |  3  |
        \_____ arbitration _/ \____ control ____/
```

| Field | Bits | Meaning |
|---|---|---|
| **SOF** (start of frame) | 1 | One dominant bit. Tells all nodes to synchronise their clocks |
| **Identifier** | 11 | What the message is, and its priority |
| **RTR** | 1 | 0 = data frame, 1 = remote request |
| **IDE** | 1 | 0 = standard 11-bit ID, 1 = extended 29-bit ID |
| **r0** | 1 | Reserved |
| **DLC** (data length code) | 4 | Number of data bytes, 0 to 8 |
| **Data** | 0 to 64 | The payload |
| **CRC** | 15 | Checksum over SOF to data. Receiver recomputes and compares |
| **CRC delimiter** | 1 | Always recessive |
| **ACK slot** | 1 | Transmitter sends recessive; **any receiver that got the frame correctly drives it dominant** |
| **ACK delimiter** | 1 | Always recessive |
| **EOF** (end of frame) | 7 | Seven recessive bits |
| **IFS** (interframe space) | 3 | Gap before the next frame |

**Size of a frame**

- Overhead without data = 1 + 11 + 1 + 1 + 1 + 4 + 15 + 1 + 1 + 1 + 7 + 3 = **47 bits**
- With 8 data bytes = 47 + 64 = **111 bits** (before bit stuffing)
- At 250 kbit/s one bit = 4 µs, so one 8-byte frame is about **0.44 ms**
- With worst-case bit stuffing (section 6) it can reach about 135 bits, about **0.54 ms**

**Our bus load:** one 8-byte frame every 100 ms is 10 frames/s × 111 bits = 1.1 kbit/s, which is **about 0.4 %** of 250 kbit/s. There is a lot of spare capacity.

## Extended frame (CAN 2.0B, 29-bit ID)

Same idea with a longer ID: the 11-bit base ID, then **SRR** and **IDE** (IDE = 1), then 18 more ID bits. Used by protocols such as J1939 and CANopen variants. The STM32F407 supports both (it is "CAN 2.0B active"). **We use standard 11-bit IDs.**

## What CAN does not do

- Maximum **8 data bytes** per frame. Larger data must be split by software.
- **CAN FD** (up to 64 bytes, faster data phase) is a different standard. The STM32F407's bxCAN does **not** support it, so we use **classic CAN**.

---

# 6. Bit stuffing

CAN has no separate clock wire. Receivers re-synchronise on signal edges, so a long run of identical bits would let them drift.

**Rule:** after **five consecutive bits of the same value**, the transmitter inserts one bit of the opposite value. The receiver removes it again. This applies from SOF to the end of the CRC.

Example: data bits `0 0 0 0 0 0 1` are sent as `0 0 0 0 0 1 0 1` (a `1` is stuffed after the five zeros).

- Six identical bits in a row inside a frame is a **stuff error**, which is one way errors are detected.
- This is why real frame length varies and why we quote a worst case.

---

# 7. Errors and acknowledgement

## Five error checks

| Check | Detected by | What triggers it |
|---|---|---|
| **Bit error** | Transmitter | It reads back a different bit from the one it sent (outside arbitration and ACK) |
| **Stuff error** | Receivers | Six same-value bits in a row |
| **CRC error** | Receivers | Computed CRC differs from the received one |
| **Form error** | Receivers | A fixed-format bit (delimiter, EOF) has the wrong value |
| **ACK error** | Transmitter | Nobody pulled the ACK slot dominant |

When a node detects an error it sends an **error frame**; all nodes discard the frame, and the transmitter **automatically retries**.

## Error counters and fault confinement

Each node keeps a transmit error counter (TEC) and a receive error counter (REC). Errors raise them, good frames lower them.

| State | Condition | Behaviour |
|---|---|---|
| **Error active** | counters below 128 | Normal operation |
| **Error passive** | a counter 128 or more | Still communicates but is "quieter" when flagging errors |
| **Bus-off** | TEC above 255 | Node disconnects itself from the bus so one faulty node cannot block everybody |

## Important practical gotcha: ACK

A frame is only "successful" if **at least one other node acknowledges it**.
If an STM32 sends on a bus with **no other working node** (BeagleBone not connected, wrong bit rate, no termination), the transmitter gets ACK errors and **retries forever**, driving itself towards error-passive.
So *"it sends nothing visible"* does not always mean the code is broken. Use **loopback mode** (section 10) for first tests.

---

# 8. Bit rate and bit timing

Every node must be set to **exactly the same bit rate**. There is no negotiation and no auto-detect in classic CAN.

## One bit is divided into time quanta (tq)

```
|<-------------------- 1 bit time -------------------->|
| Sync_Seg |        BS1         |        BS2           |
|   1 tq   | (Prop + Phase1)    |     (Phase2)         |
                                ^
                           sample point
```

- **tq** = prescaler / CAN clock. The CAN clock on the STM32F407 is **APB1**.
- **Bit time** = 1 + BS1 + BS2 (in tq).
- **Bit rate** = CAN clock / (prescaler × (1 + BS1 + BS2)).
- **Sample point** = (1 + BS1) / (1 + BS1 + BS2). Aim for **75 % to 87.5 %**.
- **SJW** (synchronisation jump width) is how many tq a node may stretch or shrink a bit to re-synchronise. 1 tq is fine for us.

## Our settings on the STM32F407

**Assumption: APB1 = 42 MHz** (the usual CubeIDE setting with SYSCLK 168 MHz). Check **Clock Configuration** in CubeIDE; if it differs, recompute prescaler = f_APB1 / (bit rate × 14).

With 14 tq per bit (1 + 11 + 2):

| Bit rate | Prescaler | BS1 | BS2 | SJW | Sample point |
|---|---|---|---|---|---|
| 125 kbit/s | 24 | 11 tq | 2 tq | 1 tq | 85.7 % |
| **250 kbit/s** | **12** | **11 tq** | **2 tq** | **1 tq** | **85.7 %** |
| 500 kbit/s | 6 | 11 tq | 2 tq | 1 tq | 85.7 % |
| 1 Mbit/s | 3 | 11 tq | 2 tq | 1 tq | 85.7 % |

Check for 250 kbit/s: 42 MHz / (12 × 14) = 250 kHz ✓.

On the BeagleBone you only give the bit rate (`bitrate 250000`) and Linux calculates the timing. You can also set `sample-point 0.857` to match the STM32.

---

# 9. Our message design (proposal: agree this with the team)

CAN IDs are ours to choose. Because **lower ID = higher priority**, give the **fault/classification message a lower ID than routine telemetry**, so a fault is never delayed behind telemetry.

| ID | Name | Rate | Content |
|---|---|---|---|
| `0x100` | **Condition result** | on change and every 1 s | Class (0 = Normal, 1 = Abnormal), confidence %, counter |
| `0x200` | **Telemetry** | every 100 ms | Temperature, current RMS, vibration RMS, status, counter |

**Payload of `0x200` (8 bytes, little-endian, because both Cortex-M4 and Cortex-A8 are little-endian)**

| Byte | Field | Type | Scale |
|---|---|---|---|
| 0–1 | Temperature | int16 | value × 0.1 °C (e.g. 253 = 25.3 °C) |
| 2–3 | Current RMS | uint16 | value × 0.01 A |
| 4–5 | Vibration RMS | uint16 | value × 0.001 g |
| 6 | Status | uint8 | 0 = Normal, 1 = Abnormal |
| 7 | Counter | uint8 | increments each frame (lets the BBB detect lost frames) |

**Payload of `0x100` (3 bytes used, DLC = 3)**

| Byte | Field | Type |
|---|---|---|
| 0 | Class | uint8 (0 = Normal, 1 = Abnormal) |
| 1 | Confidence | uint8 (0 to 100 %) |
| 2 | Counter | uint8 |

Why integers and scales instead of floats? Eight bytes is tight, and fixed-point integers are smaller and need no float format agreement between the two sides.

---

# 10. STM32F407 side (bxCAN)

## What bxCAN gives us

| Feature | Value |
|---|---|
| Controllers | **CAN1** (master) and **CAN2** (slave; needs the CAN1 clock enabled) |
| Standard | CAN 2.0A and 2.0B active |
| Transmit mailboxes | 3 |
| Receive FIFOs | 2, each 3 messages deep |
| Filter banks | 28 shared between CAN1 and CAN2 (14 each by default) |
| Test modes | Normal, **Loopback**, Silent, Silent + Loopback |
| Clock | APB1 |

**Filters** decide which received IDs are accepted, in hardware, so the CPU is not interrupted for messages it does not care about. For the first test, accept everything.

## Pins

CAN1 default pins are **PA11 (RX) and PA12 (TX)**, but **on the STM32F4 Discovery board PA11/PA12 are wired to the USB connector.** Use the alternative pins:

| Signal | Pin | Alternate function |
|---|---|---|
| **CAN1_RX** | **PD0** | AF9 |
| **CAN1_TX** | **PD1** | AF9 |

(PB8/PB9 are also CAN1 pins but PB9 is shared with the audio codec I2C on the Discovery board.) **Verify against the board manual UM1472 and the CubeIDE pinout view before wiring.** Do not use PA5/PA6/PA7 (our SPI1 for the ADXL345).

## CubeIDE configuration

1. **Connectivity → CAN1 → Mode: Activated.** Under Pinout choose PD0 and PD1.
2. **Parameter Settings** (bit timing for 250 kbit/s at APB1 = 42 MHz):

| Setting | Value |
|---|---|
| Prescaler (for Time Quantum) | 12 |
| Time Quanta in Bit Segment 1 | 11 Times |
| Time Quanta in Bit Segment 2 | 2 Times |
| ReSynchronization Jump Width | 1 Time |
| Time Triggered Communication Mode | Disable |
| Automatic Bus-Off Management | **Enable** |
| Automatic Wake-Up Mode | Disable |
| Automatic Retransmission | **Enable** |
| Receive FIFO Locked Mode | Disable |
| Transmit FIFO Priority | Disable |
| Operating Mode | **Loopback** for the first test, then **Normal** |

3. **NVIC Settings:** enable **CAN1 RX0 interrupts**.

The generated HAL structure:

```c
hcan1.Init.Prescaler = 12;
hcan1.Init.Mode = CAN_MODE_LOOPBACK;          // change to CAN_MODE_NORMAL later
hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
hcan1.Init.TimeSeg1 = CAN_BS1_11TQ;
hcan1.Init.TimeSeg2 = CAN_BS2_2TQ;
hcan1.Init.TimeTriggeredMode = DISABLE;
hcan1.Init.AutoBusOff = ENABLE;
hcan1.Init.AutoWakeUp = DISABLE;
hcan1.Init.AutoRetransmission = ENABLE;
hcan1.Init.ReceiveFifoLocked = DISABLE;
hcan1.Init.TransmitFifoPriority = DISABLE;
```

## Step 1: accept all messages (filter), then start

```c
CAN_FilterTypeDef filter;
filter.FilterBank = 0;
filter.FilterMode = CAN_FILTERMODE_IDMASK;
filter.FilterScale = CAN_FILTERSCALE_32BIT;
filter.FilterIdHigh = 0x0000;
filter.FilterIdLow = 0x0000;
filter.FilterMaskIdHigh = 0x0000;        // mask 0 = "don't care" = accept everything
filter.FilterMaskIdLow = 0x0000;
filter.FilterFIFOAssignment = CAN_RX_FIFO0;
filter.FilterActivation = ENABLE;
filter.SlaveStartFilterBank = 14;

HAL_CAN_ConfigFilter(&hcan1, &filter);
HAL_CAN_Start(&hcan1);
HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
```

## Step 2: send the telemetry frame (ID 0x200)

```c
CAN_TxHeaderTypeDef txHeader;
uint8_t  txData[8];
uint32_t txMailbox;

int16_t  temp_x10   = (int16_t)(temperature_c * 10.0f);
uint16_t cur_x100   = (uint16_t)(current_rms_a * 100.0f);
uint16_t vib_x1000  = (uint16_t)(vibration_rms_g * 1000.0f);

txData[0] = temp_x10 & 0xFF;   txData[1] = (uint16_t)temp_x10 >> 8;
txData[2] = cur_x100 & 0xFF;   txData[3] = cur_x100 >> 8;
txData[4] = vib_x1000 & 0xFF;  txData[5] = vib_x1000 >> 8;
txData[6] = status;            // 0 = Normal, 1 = Abnormal
txData[7] = counter++;

txHeader.StdId = 0x200;
txHeader.ExtId = 0;
txHeader.IDE = CAN_ID_STD;
txHeader.RTR = CAN_RTR_DATA;
txHeader.DLC = 8;
txHeader.TransmitGlobalTime = DISABLE;

if (HAL_CAN_AddTxMessage(&hcan1, &txHeader, txData, &txMailbox) != HAL_OK)
{
    Error_Handler();           // e.g. all 3 mailboxes busy
}
```

## Step 3: receive (interrupt callback)

```c
CAN_RxHeaderTypeDef rxHeader;
uint8_t rxData[8];

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, rxData) == HAL_OK)
    {
        // rxHeader.StdId = ID, rxHeader.DLC = length, rxData = payload
    }
}
```

In FreeRTOS, keep the callback short (copy the frame into a **queue**) and let a task process it. The CAN interrupt priority must be numerically at or above `configMAX_SYSCALL_INTERRUPT_PRIORITY` if the ISR calls `...FromISR` functions. This matches **Task 4: CAN frame packing and transmission** in our architecture.

## Testing without any other hardware: loopback

In **loopback mode** the controller feeds its own transmitted frames back to its receiver, ignores the RX pin and **ignores ACK errors**. So the whole chain (bit timing, send, filter, receive interrupt) can be tested with no transceiver and no second node. Only after that works, switch to **Normal** mode and connect hardware.

---

# 11. BeagleBone Black side (SocketCAN)

## Hardware

The AM3358 has two CAN controllers, **DCAN0** and **DCAN1**. We use **DCAN1**:

| Signal | BBB header pin |
|---|---|
| **DCAN1_RX** | **P9_24** |
| **DCAN1_TX** | **P9_26** |
| 3.3 V | P9_3 or P9_4 |
| GND | P9_1 or P9_2 |

(DCAN0 shares its pins with I2C2 on P9_19/P9_20, so DCAN1 is the usual choice.) The BBB I/O is 3.3 V, which matches the SN65HVD230.

## Software: CAN looks like a network interface

Linux treats CAN as a network device (**SocketCAN**): you configure it like Ethernet and use sockets or tools to send and receive.

```bash
# 1. Install the tools (once)
sudo apt update
sudo apt install can-utils

# 2. Switch the two pins to CAN function (needed after every boot)
sudo config-pin p9.24 can
sudo config-pin p9.26 can

# 3. See the interface name (it is usually can1 for DCAN1; on some images it shows up as can0)
ip link

# 4. Set the bit rate and bring it up. Must equal the STM32 setting.
sudo ip link set can1 up type can bitrate 250000

# 5. Check state and error counters
ip -details -statistics link show can1
```

To make this survive a reboot, put the `config-pin` and `ip link` lines in a startup script or service.

## Tools from `can-utils`

| Command | What it does |
|---|---|
| `candump can1` | Prints every frame on the bus (like a CAN sniffer) |
| `cansend can1 200#FD00C80064000001` | Sends a frame: ID `200`, then data bytes in hex |
| `cangen can1` | Generates random traffic (stress test) |
| `ip -details -statistics link show can1` | Shows bit timing, state (ERROR-ACTIVE, ERROR-PASSIVE, BUS-OFF) and error counters |

Interface stuck in an error state: `sudo ip link set can1 down`, then set it up again. Or add `restart-ms 100` to the `ip link` line so it recovers from bus-off automatically.

## Reading our telemetry in Python (logging side)

```python
import struct
import can                                    # pip install python-can

bus = can.Bus(channel="can1", interface="socketcan")

for msg in bus:
    if msg.arbitration_id == 0x200:           # telemetry
        temp, cur, vib, status, counter = struct.unpack("<hHHBB", msg.data)
        print(temp / 10, "C", cur / 100, "A", vib / 1000, "g", status, counter)
    elif msg.arbitration_id == 0x100:         # condition result
        cls, conf, counter = struct.unpack("<BBB", msg.data[:3])
        print("class", cls, "confidence", conf, "%")
```

`"<hHHBB"` means little-endian: int16, uint16, uint16, uint8, uint8 = 8 bytes, the same layout as section 9. Each decoded record can then go into the SQLite/CSV log and the dashboard. Compare the `counter` with the previous value to spot lost frames.

---

# 12. Wiring STM32 to BeagleBone

| Signal | STM32F407 board | Transceiver A (STM32 side) | Bus | Transceiver B (BBB side) | BeagleBone |
|---|---|---|---|---|---|
| TX to transceiver | **PD1** (CAN1_TX) | **D / CTX** | | **D / CTX** | **P9_26** (DCAN1_TX) |
| RX from transceiver | **PD0** (CAN1_RX) | **R / CRX** | | **R / CRX** | **P9_24** (DCAN1_RX) |
| Power | 3V3 | VCC | | VCC | P9_3 (3.3 V) |
| Ground | GND | GND | | GND | P9_1 (GND) |
| Bus high | | **CAN_H** | ─────── | **CAN_H** | |
| Bus low | | **CAN_L** | ─────── | **CAN_L** | |
| **Common ground between boards** | **GND ─────────────────────────────── GND** | | | | |

Rules:
- **CAN_H to CAN_H, CAN_L to CAN_L.** Do not swap them.
- Use a **twisted pair** for CAN_H and CAN_L, and keep it short on the bench.
- **Termination: 60 ohm across CAN_H and CAN_L with the power off** (one 120 ohm at each end).
- **Common GND** between the boards.
- The transceivers run from **3.3 V**, never 5 V (the SN65HVD230 is a 3.3 V part, and 5 V on its logic pins could damage the STM32 or BBB inputs).
- Keep the CAN wires away from the motor's power cables, or at least cross them at right angles.

---

# 13. Bring-up order and troubleshooting

Test one layer at a time, so a failure points to one place.

| Step | Test | Passes when |
|---|---|---|
| 1 | STM32 in **loopback**, send a frame, receive it in the callback | Received ID and data equal what was sent |
| 2 | Power off, measure **across CAN_H and CAN_L** | About 60 ohm |
| 3 | BBB alone: `ip link` shows `can1` and `cansend` / `candump` work in a second terminal (use `vcan` or loopback if no second node) | Frames printed |
| 4 | STM32 switched to **Normal** mode, connected, bus idle: measure CAN_H and CAN_L at rest | Both about 1.5 to 2.5 V (recessive), roughly equal |
| 5 | STM32 sends, BBB runs `candump can1` | Frames with ID `200` appear |
| 6 | Decode data with the Python script | Values match what the STM32 sent |
| 7 | Run for several minutes, check counters | No errors, no counter gaps |

**If `candump` shows nothing**

| Symptom | Likely cause |
|---|---|
| Nothing on the bus at all | `config-pin` not run; interface not up; wrong interface name; transceiver not powered (3.3 V) |
| Interface goes **ERROR-PASSIVE / BUS-OFF** | Bit rates differ; missing termination; CAN_H and CAN_L swapped; no other node acknowledging |
| STM32 sends but BBB sees nothing | Bit rate or sample point mismatch; STM32 and BBB grounds not connected |
| Garbage or random errors | Termination missing or doubled; long unshielded wires near the motor; bad ground |
| Works in loopback, fails in Normal | Wiring or transceiver problem, not the code. Check TX goes to **D** and RX to **R**; scope PD1 |
| Reading 120 ohm instead of 60 | One terminator missing (or a module's resistor is not fitted/jumpered) |

**Tools:** a multimeter (resistance, DC levels), a logic analyser on PD1/PD0 (decode as CAN if the software supports it), and an oscilloscope on CAN_H/CAN_L (good for checking differential levels and noise).

---

# 14. Interview questions

1. **What is CAN and why is it used in automotive and industrial systems?** Multi-master, differential, noise-immune, error-checked bus; priority by ID; few wires.
2. **Explain arbitration.** Nodes compare bits as they send the ID; a node that sends recessive but reads dominant stops. Lowest ID wins, without data loss or delay for the winner.
3. **Dominant vs recessive?** Dominant (logic 0) overrides recessive (logic 1). Wired-AND on the bus.
4. **Why twisted pair and 120 ohm termination?** Twisted pair cancels common-mode noise; terminators stop reflections. 60 ohm total.
5. **Controller vs transceiver?** Controller: protocol logic (inside the MCU). Transceiver: converts logic levels to differential bus levels.
6. **How is a CAN frame structured?** SOF, ID, RTR, IDE, DLC, data (0 to 8 bytes), CRC, ACK, EOF.
7. **What is bit stuffing and why?** A complementary bit inserted after five identical bits, to guarantee edges for re-synchronisation.
8. **How are errors detected?** Bit, stuff, CRC, form and ACK errors; error frames; automatic retransmission; TEC/REC counters; bus-off.
9. **How is the CAN bit rate set on STM32?** Prescaler, BS1, BS2 and SJW; rate = f_APB1 / (prescaler × (1 + BS1 + BS2)); sample point about 85 %.
10. **Standard vs extended ID?** 11-bit vs 29-bit. CAN FD is not supported by bxCAN.
11. **What are filters for?** Hardware acceptance of only the IDs a node needs, to save CPU time.
12. **How do you test CAN without a bus?** Loopback mode.
13. **Why did we pick CAN instead of UART for this project?** Noise immunity near a motor, multiple nodes later, error handling, distance.
14. **How does Linux handle CAN?** SocketCAN: CAN controllers appear as network interfaces; use `ip link`, `candump`, `cansend`, or sockets / `python-can`.

---

# 15. Self-check (answer in your own words)

1. Why does CAN use two wires and read their *difference*?
2. If node A sends 0 and node B sends 1 at the same time, what does the bus show and why?
3. Which of the two nodes in the example in section 4 wins, and at which bit does the other one lose?
4. What does a CAN controller do that a transceiver cannot, and which one is the SN65HVD230?
5. How many bits are in a standard frame with 8 data bytes (before stuffing), and how long does it take at 250 kbit/s?
6. What happens if the STM32 transmits on a bus with no other working node?
7. Calculate the prescaler for 500 kbit/s with BS1 = 11, BS2 = 2 at APB1 = 42 MHz.
8. Why should the fault message have a smaller ID than the telemetry message?
9. Which BeagleBone pins are DCAN1 RX and TX, and what must be run before `ip link set can1 up`?
10. Why are the STM32's PA11/PA12 not usable for CAN on the Discovery board?

---

# Things to verify on our actual hardware

- [ ] APB1 clock in CubeIDE is 42 MHz (otherwise recompute the prescaler).
- [ ] PD0 and PD1 are free on our board (UM1472) and set as CAN1_RX / CAN1_TX.
- [ ] Which BBB image we have; the CAN interface name (`can0` or `can1`) from `ip link`.
- [ ] Whether the SN65HVD230 modules already include a 120 ohm resistor.
- [ ] The `0x100` / `0x200` IDs and payload layout agreed with the whole team.

---

# References

- **RM0090** (STM32F407 reference manual), chapter *bxCAN*
- **UM1472** (STM32F4 Discovery user manual), for pin conflicts
- **SN65HVD230** datasheet (Texas Instruments)
- **AM335x Technical Reference Manual**, chapter *DCAN*
- ISO 11898-1 (data link layer) and ISO 11898-2 (high-speed physical layer)
- Linux kernel SocketCAN documentation and the `can-utils` project
- Wiring / setup walkthroughs: element14 "Test CAN bus on BeagleBone" and beyondlogic.org "Adding CAN to the BeagleBone (Black)"
