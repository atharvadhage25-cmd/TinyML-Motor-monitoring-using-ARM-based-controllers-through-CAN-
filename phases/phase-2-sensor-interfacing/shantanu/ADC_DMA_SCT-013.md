# Module 2: ADC + DMA — SCT-013 Current Measurement

# First lets understand what we are measuring

The SCT-013 is a current transformer (CT). It measures AC current flowing through a conductor without requiring a direct electrical connection to that conductor.

Its output is an analog signal.

The STM32 cannot directly understand analog voltage. It needs to convert that voltage into a digital number using its ADC.

What exactly is an ADC?

ADC stands for **Analog-to-Digital Converter**.

It converts a continuously varying analog voltage into a digital numerical value.

For example, suppose we connect a signal to an STM32 ADC input.

- Input voltage: 0 V
- Input voltage: 1 V
- Input voltage: 2 V
- Input voltage: 3 V

The ADC converts these voltages into corresponding digital values.

### **STM32F407 ADC specifications**

| Feature               | STM32F407                      |
|-----------------------|--------------------------------|
| ADC resolution        | 12-bit                         |
| Maximum digital value | 4095                           |
| ADC reference         | VDDA                           |
| ADC architecture      | Successive Approximation (SAR) |
| ADC units             | ADC1, ADC2, ADC3               |
| ADC input range       | 0 to VDDA                      |

The 12-bit resolution means:

2^12=4096

Therefore, the ADC output ranges from:

0 to 4095

### **How does voltage conversion work?**

Assume the ADC reference voltage is 3.3 V.

The conversion formula is:

ADCvalue = Vin/Vref \* 4095

Let's calculate some examples.

| Input voltage | ADC value (approx.) |
|---------------|---------------------|
| 0 V           | 0                   |
| 0.825 V       | 1024                |
| 1.65 V        | 2048                |
| 2.475 V       | 3071                |
| 3.3 V         | 4095                |

## **Why is this important for our SCT-013?**

The SCT-013 measures AC current, so its output waveform alternates between positive and negative values.

However, the STM32 ADC input cannot accept a negative voltage.

Its input must stay between 0 V and VDDA (approximately 3.3 V in our setup).

Therefore, we need a **signal-conditioning circuit** that shifts the AC waveform around a DC midpoint, typically 1.65 V.

For example:

- No AC signal: ADC sees approximately 1.65 V.
- Positive half-cycle: ADC sees voltage above 1.65 V.
- Negative half-cycle: ADC sees voltage below 1.65 V.

This allows the STM32 to capture both halves of the AC waveform without receiving negative input voltage.

**Why does STM32F407 use a 12-bit ADC?**

**Because it can represent the input voltage using 4096 discrete levels, providing finer measurement resolution than a lower-bit ADC.**

# **ADC + DMA : Resolution, Quantization and Sampling Time**

**Before configuring ADC1 on our STM32F407VGT6, we need to understand three important parameters:**

1. ADC resolution
2. Quantization error
3. ADC sampling time and conversion time

**1.ADC resolution**

**We already know that STM32F407 has a 12-bit ADC.**

**That means it divides its input voltage range into 4096 digital levels.**

**The smallest voltage difference represented by one ADC count is called the** **voltage resolution.**

**Resolution = Vref/2^12**

**for 3.3 v reference:**

**Resolution = 3.3 / 4096 = 0.0008057V**

**This means that an increase of approximately 0.806 mV in the input voltage produces an increase of one ADC count.**

**For example:**

| ADC count | Approximate input voltage |
|-----------|---------------------------|
| 0         | 0 V                       |
| 1000      | 0.806 V                   |
| 2048      | 1.65 V                    |
| 3000      | 2.417 V                   |
| 4095      | 3.299 V                   |

**2.What is quantization?**

An analog signal is continuous, but an ADC can represent only discrete digital values.

The ADC rounds the input voltage to the nearest available digital level. This process is called **quantization**.

For example, suppose the ADC resolution is 0.806 mV.

**If the input voltage is 1.651 V, the ADC cannot represent that exact voltage. It selects the nearest digital level.**

**This introduces a small difference between the actual input and the voltage represented by the ADC result.**

**That difference is called quantization error.**

