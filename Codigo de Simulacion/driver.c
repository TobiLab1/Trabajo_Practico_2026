#include "mylib.h"
#include "avr_api.h"
#include <util/atomic.h>

#define UMBRAL_SIN_STOCK  102   // ~10% de 1023 (0.5 V)
#define UMBRAL_NIVEL_BAJO 307   // ~30% de 1023 (1.5 V)

volatile unsigned int tiempo_restante = 0;
volatile int timer_activo = 0;

static void init_adc0(void) {

    DDRF &= ~(1 << PF0);
    PORTF &= ~(1 << PF0);

    ADMUX = (1 << REFS0);

    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
}

static uint16_t leer_adc0(void) {
    // Inicia una conversión simple
    ADCSRA |= (1 << ADSC);
    // Espera a que termine (ADSC vuelve a 0)
    while (ADCSRA & (1 << ADSC));
    // Devuelve el valor de 10 bits (0 a 1023)
    return ADC;
}

void init_driver(void) {
    // LEDs como salida (PA0: verde, PA1: amarillo, PA2: rojo)
    GpioInitStructure_AVR leds;
    leds.port = avr_GPIO_A;
    leds.modo = avr_GPIO_mode_Output;
    leds.pines = avr_GPIO_PIN_0 | avr_GPIO_PIN_1 | avr_GPIO_PIN_2;
    init_gpio(leds);

    // Sensor IR de mano (PB0) como entrada
    GpioInitStructure_AVR sensor_mano;
    sensor_mano.port = avr_GPIO_B;
    sensor_mano.modo = avr_GPIO_mode_Input;
    sensor_mano.pines = avr_GPIO_PIN_0;
    init_gpio(sensor_mano);

    // Bomba (PB1) como salida
    GpioInitStructure_AVR bomba;
    bomba.port = avr_GPIO_B;
    bomba.modo = avr_GPIO_mode_Output;
    bomba.pines = avr_GPIO_PIN_1;
    init_gpio(bomba);

    // Inicializa ADC0 (PF0) para el potenciómetro de nivel
    init_adc0();

    // Configura Timer0 como Systick de 1 ms
    SystickInitStructure_AVR systick;
    systick.timernumber = avr_TIM0;
    systick.time_ms = 1;
    systick.avr_systick_handler = driver_tick_1ms;
    init_Systick_timer(systick);

    sei();
}

// LEDs
void driver_led_verde_on(void)     { set_pin(avr_GPIOA_OUT, avr_GPIO_PIN_0); }
void driver_led_verde_off(void)    { clear_pin(avr_GPIOA_OUT, avr_GPIO_PIN_0); }

void driver_led_amarillo_on(void)  { set_pin(avr_GPIOA_OUT, avr_GPIO_PIN_1); }
void driver_led_amarillo_off(void) { clear_pin(avr_GPIOA_OUT, avr_GPIO_PIN_1); }

void driver_led_rojo_on(void)      { set_pin(avr_GPIOA_OUT, avr_GPIO_PIN_2); }
void driver_led_rojo_off(void)     { clear_pin(avr_GPIOA_OUT, avr_GPIO_PIN_2); }

// Sensores
int driver_mano_detectada(void) {
    return avr_GPIOB_IN_0;
}

int driver_nivel_ok(void) {
    return (leer_adc0() >= UMBRAL_SIN_STOCK);
}

int driver_nivel_bajo(void) {
    uint16_t nivel = leer_adc0();
    return (nivel >= UMBRAL_SIN_STOCK && nivel < UMBRAL_NIVEL_BAJO);
}

// Bomba
void driver_bomba_on(void)  { set_pin(avr_GPIOB_OUT, avr_GPIO_PIN_1); }
void driver_bomba_off(void) { clear_pin(avr_GPIOB_OUT, avr_GPIO_PIN_1); }
// Temporizadores
void driver_iniciar_timer(unsigned int ms) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        tiempo_restante = ms;
        timer_activo = 1;
    }
}

int driver_timer_termino(void) {
    int termino = 0;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (timer_activo && tiempo_restante == 0) {
            timer_activo = 0;
            termino = 1;
        }
    }
    return termino;
}

void driver_tick_1ms(void) {
    if (timer_activo && tiempo_restante > 0) {
        tiempo_restante--;
    }
}