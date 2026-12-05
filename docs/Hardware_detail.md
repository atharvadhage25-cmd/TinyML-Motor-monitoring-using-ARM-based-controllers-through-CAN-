# Day 1

**Motor monitoring, sensors and STM32 fundamentals**

*Understanding actual problem*

imagine a factory where several electric motors operate continuously

these motors operate mechanical equipment such as

- pumps

- conveyers

- fans

- compressors

- industrial machineries

now if one machine start developing a bearing problem

initially might still be working but as time goes by its vibration characteristics will start to change

its temperature might increase. It might start to drive more current

if nobody notice these changes then motor might eventually fail

this is the problem our project attempts to address

motor monitoring is a process where continuously and periodically monitoring parameters of motors to understand its operating condition

we are going to monitor parameters such as

vibration – Mechanical behaviour of that motor

Current – electrical loading and operating behaviour

temperature – thermal condition of the motor

by analysing these measurement condition we can identify changes in operating behaviour

note : single bad measurement does not indicate fault we need to consider everything

- condition monitoring vs predictive maintainance

| Condition monitoring | Observing the current health of equipment through measurements |
| - | - |
| Fault detection | Identifying whether abnormal behaviour is present |
| Fault diagnosis | Determining which fault is responsible |
| Predictive maintenance | Using condition information and other evidence to anticipate maintenance needs or future failure |


- **Why do we need these sensors ?**

1. **Vibration sensor**

**A vibration sensor aka accelerometer measures acceleration caused by movement or vibration**

**An accelerometer can measure acceleration along three axes:**

- X-axis

- Y-axis

- Z-axis

**For example, when mounted on a motor housing, it can capture vibration patterns caused by mechanical operation**

**which common mechanical abnormilieties can occur :**

- **Misalignment**

- **Imbalance**

- **bearing related problems**

- **mechanical looseness**

**these parameters can produce different vibration characteristics**

**also we know acceleration commonly represented in**

**m/s^2**

**1g = 9.81 m/s^2**

1. **current sensor**

**current sensor will measure the current is consumed by electric motor**

**possible technologies we have**

- **Hall effect current sensor**

- **Current Transformer**

**suppose the motors load changes its current consumption may change as well**

**so measuring current is also important characteristics to determine faulty condition**

1. **Temperature sensor**

**temperature sensor will measure thermal condition**

**LM35 – Analog temperature sensor**

**why is measuring temperature is important ?**

**A motor may heat up because of**

**-increase load**

- **cooling problems**

- **electrical abnormilities**

- **mechanical friction**

- **environmental condition**

**but temperature is slower changing parameter compare to others**

**that means we will use different sampling rates for different sensors**

**why combine all three parameters together ?**

**This Is called multiparamter monitoring**

**instead of making decision based on one measurement we will analyze multiple sources of info.**

**For example:**

| **Measurement** | **Possible observation** |
| :-: | :-: |
| Vibration increases | Mechanical behaviour has changed |
| Current increases | Electrical load or operating condition has changed |
| Temperature increases | Thermal condition has changed |


**Let's break it into individual responsibilities.**

| **Component** | **Responsibility** |
| :-: | :-: |
| STM32 microcontroller | Executes embedded firmware |
| GPIO | Controls digital input/output |
| ADC | Converts analog sensor voltage into digital values |
| I2C/SPI | Communicates with supported digital sensors |
| DMA | Transfers data between peripherals and memory |
| Timers | Provide periodic timing and sampling triggers |
| FreeRTOS | Schedules independent software tasks |
| Signal preprocessing | Prepares raw sensor data |
| Feature extraction | Calculates meaningful numerical characteristics |
| TinyML | Classifies motor operating conditions |


# System block diagram

