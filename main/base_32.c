#include <stdio.h>
#include <string.h> 

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "freertos/queue.h"
#include "driver/gpio.h"

#define BUF_SIZE 128
#define BUILD_IN_LED GPIO_NUM_2
#define TURN_ON_LED_COMMAND 'u'
#define TURN_OFF_LED_COMMAND 'd'

static QueueHandle_t queue;

void blinkTask(void* args);
void serialCommunicationTask(void* args);
void heartBeatHandler(TimerHandle_t xTimer);

void app_main(void)
{
    printf("Starting system initialization\n");

    printf("Initializing peripherials\n");
    gpio_set_direction(BUILD_IN_LED, GPIO_MODE_OUTPUT);
    printf("Peripherials initialized\n");

    printf("Initializing tasks\n");
    queue = xQueueCreate(10, sizeof(char));
    xTaskCreate(blinkTask, "toggle LED taks", 1024, NULL, 1, NULL);
    xTaskCreate(serialCommunicationTask, "serial communication", 1024 * 2, NULL, 1, NULL);
    printf("Task initialized\n");

    printf("Initializing timers\n");
    TimerHandle_t handle = xTimerCreate("heartbeat timer", pdMS_TO_TICKS(10000), pdTRUE, NULL, heartBeatHandler);
    xTimerStart(handle, 0);
    printf("Timers initialized\n");

    printf("System initialization finished\n");
}

void blinkTask(void* args) {
    bool status = true;
    while (true) {
        if (status) {
            gpio_set_level(BUILD_IN_LED, true);
            vTaskDelay(pdMS_TO_TICKS(500));
            gpio_set_level(BUILD_IN_LED, false);
            vTaskDelay(pdMS_TO_TICKS(500));
        } else {
            vTaskDelay(pdMS_TO_TICKS(portTICK_PERIOD_MS));
        }
        char instruction;
        if(xQueueReceive(queue, &instruction, 0)) {
            if (instruction == TURN_ON_LED_COMMAND) {
                status = true;
            } else if (instruction == TURN_OFF_LED_COMMAND) {
                status = false;
            }
        }
    }
}

void serialCommunicationTask(void* args) {
    char buffer[BUF_SIZE];
    printf("Enter command; available commands: 'ledon', 'ledoff'\n");
    while (true) {
        if (fgets(buffer, BUF_SIZE, stdin) != NULL) {
            buffer[strcspn(buffer, "\r\n")] = 0;
            buffer[strcspn(buffer, "\n")] = 0;
            if (strcmp(buffer, "ledon") == 0) {
                printf("Accepted command 'ledon', turning on led\n");
                char instruction = TURN_ON_LED_COMMAND;
                xQueueSend(queue, &instruction, 0);
            } else if (strcmp(buffer, "ledoff") == 0) {
                printf("Accepted command 'ledoff', turning on led\n");
                char instruction = TURN_OFF_LED_COMMAND;
                xQueueSend(queue, &instruction, 0);
            } else if (strcmp(buffer, "") == 0) {
                // no command present; skip
            } else {
                printf("Invalid command; available commands: 'ledon', 'ledoff'\n");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(portTICK_PERIOD_MS));
    }
}

void heartBeatHandler(TimerHandle_t xTimer) {
    printf("Heart beat...\n");
}