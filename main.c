#include <stdio.h>

#include "libimobiledevice.h"
#include "screenshotr.h"
#include "lockdown.h"

int main(){
    const char *version = libimobiledevice_version();
    printf("libimobiledevice: %s\n", version);

    int device_count = 69;
    idevice_info_t *devices = NULL;

    idevice_error_t error;
    error = idevice_get_device_list_extended(&devices, &device_count);
    if (error != IDEVICE_E_SUCCESS) {
        printf("device list err: %d\n", error); 
        return 1;
    }

    printf("devices found: %d\n", device_count);


    const char *udid = devices[0]->udid;
    printf("device id: %s\n", udid);

    idevice_t device = NULL;

    error = idevice_new_with_options(&device, udid, IDEVICE_LOOKUP_NETWORK);
    if (error != IDEVICE_E_SUCCESS) {
        printf("failed to create new device: %d\n", error); 
        return 1;
    }
    lockdownd_error_t lockdown_error;
    lockdownd_client_t lockdownd_client;

    lockdown_error = lockdownd_client_new_with_handshake(device, &lockdownd_client, "Iagos program");
    if (lockdown_error != LOCKDOWN_E_SUCCESS) {
        printf("failed to create lockdown client: %d\n", lockdown_error); 
        return 1;
    }

    lockdownd_service_descriptor_t lockdownd_service;
    lockdown_error = lockdownd_start_service(lockdownd_client, SCREENSHOTR_SERVICE_NAME, &lockdownd_service);

    if (lockdown_error != LOCKDOWN_E_SUCCESS) {
         printf("failed to start lockdown service: %d\n", lockdown_error); 
         return 1;
    }



    screenshotr_client_t screenshot_client;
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
            printf("Screenshot saved to %s\n", filename);
        } 
    }
    return 0;
}

