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

## Third function: Read multiple registers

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

**Fourth function: Verify the ADXL345**

Before configuring the sensor, we should confirm that the STM32 can communicate with it.

he ADXL345 has a device-identification register:

- Register address: *0x00*
- Expected value: *0xE5*

creating a verification function.

```c
HAL_StatusTypeDef ADXL345_CheckDevice(void)

{

    uint8_t id = 0;

    HAL_StatusTypeDef status =

        ADXL345_ReadRegister(0x00, &id);

    if (status != HAL_OK)

    {

        return status;

    }

    if (id != 0xE5)

    {

        return HAL_ERROR;

    }

    return HAL_OK;

}
```

We are going to call it after

***MX_SPI1_Init()***

and after GPIO initialization

```c
if (ADXL345_CheckDevice() == HAL_OK)

{

    // ADXL345 detected successfully

}

else

{

    // Communication failed or device ID is incorrect

}
```

xpected result

Register address

**0x00**

Expected device ID,

# **0xE5**

Decimal equivalent

**229**

if we receive anyother value like 0x00 or 0xFF or another unexpected value that doesn’t mean our sensor is broken it means we need to check wiring and configuration again even having different SPI mode can cause such possibility

**SPI – Complete ADXL345 comfiguration and reading X,Y, Z acceleration**

Now that we have the SPI driver functions, let's configure the ADXL345 for our motor vibration-monitoring project.

Our objective is to make the sensor continuously measure acceleration along three axes and retrieve those measurements through SPI.

**The kind of configuration we need**

The ADXL345 supports several measurement ranges and output data rates.

For our initial testing, we'll use:

| Parameter         | Initial setting | Reason                             |
|-------------------|-----------------|------------------------------------|
| Measurement range | ±4 g            | More headroom for motor vibration  |
| Resolution        | Full resolution | Consistent scale across ranges     |
| Output data rate  | 400 Hz          | Good initial rate for testing      |
| SPI mode          | Mode 3          | Our selected ADXL345 configuration |
| Measurement mode  | Enabled         | Starts acceleration measurement    |

These are starting values, not our final TinyML sampling configuration. We'll later select the rate based on the motor's vibration frequency range and the model's requirements.

## Configure the ADXL345 registers

Three registers are particularly important.

**A. BW_RATE – Address** ***0x2C***

Controls the output data rate.

For 400Hz

We need to write

```c
ADXL345_WriteRegister(0x2C, 0x0C);
```

Why ***0x0C***?

The lower four bits of BW_RATE select the output data rate. The value ***0x0C*** corresponds to 400 Hz.

**B. DATA_FORMAT – Address** ***0x31***

Controls the measurement range and data representation.

For ±4 g with full resolution:

```c
ADXL345_WriteRegister(0x31, 0x09);
```

Breaking down ***0x09***:

| Bit   | Value | Meaning              |
|-------|-------|----------------------|
| D3    | 1     | Full-resolution mode |
| D2    | 0     | Right-justified data |
| D1:D0 | *01*  | ±4 g range           |

**C. POWER_CTL – Address** ***0x2D***

Enables measurement mode.

```c
ADXL345_WriteRegister(0x2D, 0x08);
```

D3 = 1 enables measurement mode.

**We need to create Sensor Initialization function**

Lets Combine these operations

```c
HAL_StatusTypeDef ADXL345_Init(void)

{

    uint8_t id = 0;

    // Verify sensor identity

    if (ADXL345_ReadRegister(0x00, &id) != HAL_OK)

    {

        return HAL_ERROR;

    }

    if (id != 0xE5)

    {

        return HAL_ERROR;

    }

    // Configure output data rate: 400 Hz

    if (ADXL345_WriteRegister(0x2C, 0x0C) != HAL_OK)

    {

        return HAL_ERROR;

    }

    // Configure range: +/-4g, full resolution

    if (ADXL345_WriteRegister(0x31, 0x09) != HAL_OK)

    {

        return HAL_ERROR;

    }

    // Enable measurement mode

    if (ADXL345_WriteRegister(0x2D, 0x08) != HAL_OK)

    {

        return HAL_ERROR;

    }

    return HAL_OK;

}
```

it will come after initializing SPI and GPIO:

```c
if (ADXL345_Init() == HAL_OK)

{

    // Sensor initialized

}

else

{

    // Sensor initialization failed

}
```

the sequence is really important first we need to verify the sensor, then configure its operating parameters and then enable measurement

## Read the X, Y and Z acceleration values

The ADXL345 does not directly send a floating-point acceleration value. It stores each axis as a **16-bit signed integer**, split across two 8-bit registers.

For example, the X-axis registers are:

- *DATAX0* = *0x32* (lower byte)
- *DATAX1* = *0x33* (upper byte)

We need to combine those lower bits and upper bites to get full data

how can we do that

we need to left shift the higher bits by 8 bit and OR ing with lower bits that will combine both bits into 16bit data

In C, we combine them like this:

```c
int16_t x;

x = (int16_t) ((uint16_t)data[1] << 8 | (uint16_t)data[0]);
```