**3.What is ADC sampling time?**

**The STM32 ADC does not instantly measure the input voltage. Internally, it uses a sample-and-hold circuit.**

### **A simplified explaination would be :**

- The ADC connects and internal sampling capacitor to the analog input
- the capacitor charges towards the input voltage
- the ADC disconnects the input and converts the stored voltage into a digital values

The time allowed for this charging process is called **sampling time**.

If sampling time is too short, the capacitor may not charge sufficiently. The ADC result may then be inaccurate.

**Sampling time options on STM32F407**

**STM32F407 provides eight selectable sampling times:**

| Sampling time | ADC clock cycles |
|---------------|------------------|
| Very short    | 3                |
|               | 15               |
|               | 28               |
|               | 56               |
|               | 84               |
|               | 112              |
|               | 144              |
| Longest       | 480              |

**How do we choose?**

- Short sampling time: faster conversion, but requires the input signal to charge the internal capacitor quickly.
- Long sampling time: more time for charging, useful with higher-impedance signal sources, but increases conversion time.

**What is ADC conversion time?**

**After sampling, the ADC converts the captured voltage into a digital value.**

**For STM32F407 operating in 12-bit mode:**

Tconversion = Tsampling + 12/fADC

Here, the ADC needs 12 additional ADC clock cycles for conversion.

**Let's calculate an example.**

Assume:

- ADC clock = 21 MHz
- Sampling time = 15 cycles
- Resolution = 12-bit

**Total cycles:**

15+12=27

**therefore:**

**Tconversion = 27/21MHz**

**T coversion = 1.286 us**

**So one conversion takes approximately 1.286 microseconds.**

**ADC clock on STM32F407VGT6**

**The ADC clock is derived from the APB2 peripheral clock (PCLK2).**

**STM32F407 supports ADC clock prescalers:**

- Divide by 2
- Divide by 4
- Divide by 6
- Divide by 8

## **Sampling time vs sampling frequency**

| Sampling time                                   | Sampling frequency                          |
|-------------------------------------------------|---------------------------------------------|
| Time the ADC spends acquiring the input voltage | How frequently we take measurements         |
| Configured inside ADC settings                  | Controlled by software or a timer trigger   |
| Affects conversion duration                     | Determines the number of samples per second |

### **For example, if we collect 4,000 samples per second:**

**Ts = 1/4000 = 250us**

**That means the ADC starts one sample every 250 microseconds.**

# **ADC + DMA : ADC Operating Modes on STM32F407**

**STM32F407 provides three ADC peripherals:**

- ADC1
- ADC2
- ADC3

**Each ADC supports different conversion mode**

**1.Single conversion mode**

**In single conversion mode, the ADC performs one conversion and stops.**

**For example:**

1. STM32 starts ADC conversion.
2. ADC samples the input voltage.
3. ADC converts it into a 12-bit value.
4. Conversion completes.
5. STM32 reads the result.

**Example HAL code:**

```c
HAL_ADC_Start(&hadc1);

HAL_ADC_PollForConversion(&hadc1, 100);

uint32_t value = HAL_ADC_GetValue(&hadc1);

HAL_ADC_Stop(&hadc1);
```

**2.Continuous conversion mode**

**In continuous mode, the ADC automatically starts another conversion after completing the previous one.**

**You start the ADC once, and it keeps converting.**

**Example:**

```c
HAL_ADC_Start(&hadc1);

while (1)

{

    if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK)

    {

        uint32_t value = HAL_ADC_GetValue(&hadc1);

    }

}
```

**This avoids manually restarting each conversion.**

**However, there is an important problem: the CPU must keep collecting the results. If the CPU doesn't read them quickly enough, later conversions can overwrite the previous result.**

**That's one reason DMA is useful.**

**Scan conversion mode**

**Suppose we have three analog sensors connected to:**

- ADC Channel 0
- ADC Channel 1
- ADC Channel 2

**Instead of configuring and starting each channel separately, we can use scan mode.**

**The ADC automatically converts the configured channels in sequence.**

**Scan mode is useful when acquiring multiple analog signals.**

**For example, we could eventually measure current and other analog parameters using multiple ADC channels.**

**What is discontinuous conversion mode?**

**STM32F407 also supports discontinuous conversion mode.**

