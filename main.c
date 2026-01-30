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
    printf("Available Commands\n - screenshot\n\nUSAGE: %s screenshot\n", program_name);
}

// Globals
idevice_t device = NULL;
lockdownd_client_t lockdownd_client = NULL;
lockdownd_service_descriptor_t lockdownd_service = NULL;
screenshotr_client_t screenshot_client = NULL;

// Screenshot Variables
char *imgdata;
uint64_t imgsize;
const char *filename = "screenshot.png";


void get_first_device() {
    int device_count = 0;
    idevice_info_t *devices = NULL;
    idevice_error_t error;

    error = idevice_get_device_list_extended(&devices, &device_count);
    if (error != IDEVICE_E_SUCCESS) {
        printf("ERROR: failed to get device: %d\n", error);
        idevice_device_list_extended_free(devices);
        exit(1);
    }

    error = idevice_new_with_options(&device, devices[0]->udid, IDEVICE_LOOKUP_USBMUX);

    idevice_device_list_extended_free(devices);

    if (error != IDEVICE_E_SUCCESS) {
        printf("ERROR: failed to create device: %d\n", error);
        exit(1);
    }
}

void init_lockdownd() {
    lockdownd_error_t lockdown_error;

    lockdown_error = lockdownd_client_new_with_handshake(device, &lockdownd_client, "Iagos program");
    if (lockdown_error != LOCKDOWN_E_SUCCESS) {
        if (lockdownd_client != NULL) lockdownd_client_free(lockdownd_client);
        printf("ERROR: failed to create lockdown client: %d\n", lockdown_error);
        exit(1);
    }

    lockdown_error = lockdownd_start_service(lockdownd_client, SCREENSHOTR_SERVICE_NAME, &lockdownd_service);
    if (lockdown_error != LOCKDOWN_E_SUCCESS) {
        if (lockdownd_service != NULL) lockdownd_service_descriptor_free(lockdownd_service);
        printf("ERROR: failed to start lockdown service: %d\n", lockdown_error);
        exit(1);
    }
}

void create_screenshot_client() {
    screenshotr_error_t screenshot_error;
    screenshot_error = screenshotr_client_new(device, lockdownd_service, &screenshot_client);
    if (screenshot_error != SCREENSHOTR_E_SUCCESS) {
        printf("ERROR: failed to create screenshot client: %d\n", screenshot_error);
        exit(1);
    }
}

void save_img_to_file(const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (f) {
        size_t written = fwrite(imgdata, 1, (size_t)imgsize, f);
        if (written == imgsize) {
            printf("INFO: Screenshot saved to %s\n", filename);
        } else {
            printf("ERROR: Written data does not match imgsize. written: %lu, imgsize: %lu\n", written, imgsize);
        }
    } else {
        printf("ERROR: Could not open file");
    }
    fclose(f);
}

void take_screenshot() {
    screenshotr_error_t take_screenshot_error;
    take_screenshot_error = screenshotr_take_screenshot(screenshot_client, &imgdata, &imgsize);
    if (take_screenshot_error != SCREENSHOTR_E_SUCCESS) {
        screenshotr_client_free(screenshot_client);
        printf("ERROR: failed to take screenshot: %d\n", take_screenshot_error);
        exit(1);
    }

    save_img_to_file(filename);
}

int main(int argc, char **argv){
    char *program_name = argv[0];
    if (argc != 2) {
        PRINT_CLI_HELP(program_name);
        exit(1);
    }

    char *raw_command = argv[1];
    CommandType command = get_command_type(raw_command);

    if (command != NOT_FOUND_CMD_CODE) {
        const char *version = libimobiledevice_version();
        printf("INFO: using libimobiledevice %s\n", version);
    }

    switch (command) {
        case SCREENSHOT_CMD_CODE:
            printf("INFO: Taking a screenshot\n");

            get_first_device();
            init_lockdownd();
            create_screenshot_client();
            take_screenshot();

            free(imgdata);
            idevice_free(device);
            lockdownd_client_free(lockdownd_client);
            lockdownd_service_descriptor_free(lockdownd_service);
            screenshotr_client_free(screenshot_client);
            break;
        case NOT_FOUND_CMD_CODE:
            printf("ERROR: Could not find command: %s\n", raw_command);
            PRINT_CLI_HELP(program_name);
    }
    return 0;
}

