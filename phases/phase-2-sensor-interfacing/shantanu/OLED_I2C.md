## **OLED interfacing – Lesson 1: Understanding the display**

Which OLED we are using

**0.96-inch OLED, SSD1306 controller, 128 × 64 resolution, I2C interface.**

| Specification       | Value           |
|---------------------|-----------------|
| Controller          | SSD1306         |
| Resolution          | 128 × 64 pixels |
| Interface           | I2C             |
| Communication       | Serial          |
| Typical I2C address | 0x3C            |
| Display technology  | OLED            |

### **2. How does I2C OLED communication work?**

I2C requires only two communication lines:

- **SCL:** Serial Clock
- **SDA:** Serial Data

The STM32 acts as the I2C master, and the OLED acts as the slave.

### **3. Why SSD1306?**

- Simple I2C communication.
- Low pin requirement.
- Supports text and graphics.
- Suitable for displaying sensor measurements.
- Plenty of existing STM32 HAL implementation examples.

# What will our display show

For exaple :

MOTOR MONITOR

Current : 2.45 A

Temp : 38.5 C

Vibration: NORMAL

Status : HEALTHY

## **OLED – Lesson 2: Understanding the SSD1306 architecture**

The SSD1306 is a display controller. It manages the OLED pixels and receives commands and display data from our STM32.

Our STM32 does not directly control every OLED pixel through individual GPIO pins. Instead, it sends commands and pixel data through I2C.

### **Understanding the resolution**

Our display has:

- 128 horizontal pixels.
- 64 vertical pixels.

Total pixels:

128 \* 64 = 8192

Each pixel has two possible states:

- 0 = OFF
- 1 = ON

This is a monochrome display.

### **What is GDDRAM?**

GDDRAM stands for **Graphic Display Data RAM**.

It is the memory inside the SSD1306 that stores the pixel information.

For our 128×64 display:

128 \* 64 / 8=1024bytes

divide by 8 because each byte has 8 bits and each bit represents each pixel

so display memory requires 1024 bytes

The SSD1306 organizes its display memory into pages.

### For a 128×64 display:

64 / 8 = 8 pages

Each page contains 8 rows of pixels and 128 columns.

How does displaying text works ?

Suppose we want to display

TEMP = 38 C

Our firmware needs to:

1. Convert the characters into pixel patterns using a font table.
2. Store those patterns in a display buffer.
3. Send the buffer to the SSD1306 through I2C.
4. The SSD1306 updates its GDDRAM and displays the pixels.

## **OLED – Lesson 3: I2C communication with SSD1306**

### **OLED I2C address**

The SSD1306 commonly uses one of two 7-bit I2C addresses:

| Address | Meaning                |
|---------|------------------------|
| *0x3C*  | Common default address |
| *0x3D*  | Alternative address    |

One important STM32 HAL detail: *HAL_I2C* expects the 7-bit address shifted left by one bit.

```c
#define OLED_ADDRESS (0x3C << 1)
```

7-bit address: 0x3C

HAL address: 0x78

### **2. OLED control byte**

The SSD1306 uses a control byte to distinguish between commands and display data.

There are two important control bytes:

| Control byte | Purpose           |
|--------------|-------------------|
| *0x00*       | Command mode      |
| *0x40*       | Display data mode |

**Why?**

- *0x00* tells the SSD1306 that the following bytes are commands.
- *0x40* tells it that the following bytes are display pixel data.

### **Command transmission**

Suppose we want to send the command *0xAE*, which turns the display OFF.

### The transition is :

I2C starts - \> 0x3C + write (slave address) - \> 0x00 (command control byte) - \> 0xAE (display OFF command) - \> STOP

### **4. Display data transmission**

When sending pixel data, we use *0x40* instead.

### For example :

START

0x3C + Write

0x40

Pixel data byte 1

Pixel data byte 2

Pixel data byte 3

...STOP

The SSD1306 stores those bytes in its display memory.

### **5. Important SSD1306 commands**

Here are some commands we'll use during initialization:

| Command | Purpose                     |
|---------|-----------------------------|
| *0xAE*  | Display OFF                 |
| *0xAF*  | Display ON                  |
| *0xA6*  | Normal display              |
| *0xA7*  | Inverted display            |
| *0x20*  | Memory addressing mode      |
| *0x21*  | Set column address          |
| *0x22*  | Set page address            |
| *0xD5*  | Display clock configuration |
| *0xA8*  | Multiplex ratio             |
| *0x8D*  | Charge pump configuration   |

