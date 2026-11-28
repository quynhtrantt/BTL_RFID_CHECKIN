/*
 * app_control.h
 *
 *  Created on: Nov 20, 2026
 *      Author: Quynh
 */

#ifndef M0_APP_APP_CONTROL_APP_CONTROL_H_
#define M0_APP_APP_CONTROL_APP_CONTROL_H_

void App_ControlInit(void);
void App_ControlTask(void);
void App_Control_FreeRtos(void *pvParameters);

#endif /* M0_APP_APP_CONTROL_APP_CONTROL_H_ */
