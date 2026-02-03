
// LCD I/O Registers

#define DISPCNT     0x0000 //  2    R/W   LCD Control
#define UND0        0x0002 //  2    R/W   Undocumented - Green Swap
#define DISPSTAT    0x0004 //  2    R/W   General LCD Status (STAT,LYC)
#define VCOUNT      0x0006 //  2    R     Vertical Counter (LY)
#define BG0CNT      0x0008 //  2    R/W   BG0 Control
#define BG1CNT      0x000A //  2    R/W   BG1 Control
#define BG2CNT      0x000C //  2    R/W   BG2 Control
#define BG3CNT      0x000E //  2    R/W   BG3 Control
#define BG0HOFS     0x0010 //  2    W     BG0 X-Offset
#define BG0VOFS     0x0012 //  2    W     BG0 Y-Offset
#define BG1HOFS     0x0014 //  2    W     BG1 X-Offset
#define BG1VOFS     0x0016 //  2    W     BG1 Y-Offset
#define BG2HOFS     0x0018 //  2    W     BG2 X-Offset
#define BG2VOFS     0x001A //  2    W     BG2 Y-Offset
#define BG3HOFS     0x001C //  2    W     BG3 X-Offset
#define BG3VOFS     0x001E //  2    W     BG3 Y-Offset
#define BG2PA       0x0020 //  2    W     BG2 Rotation/Scaling Parameter A (dx)
#define BG2PB       0x0022 //  2    W     BG2 Rotation/Scaling Parameter B (dmx)
#define BG2PC       0x0024 //  2    W     BG2 Rotation/Scaling Parameter C (dy)
#define BG2PD       0x0026 //  2    W     BG2 Rotation/Scaling Parameter D (dmy)
#define BG2X        0x0028 //  4    W     BG2 Reference Point X-Coordinate
#define BG2Y        0x002C //  4    W     BG2 Reference Point Y-Coordinate
#define BG3PA       0x0030 //  2    W     BG3 Rotation/Scaling Parameter A (dx)
#define BG3PB       0x0032 //  2    W     BG3 Rotation/Scaling Parameter B (dmx)
#define BG3PC       0x0034 //  2    W     BG3 Rotation/Scaling Parameter C (dy)
#define BG3PD       0x0036 //  2    W     BG3 Rotation/Scaling Parameter D (dmy)
#define BG3X        0x0038 //  4    W     BG3 Reference Point X-Coordinate
#define BG3Y        0x003C //  4    W     BG3 Reference Point Y-Coordinate
#define WIN0H       0x0040 //  2    W     Window 0 Horizontal Dimensions
#define WIN1H       0x0042 //  2    W     Window 1 Horizontal Dimensions
#define WIN0V       0x0044 //  2    W     Window 0 Vertical Dimensions
#define WIN1V       0x0046 //  2    W     Window 1 Vertical Dimensions
#define WININ       0x0048 //  2    R/W   Inside of Window 0 and 1
#define WINOUT      0x004A //  2    R/W   Inside of OBJ Window & Outside of Windows
#define MOSAIC      0x004C //  2    W     Mosaic Size
//      -           0x004E //       -     Not used
#define BLDCNT      0x0050 //  2    R/W   Color Special Effects Selection
#define BLDALPHA    0x0052 //  2    R/W   Alpha Blending Coefficients
#define BLDY        0x0054 //  2    W     Brightness (Fade-In/Out) Coefficient
//      -           0x0056 //       -     Not used

// Sound Registers

#define SOUND1CNT_L 0x0060 //  2    R/W   Channel 1 Sweep register       (NR10)
#define SOUND1CNT_H 0x0062 //  2    R/W   Channel 1 Duty/Length/Envelope (NR11, NR12)
#define SOUND1CNT_X 0x0064 //  2    R/W   Channel 1 Frequency/Control    (NR13, NR14)
//      -           0x0066 //       -     Not used
#define SOUND2CNT_L 0x0068 //  2    R/W   Channel 2 Duty/Length/Envelope (NR21, NR22)
//      -           0x006A //       -     Not used
#define SOUND2CNT_H 0x006C //  2    R/W   Channel 2 Frequency/Control    (NR23, NR24)
//      -           0x006E //       -     Not used
#define SOUND3CNT_L 0x0070 //  2    R/W   Channel 3 Stop/Wave RAM select (NR30)
#define SOUND3CNT_H 0x0072 //  2    R/W   Channel 3 Length/Volume        (NR31, NR32)
#define SOUND3CNT_X 0x0074 //  2    R/W   Channel 3 Frequency/Control    (NR33, NR34)
//      -           0x0076 //       -     Not used
#define SOUND4CNT_L 0x0078 //  2    R/W   Channel 4 Length/Envelope      (NR41, NR42)
//      -           0x007A //       -     Not used
#define SOUND4CNT_H 0x007C //  2    R/W   Channel 4 Frequency/Control    (NR43, NR44)
//      -           0x007E //       -     Not used
#define SOUNDCNT_L  0x0080 //  2    R/W   Control Stereo/Volume/Enable   (NR50, NR51)
#define SOUNDCNT_H  0x0082 //  2    R/W   Control Mixing/DMA Control
#define SOUNDCNT_X  0x0084 //  2    R/W   Control Sound on/off           (NR52)
//      -           0x0086 //       -     Not used
#define SOUNDBIAS   0x0088 //  2    BIOS  Sound PWM Control
//      -           0x008A //       -     Not used
#define WAVE_RAM    0x0090 // 10h   R/W   Channel 3 Wave Pattern RAM (2 banks!!)
#define FIFO_A      0x00A0 //  4    W     Channel A FIFO, Data 0-3
#define FIFO_B      0x00A4 //  4    W     Channel B FIFO, Data 0-3
//      -           0x00A8 //       -     Not used