## **OLED – Lesson 4: STM32F407 I2C configuration**

### **Selecting the I2C peripheral**

The STM32F407 has three I2C peripherals:

- I2C1
- I2C2
- I2C3

we will use I2C1

Suggested pin mapping:

| STM32 pin | Function |
|-----------|----------|
| PB8       | I2C1_SCL |
| PB9       | I2C1_SDA |

### **2. Why use 100 kHz initially?**

I2C supports different communication speeds.

| Mode          | Speed   |
|---------------|---------|
| Standard mode | 100 kHz |
| Fast mode     | 400 kHz |

We'll begin with **100 kHz**.

Reliable starting configuration.

- More than sufficient for basic OLED text.
- Easier initial debugging.
- We can increase it to 400 kHz if needed.

STMCUBEIDE configuration

**Connectivity → I2C1**

| Parameter       | Selection     |
|-----------------|---------------|
| I2C mode        | I2C           |
| Speed mode      | Standard mode |
| Clock speed     | 100000 Hz     |
| Addressing mode | 7-bit         |
| Dual address    | Disabled      |
| General call    | Disabled      |
| No-stretch mode | Disabled      |

**GPIO configuration**

| Parameter  | Selection                     |
|------------|-------------------------------|
| PB8        | Alternate Function Open Drain |
| PB9        | Alternate Function Open Drain |
| Pull-up    | External pull-ups preferred   |
| GPIO speed | High                          |

### **4. Why open-drain?**

I2C devices don't actively drive the bus HIGH.

Instead:

- Devices pull the line LOW.
- External pull-up resistors bring the line HIGH.
- Multiple devices can share the bus safely.

## **OLED – Lesson 5: Creating the OLED driver**

Responsibilities:

| File      | Responsibility                            |
|-----------|-------------------------------------------|
| *oled.h*  | Function declarations and definitions     |
| *oled.c*  | I2C communication and OLED operations     |
| *main.c*  | Initialization and calling OLED functions |
| *i2c.c/h* | CubeIDE-generated I2C configuration       |

### **3. Understanding HAL_I2C_Master_Transmit()**

Parameters:

| Parameter      | Meaning                                 |
|----------------|-----------------------------------------|
| *&hi2c1*       | I2C1 peripheral handle                  |
| *OLED_ADDRESS* | OLED slave address, shifted left by one |
| *data*         | Data buffer to transmit                 |
| *size*         | Number of bytes                         |
| *timeout*      | Maximum waiting time                    |

```c
#define OLED_ADDRESS (0x3C << 1)
```

We have done creating code files

which has .h file and .c file

in .c file we created two function

one function to write command and one function to write data

## **OLED – Lesson 6: SSD1306 initialization sequence**

Now we'll initialize the SSD1306 controller so that it knows how to operate the 128×64 OLED.

When the STM32 powers up, we shouldn't immediately start sending display text. First, we need to configure the controller.

### **1. Why initialization is necessary**

The SSD1306 needs configuration for:

- Display clock.
- Multiplex ratio.
- Display offset.
- Starting line.
- Memory addressing mode.
- Segment and COM output direction.
- Contrast.
- Charge pump.
- Display operation.

These settings determine how the display operates.

### **2. Important initialization commands**

For our 128×64 OLED, we'll use the following configuration.

| Command        | Value        | Purpose                      |
|----------------|--------------|------------------------------|
| Display OFF    | *0xAE*       | Disable display during setup |
| Clock          | *0xD5, 0x80* | Configure display clock      |
| Multiplex      | *0xA8, 0x3F* | Configure 64 rows            |
| Display offset | *0xD3, 0x00* | No vertical offset           |
| Start line     | *0x40*       | Starting display line        |
| Charge pump    | *0x8D, 0x14* | Enable internal charge pump  |
| Addressing     | *0x20, 0x00* | Horizontal addressing        |
| Segment remap  | *0xA1*       | Configure horizontal mapping |
| COM scan       | *0xC8*       | Configure vertical mapping   |
| Contrast       | *0x81, 0x7F* | Set contrast                 |
| Normal display | *0xA6*       | Normal pixel polarity        |
| Display ON     | *0xAF*       | Enable display               |
