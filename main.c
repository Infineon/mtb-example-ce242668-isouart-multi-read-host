/******************************************************************************
 * File Name: main.c
 *
 * Description: iso UART host with multi-read command example for
 *              PSOC4 HVPA-SPM1.0.
 *              Demonstrates the multi-read feature which reads multiple
 *              SRAM addresses from a node in a single command frame.
 *              Communicates with an iso UART node, toggles an LED based
 *              on data read from base address A, and reads back multiple
 *              data values from base address B.
 *
 * Related Document: See README.md
 *
 ******************************************************************************
 * (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
 *****************************************************************************/

/******************************************************************************
 * Include header files
 *****************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "cy_retarget_io.h"

/******************************************************************************
 * Macros
 *****************************************************************************/

/* Node SRAM base addresses used for multi-read.
 * Base address A (0x20): used for LED state (1 address).
 * Base address B (0x40): used for demonstration data (5 addresses).
 * These must match the baseAddressA / baseAddressB configured on the node side
 * via Device Configurator or Cy_ISOUART_NodeInit(). */
#define BASE_ADDR_A         (32u)
#define BASE_ADDR_B         (64u)

/* Timeout duration [ms] to wait for node reply after host transmission completes */
#define REPLY_TIMEOUT_MS    (100u)

/* Wakeup delay count for 500us at 24MHz HFCLK (0x2EE0 = 12000 cycles) */
#define WAKEUP_DELAY_COUNT  (0x2EE0u)

/* Delay [ms] after receiving a frame before next operation */
#define POST_FRAME_DELAY_MS (10u)

/* Main loop interval [ms] */
#define LOOP_INTERVAL_MS    (500u)

/* LED command values */
#define LED_ON              (0xFFFFu)
#define LED_OFF             (0x0000u)

/* Number of SRAM addresses to read from each base address range.
 * Multi-read reads NUM_OF_ADDR_A consecutive addresses starting from BASE_ADDR_A,
 * followed by NUM_OF_ADDR_B consecutive addresses starting from BASE_ADDR_B. */
#define NUM_OF_ADDR_A       (1u)
#define NUM_OF_ADDR_B       (5u)

/* In raw mode, each frame occupies 3 SRAM rows (ID+addr, data, CRC) */
#define FRAME_NUM_PER_ADDR  (3u)

/* Multi-read configuration subtract field values.
 * SUBTRACT_ONE_REG_OUTPUT (0): The node returns data as-is from SRAM.
 * AS_IS_REG_OUTPUT        (1): The node subtracts the value of the previous
 *                               address from the current value before replying.
 *                               Useful for delta-encoding sensor data. */
#define SUBTRACT_ONE_REG_OUTPUT (0u)
#define AS_IS_REG_OUTPUT    (1u)

/* Total SRAM rows required on host side for raw-mode multi-read reception.
 * Each address needs 3 SRAM rows (raw mode), so total = (A_count + B_count) * 3. */
#define SRAM_FRAME_NUM_BASE_ADDR_A (NUM_OF_ADDR_A * FRAME_NUM_PER_ADDR)
#define SRAM_FRAME_NUM_BASE_ADDR_B (NUM_OF_ADDR_B * FRAME_NUM_PER_ADDR)
#define MIN_SRAM_SIZE       (SRAM_FRAME_NUM_BASE_ADDR_A + SRAM_FRAME_NUM_BASE_ADDR_B)

/* This example uses only one node */
#define BLOCK_ID            (0u)
#define NODE_ID             (1u)
#define IS_FINAL_NODE       true

/* Reserved ID for enumeration command (node ID must be 0) */
#define ID_FOR_READ_CONFIG  (0u)

/* Reserved ID for broadcast command (node ID = 63 addresses all nodes) */
#define ID_FOR_BC           (63u)

/* For raw mode, three SRAM address rows are used for each frame and read data
 * is stored in SRAM address with offset 1. */
#define SRAM_ADDR_FOR_CONFIG (0u)
#define SRAM_DATA_PACKET    (SRAM_ADDR_FOR_CONFIG + 1)

/******************************************************************************
 * Function Prototypes
 *****************************************************************************/
