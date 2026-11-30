#ifndef BSP_MCP_H
#define BSP_MCP_H

#include <stdint.h>
#include <stdbool.h>

bool BSP_MCP_PrepareEEPROM(void);
const char *BSP_MCP_ErrorText(void);
bool BSP_MCP_ReadEEPROM(uint8_t addr, uint8_t *data, uint16_t len);
bool BSP_MCP_WriteEEPROM(uint8_t addr, const uint8_t *data, uint16_t len);
bool BSP_MCP_ReadRTC(uint8_t reg, uint8_t *data, uint16_t len);
bool BSP_MCP_WriteRTC(uint8_t reg, const uint8_t *data, uint16_t len);
uint32_t BSP_MCP_GetTick(void);

#endif