// DMA Transfer Channels

#define DMA0SAD     0x00B0 //  4    W     DMA 0 Source Address
#define DMA0DAD     0x00B4 //  4    W     DMA 0 Destination Address
#define DMA0CNT_L   0x00B8 //  2    W     DMA 0 Word Count
#define DMA0CNT_H   0x00BA //  2    R/W   DMA 0 Control
#define DMA1SAD     0x00BC //  4    W     DMA 1 Source Address
#define DMA1DAD     0x00C0 //  4    W     DMA 1 Destination Address
#define DMA1CNT_L   0x00C4 //  2    W     DMA 1 Word Count
#define DMA1CNT_H   0x00C6 //  2    R/W   DMA 1 Control
#define DMA2SAD     0x00C8 //  4    W     DMA 2 Source Address
#define DMA2DAD     0x00CC //  4    W     DMA 2 Destination Address
#define DMA2CNT_L   0x00D0 //  2    W     DMA 2 Word Count
#define DMA2CNT_H   0x00D2 //  2    R/W   DMA 2 Control
#define DMA3SAD     0x00D4 //  4    W     DMA 3 Source Address
#define DMA3DAD     0x00D8 //  4    W     DMA 3 Destination Address
#define DMA3CNT_L   0x00DC //  2    W     DMA 3 Word Count
#define DMA3CNT_H   0x00DE //  2    R/W   DMA 3 Control
//      -           0x00E0 //       -     Not used

// Timer Registers

#define TM0CNT_L    0x0100 //  2    R/W   Timer 0 Counter/Reload
#define TM0CNT_H    0x0102 //  2    R/W   Timer 0 Control
#define TM1CNT_L    0x0104 //  2    R/W   Timer 1 Counter/Reload
#define TM1CNT_H    0x0106 //  2    R/W   Timer 1 Control
#define TM2CNT_L    0x0108 //  2    R/W   Timer 2 Counter/Reload
#define TM2CNT_H    0x010A //  2    R/W   Timer 2 Control
#define TM3CNT_L    0x010C //  2    R/W   Timer 3 Counter/Reload
#define TM3CNT_H    0x010E //  2    R/W   Timer 3 Control
//      -           0x0110 //       -     Not used

// Serial Communication (1)

#define SIODATA32   0x0120 //  4    R/W   SIO Data (Normal-32bit Mode; shared with below)
#define SIOMULTI0   0x0120 //  2    R/W   SIO Data 0 (Parent)    (Multi-Player Mode)
#define SIOMULTI1   0x0122 //  2    R/W   SIO Data 1 (1st Child) (Multi-Player Mode)
#define SIOMULTI2   0x0124 //  2    R/W   SIO Data 2 (2nd Child) (Multi-Player Mode)
#define SIOMULTI3   0x0126 //  2    R/W   SIO Data 3 (3rd Child) (Multi-Player Mode)
#define SIOCNT      0x0128 //  2    R/W   SIO Control Register
#define SIOMLT_SEND 0x012A //  2    R/W   SIO Data (Local of MultiPlayer; shared below)
#define SIODATA8    0x012A //  2    R/W   SIO Data (Normal-8bit and UART Mode)
//      -           0x012C //       -     Not used

// Keypad Input

#define KEYINPUT    0x0130 //  2    R     Key Status
#define KEYCNT      0x0132 //  2    R/W   Key Interrupt Control

// Serial Communication (2)

#define RCNT        0x0134 //  2    R/W   SIO Mode Select/General Purpose Data
//                  0x0136 //       -     Ancient - Infrared Register (Prototypes only)
//      -           0x0138 //       -     Not used
#define JOYCNT      0x0140 //  2    R/W   SIO JOY Bus Control
//      -           0x0142 //       -     Not used
#define JOY_RECV    0x0150 //  4    R/W   SIO JOY Bus Receive Data
#define JOY_TRANS   0x0154 //  4    R/W   SIO JOY Bus Transmit Data
#define JOYSTAT     0x0158 //  2    R/?   SIO JOY Bus Receive Status
//      -           0x015A //       -     Not used

// Interrupt, Waitstate, and Power-Down Control

#define IE          0x0200 //  2    R/W   Interrupt Enable Register
#define IF          0x0202 //  2    R/W   Interrupt Request Flags / IRQ Acknowledge
#define WAITCNT     0x0204 //  2    R/W   Game Pak Waitstate Control
//      -           0x0206 //       -     Not used
#define IME         0x0208 //  2    R/W   Interrupt Master Enable Register
//      -           0x020A //       -     Not used
#define POSTFLG     0x0300 //  1    R/W   Undocumented - Post Boot Flag
#define HALTCNT     0x0301 //  1    W     Undocumented - Power Down Control
//      -           0x0302 //       -     Not used
#define UND1        0x0410 //  ?    ?     Undocumented - Purpose Unknown / Bug ??? 0FFh
//      -           0x0411 //       -     Not used
#define UND2        0x0800 //  4    R/W   Undocumented - Internal Memory Control (R/W) (repeated each 64K)
//      -           0x0804 //       -     Not used
