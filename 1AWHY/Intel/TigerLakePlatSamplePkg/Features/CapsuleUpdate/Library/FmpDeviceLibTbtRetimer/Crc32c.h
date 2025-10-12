/**********************************************************************
 *
 * Filename:    crc.h
 *
 * Description: A header file describing the various CRC standards.
 *
 * Notes:
 *
 *
 * Copyright (c) 2000 by Michael Barr.  This software is placed into
 * the public domain and may be used for any purpose.  However, this
 * notice must not be changed or removed and no warranty is either
 * expressed or implied by its publication or distribution.
 **********************************************************************/

#ifndef _CRC_H
#define _CRC_H

#ifndef FALSE
   #define FALSE  0
#endif

#ifndef TRUE
   #define TRUE   !FALSE
#endif

typedef unsigned int CRC;

#define CRC_NAME           "CRC-32"
#define POLYNOMIAL         0x1EDC6F41 //asv 0x04C11DB7
#define INITIAL_REMAINDER  0xFFFFFFFF
#define FINAL_XOR_VALUE    0xFFFFFFFF
#define CHECK_VALUE        0xCBF43926

void  CrcInit( void );
CRC   CrcSlow( unsigned char const message[], int nBytes );
CRC   CrcFast( unsigned char const message[], int nBytes );

#endif /* _CRC_H */
