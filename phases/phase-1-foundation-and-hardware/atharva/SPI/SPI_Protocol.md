
# Introduction

SPI is **synchronous**, **full duplex** main-subnode based interface. Main-subnode can also be said as Master-slave based interface. There will be only one main device on the bus, in our project it will be **STM32F407VGT6** (Discovery board).

The **Main device or Master device** will have 100% control over the bus.
What all things Master has control over?

- When will conversation start
- How fast data transfers
- When will conversation stop
- Master also generates Clock *SCLK* for the SPI bus.

**Subnode or Slave**, it never starts a conversation or drive the clock, slaves will be sensors, displays, external flash etc.
When Subnodes or Slaves have to communicate with Master it will depend on following things:

- Master to pull **LOW** the **Chip Select** (CS) pin, until then slave will not be able to communicate with Master.
- Clock signal from Master, because data in slave are like boxes waiting on conveyer belt. So until clock signal from Master is not received the data won't be send.
When slave has to send data it uses **MISO** (Master In Slave Out) line and on that it pushes 1 bit for each tick of Master's clock on *SCLK*

So data from Master or Slave both are synchronized on the rising or falling edge of clock pulses.

## Interface & Signal Lines
