# SPI communication with ADXL345

**Why SPI instead of I2C?**

- SPI generally provides higher communication speed.
- it is useful when we need frequent vibration samples
- it allows us to read multiple sensor registers efficiently
- it is a good fit for our planned vibration acquisition

**For example, when STM32 wants to read the ADXL345 device ID:**

1. STM32 pulls CS Low
2. STM32 sends the register read command
3. STM32 generates clock pulses on SCK
4. ADXL345 returns the register value through MISO
5. STM32 pulls CS HIGH

this is our first hardware communication milestone

**Three concepts are particularly important:**

- **Alternate Function (AF):** Configures an MCU pin to work with a peripheral such as SPI rather than ordinary GPIO.
- **SPI clock (SCK):** Controls the speed at which bits are transferred.
- **Chip Select (CS):** Tells the slave device that it is the target of the current transaction.

## Understand the four SPI signals

| Signal | Full form           | Direction from STM32 master | Purpose                        |
|--------|---------------------|-----------------------------|--------------------------------|
| MOSI   | Master Out Slave In | Output                      | Sends commands/data to ADXL345 |
| MISO   | Master In Slave Out | Input                       | Receives data from ADXL345     |
| SCK    | Serial Clock        | Output                      | Synchronises data transfer     |
| CS     | Chip Select         | Output                      | Selects the slave device       |

**How does one byte travel?**

One bit is transferred per clock cycle

for an 8 bit transfer

8 clock cycle = 1 byte

if the SPI clock cycle is 1MHz

Tclk = 1/1000000 = 1 us

so

8 \* 1 = 8 us

This is the ideal data-transfer time for one byte, excluding chip-select setup, software overhead and other timing requirements.

## SPI is synchronous: why do we need a clock?

Unlike UART, SPI uses a clock signal to coordinate both devices.

The STM32 generates SCK, and the ADXL345 uses that clock to determine when to read incoming bits and send outgoing bits.

**At which edge of the clock should the sensor read or change data?**

This is where CPOL and CPHA come in.

**What is CPOL?**

CPOL stands for clock polarity

it determines clock idle state meaning the state of SCK when no data is being transferred

There are two possibilities:

| CPOL | Clock idle state |
|------|------------------|
| 0    | LOW              |
| 1    | HIGH             |

**What is CPHA?**

CPHA stands for clock phase

it determines which clock edge is used to sample the incoming data

There are two possibilities:

- CPHA = 0: sample on the first clock edge.
- CPHA = 1: sample on the second clock edge.

**A clock pulse has two edges:**

- Leading edge: first transition away from the idle state.
- Trailing edge: second transition, returning to the idle state.

**The important distinction is that CPHA chooses the sampling edge, not the idle clock level.**

# Combining CPOL and CPHA: four SPI modes

**Mode 0**

CPOL 0 · CPHA 0

- Clock idle: LOW
- Sample: first edge (rising)
- Change data: second edge (falling)

**Mode 1**

CPOL 0 · CPHA 1

- Clock idle: LOW
- Sample: second edge (falling)
- Change data: first edge (rising)

**Mode 2**

CPOL 1 · CPHA 0

- Clock idle: HIGH
- Sample: first edge (falling)
- Change data: second edge (rising)

**Mode 3**

CPOL 1 · CPHA 1

- Clock idle: HIGH
- Sample: second edge (rising)
- Change data: first edge (falling)

![SPI modes](images/spi-modes.jpg)

**Which mode does our ADXL345 require?**

The ADXL345 datasheet specifies:

| Setting          | Required value |
|------------------|----------------|
| CPOL             | 1              |
| CPHA             | 1              |
| SPI mode         | 3              |
| Bit order        | MSB first      |
| Clock idle state | HIGH           |
| Data sampling    | Rising edge    |
| Data changes     | Falling edge   |

The ADXL345 changes its output on the falling edge and expects the master to sample it on the rising edge. If the STM32 uses a different timing mode, it may sample at the wrong point and receive corrupted data.

