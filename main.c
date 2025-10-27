#include <zephyr/kernel.h>
#include <math.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>
#include <zephyr/display/mb_display.h>

#define ACCEL_NODE DT_ALIAS(accel0)
#define DEG2RAD (M_PI / 180.0)

static const struct device *const accel = DEVICE_DT_GET(ACCEL_NODE);
struct sensor_value ax, ay, az;
double Ax, Ay, Az, Ax2, Ay2, Az2;
int rc=0;

struct mb_display* disp;

// Imágenes (necesitas crear las 10)
// 0: Up, 1: Down, 2-9: flechas cada 45°
static const struct mb_image multi_imag[] = {
    // Up
    MB_IMAGE({0,0,0,0,0},{0,0,1,0,0},{0,1,1,1,0},{0,0,1,0,0},{0,0,0,0,0}),
    // Down
    MB_IMAGE({1,0,0,0,1},{0,1,0,1,0},{0,0,1,0,0},{0,1,0,1,0},{1,0,0,0,1}),
    // Arrow 0 deg (right)
    MB_IMAGE({0,0,1,0,0},{0,0,0,1,0},{1,1,1,1,1},{0,0,0,1,0},{0,0,1,0,0}),
    // Arrow 45 deg (down-right)
    MB_IMAGE({1,1,1,1,1},{0,0,0,1,1},{0,0,1,0,1},{0,1,0,0,1},{1,0,0,0,1}),
    // Arrow 90 deg (down)
    MB_IMAGE({0,0,1,0,0},{0,1,1,1,0},{1,0,1,0,1},{0,0,1,0,0},{0,0,1,0,0}),
    // Arrow 135 deg (down-left)
    MB_IMAGE({1,1,1,1,1},{1,1,0,0,0},{1,0,1,0,0},{1,0,0,1,0},{1,0,0,0,1}),
    // Arrow 180 deg (left)
    MB_IMAGE({0,0,1,0,0},{0,1,0,0,0},{1,1,1,1,1},{0,1,0,0,0},{0,0,1,0,0}),
    // Arrow 225 deg (up-left)
    MB_IMAGE({1,0,0,0,1},{1,0,0,1,0},{1,0,1,0,0},{1,1,0,0,0},{1,1,1,1,1}),
    // Arrow 270 deg (up)
    MB_IMAGE({0,0,1,0,0},{0,0,1,0,0},{1,0,1,0,1},{0,1,1,1,0},{0,0,1,0,0}),
    // Arrow 315 deg (up-right)
    MB_IMAGE({1,0,0,0,1},{0,1,0,0,1},{0,0,1,0,1},{0,0,0,1,1},{1,1,1,1,1}),
};

int get_arrow_index(double angle_deg) {
    // Angulo entre -180 y 180 grados.
    // Mapeo:
    // 0:  -22.5° a 22.5°     (derecha)
    // 1:  22.5°  a 67.5°     (down-right)
    // 2:  67.5°  a 112.5°    (down)
    // 3:  112.5° a 157.5°    (down-left)
    // 4:  157.5° a 180° o -180° a -157.5° (left)
    // 5:  -157.5° a -112.5°  (up-left)
    // 6:  -112.5° a -67.5°   (up)
    // 7:  -67.5° a -22.5°    (up-right)
    if ((angle_deg > -22.5) && (angle_deg <= 22.5)) return 2; // right
    else if ((angle_deg > 22.5) && (angle_deg <= 67.5)) return 3; // down-right
    else if ((angle_deg > 67.5) && (angle_deg <= 112.5)) return 4; // down
    else if ((angle_deg > 112.5) && (angle_deg <= 157.5)) return 5; // down-left
    else if ((angle_deg > 157.5) || (angle_deg <= -157.5)) return 6; // left
    else if ((angle_deg > -157.5) && (angle_deg <= -112.5)) return 7; // up-left
    else if ((angle_deg > -112.5) && (angle_deg <= -67.5)) return 8; // up
    else return 9; // up-right
}

int main(void)
{
    disp = mb_display_get();
    if (!device_is_ready(accel)) printk("Acelerometro fuera de servicio :( \n");

    while (1)
    {
        rc = sensor_sample_fetch(accel);

        if (rc != 0)
        {
            printk("No se pudo leer :( \n");
            goto end;
        }
        rc = sensor_channel_get(accel, SENSOR_CHAN_ACCEL_X, &ax);
        if (rc == 0)
        {
            rc = sensor_channel_get(accel, SENSOR_CHAN_ACCEL_Y, &ay);
        }
        if (rc == 0)
        {
            rc = sensor_channel_get(accel, SENSOR_CHAN_ACCEL_Z, &az);
        }

        if (rc != 0)
        {
            printk("No se pudo leer :( \n");
            goto end;
        }

        Ax2 = ax.val2;
        Ax = ax.val1 + (Ax2 / 1000000);
        Ay2 = ay.val2;
        Ay = ay.val1 + (Ay2 / 1000000);
        Az2 = az.val2;
        Az = az.val1 + (Az2 / 1000000);

        // Estado arriba/abajo:
        if (Az > 8) {
            mb_display_image(disp, MB_DISPLAY_MODE_SINGLE, 500, &multi_imag[0], 1); // Up
        }
        else if (Az < -8) {
            mb_display_image(disp, MB_DISPLAY_MODE_SINGLE, 500, &multi_imag[1], 1); // Down
        }
        else {
            // Ángulo horizontal X/Y
            double angle = atan2(Ay, Ax) * 180.0 / 3.1416; // grados
            int idxImage = get_arrow_index(angle);
            mb_display_image(disp, MB_DISPLAY_MODE_SINGLE, 500, &multi_imag[idxImage], 1);
        }
        end:
        k_msleep(500);
    }
    return 0;
}