```mermaid
flowchart LR

    subgraph SENSING["1. Motor & Sensing Unit"]

        direction TB

        MOTOR["⚙️ Electric Motor<br/>(Target Asset)"]

        VIB["📈 Vibration Sensor<br/>(MEMS Accelerometer)<br/><i>I2C / SPI</i>"]

        CURR["⚡ Current Sensor<br/>(Hall Effect / CT)<br/><i>Analog (ADC + DMA)</i>"]

        TEMP["🌡️ Temperature Sensor<br/>(DS18B20 / LM35)<br/><i>1-Wire / Analog ADC</i>"]


        MOTOR -. "Mechanical<br/>Vibration" .-> VIB

        MOTOR -. "Phase / Line<br/>Current" .-> CURR

        MOTOR -. "Surface / Housing<br/>Thermal" .-> TEMP

    end


    subgraph EDGE_MCU["2. Embedded Processing Unit (STM32 + FreeRTOS)"]

        direction TB

        MCU_HW["🔲 STM32 Microcontroller<br/>(ARM Cortex-M4 / M7)"]

        

        subgraph RTOS["FreeRTOS Real-Time Scheduler"]

            direction TB

            T1["Task 1: Sensor Acquisition<br/>(ADC+DMA, I2C/SPI Polling)"]

            T2["Task 2: Signal Preprocessing &<br/>Feature Extraction (RMS, FFT, Peak)"]

            T3["Task 3: TinyML Inference<br/>(TFLite Micro + CMSIS-NN)"]

            T4["Task 4: CAN Frame Packing &<br/>Transmission"]

            T1 --> T2 --> T3 --> T4

        end


        CLASS["Condition Classification<br/>✅ Normal | ⚠️ Abnormal / Fault"]

        MCU_HW --- RTOS

        T3 --> CLASS

    end


    subgraph CAN_BUS["3. Industrial Fieldbus (CAN)"]

        direction LR

        TRANS1["🔌 CAN Transceiver<br/>(TJA1050 / MCP2551)"]

        BUS(("CANH / CANL<br/>Differential Bus<br/>120Ω Terminated"))

        TRANS2["🔌 CAN Interface / Transceiver<br/>(MCP2515 + TJA1050 / DCAN)"]

        TRANS1 <--> BUS <--> TRANS2

    end


    subgraph LINUX_GW["4. Linux Gateway & Monitoring (BeagleBone Black)"]

        direction TB

        BBB["🖥️ BeagleBone Black<br/>(AM335x ARM Cortex-A8)<br/>Embedded Linux (Debian)"]

        SOCK["SocketCAN Interface<br/>(can0)"]

        DB["🗄️ Data Reception & Logging<br/>(SQLite / CSV Storage)"]

        DIAG["📊 Diagnostics & Trend Analysis"]

        DASH["🌐 Monitoring Dashboard<br/>(Flask / Node.js Web Server)"]


        BBB --- SOCK --> DB --> DIAG --> DASH

    end


    VIB & CURR & TEMP --> MCU_HW

    T4 --> TRANS1

    TRANS2 --> SOCK


    style SENSING fill:#f0f4f8,stroke:#1b4f72,stroke-width:2px

    style EDGE_MCU fill:#ebf5fb,stroke:#154360,stroke-width:2px

    style CAN_BUS fill:#f5eef8,stroke:#5b2c6f,stroke-width:2px

    style LINUX_GW fill:#e8f8f5,stroke:#0e6251,stroke-width:2px
```

# End to End flow

```
[Electric Motor] 

 │

      ▼

[Sensors: Vibration + Current + Temperature]

      │  (ADC / I2C / SPI / 1-Wire)

      ▼

[STM32 Microcontroller + FreeRTOS]

      │  ├── Task 1: Multi-sensor sampling (DMA + Interrupts)

      │  ├── Task 2: Windowing, filtering & feature extraction

      │  ├── Task 3: Local TinyML inference (Normal vs. Abnormal)

      │  └── Task 4: CAN message serialization

      ▼

[CAN Bus (Differential CANH / CANL @ 250–500 kbps)]

      │

      ▼

[BeagleBone Black (Embedded Linux + SocketCAN)]

      │  ├── Receive & parse CAN telemetry frames

      │  ├── Persist historical logs (SQLite / CSV)

      │  └── Serve real-time diagnostics UI (Web Dashboard)
```














### Hardware Selection :


1 Vibration sensor – **ADXL345**


## **Why ADXL345?**


**So ADXL345 is a strong fit for motor vibration monitoring it pairs high speed sampling with built in FIFO buffer for our STM32**


**key techinical details :**

- **Selectable G range measures ±2g, ±4g, ±8g, or ±16g, so we can tune sensitivity to motor size.**

- **13 – bit full resolution keeps a 3.9 mg/LSB scale factor across all ranges catching tiny early bearing wear.**

- **3200hz output rate delivers upto 1600Hz bandwidth capturing high frequency mechanical fault about 50hz shaft speed**