Why ***int16_t***?

Because acceleration can be positive or negative. A signed 16-bit integer represents values from −32768 to +32767.

## Lets Create the XYZ reading function

```c
HAL_StatusTypeDef ADXL345_ReadXYZ(int16_t *x,

                                  int16_t *y,

                                  int16_t *z)

{

    uint8_t data[6];

    if (x == NULL || y == NULL || z == NULL)

    {

        return HAL_ERROR;

    }

    if (ADXL345_ReadMultiple(0x32, data, 6) != HAL_OK)

    {

        return HAL_ERROR;

    }

    *x = (int16_t)((uint16_t)data[1] << 8 | data[0]);

    *y = (int16_t)((uint16_t)data[3] << 8 | data[2]);

    *z = (int16_t)((uint16_t)data[5] << 8 | data[4]);

    return HAL_OK;

}
```

The six received bytes are arranged like this:

| Array index | Register | Axis   |
|-------------|----------|--------|
| *data[0]*   | *DATAX0* | X low  |
| *data[1]*   | *DATAX1* | X high |
| *data[2]*   | *DATAY0* | Y low  |
| *data[3]*   | *DATAY1* | Y high |
| *data[4]*   | *DATAZ0* | Z low  |
| *data[5]*   | *DATAZ1* | Z high |

Notice that the low byte arrives first, but we place the high byte in the upper 8 bits.

**Need to convert raw values into acceleration**

In full-resolution mode, the ADXL345 has approximately **3.9 mg/LSB**, or:

0.0039g/LSB

### Therefore:

**Acceleration(g) = RawValue \* 0.0039**

Example:

If the raw X value is 384:

X = 384 \* 0.0039

$X \approx 1.498g$

In C

```c
float ax, ay, az;

ax = x * 0.0039f;

ay = y * 0.0039f;

az = z * 0.0039f;
```

For better accuracy, we will eventually calibrate the sensor and use its actual sensitivity rather than relying only on the nominal value.

**Test the sensor**

In our main loop we can directly put this function

```c
int16_t x, y, z;

if (ADXL345_ReadXYZ(&x, &y, &z) == HAL_OK)

{

    

}
```

When the sensor is stationary, one axis should show approximately ±1 g due to gravity, depending on its physical orientation. The other two should be near zero, subject to sensor noise and alignment.

# SPI – Part 10: ADXL345 Data-Ready Interrupt and FIFO

Suppose our STM32 continuously executes:

```c
while (1)

{

    ADXL345_ReadXYZ(&x, &y, &z);

}
```

How does the STM32 know when the ADXL345 has produced a fresh measurement?

It doesn't. It might read the same sample multiple times or read at irregular intervals.

For our motor vibration-monitoring system, we need **consistent and predictable sample acquisition**.

That's where Data-Ready interrupts and FIFO become important.

## 1. What is a Data-Ready interrupt?

The ADXL345 continuously measures acceleration internally.

Whenever a new measurement is available, it can notify the STM32 through its interrupt output pin.

Instead of continuously asking the sensor whether data is available, we let the sensor notify the STM32.

This is an example of **interrupt-driven sensor acquisition**.

## Which ADXL345 pin generates the interrupt?

The ADXL345 provides two interrupt output pins:

| Pin  | Purpose            |
|------|--------------------|
| INT1 | Interrupt output 1 |
| INT2 | Interrupt output 2 |

We can configure either pin to generate Data-Ready.

For our initial implementation, let's use INT1.

Which registers configure Data-Ready?

Two registers are important.

**INT_ENABLE – Address** ***0x2E***

Controls which interrupt sources are enabled.

Data-Ready corresponds to bit D7.

```c
ADXL345_WriteRegister(0x2E, 0x80);
```

Only the Data-Ready interrupt is enabled.

**INT_MAP – Address** ***0x2F***

*Selects whether each interrupt source goes to INT1 or INT2.*

*For Data-Ready:*

- D7 = 0 → INT1
- D7 = 1 → INT2

*So, to route Data-Ready to INT1:*

```c
ADXL345_WriteRegister(0x2F, 0x00);
```

**This is the default mapping for Data-Ready.**

**We also need to configure STM32 GPIO interrupt according to our sensor INT1**

**Now we need to configure the STM32 pin connected to ADXL345 INT1.**

**For illustration, suppose we connect INT1 to PA1**

**In STM32CubeIDE:**

1. Select PA1.
2. Configure it as *GPIO_EXTI0*.
3. Select rising-edge trigger.
4. Configure an appropriate NVIC priority.
5. Enable the EXTI interrupt.

**The ADXL345's default interrupt output is active-high, so a rising edge is suitable.**

**What happens inside the STM32 interrupt?**

**When the sensor generates an interrupt, the STM32 calls the HAL callback:**

```c
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)

{

    if (GPIO_Pin == GPIO_PIN_0)

    {

        // Data-ready event occurred

    }

}
```

**Here, we are only detecting the event.**

**Important:** **We should not perform a long SPI transfer inside this GPIO interrupt callback.**