**It allows a configured scan sequence to be divided into smaller groups of conversions.**

**For example, if we have four channels in a sequence, we can configure the ADC to perform two conversions per trigger.**

**For our SCT-013 current waveform,** **We will use** **this architecture:**

**Timer Triggered ADC-DMA**

**Timer → ADC1 → DMA → Sample buffer**

**Why this arrangement?**

- **Timer provides consistent sampling intervals.**
- ADC converts the analog signal.
- DMA transfers the values without requiring the CPU to read every conversion.
- CPU remains available for RMS calculation, vibration processing and other application tasks.

# **ADC + DMA : Understanding DMA on STM32F407**

## **1. What is DMA?**

**DMA stands for Direct Memory Access.**

**Normally, when the ADC completes a conversion, the CPU has to read the ADC result and store it in RAM.**

**Imagine collecting 4,000 samples every second.**

**The CPU would need to handle every ADC result. It can do this, but it creates unnecessary work and makes precise timing harder.**

**With DMA, the process changes.**

**The DMA controller performs the data transfer independently of normal CPU instruction execution.**

**The CPU can perform other work while DMA transfers samples.**

**Important: DMA is not a replacement for the ADC. ADC performs the conversion; DMA transfers its result.**

**2. How does DMA work internally?**

**The STM32F407 ADC has a data register called:**

*ADC_DR*

**When conversion finishes, the ADC places the result in this register.**

**DMA is configured with three important things:**

1. **Peripheral address:** Where the data comes from.
2. **Memory address:** Where the data must go.
3. **Transfer count:** How many data items to transfer.

**For our project:**

| DMA configuration    | Value                |
|----------------------|----------------------|
| Peripheral address   | ADC1 data register   |
| Memory address       | ADC sample buffer    |
| Direction            | Peripheral to memory |
| Peripheral increment | Disabled             |
| Memory increment     | Enabled              |
| Data width           | Half-word (16-bit)   |
| Mode                 | Circular             |

**Why half-word?**

**Our ADC produces a 12-bit result, which fits inside a 16-bit variable (** ***uint16_t*** **).**

**DMA automatically stores incoming ADC samples in** **the buffer** **array.**

## **3. Normal mode vs Circular mode**

### **Normal DMA mode**

In normal mode, DMA transfers the specified number of samples and then stops.

**For example :**

```c
uint16_t adc_buffer[256];
```

**When configured for 256 transfers:**

- DMA fills **adc_buffer[0]**.
- Then **adc_buffer[1]**.
- It continues until **adc_buffer[255]**.
- DMA transfer completes and stops.

**This is useful when you need a fixed batch of samples.**

### **Circular DMA mode**

**In circular mode, once DMA reaches the end of the buffer, it automatically returns to the beginning and starts filling it again.**

**For example:**

```c
uint16_t adc_buffer[256];
```

**DMA fills all 256 elements, then starts again from element zero.**

**This is useful when collecting a continuous waveform.**

**For our SCT-013 implementation, we'll use circular DMA mode.**

**4. Half-transfer and transfer-complete interrupts**

**Suppose our buffer contains 256 samples.**

**We can divide it into two halves:**

**128 first half 128 second half**

**DMA provides two useful callbacks through the HAL:**

**1. Half-transfer callback**

```c
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)

{

    if (hadc->Instance == ADC1)

    {

        // First half is ready

    }

}
```

**2. Transfer-complete callback**

```c
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)

{

    if (hadc->Instance == ADC1)

    {

        // Second half is ready

    }

}
```

**These callbacks are invoked when the corresponding DMA events occur.**

**We should keep these callbacks short. A good approach is to set a flag or notify a task, then perform RMS calculations outside the interrupt callback.**

### **Why is this useful?**

**While DMA fills the second half, the CPU can process the first half.**

**Then, while DMA fills the first half again, the CPU can process the second half.**

**This technique is called double-buffered processing using a circular buffer with half-transfer events.**

**There is an important timing condition: the CPU must finish processing a half before DMA wraps around and overwrites that same half. Otherwise, we risk reading data while it is being replaced.**

## **DMA on STM32F407VGT6**

The STM32F407 contains two DMA controllers:

- DMA1
- DMA2

