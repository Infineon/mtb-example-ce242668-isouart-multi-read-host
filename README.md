# PSOC&trade; 4 HV: iso UART host with multi-read command

This code example demonstrates the iso UART host (master) operation using the multi-read command in **raw mode**. The host sends a single multi-read command to retrieve data from multiple SRAM addresses on a connected iso UART node (slave) in one transaction, and toggles an onboard LED based on the LED state read from the node.

The iso UART is a point-to-point differential current-edge-triggered UART interface designed for communication between battery management system (BMS) ICs, supporting high noise immunity through galvanic isolation. The multi-read feature allows the host to read from two pre-configured base address ranges (A and B) on the node with a single command frame, significantly reducing communication overhead when reading multiple registers. In **raw mode**, the host stores the entire received frame (node ID, address, data, and CRC) in SRAM, using three SRAM rows per frame, enabling software-level end-to-end integrity verification.

[View this README on GitHub.](https://github.com/Infineon/mtb-example-ce242668-isouart-multi-read-host)

[Provide feedback on this code example.](https://yourvoice.infineon.com/jfe/form/SV_1NTns53sK2yiljn?Q_EED=eyJVbmlxdWUgRG9jIElkIjoiQ0UyNDI2NjgiLCJTcGVjIE51bWJlciI6IjAwMi00MjY2OCIsIkRvYyBUaXRsZSI6IlBTT0MmdHJhZGU7IDQgSFY6IGlzbyBVQVJUIGhvc3Qgd2l0aCBtdWx0aS1yZWFkIGNvbW1hbmQiLCJyaWQiOiJzb3JhLnNhdG9AaW5maW5lb24uY29tIiwiRG9jIHZlcnNpb24iOiIxLjAuMCIsIkRvYyBMYW5ndWFnZSI6IkVuZ2xpc2giLCJEb2MgRGl2aXNpb24iOiJNQ0QiLCJEb2MgQlUiOiJBVVRPIiwiRG9jIEZhbWlseSI6IkFVVE8gUFNPQyJ9)


## Requirements

- [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) v3.7 or later (tested with v3.7)
- Board support package (BSP) minimum required version: 3.1.0
- Programming language: C
- Associated parts: [PSOC&trade; 4 HV MCU](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/psoc-4-hv-m0)


## Supported toolchains (make variable 'TOOLCHAIN')

- GNU Arm&reg; Embedded Compiler v14.2.1 (`GCC_ARM`) – Default value of `TOOLCHAIN`
- Arm&reg; Compiler v6.22 (`ARM`)
- IAR C/C++ Compiler v9.50.2 (`IAR`)


## Supported kits (make variable 'TARGET')

- [PSOC&trade; 4 HVPA-SPM 1.0 Evaluation Kit](https://www.infineon.com/design-resources/finder-selection-tools/evaluation-board) (`KIT_PSOC-HVPA-SPM1_LITE`) – Default value of `TARGET`


## Hardware setup

This code example requires two boards connected via the iso UART interface: one programmed as the **host** (this example) and the other as the **node**.

Connect the iso UART differential signal lines (IFL/IFH) between the host and node boards using the iso UART-dedicated jumper included in the kit. The default topology is **Master-On-Top (MOT)**, where the host's Low interface connects to the node's High interface. Ensure that both the boards are powered via their USB connections to the PC or through an external power supply.

**Figure 1. iso UART connection between host and node**

![](images/isouart_host_node_connection.png)

> **Note:** Some of the PSOC&trade; 4 HV kits ship with KitProg2 installed. ModusToolbox&trade; requires KitProg3. Before using this code example, make sure that the board is upgraded to KitProg3. The tool and instructions are available in the [Firmware Loader](https://github.com/Infineon/Firmware-loader) GitHub repository. If you do not upgrade, you will see an error like "unable to find CMSIS-DAP device" or "KitProg firmware is out of date".


## Software setup

See the [ModusToolbox&trade; tools package installation guide](https://www.infineon.com/ModusToolboxInstallguide) for information about installing and configuring the tools package.

Install a terminal emulator if you do not have one. Instructions in this document use [Tera Term](https://teratermproject.github.io/index-en.html).

This example requires no additional software or tools.


## Using the code example


### Create the project

The ModusToolbox&trade; tools package provides the Project Creator as both a GUI tool and a command line tool.

<details><summary><b>Use Project Creator GUI</b></summary>

1. Open the Project Creator GUI tool

   There are several ways to do this, including launching it from the dashboard or from inside the Eclipse IDE. For more details, see the [Project Creator user guide](https://www.infineon.com/ModusToolboxProjectCreator) (locally available at *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/docs/project-creator.pdf*)

2. On the **Choose Board Support Package (BSP)** page, select a kit supported by this code example. See [Supported kits](#supported-kits-make-variable-target)

   > **Note:** To use this code example for a kit not listed here, you may need to update the source files. If the kit does not have the required resources, the application may not work

3. On the **Select Application** page:

   a. Select the **Applications(s) Root Path** and the **Target IDE**

      > **Note:** Depending on how you open the Project Creator tool, these fields may be pre-selected for you

   b. Select this code example from the list by enabling its check box

      > **Note:** You can narrow the list of displayed examples by typing in the filter box

   c. (Optional) Change the suggested **New Application Name** and **New BSP Name**

   d. Click **Create** to complete the application creation process

</details>


<details><summary><b>Use Project Creator CLI</b></summary>

The 'project-creator-cli' tool can be used to create applications from a CLI terminal or from within batch files or shell scripts. This tool is available in the *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/* directory.

Use a CLI terminal to invoke the 'project-creator-cli' tool. On Windows, use the command-line 'modus-shell' program provided in the ModusToolbox&trade; installation instead of a standard Windows command-line application. This shell provides access to all ModusToolbox&trade; tools. You can access it by typing "modus-shell" in the search box in the Windows menu. In Linux and macOS, you can use any terminal application.

The following example clones the "[iso UART host with multi-read command](https://github.com/Infineon/mtb-example-ce242668-isouart-multi-read-host)" application with the desired name "isoUART_host_multiread" configured for the *KIT_PSOC-HVPA-SPM1_LITE* BSP into the specified working directory, *C:/mtb_projects*:

   ```
   project-creator-cli --board-id KIT_PSOC-HVPA-SPM1_LITE --app-id mtb-example-ce242668-isouart-multi-read-host --user-app-name isoUART_host_multiread --target-dir "C:/mtb_projects"
   ```

The 'project-creator-cli' tool has the following arguments:

Argument | Description | Required/optional
---------|-------------|-----------
`--board-id` | Defined in the <id> field of the [BSP](https://github.com/Infineon?q=bsp-manifest&type=&language=&sort=) manifest | Required
`--app-id`   | Defined in the <id> field of the [CE](https://github.com/Infineon?q=ce-manifest&type=&language=&sort=) manifest | Required
`--target-dir`| Specify the directory in which the application is to be created if you prefer not to use the default current working directory | Optional
`--user-app-name`| Specify the name of the application if you prefer to have a name other than the example's default name | Optional

<br>

> **Note:** The project-creator-cli tool uses the `git clone` and `make getlibs` commands to fetch the repository and import the required libraries. For details, see the "Project creator tools" section of the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at {ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf).

</details>


### Open the project

After the project has been created, you can open it in your preferred development environment.


<details><summary><b>Eclipse IDE</b></summary>

If you opened the Project Creator tool from the included Eclipse IDE, the project will open in Eclipse automatically.

For more details, see the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_ide_user_guide.pdf*).

</details>


<details><summary><b>Visual Studio (VS) Code</b></summary>

Launch VS Code manually, and then open the generated *{project-name}.code-workspace* file located in the project directory.

For more details, see the [Visual Studio Code for ModusToolbox&trade; user guide](https://www.infineon.com/MTBVSCodeUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_vscode_user_guide.pdf*).

</details>


<details><summary><b>Arm&reg; Keil&reg; µVision&reg;</b></summary>

Double-click the generated *{project-name}.cprj* file to launch the Keil&reg; µVision&reg; IDE.

For more details, see the [Arm&reg; Keil&reg; µVision&reg; for ModusToolbox&trade; user guide](https://www.infineon.com/MTBuVisionUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_uvision_user_guide.pdf*).

</details>


<details><summary><b>IAR Embedded Workbench</b></summary>

Open IAR Embedded Workbench manually, and create a new project. Then select the generated *{project-name}.ipcf* file located in the project directory.

For more details, see the [IAR Embedded Workbench for ModusToolbox&trade; user guide](https://www.infineon.com/MTBIARUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_iar_user_guide.pdf*).

</details>


<details><summary><b>Command line</b></summary>

If you prefer to use the CLI, open the appropriate terminal, and navigate to the project directory. On Windows, use the command-line 'modus-shell' program; on Linux and macOS, you can use any terminal application. From there, you can run various `make` commands.

For more details, see the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf*).

</details>


## Operation

1. Connect the board to your PC using the provided USB cable through the KitProg3 USB connector

2. Open a terminal program and select the KitProg3 COM port. Set the serial port parameters to 8N1 and 115200 baud

3. Program the board using one of the following:

   <details><summary><b>Using Eclipse IDE</b></summary>

      1. Select the application project in the Project Explorer

      2. In the **Quick Panel**, scroll down, and click **\<Application Name> Program (KitProg3_MiniProg4)**
   </details>


   <details><summary><b>In other IDEs</b></summary>

   Follow the instructions in your preferred IDE.

   </details>


   <details><summary><b>Using CLI</b></summary>

     From the terminal, execute the `make program` command to build and program the application using the default toolchain to the default target. The default toolchain is specified in the application's Makefile but you can override this value manually:
      ```
      make program TOOLCHAIN=<toolchain>
      ```

      Example:
      ```
      make program TOOLCHAIN=GCC_ARM
      ```
   </details>


4. Ensure that a node board is connected and programmed with the companion iso UART node example. The node must have `baseAddressA` = 32 and `baseAddressB` = 64 configured

5. After programming, the application starts automatically. Confirm that the message `Starting ISOUART Host multiread example` is displayed on the host terminal

6. The host then performs the following operations:
   - Sends a **wake-up sequence** to bring up nodes in the chain
   - **Enumerates** the node by assigning it a node ID using the ``CONFIG`` command
   - **Configures multi-read** parameters by sending a broadcast write to `CY_ISOUART_ADDR_MULTI_READ_CFG` (0x32), specifying the number of addresses to read from each base address
   - **Writes initial data** to the node's SRAM at base address B (0x40–0x44) for demonstration
   - Enters a main loop that issues a **multi-read** command to `CY_ISOUART_ADDR_MULTI_READ` (0x31), receives all frames at once, toggles the onboard LED based on the data from base address A, and writes the inverted LED state back to the node

7. Confirm that the terminal output shows the initial writes, followed by repeating multi-read data and alternating LED states:

   ```
   Starting ISOUART Host multiread example
   Write data to base address B 0x40, Node ID: 0x01 : 0x0000
   Write data to base address B 0x41, Node ID: 0x01 : 0x0001
   Write data to base address B 0x42, Node ID: 0x01 : 0x0002
   Write data to base address B 0x43, Node ID: 0x01 : 0x0003
   Write data to base address B 0x44, Node ID: 0x01 : 0x0004
   Read data from base address B 0x40, Node ID: 0x01 : 0x0000
   Read data from base address B 0x41, Node ID: 0x01 : 0x0001
   Read data from base address B 0x42, Node ID: 0x01 : 0x0002
   Read data from base address B 0x43, Node ID: 0x01 : 0x0003
   Read data from base address B 0x44, Node ID: 0x01 : 0x0004
   LED state: OFF

   Read data from base address B 0x40, Node ID: 0x01 : 0x0000
   Read data from base address B 0x41, Node ID: 0x01 : 0x0001
   Read data from base address B 0x42, Node ID: 0x01 : 0x0002
   Read data from base address B 0x43, Node ID: 0x01 : 0x0003
   Read data from base address B 0x44, Node ID: 0x01 : 0x0004
   LED state: ON
   ```

   Confirm that the onboard LED toggles accordingly on both the host and node boards.

   **Figure 2. Terminal output**

   ![](images/terminal_isouart_host_multiread.png)


## Debugging

You can debug the example to step through the code.


<details><summary><b>In Eclipse IDE</b></summary>

Use the **\<Application Name> Debug (KitProg3_MiniProg4)** configuration in the **Quick Panel**. For details, see the "Program and debug" section in the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide).

</details>


<details><summary><b>In other IDEs</b></summary>

Follow the instructions in your preferred IDE.

</details>


## Design and implementation

### Overview

The iso UART is a point-to-point differential current-edge-triggered UART interface supporting a **single-host/multiple-node** topology. The host device initiates all communication, and node devices respond. This code example implements the **host** (master) side using the **multi-read** command in **raw mode**.

Unlike a standard read command that reads a single register per transaction, the **multi-read** command reads multiple consecutive registers from two pre-configured base address ranges (**A** and **B**) in a single command frame. This significantly reduces the number of command frames needed when reading multiple registers from a node, which is especially valuable in BMS applications that periodically collect cell voltage, temperature, and diagnostic data.

The host firmware performs the following:

1. Initializes the iso UART peripheral in host mode using the Device Configurator/BSP
2. Configures the host SRAM size to accommodate all multi-read response frames
3. Enables the iso UART and transmits a one-shot **wake-up sequence** to bring up nodes
4. **Enumerates** nodes by sending a CONFIG command that assigns a node ID, block ID, and final-node flag
5. **Configures multi-read** parameters by sending a broadcast write to `CY_ISOUART_ADDR_MULTI_READ_CFG` (0x32) on all nodes
6. Writes initial demonstration data to the node's SRAM at base address B
7. Enters a main loop that repeatedly:
   - Sends a **multi-read command** to `CY_ISOUART_ADDR_MULTI_READ` (0x31)
   - Waits for the SRAM_FULL interrupt to indicate all reply frames have been received
   - Reads all raw frames from the host's SRAM: 1 frame from base address A (LED state) and 5 frames from base address B (demonstration data)
   - Toggles the onboard LED and sends a **write command** with the inverted LED state back to the node's base address A


### iso UART host configuration

The iso UART host peripheral is configured using the Device Configurator. The key settings used in this example are:

**Table 1. iso UART host configuration parameters**

Parameter     | Value                            | Description
:------------ | :------------------------------- | :-----------------------------------------------------------------------------
Topology      | `CY_ISOUART_MOT` (Master-On-Top) | Host at top of chain, communicates via the Low interface
Receiver mode | `CY_ISOUART_RECEIVER_MODE_RAW`   | Entire frame (ID, address, data, CRC) is stored in SRAM (3 rows per frame)
Bit rate      | `CY_ISOUART_HOST_BITRATE_2_1MBPS`| 2.1 Mbps data rate
CRC policy    | `CY_ISOUART_CRC8_SAE_J1850`      | CRC-8 polynomial per SAE J1850
Block ID      | Enabled                          | Block ID addressing is used in command frames

<br>

### Multi-read feature

The multi-read feature allows reading multiple consecutive SRAM addresses from a node using a single command. The node maintains two base address pointers (**A** and **B**) configured via the Device Configurator or `Cy_ISOUART_NodeInit()`:

**Table 2. Multi-read feature parameters**

Parameter                | Value in this example | Description
:----------------------- | :-------------------- | :-------------------------------------------------------------------------
Base address A           | 32 (0x20)             | Starting SRAM address for range A (configured on node side)
Base address B           | 64 (0x40)             | Starting SRAM address for range B (configured on node side)
Num addresses from A     | 1                     | Number of consecutive addresses to read starting from base A
Num addresses from B     | 5                     | Number of consecutive addresses to read starting from base B

<br>

When the host sends a read command to the reserved multi-read address (`CY_ISOUART_ADDR_MULTI_READ` = 0x31), the node responds with multiple frames sequentially:
1. First, `NUM_OF_ADDR_A` frames from addresses `BASE_ADDR_A`, `BASE_ADDR_A+1`, ..., `BASE_ADDR_A+(NUM_OF_ADDR_A-1)`
2. Then, `NUM_OF_ADDR_B` frames from addresses `BASE_ADDR_B`, `BASE_ADDR_B+1`, ..., `BASE_ADDR_B+(NUM_OF_ADDR_B-1)`

All frames are stored sequentially in the host's SRAM. The host's SRAM_FULL interrupt is asserted only after all frames have been received.


#### Multi-read configuration register

Before using multi-read, the host must configure the node's multi-read parameters by writing to `CY_ISOUART_ADDR_MULTI_READ_CFG` (0x32). This is done via a **broadcast write** (node ID = 63) so all nodes in the chain receive the same configuration:

**Table 3. Multi-read configuration register**

Bit field | Position   | Description
:-------- | :--------- | :--------------------------------------------------------------
A_READ_NUM | Bits [3:0] | Number of addresses to read from base A (1–15)
A_SUBTRACT | Bit [4]    | Subtract flag for base A (0 = as-is, 1 = delta from previous)
B_READ_NUM | Bits [7:5] | Number of addresses to read from base B (0–7)
B_SUBTRACT | Bit [8]    | Subtract flag for base B (0 = as-is, 1 = delta from previous)

<br>

The **subtract** feature, when enabled, causes the node to subtract the value at the previous address from the current address value before transmitting. This can be useful for delta-encoding time-series sensor data, reducing the dynamic range of transmitted values.


#### SRAM allocation for multi-read

The host must allocate enough SRAM to store all received frames before issuing a multi-read command. In raw mode, each frame uses 3 SRAM rows:

```
Total SRAM rows = (NUM_OF_ADDR_A + NUM_OF_ADDR_B) × 3
                = (1 + 5) × 3
                = 18 rows
```

This is configured by calling `Cy_ISOUART_HostSetSramSize(ISOUART_HOST_HW, 18, 0)` before enabling the iso UART. The second parameter (high SRAM size) is '0' because the MOT topology uses only the Low interface.


### Receiver modes

The iso UART host supports three receiver modes for handling node reply frames:

**Table 4. Receiver modes**

Mode     | SRAM usage          | Description
:------- | :------------------ | :----------------------------------------------------------------------------------------------------------------------
Register | None                | Reply data stored only in interface receive registers (**LOW_INTERFACE_READ**/**HIGH_INTERFACE_READ**); no SRAM is used
Unpacked | 1 row/frame       | Only the 16-bit data field is extracted and stored in SRAM
**Raw**  | **3 rows / frame**  | **The entire frame (ID, address, data, CRC) is stored in SRAM for end-to-end integrity checks (used in this example)**

<br>

Raw mode stores all frame fields in SRAM, allowing the host firmware to verify every aspect of the received frame in software — including the source node ID, target address, payload data, and CRC. This is particularly useful in safety-critical BMS applications where end-to-end data integrity must be verified at the application level.

The three SRAM rows per frame are laid out as follows:

**Table 5. SRAM row in raw mode**

SRAM row      | Content
:------------ | :--------------------------------------------------------------
Row N         | Address (bits [7:0]), Node ID (bits [15:8]), ECC (bits [31:25])
Row N+1       | Data (bits [15:0])
Row N+2       | CRC (bits [7:0])

<br>

### Initialization sequence

The initialization is as follows:

1. `cybsp_init()`: Initializes the device clocks, pins, and peripherals. This internally calls `Cy_ISOUART_HostInit()` with the Device Configurator–generated configuration
2. `Cy_ISOUART_HostSetSramSize()`: Configures the host SRAM allocation to hold all multi-read response frames (18 rows for the Low interface in this example)
3. `Cy_ISOUART_Enable()`: Enables the iso UART block
4. `Cy_ISOUART_SetInterruptMask(ISOUART_HOST_HW, 0)`: Disables all interrupts; this example uses polling
5. `Cy_ISOUART_HostEnableWakeSequence()`: Requests a one-shot wake-up sequence to be sent before the first command frame. The wake delay (`0x2EE0` = 12000 cycles at 24 MHz HFCLK ≈ 500 µs) allows nodes to initialize


### Node enumeration

Before communicating with nodes, the host must assign each node a unique ID. This is implemented by writing to the reserved CONFIG address (`CY_ISOUART_ADDR_CONFIG` = `0x36`):

1. The host forms a 16-bit configuration word containing the **node ID** (bits [5:0]), **block ID** (bits [8:6]), and **final-node flag** (bit [11])
2. A write command is sent with `nodeId = 0` (enumeration ID) to address `CY_ISOUART_ADDR_CONFIG`
3. As the wake-up sequence is requested earlier, it is automatically transmitted before this first command frame
4. The host reads back the configuration from the newly assigned node ID using a read command. In raw mode, the reply occupies three SRAM rows; the data field is at offset +1, so the code uses `Cy_ISOUART_ReadSramRow16(ISOUART_HOST_HW, SRAM_DATA_PACKET)` to directly read the 16-bit configuration word from SRAM row 1
5. The host verifies that the node ID, block ID, and final-node flag in the read-back data match the intended values

> **Note:** The bit layout of the configuration word (shift values for block ID and final-node flag) depends on the node device. For the PSOC&trade; 4 HVPA SPM 1.0, the block ID starts at bit 6 and the final-node flag is at bit 11. See the device reference manual for details.


### Multi-read configurations

After enumeration, the host configures the multi-read parameters on all nodes via a broadcast write to `CY_ISOUART_ADDR_MULTI_READ_CFG` (0x32):

```c
const uint16_t multiReadConfigData =
    ((NUM_OF_ADDR_A           << CY_ISOUART_IF_MULTI_READ_CFG_A_READ_NUM_Pos) |
     (SUBTRACT_ONE_REG_OUTPUT << CY_ISOUART_IF_MULTI_READ_CFG_A_SUBTRACT_Pos) |
     (NUM_OF_ADDR_B           << CY_ISOUART_IF_MULTI_READ_CFG_B_READ_NUM_Pos) |
     (SUBTRACT_ONE_REG_OUTPUT << CY_ISOUART_IF_MULTI_READ_CFG_B_SUBTRACT_Pos));
```

This sets:
- Read 1 address from base A, no subtraction
- Read 5 addresses from base B, no subtraction

The broadcast write (node ID = 63) ensures that all nodes receive the same multi-read configuration. The base addresses (A = 0x20, B = 0x40) are configured on the node side, not via this register.


### Host command flow

All iso UART communication is initiated by the host. This example uses three types of operations:

**Write command** (`Cy_ISOUART_HostSendWriteCommand`):
- Sends a 16-bit data value to a specified SRAM address on the target node
- The node processes the write and sends a reply frame back to the host
- Completion is detected by polling for `CY_ISOUART_INTR_WRITE_COMPLETE` (command frame sent) followed by `CY_ISOUART_INTR_MASTER_LOW_FRAME_RECEIVED` (node reply received)

**Multi-read command** (`Cy_ISOUART_HostSendReadCommand` with address `CY_ISOUART_ADDR_MULTI_READ`):
- Requests the node to return data from multiple consecutive SRAM addresses in both base address ranges
- The node responds with `NUM_OF_ADDR_A + NUM_OF_ADDR_B` frames sequentially
- In raw mode, all reply frames are stored across consecutive SRAM rows on the host
- Completion is detected by polling for `CY_ISOUART_INTR_WRITE_COMPLETE` followed by `CY_ISOUART_INTR_MASTER_LOW_SRAM_FULL` / `CY_ISOUART_INTR_MASTER_HIGH_SRAM_FULL` (all reply data stored in SRAM)
- The frames are then read using `Cy_ISOUART_HostReadSramRaw()`, which populates a `cy_stc_isouart_raw_frame_t` structure containing the `addr`, `nodeId`, `data`, and `crc` fields

**Broadcast write** (`Cy_ISOUART_HostSendWriteCommand` with node ID = 63):
- Writes the same data to all nodes simultaneously
- Used to configure multi-read parameters on all nodes at once

Both completion-wait functions implement a timeout (`REPLY_TIMEOUT_MS` = 100 ms) and assert if no reply is received.


### Interface side and topology

The iso UART host has two physical interfaces: **Low** and **High**. The interface used for communication depends on the chain topology.

**Table 6. Interface side and topology**

Topology | Interface used for node replies | Description
:------- | :------------------------------ | :-------------------------------------
MOT      | Low                             | Master-On-Top, chain extends downward
MOB      | High                            | Master-On-Bottom, chain extends upward
MOT_RING | Low (+ High for loopback)       | Master-On-Top with ring return path
MOB_RING | High (+ Low for loopback)       | Master-On-Bottom with ring return path

<br>

In this example, the interface side is set to `CY_ISOUART_IF_LOW` for the default MOT topology. When using a different topology, change the interface side argument passed to `Cy_ISOUART_HostReadSramRaw()` and SRAM size allocation in `Cy_ISOUART_HostSetSramSize()` according to the table above.


### Main loop

The main loop repeats every 500 ms intervals (`LOOP_INTERVAL_MS`) and performs the following:
1. **Multi-read** all configured addresses from the node by sending a read command to `CY_ISOUART_ADDR_MULTI_READ` (0x31)
2. **Parse** the received raw frames from host SRAM using `Read_Multi_Sram_Raw()`:
   - `rawFrameA[0]`: LED state from base address A (0x20)
   - `rawFrameB[0..4]`: demonstration data from base address B (0x40–0x44)
3. **Print** the data from base address B to the terminal for diagnostic purposes
4. **Check** the LED state from base address A (`rawFrameA[0].data`):
   - If non-zero: Turn on the host's onboard LED and prepare `LED_OFF` (`0x0000`) as the next write value
   - If zero: Turn off the host's onboard LED and prepare `LED_ON` (`0xFFFF`) as the next write value
5. **Write** the inverted LED state back to the node at base address A (0x20)

This creates an alternating LED toggle pattern between the host and node boards, while simultaneously demonstrating the multi-read capability by reading multiple registers per transaction.

> **Note:** In a typical BMS application, the host should periodically send a watchdog refresh command to the reserved watchdog address (`CY_ISOUART_ADDR_WDOG_CNT` = `0x3D`) to keep nodes awake. In this example, the node refreshes its own watchdog locally for simplicity.


### Resources and settings

**Table 7. Application resources**

Resource   | Alias/object   | Purpose
:--------- | :------------- | :-------------------------------------------------------------------------------
ISOUART    | ISOUART_HOST   | iso UART peripheral configured in host mode (raw mode, multi-read enabled)
UART (SCB) | UART           | SCB UART used for debug output to a terminal emulator
GPIO       | CYBSP_LED6     | onboard LED toggled based on the LED state read from the node via multi-read

<br>

## Related resources

Resources  | Links
-----------|----------------------------------
Application notes  | [AN230264](https://documentation.infineon.com/psoc4atv/docs/ygz1669348171791) – Getting started with PSOC&trade; HVPA family <br> [AN0034](https://www.infineon.com/row/public/documents/10/42/infineon-an0034-getting-started-with-psoc-4-hv-ms-mcus-in-modustoolbox-applicationnotes-en.pdf) – Getting started with PSOC&trade; 4 HVMS and PSOC&trade; 4 HVPA MCUs in ModusToolbox&trade;
Code examples  | [Using ModusToolbox&trade;](https://github.com/Infineon/Code-Examples-for-ModusToolbox-Software) on GitHub
Device documentation | [PSOC&trade; 4 HVPA MCU reference manuals](https://documentation.infineon.com/psoc4atv/docs/vkg1670389100008) <br>[PSOC&trade; 4 HVPA datasheets](https://documentation.infineon.com/psoc4atv/docs/rsd1669346756301)
Development kits | Select your kits from the [Evaluation board finder](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board)
Libraries on GitHub | [mtb-pdl-cat2](https://github.com/Infineon/mtb-pdl-cat2) – PSOC&trade; 4 Peripheral Driver Library (PDL)<br> [mtb-hal-cat2](https://github.com/Infineon/mtb-hal-cat2) – Hardware Abstraction Layer (HAL) library
Tools  | [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) – ModusToolbox&trade; software is a collection of easy-to-use libraries and tools enabling rapid development with Infineon MCUs for applications ranging from wireless and cloud-connected systems, edge AI/ML, embedded sense and control, to wired USB connectivity using PSOC&trade; Industrial/IoT MCUs, AIROC&trade; Wi-Fi and Bluetooth&reg; connectivity devices, XMC&trade; Industrial MCUs, and EZ-USB&trade;/EZ-PD&trade; wired connectivity controllers. ModusToolbox&trade; incorporates a comprehensive set of BSPs, HAL, libraries, configuration tools, and provides support for industry-standard IDEs to fast-track your embedded application development

<br>


## Other resources

Infineon provides a wealth of data at [www.infineon.com](https://www.infineon.com) to help you select the right device, and quickly and effectively integrate it into your design.


## Document history

Document title: *CE242668* - *PSOC&trade; 4 HV: iso UART host with multi-read command*

Version | Description of change
------- | ---------------------
1.0.0   | New code example
<br>


All referenced product or service names and trademarks are the property of their respective owners.

The Bluetooth&reg; word mark and logos are registered trademarks owned by Bluetooth SIG, Inc., and any use of such marks by Infineon is under license.

PSOC&trade;, formerly known as PSoC&trade;, is a trademark of Infineon Technologies. Any references to PSoC&trade; in this document or others shall be deemed to refer to PSOC&trade;.

---------------------------------------------------------

(c) 2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.
This software, associated documentation and materials ("Software") is owned by Infineon Technologies AG or one of its affiliates ("Infineon") and is protected by and subject to worldwide patent protection, worldwide copyright laws, and international treaty provisions. Therefore, you may use this Software only as provided in the license agreement accompanying the software package from which you obtained this Software. If no license agreement applies, then any use, reproduction, modification, translation, or compilation of this Software is prohibited without the express written permission of Infineon.
<br>
Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A SPECIFIC USE/PURPOSE OR MERCHANTABILITY. Infineon reserves the right to make changes to the Software without notice. You are responsible for properly designing, programming, and testing the functionality and safety of your intended application of the Software, as well as complying with any legal requirements related to its use. Infineon does not guarantee that the Software will be free from intrusion, data theft or loss, or other breaches ("Security Breaches"), and Infineon shall have no liability arising out of any Security Breaches. Unless otherwise explicitly approved by Infineon, the Software may not be used in any application where a failure of the Product or any consequences of the use thereof can reasonably be expected to result in personal injury.