### How do we configure Mode 3 in STM32CubeIDE?

When we enable SPI1 in CubeIDE, these are the important settings:

| CubeIDE setting     | Value                         |
|---------------------|-------------------------------|
| Mode                | Full-Duplex Master            |
| Data Size           | 8 Bits                        |
| First Bit           | MSB First                     |
| Clock Polarity      | High                          |
| Clock Phase         | 2 Edge                        |
| NSS                 | Software                      |
| Baud Rate Prescaler | Start conservatively, e.g. 16 |

**The HAL configuration will contain:**

```c
hspi1.Init.Mode = SPI_MODE_MASTER;

hspi1.Init.Direction = SPI_DIRECTION_2LINES;

hspi1.Init.DataSize = SPI_DATASIZE_8BIT;

hspi1.Init.CLKPolarity = SPI_POLARITY_HIGH;

hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;

hspi1.Init.NSS = SPI_NSS_SOFT;

hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
```

# Understanding the SPI command byte

**Now we move from clock timing to actual communication with the ADXL345.**

This is where SPI becomes practical.

**How does the ADXL345 understand our commands?**

The ADXL345 has internal registers.

Each register has an address and stores a particular configuration or measurement.

**For example:**

| Register    | Address | Purpose                           |
|-------------|---------|-----------------------------------|
| DEVID       | *0x00*  | Device identification             |
| BW_RATE     | *0x2C*  | Output data rate and bandwidth    |
| POWER_CTL   | *0x2D*  | Power and measurement control     |
| DATA_FORMAT | *0x31*  | Measurement range and data format |
| DATAX0      | *0x32*  | X-axis lower byte                 |
| DATAX1      | *0x33*  | X-axis upper byte                 |
| DATAY0      | *0x34*  | Y-axis lower byte                 |
| DATAY1      | *0x35*  | Y-axis upper byte                 |
| DATAZ0      | *0x36*  | Z-axis lower byte                 |
| DATAZ1      | *0x37*  | Z-axis upper byte                 |

The STM32 communicates with these registers by sending a command byte.

The ADXL345 uses an 8-bit command:

| D7  | D6  | D5  | D4  | D3  | D2  | D1  | D0  |
|-----|-----|-----|-----|-----|-----|-----|-----|
| R/W | MB  | A5  | A4  | A3  | A2  | A1  | A0  |

- **D7 — R/W:** 1 means read, 0 means write.
- **D6 — MB:** 1 means multiple-byte transfer, 0 means single-byte transfer.
- **D5–D0:** Register address.

## Example: Reading the device ID

We want to read register *0x00*.

The device ID register should return:

0xE5

Let's construct the command.

| Bit     | Value    | Meaning       |
|---------|----------|---------------|
| R/W     | 1        | Read          |
| MB      | 0        | Single-byte   |
| Address | *000000* | Register 0x00 |

### Therefore:

10000000

In hexadecimal:

10000000<sub>2</sub> = 0x80

So our STM32 must transmit *0x80*.

**SPI device-ID read transaction**

1. STM32 pulls CS LOW.
2. STM32 sends *0x80* on MOSI.
3. STM32 sends dummy *0x00* on MOSI.
4. ADXL345 returns *0xE5* on MISO during the second byte.
5. STM32 pulls CS HIGH.

This is our first hardware communication test

## Example: Writing to a register

Suppose we want to enable measurement mode.

The ADXL345 uses the POWER_CTL register at address *0x2D*

The measurement-mode bit is bit 3.

we want :

00001000 = 0x08

Because this is a write operation:

- R/W = 0
- MB = 0
- Address = *0x2D*

the command byte is therefore:

00101101 = 0x2D

Our STM32 sends two bytes:

```
MOSI: 0x2D 0x08
```

Command Data

The ADXL345 receives the command and writes *0x08* into POWER_CTL.

This is how we configure the accelerometer.

**Multiple-byte SPI transfers**

The ADXL345 has six consecutive output registers containing the three-axis acceleration data.