**Each controller has multiple streams, and each stream has selectable channels.**

**For our ADC1 implementation, the relevant mapping is:**

| Peripheral | DMA controller | Stream   | Channel   |
|------------|----------------|----------|-----------|
| ADC1       | DMA2           | Stream 0 | Channel 0 |

**This is the hardware mapping we'll use for ADC1 DMA.**

- **A stream is the DMA transfer engine.**
- A channel selects which peripheral request is connected to that stream.

# **ADC + DMA : Configuring ADC1 and DMA in STM32CubeIDE**

**Pin selection**

**ADC peripheral: ADC1**

- ADC channel: 10
- GPIO: PC0
- DMA: DMA2 Stream 0, Channel 0

# **ADC + DMA : Writing Our First ADC + DMA Code**

| Parameter   | Configuration              |
|-------------|----------------------------|
| MCU         | STM32F407VGT6              |
| ADC         | ADC1                       |
| Input       | PC0 / ADC1_IN10 (proposed) |
| Resolution  | 12-bit                     |
| DMA         | DMA2 Stream 0, Channel 0   |
| DMA mode    | Circular                   |
| Buffer size | 256 samples                |
| Data type   | *uint16_t*                 |

## **1. Understand the generated ADC initialization**

```c
ADC_HandleTypeDef hadc1;

void MX_ADC1_Init(void)

{

    hadc1.Instance = ADC1;

    hadc1.Init.Resolution = ADC_RESOLUTION_12B;

    hadc1.Init.ScanConvMode = DISABLE;

    hadc1.Init.ContinuousConvMode = DISABLE;

    hadc1.Init.DiscontinuousConvMode = DISABLE;

    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;

    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;

    hadc1.Init.NbrOfConversion = 1;

    HAL_ADC_Init(&hadc1);

}
```

**Let's understand the important settings:**

- **Instance = ADC1**: Selects ADC1.
- **Resolution = ADC_RESOLUTION_12B**: Uses 12-bit conversion.
- **ScanConvMode = DISABLE**: We are measuring one channel.
- **ContinuousConvMode = DISABLE**: We will control conversion timing.
- **DataAlign = ADC_DATAALIGN_RIGHT**: Stores the result in the lower 12 bits.
- **NbrOfConversion = 1**: One conversion per trigger.

**2. Configure the ADC channel**

**The channel configuration is separate from the general ADC initialization.**

**For PC0:**

```c
ADC_ChannelConfTypeDef sConfig = {0};

sConfig.Channel = ADC_CHANNEL_10;

sConfig.Rank = 1;

sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;

HAL_ADC_ConfigChannel(&hadc1, &sConfig);
```

***ADC_CHANNEL_10*** **corresponds to PC0 on STM32F407.**

***Rank = 1*** **means this is the first conversion in the regular conversion sequence.**

***SamplingTime = ADC_SAMPLETIME_84CYCLES*** **gives the internal sampling capacitor additional time to settle.**

**3. Understand the DMA initialization**

```c
hdma_adc1.Instance = DMA2_Stream0;

hdma_adc1.Init.Channel = DMA_CHANNEL_0;

hdma_adc1.Init.Direction = DMA_PERIPH_TO_MEMORY;

hdma_adc1.Init.PeriphInc = DMA_PINC_DISABLE;

hdma_adc1.Init.MemInc = DMA_MINC_ENABLE;

hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;

hdma_adc1.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;

hdma_adc1.Init.Mode = DMA_CIRCULAR;

hdma_adc1.Init.Priority = DMA_PRIORITY_HIGH;

HAL_DMA_Init(&hdma_adc1);

__HAL_LINKDMA(&hadc1, DMA_Handle, hdma_adc1);
```

**this last line connects the DMA handle to the ADC handle**

**Without the proper DMA linkage, the HAL ADC DMA functions cannot use that DMA configuration.**

**We have to create sample buffer in main.c**

```c
uint16_t adc_buffer[256];
```

## **5. Start ADC + DMA**

```c
HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, 256);
```

**This starts ADC conversion and configures DMA to transfer the results into our buffer.**

# **ADC + DMA : Timer-Triggered ADC Sampling**

**Why do we need timer?**

**Lets consider two different approaches**