static void WaitForWriteCompletion(void);
static void WaitForReplyFrame(void);
static void WaitForReadCompletion(void);
static void Read_Multi_Sram_Raw(cy_en_isouart_interface_side_t iSide,
                                cy_stc_isouart_raw_frame_t rawFrameA[],
                                cy_stc_isouart_raw_frame_t rawFrameB[],
                                uint32_t numOfAddrA,
                                uint32_t numOfAddrB);

/******************************************************************************
 * Function Definitions
 *****************************************************************************/

/******************************************************************************
 * Function Name: main
 ******************************************************************************
 * Summary:
 *   1. Initializes the device and board peripherals.
 *   2. Enables the ISOUART and sends wakeup sequence.
 *   3. Enumerates the node in the chain (CONFIG command).
 *   4. Configures multi-read parameters via broadcast write.
 *   5. Writes initial demonstration data to node SRAM at base address B.
 *   6. Continuously issues multi-read commands to read LED state from
 *      base address A and data from base address B in a single transaction,
 *      toggles the on-board LED, and writes the inverted LED state back.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  int
 *
 *****************************************************************************/
int main(void)
{
    cy_rslt_t result;
    cy_stc_scb_uart_context_t UART_context;

    /* Arrays to hold raw frames received from multi-read.
     * rawFrameA: frames from base address A (LED state).
     * rawFrameB: frames from base address B (demonstration data). */
    cy_stc_isouart_raw_frame_t rawFrameA[NUM_OF_ADDR_A];
    cy_stc_isouart_raw_frame_t rawFrameB[NUM_OF_ADDR_B];

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();

    /* Initialize retarget-io for printf */
    Cy_SCB_UART_Init(CYBSP_UART_HW, &CYBSP_UART_config, &UART_context);
    Cy_SCB_UART_Enable(CYBSP_UART_HW);
    cy_retarget_io_init(CYBSP_UART_HW);
    printf("Starting ISOUART Host multiread example\r\n");

    /* Allocate host SRAM for multi-read reception.
     * The required size depends on the total number of frames to receive.
     * In raw mode, each frame uses 3 SRAM rows, so:
     * Low side: (NUM_OF_ADDR_A + NUM_OF_ADDR_B) * 3 = 18 rows.
     * High side: 0 (not used in MOT topology). */
    Cy_ISOUART_HostSetSramSize(ISOUART_HOST_HW, MIN_SRAM_SIZE, 0);

    /* Enable the ISOUART */
    Cy_ISOUART_Enable(ISOUART_HOST_HW);

    /* Do not use interrupts. Use polling instead */
    Cy_ISOUART_SetInterruptMask(ISOUART_HOST_HW, 0);

    /**************************************************************************
     * For 1st command, need to enable wakeup sequence to awake nodes in the
     * chain.
     * This request is oneshot, and no need to send the wakeup sequence
     * other than 1st command. The wakeup delay depends on nodes in the chain,
     * the delay allows nodes to set themselves up to react to commands.
     * For PSOC4 HVPA SPM 1.0 minimal 500us delay is enough.
     *************************************************************************/
    Cy_ISOUART_HostEnableWakeSequence(ISOUART_HOST_HW, WAKEUP_DELAY_COUNT);

    /**************************************************************************
     * Enumerate nodes in the chain.
     * This example uses only one node, but this step is necessary to apply
     * node ID to the node and make the node ready for communication.
     *************************************************************************/
    {
        /* ISOUART_IF_CONFIG type:
         * Shift value varies based on the node device, please refer to the device TRM for details.
         * For PSOC4 HVPA SPM 1.0 as a node, the shift value is 6 for block ID, and 11 for final node.
         */
        const uint16_t configData = (NODE_ID | (BLOCK_ID << 6) | (IS_FINAL_NODE << 11));

        /* Issue CONFIG command into the bus.
         * Node ID in the enumeration command must be 0.
         * Prior to the command frame, requested wakeup sequence will be sent.
         */
        Cy_ISOUART_HostSendWriteCommand(ISOUART_HOST_HW, BLOCK_ID, ID_FOR_READ_CONFIG,
                                        CY_ISOUART_ADDR_CONFIG, configData);
        WaitForWriteCompletion();

        /* This is not mandatory, but for safety, applied node ID should be read back and verified */
        Cy_ISOUART_HostSendReadCommand(ISOUART_HOST_HW, BLOCK_ID, NODE_ID, CY_ISOUART_ADDR_CONFIG);
        WaitForReplyFrame();

        /* Read back the config data from SRAM row 1 (data packet offset in raw mode) */
        const uint16_t readData = Cy_ISOUART_ReadSramRow16(ISOUART_HOST_HW, SRAM_DATA_PACKET);

        /* CONFIG command data bit layout (refer to device TRM for bit positions):
         * Bits [5:0]  = Node ID
         * Bits [8:6]  = Block ID
         * Bit  [11]   = Final Node flag
         */
        uint8_t readNodeId   = (uint8_t)((readData >> 0)  & 0x3F);
        uint8_t readBlockId  = (uint8_t)((readData >> 6)  & 0x7);
        bool readIsFinalNode = (bool)   ((readData >> 11) & 0x1);

        if ((BLOCK_ID      != readBlockId)    ||
            (NODE_ID       != readNodeId)     ||
            (IS_FINAL_NODE != readIsFinalNode))
        {
            /* Block ID, node ID, or final node flag mismatch */
            CY_ASSERT(0);
        }
    }

    /**************************************************************************
     * Configure multi-read parameters by broadcast write command.
     *
     * The multi-read configuration register (CY_ISOUART_ADDR_MULTI_READ_CFG
     * = 0x32) is a 16-bit register on the node that defines how many
     * consecutive addresses to read from each base address range:
     *
     *   Bits [3:0]  = Number of addresses to read from base A (1..15)
     *   Bit  [4]    = Subtract flag for base A
     *   Bits [7:5]  = Number of addresses to read from base B (0..7)
     *   Bit  [8]    = Subtract flag for base B
     *
     * This must be sent as a broadcast write (node ID = 63) so all nodes
     * in the chain receive the same configuration.
     *************************************************************************/
    {
        const uint16_t multiReadConfigData = ((NUM_OF_ADDR_A           << CY_ISOUART_IF_MULTI_READ_CFG_A_READ_NUM_Pos) |
                                              (SUBTRACT_ONE_REG_OUTPUT << CY_ISOUART_IF_MULTI_READ_CFG_A_SUBTRACT_Pos) |
                                              (NUM_OF_ADDR_B           << CY_ISOUART_IF_MULTI_READ_CFG_B_READ_NUM_Pos) |
                                              (SUBTRACT_ONE_REG_OUTPUT << CY_ISOUART_IF_MULTI_READ_CFG_B_SUBTRACT_Pos));

        Cy_ISOUART_HostSendWriteCommand(ISOUART_HOST_HW, BLOCK_ID, ID_FOR_BC,
                                        CY_ISOUART_ADDR_MULTI_READ_CFG, multiReadConfigData);
        WaitForWriteCompletion();
    }

    /**************************************************************************
     * Write initial demonstration data to node SRAM at base address B.
     * This is just for demonstration and not mandatory for multi-read
     * operation. When used with real BMS data, the node would already have
     * measurement values stored at these addresses.
     *************************************************************************/
    for (uint8_t i = 0; i < NUM_OF_ADDR_B; i++)
    {
        rawFrameB[i].data = i;
        Cy_ISOUART_HostSendWriteCommand(ISOUART_HOST_HW, BLOCK_ID, NODE_ID, BASE_ADDR_B + i, rawFrameB[i].data);
        WaitForWriteCompletion();
        printf("Write data to base address B 0x%02X, Node ID: 0x%02X : 0x%04X\n\r", BASE_ADDR_B + i, NODE_ID, rawFrameB[i].data);
    }

    for (;;)
    {
        /* Normally, needs to send WDG command cyclically to nodes to continue awaking nodes.
         * In this case, node feeds WDG by itself.
         */

        /* Issue a multi-read command.
         * The host sends a single read command to the reserved multi-read address
         * (CY_ISOUART_ADDR_MULTI_READ = 0x31). The node responds with multiple
         * frames: first NUM_OF_ADDR_A frames from base address A, then
         * NUM_OF_ADDR_B frames from base address B. All frames are stored
         * sequentially in the host's SRAM. */
        Cy_ISOUART_HostSendReadCommand(ISOUART_HOST_HW, BLOCK_ID, NODE_ID, CY_ISOUART_ADDR_MULTI_READ);
        WaitForReadCompletion();

        /* Parse received frames from host SRAM (raw mode).
         * Interface side is CY_ISOUART_IF_LOW for MOT topology.
         * For other topologies:
         *   MOB      => CY_ISOUART_IF_HIGH
         *   MOT_RING => CY_ISOUART_IF_LOW
         *   MOB_RING => CY_ISOUART_IF_LOW
         */
        Read_Multi_Sram_Raw(CY_ISOUART_IF_LOW, rawFrameA, rawFrameB, NUM_OF_ADDR_A, NUM_OF_ADDR_B);

        /* Print data received from base address B range */
        for (uint8_t i = 0; i < NUM_OF_ADDR_B; i++)
        {
            printf("Read data from base address B 0x%02X, Node ID: 0x%02X : 0x%04X\n\r",
                   rawFrameB[i].addr, rawFrameB[i].nodeId, rawFrameB[i].data);
        }

        /* Check LED state from base address A (first frame) */
        uint16_t ledCommand = rawFrameA[0].data;

        if (ledCommand != 0u)
        {
            Cy_GPIO_Set(CYBSP_LED6_PORT, CYBSP_LED6_PIN);
            ledCommand = LED_OFF;
            printf("LED state: ON\n\n\r");
        }
        else
        {
            Cy_GPIO_Clr(CYBSP_LED6_PORT, CYBSP_LED6_PIN);
            ledCommand = LED_ON;
            printf("LED state: OFF\n\n\r");
        }

        /* Flip LED state and write LED state to node SRAM base address A */
        Cy_ISOUART_HostSendWriteCommand(ISOUART_HOST_HW, BLOCK_ID, NODE_ID, BASE_ADDR_A, ledCommand);
        WaitForWriteCompletion();

        Cy_SysLib_Delay(LOOP_INTERVAL_MS);
    }
}

