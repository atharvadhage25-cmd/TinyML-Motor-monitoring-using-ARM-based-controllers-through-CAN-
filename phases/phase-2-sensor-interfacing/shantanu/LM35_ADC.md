## **Next sensor: LM35 – Temperature measurement**

The LM35 is an analog temperature sensor. It converts temperature directly into an output voltage.

Its key characteristics:

| Parameter      | Value         |
|----------------|---------------|
| Output type    | Analog        |
| Supply voltage | 4–30 V        |
| Sensitivity    | 10 mV/°C      |
| Output at 0°C  | 0 V (nominal) |
| Interface      | STM32 ADC     |

How does it work?

The LM35 produces 10 mV for every degree Celsius.

For example:

| Temperature | Output voltage |
|-------------|----------------|
| 0°C         | 0 mV           |
| 25°C        | 250 mV         |
| 40°C        | 400 mV         |
| 60°C        | 600 mV         |
| 100°C       | 1000 mV        |

The relationship is:

Vout = Temperature \* 0.01

therefore:

Temperature = Vout / 0.01

How will STM32 read it?

The LM35 produces an analog voltage. Our STM32F407VGT6 ADC converts that voltage into a digital value.

## **Lesson 2: Converting LM35 output into temperature**

### **1. LM35 output relationship**

The LM35 has a sensitivity of:

10mV/C = 0.01V/C

therefore:

temperature = Vout / 0.01

For example, if the LM35 produces 0.35 V:

temperature = 0.35 / 0.01 = 35 C

### **2. How does STM32 ADC calculate voltage?**

Our STM32 ADC has 12-bit resolution.

- Minimum ADC value = 0
- Maximum ADC value = 4095
- Reference voltage = 3.3 V

The voltage calculation is :

Vout = ADCvalue \* 3.3 / 4095

lets take one example

suppose the ADC reads 434

Vout = 434 \* 3.3 / 4095

Vout approx = 0.3498 V

### **3. Convert ADC voltage into temperature**

T = 0.3498 / 0.01

T = 35 C

lets combine both formulas

# T = ADC \* 3.3 / 4095 \* 0.01

T = ADC \* 330/4095

implementing conversion formula

```c
float LM35_ConvertToTemperature(uint16_t adc_value)

{

    float voltage = (adc_value * 3.3f) / 4095.0f;

    return voltage * 100.0f;

}
```

### **6. Why do we need ADC averaging?**

The ADC reading can fluctuate slightly because of:

- Electrical noise.
- Supply variations.
- Sensor output noise.
- ADC quantization.

Now selecting ADC peripheral from STM32

we will use ADC1

because it supports multiple analog input channels

A possible candidate is:

| Pin | ADC channel |
|-----|-------------|
| PC0 | ADC1_IN10   |
| PC1 | ADC1_IN11   |
| PC2 | ADC1_IN12   |
| PC3 | ADC1_IN13   |

We will use PC1 and leave PC0 for current sensor

Select PC1 in the pinout view.

1. Choose *ADC1_IN11*.
2. Open ADC1 configuration.
3. Configure the following settings.

| Setting               | Value                                    |
|-----------------------|------------------------------------------|
| Resolution            | 12 Bits                                  |
| Data alignment        | Right                                    |
| Scan conversion       | Disabled                                 |
| Continuous conversion | Disabled                                 |
| Number of conversions | 1                                        |
| External trigger      | Software start                           |
| Sampling time         | 84 cycles                                |
| DMA                   | Disabled for initial LM35 implementation |

**Why software trigger?**

LM35 changes temperature slowly. Unlike our SCT-013 waveform, it does not need thousands of samples per second.

We can simply start an ADC conversion whenever we want a temperature reading.

**Why 84 cycles?**

It provides a reasonably long acquisition time for an initial measurement. We'll verify the ADC clock and input-source requirements when we finalize the configuration.

### **4. Why aren't we using DMA?**

For current sensing, DMA is useful because we need continuous waveform acquisition at 4 kHz.

For temperature sensing, we can take a few readings and average them.

For example:

- Take 16 ADC readings.
- Calculate their average.
- Convert the average into Celsius.

This is simple and sufficient for our initial temperature-monitoring implementation.

Wait but our current sensor uses ADC1 for continuous acquisition and its trigger by timer continuously so we should avoid disturbing it with our LM35

so lets use ADC3 instead of ADC1

Current sensor needs high speed sampling but our temperature sensor does not need high speed sampling

This allows ADC1 to keep collecting current samples while our program reads the LM35 through ADC3.

### **2. Selecting the LM35 pin**

Our proposed pin is:

| Setting         | Selection |
|-----------------|-----------|
| GPIO pin        | PC1       |
| ADC peripheral  | ADC3      |
| ADC channel     | ADC3_IN11 |
| Conversion mode | Single    |
| Trigger         | Software  |

## **LM35 – Lesson 5: Writing the temperature-reading code**

Now we'll create two files:

- *lm35.h* – function declaration.
- *lm35.c* – ADC reading and temperature calculation.