**Approach A : software controlled sampling**

```c
while (1)

{

    HAL_ADC_Start(&hadc1);

    HAL_ADC_PollForConversion(&hadc1, 100);

    uint16_t value = HAL_ADC_GetValue(&hadc1);

    HAL_Delay(1);

}
```

**The problem is that** ***HAL_Delay()*** **is not a precise sampling mechanism.**

Execution time, interrupt activity and other operations can introduce timing variations.

**Approach B: Timer-Triggered sampling**

**A hardware timer generates regular trigger events.**

**Each event starts an ADC conversion automatically.**

**The CPU does not have to initiate every conversion.**

## **Integrating TIM2 + ADC1 + DMA2**

## **1. Final peripheral configuration**

We'll use these settings as our initial configuration:

| Peripheral    | Configuration             |
|---------------|---------------------------|
| ADC           | ADC1, 12-bit, one channel |
| ADC trigger   | TIM2 TRGO, rising edge    |
| DMA           | DMA2 Stream 0, Channel 0  |
| DMA mode      | Circular                  |
| Buffer        | 256 samples               |
| Timer         | TIM2                      |
| Sampling rate | 4 kHz                     |

## **2. Configure ADC1 in CubeIDE**

Open ADC1 configuration.

Set:

| Setting                 | Value                     |
|-------------------------|---------------------------|
| Resolution              | 12-bit                    |
| Data alignment          | Right                     |
| Scan conversion         | Disabled                  |
| Continuous conversion   | Disabled                  |
| Number of conversions   | 1                         |
| External trigger        | TIM2 TRGO                 |
| External trigger edge   | Rising                    |
| DMA continuous requests | Enabled                   |
| Channel                 | ADC1_IN10 (PC0 candidate) |
| Rank                    | 1                         |
| Sampling time           | 84 cycles                 |

## **3. Configure DMA2**

Under ADC1's DMA settings, add:

| Setting               | Value                |
|-----------------------|----------------------|
| DMA controller        | DMA2                 |
| Stream                | Stream 0             |
| Channel               | Channel 0            |
| Direction             | Peripheral to Memory |
| Peripheral increment  | Disabled             |
| Memory increment      | Enabled              |
| Peripheral data width | Half Word            |
| Memory data width     | Half Word            |
| Mode                  | Circular             |
| Priority              | High                 |

**Enable the DMA2 Stream 0 global interrupt in NVIC.**

## **Configure TIM2**

Use the settings from our previous lesson:

| Setting              | Value        |
|----------------------|--------------|
| Prescaler (PSC)      | 83           |
| Counter period (ARR) | 249          |
| Counter mode         | Up           |
| Clock source         | Internal     |
| TRGO                 | Update Event |

**At 4 kHz:**

- After 128 samples, DMA generates a half-transfer interrupt.
- After 256 samples, DMA generates a transfer-complete interrupt.
- Circular mode then starts overwriting the buffer from the beginning.

That means we must process each half before DMA overwrites it.

# **Understanding the SCT-013 waveform before RMS calculation**

## **1. What does the ADC actually receive?**

**Our SCT-013-030 is a voltage-output current transformer.**

**Its output is an AC voltage proportional to the current flowing through the motor wire.**

**However, the STM32 ADC cannot measure negative voltages. Its input range is approximately 0–3.3 V.**

**So we need to shift the AC waveform upward using a DC bias.**

**For example, suppose our signal-conditioning circuit produces:**

- DC bias: 1.65 V
- AC signal peak: 0.5 V

**The ADC now sees a waveform between:**

Vmin = 1.65-0.5 = 1.15V

Vmax = 1.65+0.5 = 2.15V

This is safely within the ADC's 0–3.3 V range.

## **2. Why can't we directly calculate current from ADC voltage?**

**Because the ADC reading contains two components:**

Vadc = Vbias + Vac

The 1.65 V bias is not part of the actual AC signal. We must remove it mathematically.

For example:

| ADC voltage | Voltage after removing 1.65 V bias |
|-------------|------------------------------------|
| 1.65 V      | 0 V                                |
| 1.85 V      | +0.20 V                            |
| 1.45 V      | -0.20 V                            |
| 2.05 V      | +0.40 V                            |
| 1.25 V      | -0.40 V                            |