/******************************************************************************
 * Function Name: WaitForWriteCompletion
 ******************************************************************************
 * Summary:
 *   Waits for write command completion by polling.
 *   Phase 1: Waits for WRITE_COMPLETE (host has finished sending the command frame).
 *   Phase 2: Waits for FRAME_RECEIVED (node reply) with timeout.
 *   Asserts on timeout if no node reply is received.
 *
 *   The receiving I/F side depends on the topology:
 *   - MOT      => received by LOW I/F
 *   - MOB      => received by HIGH I/F
 *   - MOT_RING => received by HIGH I/F
 *   - MOB_RING => received by LOW I/F
 *
 * Parameters:
 *  none
 *
 * Return:
 *  void
 *
 *****************************************************************************/
static void WaitForWriteCompletion(void)
{
    uint32_t intrStatus = 0u;

    /* Phase 1: Wait for WRITE_COMPLETE - host has finished sending the command frame */
    do
    {
        intrStatus = Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW);
    } while ((intrStatus & CY_ISOUART_INTR_WRITE_COMPLETE) == 0u);

    Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_WRITE_COMPLETE);

    /* Phase 2: Wait for FRAME_RECEIVED (node reply) with timeout.
     * Both LOW and HIGH FRAME_RECEIVED are checked to support any topology. */
    for (uint32_t elapsed = 0u; elapsed < REPLY_TIMEOUT_MS; elapsed++)
    {
        intrStatus = Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW);
        if (((intrStatus & CY_ISOUART_INTR_MASTER_LOW_FRAME_RECEIVED)  != 0u) ||
            ((intrStatus & CY_ISOUART_INTR_MASTER_HIGH_FRAME_RECEIVED) != 0u))
        {
            Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_MASTER_LOW_FRAME_RECEIVED |
                                                       CY_ISOUART_INTR_MASTER_HIGH_FRAME_RECEIVED);
            Cy_SysLib_Delay(POST_FRAME_DELAY_MS);
            return;
        }
        Cy_SysLib_Delay(1u);
    }

    /* Timeout: No node reply received */
    CY_ASSERT(0);
}