- **32- level hardware FIFO Buffers 32 XYZ sample sets internally cutting STM32 interrupt overhead during high speed sampling **

- **SPI and I2C interfaces : supports four wire SPI and I2C at 3.3v logic. **

- **Industrial durability survives 10k g shocks and runs from – 40C to 85C on warm motor frames **


**we can implements using this sensor :**

**three axis vibration acquisition**

**RMS calculation**

**peak acceleration**

**peak to peak measurement**

**standard deviation**

**crest factor**

**basic FFT analysis**

**motor imbalance and abnormal vibration experiments**

**tinyMl classififcation using extracted features**

**this is enough to develop our project**

**it has lower bandwidth than other option so we cant say that our prototype can reliably identify every high frequency bearing fault**

**We can study vibration anomalies, imbalance-like conditions and selected abnormal operating patterns, provided we have suitable test data**

**We are starting with ADXL345 initially then later on we can upgrade it according to need**

**IIS3DWB would have been better option for industrial purpose but due to budget restrain we would stick with ADXL345**


**next is**

2. **Current sensor - YHDC SCT-013-030 (30 A / 1 V)**

**why this exact model fits best for our project :**

- **built in internal sampling register Unlike the `SCT-013-000` this 030 model han an internal burden register. We wont risk dangerious open circuit voltage spikes if a jumper wire comes loose **

- **A sharper Tinyml resolution A 30A range gives over three times finer ADC details than a 100A sensor **

- **Safe voltage swings at full 30A RMS it outputs 1V RMS centered at 1.65A the signal stays safely inside your STM32’s 0V to 3.3V ADC limits**

- **Full electrical isolation its split core ferrite clamps gives 1000v to 3500v AC isolation without touching bare copper wires**

**Key techinical specs:**

**current range – 0 to 30A AC continuous**

**output signal – 0 to 1V AC RMS across a 50Hz to 1khz frequency band**

**Accuracy - +-1% accuracy with + - 0.2% linearity**

**window and housing - 	13mm x 13mm opening in a UL94-V0 flame-retardant case (-25°C to +70°C)**

**Cable and connector – 1m lead wire ending in a standard 3.5mm TRS audio plug**


**Pin connection of current sensor to our STM32**

we need to use breakout board to connect with STM32

**why use breakout board ?**

**A 3.5mm female TRS Tip Ring Sleeve breakout board exposes the internal spring contacts of the audio jack as standard header pins labeled T,R,S plugging the sensor into the breakout lets us  route wires on breadboard whit keeping the plug intact.**

### **Pin by pin breakdown :**

**TIP( S1 signal output ) to PA0 (ADC\_IN0) the pointed metal tip carries the active varying voltage from the sensor Wiring it to `PA0` feeds that voltage into Channel 0 of the STM32's first ADC, allowing our code to sample the waveform.**

**Ring (`N.C.` — Not connected): The middle metal band on a 3-conductor stereo plug is unused for a two-wire sensor, so you leave its pin open (floating). Leaving Ring unconnected also prevents a hardware short**

**Sleeve (`S2` — Return reference) to 1.65V DC bias node Instead of connecting the plug's base barrel to `0V` Ground (`GND`), you connect it to a steady `1.65V` DC reference voltage.**


### **Why `1.65V` Instead of Ground?**

**STM32 ADC pins are unipolar they can only read positive voltage between 0v to 3.3 v any voltage that dips below 0v gets clipped to zero and can damage the STM32 pins internal protection diode**

**Many sensors output bipolar (AC) signals that swing both positive and negative relative to their return wire (`S2`)**

**By lifting `S2` to 1.65V exactly half of the STM32's `3.3V` supply we shift the sensor's entire voltage swing into the center of the ADC's readable window**


| **Sensor Output (S1 relative to S2)** | **Voltage Seen at STM32 PA0** | **12-Bit ADC Reading (0–4095)** |
| - | - | - |
| **+1.0V** (positive peak) | `2.65V` | ~`3289` |
| **0.0V** (resting / zero) | `1.65V` | ~`2048` |
| **-1.0V** (negative trough) | `0.65V` | ~`807` |





How we going to build 1.65v DC bias node

components -

R1 – 10kOhm resistor

R2 – 10kOhm resistor

C1 – 10uF to 47 uF capacitor


![Day 1 circuit diagram](images/day1-bias-circuit.png)