**Interrupt handlers should execute quickly. A lengthy SPI operation inside an interrupt can delay other important interrupts and affect system responsiveness.**

**Instead, we can set a flag:**

```c
volatile uint8_t adxlDataReady = 0;

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)

{

    if (GPIO_Pin == GPIO_PIN_0)

    {

        adxlDataReady = 1;

    }

}
```

**Then our main loop handles the SPI transaction:**

```c
while (1)

{

    if (adxlDataReady)

    {

        adxlDataReady = 0;

        ADXL345_ReadXYZ(&x, &y, &z);

    }

}
```

**\*Now** **to** **understand FIFO**

**Data-Ready interrupts solve one problem, but consider this situation:**

- **ADXL345 produces 400 samples per second.**
- STM32 is temporarily busy processing another task.
- The STM32 doesn't read the sensor immediately.

**What happens to the previous samples?**

**Without buffering, we risk losing measurements.**

**The ADXL345 has an internal** **32-sample FIFO (First In, First Out)** **to help solve this problem.**

**FIFO means:**

- First sample entered is the first sample removed.
- Samples are stored in sequence.
- The STM32 can retrieve several accumulated samples together.

| Time | Sensor action                   |
|------|---------------------------------|
| T1   | Sample 1 stored                 |
| T2   | Sample 2 stored                 |
| T3   | Sample 3 stored                 |
| T4   | Sample 4 stored                 |
| T5   | STM32 reads accumulated samples |

**This is useful when the processor cannot immediately service every sensor data-ready event.**

## **ADXL345 FIFO operating modes**

The FIFO has three operating modes.

| Mode   | Behavior                                                         | Typical use            |
|--------|------------------------------------------------------------------|------------------------|
| Bypass | FIFO disabled                                                    | Simple direct readings |
| FIFO   | Collects samples until full                                      | Capture a finite block |
| Stream | Continuously stores newest samples, overwriting oldest when full | Continuous monitoring  |

**For our motor monitoring system,** **Stream mode** **is a useful candidate because we want continuous vibration acquisition**

**The FIFO mode is particularly useful for capturing a finite block of samples.**

**The operating mode is configured using register** *FIFO_CTL (0x38)***.**

**Its important fields are:**

- D7:D6 – FIFO mode
- D5:D0 – Samples threshold

**The mode values are:**

| D7:D6 | Mode   |
|-------|--------|
| *00*  | Bypass |
| *01*  | FIFO   |
| *10*  | Stream |

```c
ADXL345_WriteRegister(0x38, 0x90);
```

*0x90* = *10010000* in binary:

- D7:D6 = *10* → Stream mode
- D5:D0 = *010000* → 16 samples

**We can configure the watermark interrupt to notify the STM32 when the FIFO reaches that threshold.**

**The FIFO stores complete XYZ measurement sets, not independent arbitrary bytes. We must read the corresponding data registers in the correct sequence.**

**This is how the flow can be**

**ADXL345 continuously collects samples in Stream FIFO mode.**

1. FIFO reaches a watermark threshold.
2. ADXL345 generates a watermark interrupt.
3. STM32 receives the interrupt.
4. STM32 reads a block of acceleration samples through SPI.

**You can use SPI RX interrupts instead of blocking SPI reception, but you cannot use them as a direct replacement for the ADXL345's Data-Ready signal.**

Let's understand why.

## **1. What does SPI RX interrupt actually do?**

**An SPI RX interrupt tells the STM32:**

**" I have received data through SPI. "**

```c
HAL_SPI_Receive_IT(&hspi1, rxBuffer, 6);
```

**This starts an interrupt-driven SPI reception of six bytes.**

**When reception completes, HAL calls:**

```c
void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)

{

    if (hspi->Instance == SPI1)

    {

        // Six bytes received successfully

    }

}
```

**Notice something important: the STM32 must already have started the SPI reception before this callback can occur.**

## **2. But how does the STM32 know when the ADXL345 has new data?**

**It produces a new XYZ measurement every:**

T = 1/400 = 2.5ms

The sensor doesn't automatically start an SPI transfer whenever it generates a measurement.

**The STM32 is the SPI master. It controls when SPI communication starts by generating the clock.**

**Therefore, something must tell the STM32 when it should start reading.**

**That's what the ADXL345 Data-Ready interrupt does.**

## **GPIO interrupt vs SPI RX interrupt**

| Feature                         | GPIO EXTI interrupt                     | SPI RX interrupt                 |
|---------------------------------|-----------------------------------------|----------------------------------|
| Triggered by                    | ADXL345 INT pin                         | Received SPI data                |
| Purpose                         | Notify new sensor data / FIFO threshold | Notify transfer completion       |
| Starts SPI communication?       | Our firmware does                       | No, firmware must start it first |
| Requires sensor INT connection? | Yes                                     | No                               |
| Useful for our project?         | Yes                                     | Yes                              |

**I'd use:**

- **ADXL345 FIFO watermark interrupt:** tells us when a block of samples is available.
- **SPI DMA:** transfers the acceleration data into STM32 RAM.
- **DMA completion callback:** signals that the buffer is ready for processing.
