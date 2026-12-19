/* EeHw.h
 * Low-level hardware-dependent functions to read and write EEPROM
 */

#ifndef EE_HW_H
#define EE_HW_H

#include <stdint.h>

#define EE_CLEAR_VALUE 0xFF

/// the type of the EE address can be changed to suit EE size
typedef uint16_t eeAddress_t;


void eeInit(void);
void eeClear(void);

void eeWriteUint8(const eeAddress_t eeAddress,
                  const uint8_t eeData);
void eeWriteUint16(const eeAddress_t eeAddress,
                   const uint16_t eeData);
void eeWriteUint8Array(const eeAddress_t startAddress,
                       const uint8_t *eeData,
                       const uint16_t numBytes);

uint8_t eeReadUint8(const eeAddress_t eeAddress);
uint16_t eeReadUint16(const eeAddress_t eeAddress);
void eeReadUint8Array(const eeAddress_t startAddress,
                      uint8_t *buffer,
                      const uint16_t numBytes);
void eeReadPage(const uint16_t page,
                uint8_t *buffer);

eeAddress_t eeGetPageSize(void);
eeAddress_t eeGetSize(void);

/* FIXME: move the following to the hw src/header:
#include "stm32f030xc.h" // provides FLASH_BANK1_END

#define FLASH_END_ADDR                  (FLASH_BANK1_END)
#define FIRMWARE_MAJOR_VERSION_ADDR     (FLASH_END_ADDR)
#define FIRMWARE_MINOR_VERSION_ADDR     (FIRMWARE_MAJOR_VERSION_ADDR - 1)

/FIXME
*/

uint8_t eeGetMajorFirmwareVersion();
uint8_t eeGetMinorFirmwareVersion();

// NOTE: this is only used for testing, replaced with a dummy on target hardware
// TODO: replace with testInclude/assert.h
void assertEeAddressExists(const uint16_t eeAddress);

#endif