/******************************************************************************
 * Function Name: WaitForReplyFrame
 ******************************************************************************
 * Summary:
 *   Wrapper for WaitForWriteCompletion. Used after a read command
 *   that stores data via Cy_ISOUART_ReadSramRow16 (single-frame read).
 *   For multi-read, use WaitForReadCompletion instead.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  void
 *
 *****************************************************************************/
static void WaitForReplyFrame(void)
{
    WaitForWriteCompletion();
}

/******************************************************************************
 * Function Name: WaitForReadCompletion
 ******************************************************************************
 * Summary:
 *   Waits for read command completion by polling.
 *   Phase 1: Waits for WRITE_COMPLETE (host has finished sending the command frame).
 *   Phase 2: Waits for SRAM_FULL (all read data stored in SRAM) with timeout.
 *   For multi-read, SRAM_FULL is asserted only after all frames from both
 *   base address A and base address B have been received.
 *   Asserts on timeout if no node reply is received.
 *
 *   The receiving I/F side depends on the topology:
 *   - MOT      => received by LOW I/F
 *   - MOB      => received by HIGH I/F
 *   - MOT_RING => received by HIGH I/F
 *   - MOB_RING => received by LOW I/F
 *
 * Parameters:
 *  none
 *
 * Return:
 *  void
 *
 *****************************************************************************/
