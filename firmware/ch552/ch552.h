#pragma once

#include <stdint.h>

// Clock
__sfr __at(0xA1) SAFE_MOD;
__sfr __at(0xB9) CLOCK_CFG;
#define MASK_SYS_CK_SEL 0x07
#define SYS_CK_12MHZ 0x04

// Interrupts
__sfr __at(0xA8) IE;
__sbit __at(0xAF) EA;
__sbit __at(0xA9) ET0;
#define INT_NO_TMR0 1

// Timer 0
__sbit __at(0x8C) TR0;
__sfr __at(0x89) TMOD;
__sfr __at(0x8A) TL0;
__sfr __at(0x8C) TH0;

// GPIO
__sbit __at(0x94) P1_4;
__sbit __at(0x95) P1_5;
__sfr __at(0x92) P1_MOD_OC;
__sfr __at(0x93) P1_DIR_PU;

// USB device
__sfr __at(0xD1) UDEV_CTRL;
#define bUD_PD_DIS 0x80
#define bUD_LOW_SPEED 0x04
#define bUD_PORT_EN 0x01

__sfr __at(0xD2) UEP1_CTRL;
__sfr __at(0xD3) UEP1_T_LEN;
__sfr __at(0xD8) USB_INT_FG;
__sbit __at(0xD8) UIF_BUS_RST;
__sbit __at(0xD9) UIF_TRANSFER;
__sbit __at(0xDA) UIF_SUSPEND;
__sfr __at(0xD9) USB_INT_ST;
#define MASK_UIS_TOKEN 0x30
#define MASK_UIS_ENDP 0x0F
#define UIS_TOKEN_IN 0x20
#define UIS_TOKEN_SETUP 0x30
__sfr __at(0xDA) USB_MIS_ST;
#define bUMS_SUSPEND 0x04
__sfr __at(0xDB) USB_RX_LEN;
__sfr __at(0xDC) UEP0_CTRL;
__sfr __at(0xDD) UEP0_T_LEN;
__sfr __at(0xE2) USB_CTRL;
#define bUC_DEV_PU_EN 0x20
#define bUC_INT_BUSY 0x08
#define bUC_RESET_SIE 0x04
#define bUC_CLR_ALL 0x02
#define bUC_DMA_EN 0x01
__sfr __at(0xE3) USB_DEV_AD;
__sfr __at(0xEA) UEP4_1_MOD;
#define bUEP1_TX_EN 0x40
__sfr __at(0xEC) UEP0_DMA_L;
__sfr __at(0xED) UEP0_DMA_H;
__sfr __at(0xEE) UEP1_DMA_L;
__sfr __at(0xEF) UEP1_DMA_H;

// UEPn_CTRL bits
#define bUEP_R_TOG 0x80
#define bUEP_T_TOG 0x40
#define bUEP_AUTO_TOG 0x10
#define UEP_R_RES_ACK 0x00
#define UEP_R_RES_STALL 0x0C
#define MASK_UEP_T_RES 0x03
#define UEP_T_RES_ACK 0x00
#define UEP_T_RES_NAK 0x02
#define UEP_T_RES_STALL 0x03
