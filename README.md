# Smart Water Tank Automation System
## Motivation

Many households store water in a ground-level sump and pump it to overhead tanks manually. If the overhead tank runs dry, air can enter the plumbing system, often requiring manual intervention to restore normal operation.

This project automates water transfer between the sump and two overhead tanks while providing both local and remote control. The goal was not only to automate pumping, but also to build a distributed embedded system where multiple interfaces can simultaneously monitor and control the same hardware without entering conflicting states.

## Features
### Real-Time Water Level Monitoring

Each overhead tank contains an independent sensing node equipped with an ultrasonic sensor. Water levels are measured continuously and transmitted wirelessly to the central controller.

### Automatic Pump Control

- The system automatically starts and stops pumps using configurable minimum and maximum water level thresholds.

- A hysteresis-based control strategy prevents rapid switching near threshold values.

### Dual Tank Management

The controller independently manages two overhead tanks, each with:

- Separate level monitoring
- Separate automation settings
- Independent pump control
- Independent drain control
- Remote Control Through Mobile App

A Bluetooth-connected Android application allows users to:

- Monitor tank levels
- Enable or disable automation
- Manually operate pumps
- Configure thresholds
- Drain tanks remotely
- Built-In Touchscreen Interface

A local touchscreen interface provides full system control without requiring a phone. All configuration options available through the mobile application are also available through the display.

### Tank Emptying Function

Each tank can be intentionally drained through a dedicated solenoid valve. When drain mode is enabled, automation is automatically disabled to prevent conflicting commands.

### Conflict-Free State Management

The firmware actively prevents invalid system states.

#### Examples:

Empty mode disables automation
Enabling automation disables empty mode
Invalid threshold configurations are corrected automatically
Real-Time Multi-Interface Synchronization

Changes made from any interface are immediately reflected throughout the system.

#### Examples:

Mobile app updates appear on the touchscreen
Touchscreen actions update the mobile application
Sensor updates appear on all interfaces

### Hardware Used
- Central Controller
- STM32 Microcontroller
- ILI9341 TFT Display
- Resistive Touch Panel
- 3 × HC-05 Bluetooth Modules
- Relay Module
- Pumps
- Solenoid Valves
- Tank Nodes

For each tank:

- Vega Development Board
- Ultrasonic Sensor
- HC-05 Bluetooth Module
- Communication Architecture

The STM32 acts as the central hub.

It receives:

- Tank 1 level data
- Tank 2 level data
- Mobile application commands
- Touchscreen input

It distributes:

- System state updates
- UI updates
- Actuator commands
- Software Architecture
- Single Source of Truth

The entire system is built around a centralized state structure:

typedef struct {
    TankState tank1;
    TankState tank2;
    bool pump1_on;
    bool pump2_on;
    bool solenoid1_on;
    bool solenoid2_on;
    bool system_auto_enabled;
} SystemState;

This structure serves as the single source of truth for the entire application.

Every subsystem interacts with this state:

- Bluetooth communication
- Touchscreen UI
- Automation logic
- Sensor updates
- Actuator control

Instead of allowing each subsystem to maintain its own copy of data, all components modify the same global state object.

### State Synchronization

The firmware continuously synchronizes:

- Touchscreen controls
- Mobile application
- Sensor readings
- Relay outputs

Dedicated synchronization functions update the user interfaces whenever the system state changes. This guarantees that every interface always reflects the actual system state.

### Event-Driven Communication

Incoming Bluetooth messages are processed using UART interrupts.

Each communication channel operates independently:

- Tank 1 sensor node
- Tank 2 sensor node
- Mobile application

The received commands directly update the central system state, which is then propagated throughout the application.

### Automation Logic

For each tank:

Level < Minimum Threshold
        ↓
     Pump ON

Level > Maximum Threshold
        ↓
     Pump OFF

This hysteresis-based approach prevents relay chatter and excessive pump cycling.

### Built-In Touchscreen Interface
#### Hardware Implementation

The display uses an ILI9341 TFT panel connected through a 16-bit parallel interface.

Unlike SPI-based displays, the parallel interface allows significantly faster screen updates by transferring an entire pixel word in a single write operation.

The resistive touch controller communicates with the STM32 using SPI.

#### Touch Calibration

The firmware contains an optional touch calibration routine that can be enabled during deployment.

Calibration maps raw touch coordinates into screen coordinates, improving touch accuracy across different display modules.

#### LVGL Graphics Framework

The graphical user interface is built using LVGL (Light and Versatile Graphics Library).

##### LVGL handles:

- Widget rendering
- Touch events
- Screen management
- UI updates
- Animation
- Status Screen

#### Displays:

- Tank 1 level
- Tank 2 level
- Pump status indicators
- Solenoid status indicators

Water levels are represented using dynamically coloured progress bars.

#### Settings Screen

Allows configuration of:

- Tank 1 minimum level
- Tank 1 maximum level
- Tank 2 minimum level
- Tank 2 maximum level

Thresholds are adjusted using sliders.

The firmware automatically prevents invalid configurations such as:

Minimum Level > Maximum Level

#### Operations Screen

Provides control over:

- Tank 1 automation
- Tank 2 automation
- Tank 1 drain mode
- Tank 2 drain mode
- Global automation enable
- Navigation
- Status Screen
   ├── Settings Screen
   └── Operations Screen

- Settings Screen
   └── Back

- Operations Screen
   └── Back

The Status screen acts as the system home page.

### Mobile Application

The Android application communicates with the STM32 using Bluetooth.

#### Monitoring Features
- Live tank levels
- Pump status
- Automation status
- Connection status
- Control Features
- Manual pump control
- Enable or disable automation
- Configure minimum thresholds
- Configure maximum thresholds
- Activate drain mode
- Synchronization

The application receives periodic system-state broadcasts from the STM32.

As a result, the mobile interface always reflects the actual system state, even when changes originate from the touchscreen or automation logic.

### Key Engineering Concepts Demonstrated
- Embedded Systems Design
- State-Machine Architecture
- Real-Time UI Synchronization
- LVGL GUI Development
- Bluetooth Communication
- UART Interrupt Handling
- Human Machine Interfaces (HMI)
- Distributed Sensor Networks
- Automation and Control Systems
- Conflict Resolution in Multi-Source Control Systems