| Axis | Lower byte | Upper byte |
|------|------------|------------|
| X    | *0x32*     | *0x33*     |
| Y    | *0x34*     | *0x35*     |
| Z    | *0x36*     | *0x37*     |

We don't want to perform six separate transactions every time we read the accelerometer.

Instead, we can perform one multiple-byte read.

### Constructing the command

Starting address = *0x32*

- R/W = 1
- MB = 1
- Address = *110010*

**Binary**

11110010

**Hexadecimal:**

0xF2

We send *0xF2*, followed by six dummy bytes.

The ADXL345 returns the six measurement bytes in sequence

This gives us all three axes in a single transaction.

## The STM32 HAL functions we'll use

Here are the important functions:

| HAL function                | Purpose                         |
|-----------------------------|---------------------------------|
| *HAL_SPI_Transmit()*        | Send data                       |
| *HAL_SPI_Receive()*         | Receive data                    |
| *HAL_SPI_TransmitReceive()* | Send and receive simultaneously |
| *HAL_SPI_GetState()*        | Check SPI peripheral state      |

For our first device-ID test, ***HAL_SPI_TransmitReceive()*** is convenient.

```c
uint8_t ADXL345_ReadRegister(uint8_t address)

{

    uint8_t tx[2];

    uint8_t rx[2];

    tx[0] = address | 0x80;

    tx[1] = 0x00;

    HAL_GPIO_WritePin(
        ADXL_CS_GPIO_Port,
        ADXL_CS_Pin,
        GPIO_PIN_RESET
    );

    HAL_SPI_TransmitReceive(
        &hspi1,
        tx,
        rx,
        2,
        100
    );

    HAL_GPIO_WritePin(
        ADXL_CS_GPIO_Port,
        ADXL_CS_Pin,
        GPIO_PIN_SET
    );

    return rx[1];

}
```

*address | 0x80* sets the read bit.

- CS LOW starts the transaction.
- *HAL_SPI_TransmitReceive()* exchanges two bytes.
- *rx[1]* contains the requested register value.
- CS HIGH ends the transaction.

## Configuring SPI1 in STM32CubeIDE

**STM32F407VGT6 ↔ ADXL345**

| STM32 pin | Function         | ADXL345 pin |
|-----------|------------------|-------------|
| PA5       | SPI1_SCK         | SCL / SCLK  |
| PA6       | SPI1_MISO        | SDO         |
| PA7       | SPI1_MOSI        | SDA / SDI   |
| PB0       | GPIO output (CS) | CS          |
| 3.3V      | Power            | VCC         |
| GND       | Ground           | GND         |

CubeMX assign these functions if the pins are available:

- PA5 → SPI1_SCK
- PA6 → SPI1_MISO
- PA7 → SPI1_MOSI

**What does Full-Duplex Master mean?**

- Master: STM32 controls communication.
- Full-duplex: STM32 can transmit and receive simultaneously.
- Two-line: Separate MOSI and MISO wires are used.

**8-bit data: ADXL345 communicates using 8-bit registers and command bytes.**

- MSB first: The most significant bit is transmitted first.
- Clock polarity high: CPOL = 1.
- Clock phase 2 Edge: CPHA = 1.
- Software NSS: We'll control the sensor's CS using a separate GPIO pin.

## Why are we using software NSS?

NSS is the hardware name commonly used for the SPI slave-select signal.

We have two approaches:

**Hardware NSS**

The SPI peripheral manages its NSS output according to the hardware configuration.

**Software NSS**

We control the CS pin ourselves using GPIO functions.

For our ADXL345, software NSS is convenient because we can control exactly when each transaction starts and finishes.

By using

```c
HAL_GPIO_WritePin(
    ADXL_CS_GPIO_Port,
    ADXL_CS_Pin,
    GPIO_PIN_RESET
);
```

This pulls CS LOW and selects the ADXL345.

After communication

```c
HAL_GPIO_WritePin(
    ADXL_CS_GPIO_Port,
    ADXL_CS_Pin,
    GPIO_PIN_SET
);
```

