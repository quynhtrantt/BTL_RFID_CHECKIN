#include "bsp_eeprom24c04.h"
#include "driver_mcp79410.h"

bool BSP_MCP_PrepareEEPROM(void) {
    return Driver_MCP_PrepareEEPROM();
}

const char *BSP_MCP_ErrorText(void) {
    return Driver_MCP_ErrorText();
}

bool BSP_MCP_ReadEEPROM(uint8_t addr, uint8_t *data, uint16_t len) {
    return Driver_MCP_ReadEEPROM(addr, data, len);
}

bool BSP_MCP_WriteEEPROM(uint8_t addr, const uint8_t *data, uint16_t len) {
    return Driver_MCP_WriteEEPROM(addr, data, len);
}

bool BSP_MCP_ReadRTC(uint8_t reg, uint8_t *data, uint16_t len) {
    return Driver_MCP_ReadRTC(reg, data, len);
}

bool BSP_MCP_WriteRTC(uint8_t reg, const uint8_t *data, uint16_t len) {
    return Driver_MCP_WriteRTC(reg, data, len);
}

uint32_t BSP_MCP_GetTick(void) {
    return Driver_MCP_GetTick();
}