## **3. Converting ADC counts into voltage**

**Our ADC is 12-bit, so its output ranges from 0 to 4095.**

**Assuming VDDA = 3.3 V:**

Vadc = ADC count \* 3.3 / 4095

For an ADC reading of 2048:

Vadc =approx1.65V

That is approximately our zero-current midpoint.

## **4. Removing the DC bias in software**

For every sample:

Vac = Vadc – Vbias

We can also work directly with ADC counts:

xAC[n] = x[n] – xoffset

Here, *x_offset* is the ADC count corresponding to the zero-current bias.

## **5. Why this matters for RMS**

If we calculate RMS using the raw ADC readings, the 1.65 V DC offset will incorrectly contribute to the result.

We must remove the offset first.

The next calculation will be:

![V_RMS formula](images/vrms-formula.png)

# RMS Current Calculation Using STM32 ADC Samples

**Now we'll learn how to convert the ADC samples collected through DMA into an RMS measurement.**

## **1. What is RMS current?**

**RMS stands for** **Root Mean Square.**

**AC current continiously changes direction and magnitude therefore taking its ordinary average over a complete AC cycle gives approximately zero**

**But we need a value that represents the equivalent DC current in terms of heating effect.**

**That's what RMS provides.**

**The formula is:**

![I_RMS formula](images/irms-formula.png)

**where:**

**N = number of samples**

**i[n] = instantaneous current at sample n**

**Calculate RMS from ADC samples**

**our ADC measure voltage not current**

**first we will remover DC bias from each ADC readings:**

**x[n] = ADC[n] – ADC offset**

**then calculate the mean square**

**MS = 1/N Mean n-1 n=0 x[n]^2**

**finally**

**RMS ADC = underroot MS**

**This gives RMS in ADC counts.**

**Suppose our samples after removing the offset are:**

| Sample | ADC value after offset |
|--------|------------------------|
| 1      | +100                   |
| 2      | -100                   |
| 3      | +200                   |
| 4      | -200                   |

### **Mean square :**

**MS = 100^2 + (-100)^2 + 200^2 + (-200)^2 / 4**

**MS = 25000**

**therefore :**

**RMS = underroot 25000 = 158.11**

**Our RMS value is approximately 158.11 ADC counts.**

## **3. Convert ADC counts into voltage**

**Our ADC resolution is 12-bit.**

**VDDA = 3.3V**

**VLSB = 3.3 / 4095**

**VLSB approx 0.000806V**

**therefore :**

**VRMS = 158.11 x 0.000806**

**VRMS approx 0.1274V**

**This is the RMS voltage produced by our SCT-013 signal-conditioning circuit.**

## **4. Convert RMS voltage into motor current**

**Our SCT-013-030 is nominally rated for:**

- Primary current: 30 A
- Secondary output: 1 V RMS at 30 A

Therefore, its nominal conversion factor is:

30A / 1V = 30A/V

so :

Irms = Vrms x 30

for our example :

Irms = 0.1274 x 30

Irms approx 3.82A

## **5. Implementing RMS calculation in C**

Creating files for this implementation

# Safe DMA buffer handling

## **1. The problem with our current approach**

We currently have :

```c
uint16_t adc_buffer[256];
```

DMA continuously fills this buffer in circular mode.

The problem is that DMA may return to the first half before the CPU finishes processing it.

We need safer approach

We will use seperate processing buffers

We'll retain the original DMA buffer and introduce two processing buffers.

First half – 128 from 0 to 127

second half – 128 from 128 to 255

Then why copy the samples

lets suppose DMA finishes its first 128 samples

- Half-transfer callback executes.
- We copy samples 0–127 into a separate buffer.
- DMA continues filling samples 128–255.
- CPU calculates RMS using the copied data.
- DMA can safely reuse its original buffer.

This reduces the chance of a DMA/CPU data race.

Implementing safe DMA buffer Handling

before coding lets see our data flow

- DMA fills 256 samples
- Half-transfer callback signals that the first 128 samples are ready.
- We copy those samples into a processing buffer.
- Transfer-complete callback signals that the second 128 samples are ready.
- We copy the second half into another processing buffer.
- Main loop processes the copied samples.