This deselects the sensor.

**Recommended settings:**

| Parameter            | Setting          |
|----------------------|------------------|
| GPIO Mode            | Output Push-Pull |
| Pull-up/Pull-down    | No Pull          |
| Output Speed         | Low or Medium    |
| Initial Output Level | HIGH             |

**Why HIGH initially?**

The ADXL345 CS is active LOW. We don't want the sensor accidentally selected before the STM32 starts a transaction.

```c
static void MX_SPI1_Init(void)

{

    hspi1.Instance = SPI1;

    hspi1.Init.Mode = SPI_MODE_MASTER;

    hspi1.Init.Direction =
        SPI_DIRECTION_2LINES;

    hspi1.Init.DataSize =
        SPI_DATASIZE_8BIT;

    hspi1.Init.CLKPolarity =
        SPI_POLARITY_HIGH;

    hspi1.Init.CLKPhase =
        SPI_PHASE_2EDGE;

    hspi1.Init.NSS =
        SPI_NSS_SOFT;

    hspi1.Init.BaudRatePrescaler =
        SPI_BAUDRATEPRESCALER_128;

    hspi1.Init.FirstBit =
        SPI_FIRSTBIT_MSB;

    hspi1.Init.TIMode =
        SPI_TIMODE_DISABLE;

    hspi1.Init.CRCCalculation =
        SPI_CRCCALCULATION_DISABLE;

    HAL_SPI_Init(&hspi1);

}
```

```c
hspi1.Instance = SPI1;
```

This tells HAL which hardware SPI peripheral we are configuring.

```c
hspi1.Init.Mode = SPI_MODE_MASTER;
```

The STM32 controls the communication.

```c
hspi1.Init.CLKPolarity = SPI_POLARITY_HIGH;
hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
```

These two lines configure SPI Mode 3.

```c
HAL_SPI_Init(&hspi1);
```

This applies the configuration to the SPI peripheral.

## 1. How our driver will communicate

We'll create four basic operations:

1. Read one register.
2. Write one register.
3. Read multiple consecutive registers.
4. Verify the sensor's device ID.

## First function: Read one register

The ADXL345 has several internal registers. For example:

| Register    | Address | Purpose                      |
|-------------|---------|------------------------------|
| DEVID       | *0x00*  | Identifies the sensor        |
| BW_RATE     | *0x2C*  | Output data rate             |
| POWER_CTL   | *0x2D*  | Power and measurement mode   |
| DATA_FORMAT | *0x31*  | Measurement range and format |

To read a register, we send its address with bit 7 set to ***1***.

For example, to read DEVID:

- Register address: *0x00*
- Read bit: *0x80*
- Command sent: *0x80*

We then send one dummy byte to generate another eight clock pulses. The sensor returns the register value during that second byte.

```c
HAL_StatusTypeDef ADXL345_ReadRegister(uint8_t address,
                                       uint8_t *data)

{

    uint8_t tx[2];

    uint8_t rx[2];

    if (data == NULL)

    {

        return HAL_ERROR;

    }

    // Set read bit (D7)

    tx[0] = 0x80 | (address & 0x3F);

    // Dummy byte: generates 8 additional clock pulses

    tx[1] = 0x00;

    // Select ADXL345

    HAL_GPIO_WritePin(ADXL_CS_GPIO_Port,

                      ADXL_CS_Pin,

                      GPIO_PIN_RESET);

    // Send command and receive response

    HAL_StatusTypeDef status =

        HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 100);

    // Always release the sensor

    HAL_GPIO_WritePin(ADXL_CS_GPIO_Port,

                      ADXL_CS_Pin,

                      GPIO_PIN_SET);

    if (status != HAL_OK)

    {

        return status;

    }

    // First received byte is during command transmission.

    // Second received byte contains the requested register.

    *data = rx[1];

    return HAL_OK;

}
```

**Why do we use** ***uint8_t \*data*** **?**

We want the function to return two things:

- Whether communication succeeded.
- The actual register value.

