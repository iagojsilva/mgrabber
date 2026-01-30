#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libimobiledevice.h"
#include "screenshotr.h"
#include "lockdown.h"


typedef enum {
    NOT_FOUND_CMD_CODE,
    SCREENSHOT_CMD_CODE
} CommandType;

const char *SCREENSHOT_CMD = "screenshot";

CommandType get_command_type(char *command) {
    if (strcmp(command, SCREENSHOT_CMD) == 0) return SCREENSHOT_CMD_CODE;
    return NOT_FOUND_CMD_CODE;
}

void PRINT_CLI_HELP(char *program_name) {
    printf("ERROR: Expected at least one command\nAvailable Commands\n - screenshot\n\nUSAGE: %s screenshot\n", program_name);
}


void get_first_device(idevice_t *device) {
    int device_count = 0;
    idevice_info_t *devices = NULL;
    idevice_error_t error;

    error = idevice_get_device_list_extended(&devices, &device_count);
    if (error != IDEVICE_E_SUCCESS) {
        printf("ERROR: failed to get device: %d\n", error);
        idevice_device_list_extended_free(devices);
        exit(1);
    }

    error = idevice_new_with_options(device, devices[0]->udid, IDEVICE_LOOKUP_USBMUX);

    idevice_device_list_extended_free(devices);

    if (error != IDEVICE_E_SUCCESS) {
        printf("ERROR: failed to create device: %d\n", error);
        exit(1);
    }

}

int main(int argc, char **argv){
    if (argc != 2) {
        char *program_name = argv[0];
        PRINT_CLI_HELP(program_name);
        exit(1);
    }

    const char *version = libimobiledevice_version();
    printf("INFO: using libimobiledevice %s\n", version);

   char *raw_command = "screenshot";
   CommandType command = get_command_type(raw_command);

   switch (command) {
       case SCREENSHOT_CMD_CODE:
           printf("INFO: Taking a screenshot\n");
           break;
       case NOT_FOUND_CMD_CODE:
           printf("ERROR: Could not find command\n");
   }

    idevice_t device = NULL;
    get_first_device(&device);

    lockdownd_error_t lockdown_error;
    lockdownd_client_t lockdownd_client = NULL;

    lockdown_error = lockdownd_client_new_with_handshake(device, &lockdownd_client, "Iagos program");
    if (lockdown_error != LOCKDOWN_E_SUCCESS) {
        printf("failed to create lockdown client: %d\n", lockdown_error); 
        return 1;
    }

    lockdownd_service_descriptor_t lockdownd_service = NULL;
    lockdown_error = lockdownd_start_service(lockdownd_client, SCREENSHOTR_SERVICE_NAME, &lockdownd_service);

    if (lockdown_error != LOCKDOWN_E_SUCCESS) {
         printf("failed to start lockdown service: %d\n", lockdown_error); 
         return 1;
    }

    screenshotr_client_t screenshot_client = NULL;
    screenshotr_error_t screenshot_error;
    screenshot_error = screenshotr_client_new(device, lockdownd_service, &screenshot_client);
    if (screenshot_error != SCREENSHOTR_E_SUCCESS) {
        printf("failed to create screenshot client: %d\n", screenshot_error); 
        return 1;
    }

    char *imgdata = NULL;
    uint64_t imgsize = 69;
    screenshot_error = screenshotr_take_screenshot(screenshot_client, &imgdata, &imgsize);
    if (screenshot_error != SCREENSHOTR_E_SUCCESS) {
        printf("failed to take screenshot: %d\n", screenshot_error); 
        return 1;
    }
    const char *filename = "screenshot.png";
    FILE *f = fopen(filename, "wb");
    if (f) {
        if (fwrite(imgdata, 1, (size_t)imgsize, f) == (size_t)imgsize) {
            printf("INFO: Screenshot saved to %s\n", filename);
        } 
    }
    return 0;
}

