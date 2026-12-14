# System Architecture

## TinyML-Based Motor Condition Monitoring and Fault Detection System

The architecture illustrates the integration of sensor acquisition, STM32F407, FreeRTOS, TinyML, CAN communication, and BeagleBone Black running Embedded Linux.

```mermaid
flowchart TB
    MOTOR["Three-Phase AC Induction Motor"]

    subgraph SENSORS["Sensor Acquisition"]
        VIB["Vibration Sensor"]
        CUR["Current Sensor"]
        TEMP["Temperature Sensor"]
    end

    subgraph MCU["STM32F407 Controller"]
        ACQ["Sensor Data Acquisition"]
        RTOS["FreeRTOS"]
        DSP["Signal Processing and Feature Extraction"]
        ML["TinyML Classification<br/>Normal / Abnormal"]
    end

    OLED["Mini OLED Display<br/>Measurements and Fault Status"]

    subgraph LINUX["BeagleBone Black - Embedded Linux"]
        CAN["CAN Data Reception"]
        LOG["Data Logging"]
        DASH["Basic Monitoring Dashboard"]
    end

    MOTOR --> VIB
    MOTOR --> CUR
    MOTOR --> TEMP

    VIB --> ACQ
    CUR --> ACQ
    TEMP --> ACQ

    ACQ --> RTOS
    RTOS --> DSP
    DSP --> ML

    ML --> OLED
    ML --> CAN
    CAN -->|CAN Bus| LOG
    LOG --> DASH

    classDef motor fill:#243B53,color:#fff,stroke:#102A43
    classDef sensor fill:#DCEEFF,color:#102A43,stroke:#3282B8
    classDef mcu fill:#E5F3E8,color:#174D2B,stroke:#39965A
    classDef output fill:#FFF0D9,color:#704214,stroke:#D99A35
    classDef linux fill:#EDE5FA,color:#42246B,stroke:#8764B5

    class MOTOR motor
    class VIB,CUR,TEMP sensor
    class ACQ,RTOS,DSP,ML mcu
    class OLED output
    class CAN,LOG,DASH linux
```