static void WaitForReadCompletion(void)
{
    uint32_t intrStatus = 0u;

    /* Phase 1: Wait for WRITE_COMPLETE - host has finished sending the command frame */
    do
    {
        intrStatus = Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW);
    } while ((intrStatus & CY_ISOUART_INTR_WRITE_COMPLETE) == 0u);

    Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_WRITE_COMPLETE);

    /* Phase 2: Wait for SRAM_FULL (all multi-read data stored) with timeout.
     * Both LOW and HIGH SRAM_FULL are checked to support any topology. */
    for (uint32_t elapsed = 0u; elapsed < REPLY_TIMEOUT_MS; elapsed++)
    {
        intrStatus = Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW);
        if ((intrStatus & CY_ISOUART_INTR_MASTER_LOW_SRAM_FULL)  != 0u ||
            (intrStatus & CY_ISOUART_INTR_MASTER_HIGH_SRAM_FULL) != 0u)
        {
            Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_MASTER_LOW_SRAM_FULL |
                                                       CY_ISOUART_INTR_MASTER_HIGH_SRAM_FULL);
            Cy_SysLib_Delay(POST_FRAME_DELAY_MS);
            return;
        }
        Cy_SysLib_Delay(1u);
    }

    /* Timeout: No node reply received */
    CY_ASSERT(0);
}

/******************************************************************************
 * Function Name: Read_Multi_Sram_Raw
 ******************************************************************************
 * Summary:
 *   Reads all raw frames from host SRAM after a multi-read command.
 *   The frames are stored sequentially in SRAM:
 *     - Packets 0..(numOfAddrA-1): frames from base address A
 *     - Packets numOfAddrA..(numOfAddrA+numOfAddrB-1): frames from base address B
 *   Each frame contains addr, nodeId, data, and crc fields (raw mode).
 *
 * Parameters:
 *  iSide      - Interface side to read from (LOW for MOT, HIGH for MOB).
 *  rawFrameA  - Array to store frames from base address A.
 *  rawFrameB  - Array to store frames from base address B.
 *  numOfAddrA - Number of addresses read from base A.
 *  numOfAddrB - Number of addresses read from base B.
 *
 * Return:
 *  void
 *
 *****************************************************************************/
static void Read_Multi_Sram_Raw(cy_en_isouart_interface_side_t iSide,
                                cy_stc_isouart_raw_frame_t rawFrameA[],
                                cy_stc_isouart_raw_frame_t rawFrameB[],
                                uint32_t numOfAddrA,
                                uint32_t numOfAddrB)
{
    /* Read frames from base address A range (stored first in SRAM) */
    for (uint8_t i = 0; i < numOfAddrA; i++)
    {
        Cy_ISOUART_HostReadSramRaw(ISOUART_HOST_HW, iSide, i, &rawFrameA[i]);
    }
    /* Read frames from base address B range (stored after A frames in SRAM) */
    for (uint8_t i = 0; i < numOfAddrB; i++)
    {
        Cy_ISOUART_HostReadSramRaw(ISOUART_HOST_HW, iSide, numOfAddrA + i, &rawFrameB[i]);
    }
}

/* [] END OF FILE */