### How It Works & Quick Verification


- **Why two $10\text{ k}\Omega$ resistors?** Because $R_1 = R_2$, they split the supply voltage exactly in half:

  $$V_{\text{bias}} = 3.3\text{V} \times \frac{10\text{ k}\Omega}{10\text{ k}\Omega + 10\text{ k}\Omega} = 1.65\text{V}$$

  At $20\text{k}\Omega$ total resistance, the divider draws only **$0.165\text{mA}$**, putting virtually zero load on the STM32's `3.3V` regulator.

- **Why is $C_1$ required?** Without $C_1$, the alternating current from the sensor would cause the `1.65V` node to bounce up and down. $C_1$ acts as a low-impedance path to `GND` for AC signals while blocking DC, locking your reference at a steady `1.65V`.


How does this CT current sensor works?

- current flows through motor supply conductor

- that current produces a changing magnetic field around the conductor 

- the CT’s magnetic core captures this changing magnetic flux 

- a secondary winding inside the CT produces a induced current 

- its internal burden resistor converts that current into a proportional voltage 

- we measure this voltage using the STM32 ADC after suitable signal conditioning 

- The CT does not need a direct electrical connection to the conductor 


- because it is a clamp it is easy to install 

-  	

What does this 30A / 1V means ?

The relation is

Vout = I in / 30

where :

Vout is output RMS voltage

Iin is input RMS current



| Motor current | CT output |
| :-: | :-: |
| 1 A | 0.0333 V |
| 5 A | 0.1667 V |
| 10 A | 0.3333 V |
| 15 A | 0.5000 V |
| 20 A | 0.6667 V |
| 25 A | 0.8333 V |
| 30 A | 1.0000 V |


For example the motor draws 10A RMS the sensor should produce 0.333 V RMS

this gives us conversion

Irms = 30 x Vout RMS


**Internal burden register why we need it ?**

This is one of the biggest advantages of choosing the SCT-013-030 rather than the SCT-013-000.

Inside the voltage-output CT, there is already a burden resistor

The burden resistor converts the secondary winding current into a measurable voltage.

V = I \* R


# **Important limitations we must acknowledge**


| Limitation | Engineering consequence |
| :-: | :-: |
| AC only | Cannot measure DC motor current |
| 30 A rated range | Unsuitable if motor current exceeds the chosen range |
| 13 × 13 mm aperture | Larger cables may not fit |
| Analog output | Requires signal conditioning and calibration |
| CT bandwidth | Limits high-frequency current analysis |
| Measurement accuracy | Depends on sensor quality, calibration and operating range |
| One CT per conductor | Multiple phases require multiple sensors |






Next Sensor is   
  
**3. Temperature Sensor**

### **Why LM35 Works Well Here**

- **Easy FreeRTOS DMA Integration: You can read it on `ADC1_IN1` (PA1) using the same DMA scan as your current sensor.**

- **No Microsecond Bit-Banging: Unlike the DS18B20, it doesn't need strict 1-Wire timing delays that block RTOS tasks.**

- **Safe 3.3V ADC Output: At 10 mV/°C, even 150°C outputs just 1.5V, keeping your STM32 pin safe.**

- **Fast Surface Response: Its flat plastic face sits flush against the motor frame for quick heat tracking.**

### **Key Challenges on a Motor**

- **Requires 5V Power: The chip needs 4V to 30V to run, so wire `VCC` to STM32 5V, not 3.3V.**

- **Motor Noise Pickup: A tiny 50 mV spike from the motor shifts your temperature reading by 5°C.**

- **Bare Metal Leads: Exposed TO-92 legs can short against the metal motor case without heat-shrink insulation.**

- **2°C Lower Limit: Standard wiring measures 2°C to 150°C, which still covers warm motors during normal runs.**

### **How to Wire and Mount LM35 Safely**

- **Power and Signal Pins: Wire `Vs` to 5V, `GND` to GND, and `Vout` to PA1 (`ADC1_IN1`).**

- **Add an RC Filter: Place a 1 kΩ resistor in series and a 100 nF capacitor to ground at PA1.**

- **Insulate and Clamp: Cover each pin in heat-shrink tubing, add thermal paste, and tape the flat face down.**

- **Firmware Formula: Convert your 12-bit ADC value using `Temp (°C) = (ADC_val * 330.0) / 4096.0`.**