The function returns ***HAL_OK*** or an error status. The pointer lets it place the received byte into a variable supplied by the caller.

```c
uint8_t device_id;

if (ADXL345_ReadRegister(0x00, &device_id) == HAL_OK)

{

    // device_id now contains the received value

}
```

**Why** ***address & 0x3F*** **?**

The ADXL345 command uses only the lower six bits for the register address. This masks off any unwanted upper bits.

**Why two bytes in** ***tx*** **?**

| Byte | STM32 transmits | ADXL345 does                         |
|------|-----------------|--------------------------------------|
| 1    | *0x80*          | Recognizes a read of register *0x00* |
| 2    | *0x00*          | Sends the DEVID value back           |

SPI is full duplex. The STM32 receives a byte while transmitting each byte.

Why do we set CS HIGH after communication?

CS LOW selects the ADXL345. CS HIGH ends the transaction. We must release it even if the SPI operation fails.

## Second function: Write one register

Reading isn't enough. We also need to configure the sensor.

For example, the ADXL345 starts in standby mode. To enable measurement mode, we write *0x08* to *POWER_CTL* (*0x2D*).

```c
HAL_StatusTypeDef ADXL345_WriteRegister(uint8_t address,
                                        uint8_t value)

{

    uint8_t tx[2];

    // Write command: bit 7 = 0

    tx[0] = address & 0x3F;

    // Register data

    tx[1] = value;

    HAL_GPIO_WritePin(ADXL_CS_GPIO_Port,

                      ADXL_CS_Pin,

                      GPIO_PIN_RESET);

    HAL_StatusTypeDef status =

        HAL_SPI_Transmit(&hspi1, tx, 2, 100);

    HAL_GPIO_WritePin(ADXL_CS_GPIO_Port,

                      ADXL_CS_Pin,

                      GPIO_PIN_SET);

    return status;

}
```

For enabling measurement mode:

```c
ADXL345_WriteRegister(0x2D, 0x08);
```

This sends:

| Transfer | Value  | Meaning                  |
|----------|--------|--------------------------|
| Byte 1   | *0x2D* | Write to POWER_CTL       |
| Byte 2   | *0x08* | Set measurement-mode bit |

## hird function: Read multiple registers

This is especially important for our project.

The ADXL345 stores acceleration in six consecutive registers:

| Axis | Low byte | High byte |
|------|----------|-----------|
| X    | *0x32*   | *0x33*    |
| Y    | *0x34*   | *0x35*    |
| Z    | *0x36*   | *0x37*    |

We want to read all six bytes in one SPI transaction rather than performing six separate register reads.

For multiple-byte reads, set both:

- D7 = 1 (Read)
- D6 = 1 (Multiple-byte)

The command for starting at ***0x32*** is therefore ***0xF2***.

```c
HAL_StatusTypeDef ADXL345_ReadMultiple(uint8_t startAddress,

                                       uint8_t *buffer,

                                       uint16_t length)

{

    if (buffer == NULL || length == 0)

    {

        return HAL_ERROR;

    }

    uint8_t command = 0xC0 | (startAddress & 0x3F);

    HAL_GPIO_WritePin(ADXL_CS_GPIO_Port,

                      ADXL_CS_Pin,

                      GPIO_PIN_RESET);

    HAL_StatusTypeDef status =

        HAL_SPI_Transmit(&hspi1, &command, 1, 100);

    if (status == HAL_OK)

    {

        // Receive generates the clocks needed by the master

        status = HAL_SPI_Receive(&hspi1, buffer, length, 100);

    }

    HAL_GPIO_WritePin(ADXL_CS_GPIO_Port,

                      ADXL_CS_Pin,

                      GPIO_PIN_SET);

    return status;

}
```

```c
uint8_t accelData[6];

if (ADXL345_ReadMultiple(0x32, accelData, 6) == HAL_OK)

{

    // Six acceleration bytes are now available

}
```

**Why is this better?** All six bytes are read while CS remains LOW. This gives us a single continuous burst transaction, which is useful when collecting vibration data.
