#include "mylib.h"

// Actualiza los LEDs de nivel cuando hay stock (Verde = alto, Amarillo = bajo)
static void actualizar_leds_nivel(void) {
    driver_led_rojo_off();
    if (driver_nivel_bajo()) {
        driver_led_verde_off();
        driver_led_amarillo_on();
    } else {
        driver_led_amarillo_off();
        driver_led_verde_on();
    }
}

// Estado de inicio: inicializa sistema
estados_t f_inicio(void) {
    if (!driver_nivel_ok()) {
        driver_led_verde_off();
        driver_led_amarillo_off();
        driver_led_rojo_on();
        return SIN_STOCK;
    }

    actualizar_leds_nivel();
    return ESPERA;
}

// Estado de espera: aguarda deteccion de mano o falta de stock
estados_t f_espera(void) {
    if (!driver_nivel_ok()) {
        driver_led_verde_off();
        driver_led_amarillo_off();
        driver_led_rojo_on();
        return SIN_STOCK;
    }

    actualizar_leds_nivel();

    if (driver_mano_detectada()) {
        driver_bomba_on();
        driver_iniciar_timer(600);
        return DISPENSA;
    }

    return ESPERA;
}

// Estado de dispensado: bomba activa hasta que se cumpla el tiempo
estados_t f_dispensa(void) {
    if (driver_nivel_ok()) {
        actualizar_leds_nivel();
    }

    if (driver_timer_termino()) {
        driver_bomba_off();
        driver_iniciar_timer(1500);
        return ESPERA_RETIRO;
    }

    return DISPENSA;
}

// Estado Cooldown: espera tiempo minimo antes de permitir nuevo dispensado
estados_t f_espera_retiro(void) {
    if (!driver_nivel_ok()) {
        driver_led_verde_off();
        driver_led_amarillo_off();
        driver_led_rojo_on();
        return SIN_STOCK;
    }

    actualizar_leds_nivel();

    if (driver_timer_termino()) {
        return ESPERA;
    }

    return ESPERA_RETIRO;
}

// Estado sin stock: espera hasta que se recargue el tanque
estados_t f_sin_stock(void) {
    if (!driver_nivel_ok()) {
        return SIN_STOCK;
    }

    actualizar_leds_nivel();
    return ESPERA;
}