// Bibliotecas
#include <stdint.h>

/*
    Proyecto final Sistemas operativos 2026
        Simulacion de sistema de equipo medico
        Integrates
        Arturo Emilio Gomez Ake - Lecturas ADC
        Diana Lorerei Maldona Cuevas - Display LCD
        Luis Antonio Uc Enriquez - Display Max7219
        Julian Adrian Viana Palomo - Estructura
*/

// FreeRTOS
#include "FreeRTOS.h"
#include "task.h"

// LIB
#include <libopencm3/cm3/nvic.h>    // interrupciones
#include <libopencm3/stm32/spi.h>   // serial peripheral interface
#include <libopencm3/stm32/rcc.h>   // reset and clock control
#include <libopencm3/stm32/gpio.h>  // gpio config
#include <libopencm3/stm32/adc.h>   // adc
#include <libopencm3/stm32/timer.h> // timers

// my-common-code
#include "my-common-code/delay.h"
#include "my-common-code/lcd.h"
#include "my-common-code/max7219.h"
#include "my-common-code/vrms.h"


/*  
    --- Crocquis de la ubicacion de logicas ----

        ADC -> programado en este archivo (primeros protipos - por ahi de linea 150*) 
        Alarma -> esta ubiando en este archivo (ln 300*) *ln -> linea :D*
        MAX -> todo en max7219.c (libreria hecha en clases  (semi <.<) (tarea en este codigo ln 400*) )
        LCD -> todo en lcd.c (tareas en este codigo ln 413*)

        main-> ln 467*

        *recuerden que las ln pueden cambiar <.< pero se entienden por donde estaban*
        *NO ACEPTO FUNAS *  >.> DIANA

*/


// defines
#define NUM_MUESTRAS 64

// tiempos
#define ANTIRREBOTE_MS  30
#define BUZZER_PERIODO  5000
#define BUZZER_DURACION 200
#define MSG_PERIODO     2000
#define ALERTA_MS       15000

#define ms_1  1
#define ms_10 10

#define S_2  2000
#define S_5  5000
#define S_15 15000

//banderas cambios

#define NOTIF_CAMBIO_ESTADO 0
#define NOTIF_VRMS_CERO     1



//puntero freertos
/*
    interamente en freertos es un puntero void* algo que definen como task control block - TCB
    defino en NULL pdebido a que vamos a hacer uso de una tarea por lo que aun no esta activa

    digamos que es un indentificador de tareas
*/
TaskHandle_t tarea_adc = NULL;
TaskHandle_t rmsHandle = NULL;
TaskHandle_t bateriaHandle = NULL;
TaskHandle_t displayLCDHandle = NULL;
TaskHandle_t displayMAXrmsHandle = NULL;

// variables globales

uint8_t canales[] = {ADC_CHANNEL0};
uint16_t muestras_adc[NUM_MUESTRAS] = { };

/*MANEJADORES DE ESTADOS AQUI*/
uint8_t modo_bateria = 0;   //estado incial de la logixa de los estados
uint8_t estado_anterior = 1;
/* FIN ESTADOS*/


uint32_t VRMS_data = 0;
uint32_t t_ultimo_cambio = 0;



// prototipos

void setup(void);               //prototipo donde se inciializa todo
                                /* NADA EN MAIN salvo rapidez :)*/


void configurar_adc(void);
void configurar_timer(void);
void config_alarma(void);
void configurar_spi(void);

void mostrar_normal(void);
void mostrar_alerta(void);
void tareas_display(void);



// FreeRTOS-P

void tarea_Alarma(void *args);
void tarea_LCD(void *args);
void tarea_ADC(void *pvParameters); //podriamos dejarlo en *args
void CalcularRMS_task(void *args);
void MostrarMax7219_task(void *args);

// logica
void setup(void) {

    rcc_clock_setup_pll(&rcc_hse_configs[RCC_CLOCK_HSE8_72MHZ]);  //reloj de todo a 72 MHZ

    rcc_periph_clock_enable(RCC_GPIOB); //  <.<

    gpio_set_mode(GPIOB,
                  GPIO_MODE_OUTPUT_2_MHZ,
                  GPIO_CNF_OUTPUT_PUSHPULL,
                  GPIO5);   // <.< X2


    gpio_set(GPIOB, GPIO5); //NO RECUERDO DE QUE ERA EL PIN 5?
                            //lcd?

    configurar_adc();
    config_alarma();
    configurar_spi();
    configurar_timer();

    max7219_init(SPI1, INTENSIDAD_5_32, DECODIFICAR_DIGITOS_8, DIGITOS_8); 


    /*MEJORAR*/
    lcd_gpio_init(); //podriamos limpiar lcd? o 

    max7219_limpiar(SPI1);
}

void configurar_adc(void) {

    /*Configuracion del ADC*/
    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_ADC1); //fin enables


    gpio_set_mode(GPIOA, GPIO_MODE_INPUT, GPIO_CNF_INPUT_ANALOG, GPIO0); 


    /*
        config ADC:
            *divisor del ADC /6
            *conversion unica
            *jerarquia a la derecha
            *muestreo cada 28.5 ciclos
            *canal 0
    */

    rcc_set_adcpre(RCC_CFGR_ADCPRE_DIV6);
    adc_set_single_conversion_mode(ADC1);
    adc_set_right_aligned(ADC1);
    adc_enable_external_trigger_regular(ADC1, ADC_CR2_EXTSEL_SWSTART);
    adc_set_sample_time(ADC1, ADC_CHANNEL0, ADC_SMPR_SMP_28DOT5CYC);
    adc_set_regular_sequence(ADC1, 1, canales);


    adc_power_on(ADC1);


    /*ARTUROOOO*/
    //spera de estabilización
    //delay_us(5); //recorde pq lo borre no busque como usar las funciones la incilizacion

    adc_reset_calibration(ADC1);
    adc_calibrate_async(ADC1);                      //limitador de intentos?

    /* WHILE */
    while (adc_is_calibrating(ADC1) == true) {}     //prueba de calibracion 
}

void configurar_timer(void) {

    rcc_periph_clock_enable(RCC_TIM2);
    timer_disable_counter(TIM2);

    /*
        Tipo de config:

            *reloj interno
            *por francos
            *ascenfente

            *va ser con interrupcion
    */
    timer_set_mode(TIM2, TIM_CR1_CKD_CK_INT, TIM_CR1_CMS_EDGE, TIM_CR1_DIR_UP);


    /*
        //  Freq. de muestreo:
        //  72MHz/((PSC+1)(ARR+1)) = 72MHz/72k = 1kHz = 1ms
    */
    timer_set_prescaler(TIM2, 71);
    timer_set_period(TIM2, 999);

    timer_generate_event(TIM2, TIM_EGR_UG);
    timer_clear_flag(TIM2, TIM_SR_UIF);
    timer_enable_irq(TIM2, TIM_DIER_UIE); //peticion de la interrupcion

    //config nivel de prioridad y habilitacion de isr TIM2
    nvic_set_priority(NVIC_TIM2_IRQ, 192);
    nvic_enable_irq(NVIC_TIM2_IRQ);



    timer_enable_counter(TIM2); //activacion contador

    /*  
        diras pq hay dos TIM2 activados?

        TIM3 lo usa la LCD
        TIM2 se esta usando expecificamente para el ADC

        que es lo que mas nos importa? 
        respuesta el ADC

        TIM3 no usa interrupcion esta manejando el contador interno integrado
        TIM2 tb pero usa la interrupcion, digamos que se coloco para el intento de usar hacer el esquema de nivel 1 y 2

        Y, para no mover sus codigos y luego me dijieran cosas <.<


    */
}

void tim2_isr(void) {



    BaseType_t xHigherPriorityTaskWoken = pdFALSE; //manejador deprioridad freerts

    /*
        el manejador esta porque digamos que existe una tarea de prioridad baja activa
        y ocurre la interrupcion para luego ejecutarse una de mas alto nivel

        lña de prioridad alta tendria que esperar a que la isr de baja nivel termine 
        para hacer la logixa

        para eso ocupamos que el scheduler necesita el yield (un cambio de contexto)
        en cuanto salga de la interrupcion 

        el cual usa este indentificador para manejar y hacerle entender la importancia de la interrupcion

    */

    if (timer_get_flag(TIM2, TIM_SR_UIF)) {
        timer_clear_flag(TIM2, TIM_SR_UIF);
        if (tarea_adc != NULL) {

            vTaskNotifyGiveFromISR(tarea_adc, &xHigherPriorityTaskWoken); //avisa al scheduñer  de la tarea desde la isr de que interprete con ADC
        }
    }


    //vcreditos a arturo

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);       //cuando le notificamos y termina la tarea, esto fuerza un cambio de contexto
                                                        // sales de la isr y regresas a la tarea de mayor prioridad de la CPU
                                                        // iba poner del programa pero recorde que CPU tiene sus propias prioridad como sistema :P 

}

void configurar_spi(void) {

    /*parte de la config que hicimos en clase*/

    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_AFIO);
    rcc_periph_clock_enable(RCC_SPI1); //fin enables

    gpio_set_mode(GPIOA, GPIO_MODE_OUTPUT_50_MHZ, GPIO_CNF_OUTPUT_ALTFN_PUSHPULL, GPIO7 | GPIO5);
    gpio_set_mode(GPIOA, GPIO_MODE_OUTPUT_50_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO4);

    /*
        Config SPI:
            *baudrate /16
            *cPOL = 0 & CPHA =1 *falling edge*
            *trama 8bits
            *bits MSBFIRST
    */

    rcc_periph_reset_pulse(RST_SPI1);
    spi_init_master(SPI1, SPI_CR1_BAUDRATE_FPCLK_DIV_16, SPI_CR1_CPOL_CLK_TO_0_WHEN_IDLE,
                    SPI_CR1_CPHA_CLK_TRANSITION_1, SPI_CR1_DFF_8BIT, SPI_CR1_MSBFIRST);

    spi_enable_software_slave_management(SPI1);
    spi_set_nss_high(SPI1);

    spi_enable(SPI1);
}

void config_alarma(void) {

    /*
        Digrama pines:
            Buzzer -> B14
            Led rojo -> B13
            Led verde -> B12
    */
    rcc_periph_clock_enable(RCC_GPIOB); //<.< creo que lo vi antes, o no

    gpio_set_mode(GPIOB, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO12 | GPIO13 | GPIO14);
    gpio_clear(GPIOB, GPIO12 | GPIO13 | GPIO14);
}

// Tasks
void tarea_ADC(void *pvParameters) {

    (void)pvParameters; //para no molestar al compilador <.<

    uint16_t valor_adc = 0;
    uint16_t idx = 0;

    for (;;) {


        ulTaskNotifyTake(pdTRUE, portMAX_DELAY); //un manejador mas pero para controlar el scheduler
                                                //como? la tarea no esta activa hasta que le llegue una notificacion
                                                //spoiler: vTaskNotifyGiveFromISR(tarea_adc) en isr_TIM2

        adc_start_conversion_regular(ADC1);
        while (!adc_eoc(ADC1)) {}
        valor_adc = adc_read_regular(ADC1); //hace la convertizacion uwu

        muestras_adc[idx] = valor_adc; //guardamos todo en un arrejo como si fuera un buffer
        idx++;

        //si muestras_adc sellena va reincias idx y activar la tarea para el calculo de rms
        if (idx >= NUM_MUESTRAS) {
            idx = 0;
            if (rmsHandle != NULL) {
                xTaskNotifyGive(rmsHandle); //le avisamos que active la tarea de los calculos de rms *abajo Sisi
            }
        }
    }
}

void CalcularRMS_task(void *args) {

    (void)args; //para mi amigo el compilador



    float vrms_ref = 0.0f;
    uint8_t tiene_ref = 0;
    uint8_t modo_anterior = 0; //tal vez combiene dejarlo global para la versatilidad

    for (;;) {

        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        float vrms_val = calcular_vrms(muestras_adc, NUM_MUESTRAS); //funcion de VRMS.c
                                                                    //crditos a la logica de luis

        if (!tiene_ref && vrms_val > 0.0f) {
            //manejadores de valores para lalogica de las baterias

            vrms_ref = vrms_val;
            tiene_ref = 1;

            //se guarda los valores en otra variables interna
        }

        uint8_t nuevo_modo = modo_anterior; //esto ayuda a la logica principal a definir en que estado se encuentra el sistema
        uint32_t notif = 0;

        if (tiene_ref) { //evaluamos el calculo
            if (vrms_val <= 0.01f) {
                
                //establecemos los modos
                //modo fatal
                nuevo_modo = 1;
                notif |= NOTIF_VRMS_CERO;
            } else if (vrms_val < (vrms_ref * 0.85f)) {
                //modo cittico
                nuevo_modo = 1;
            } else if (vrms_val >= (vrms_ref * 0.90f)) {
                //modo ok
                nuevo_modo = 0;
            }
        }


        /*
            pq el uso de taskENTER_CRITICAL

            ya que estos cambios son IMPORTANTISIMOS para definir estados debemos de darle la mayor seriedad posible
            al usar Freertos estamos estamps usando las prioridas y el scheduler, nos estamos metiendo con los cmabios de contexto
            que realiza nuestra CPU, como ya hemos declarado en varias parte de este midmo codigo esos cambios, que sucede si en la definicion
            de estados hay otra llamada de la lectura del ADC, tarea con mayor prioridad?, no va definir el estado del sistema y no se va actualizar esto

            entonces ahi entra taskENTER_CRITICAl y exit, dentro del code creamos un bloque donde
                pausamos los cambiuso de contexto e interrupciones
                en ese bloque actualizamos la varibale global de vrms data anterior/actual *depende como lo veas
                establecemos el modo de bateria
        */

        taskENTER_CRITICAL();
        VRMS_data = (uint32_t)(vrms_val * 1000.0f);
        modo_bateria = nuevo_modo;
        taskEXIT_CRITICAL();



        if (nuevo_modo != modo_anterior) { //condicion de actualizacion de las varias y no romper la logica

            notif |= NOTIF_CAMBIO_ESTADO;
            modo_anterior = nuevo_modo; //actualizamos el estado anterior
        }

        if (notif != 0 && bateriaHandle != NULL) {


            //notificamos que la tarea de la alarma se debe activar
            xTaskNotify(bateriaHandle, notif, eSetBits);
        }
    }
}


void tarea_Alarma(void *args) {
    (void)args; //amigo compilador :D

    uint8_t modo_prev = 0;
    uint8_t alerta = 0;
    uint8_t zum_activo = 0;


    TickType_t t_entrada = 0; //declarado TickType_t para compatibilidad con frertos,  debido a la funcion de de getTicks
    TickType_t t_buzzer = 0;
    TickType_t t_zum_on = 0;
    TickType_t t_msg = 0;



    /*NUEVO_BUZZER*/

    // una variable junto a uint8_t zum_activo = 0;
    uint8_t buzzer_latcheado = 0;


    // espera de la inicializacion de la LCD, activacion en el sheduler
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    mostrar_normal();

    for (;;) {

        TickType_t ahora = xTaskGetTickCount(); //tiempo actual con ayuda freerts

        uint8_t modo = modo_bateria;  // lo que actualizamos en la tarea de RMS :D por eso esta en dos la verificacion

        //  logica estados

        if (modo == 0 && modo_prev == 1) {

            //estado modo corriente normal/principal

            gpio_clear(GPIOB, GPIO12);
            gpio_clear(GPIOB, GPIO13);
            gpio_clear(GPIOB, GPIO14);      /* limpieza de los pines */

            /*manejo de las banderas*/
            alerta = 0; 
            zum_activo = 0;
            buzzer_latcheado = 0; //BUZZER nuevo

            mostrar_normal(); // lcd display
        }

        if (modo == 1 && modo_prev == 0) {

            //detectar modo bateria

            gpio_set(GPIOB, GPIO12);
            gpio_clear(GPIOB, GPIO13);

            t_entrada = ahora;          //el tema de manejo de banderas creo que se entiende
                                        //asignamos y luego evaluamos
            alerta = 0;

            t_buzzer = ahora;
            zum_activo = 0;

            /*BUZZER NUEVO*/
            buzzer_latcheado = 1;
            gpio_set(GPIOB, GPIO14); // Pulso inicial inmediato al encender B12
            t_zum_on = ahora;
            zum_activo = 1;
            /*BUZZER FIN*/

            mostrar_alerta();
            t_msg = ahora;
        }

        // Después de 15 segundos, activar la alerta
        if (modo == 1 &&
            alerta == 0 &&
            (TickType_t)(ahora - t_entrada) >= pdMS_TO_TICKS(ALERTA_MS)) {

            gpio_clear(GPIOB, GPIO12);
            gpio_set(GPIOB, GPIO13);

            alerta = 1;
            


            /*MEJORAR*/ 
            //IDEA INICAL COMO UN PROTOTIPO


            // Activar buzzer cada 5 segundos
            if ((TickType_t)(ahora - t_buzzer) >= pdMS_TO_TICKS(BUZZER_PERIODO)) {

                t_buzzer = ahora;

                gpio_set(GPIOB, GPIO14);
                t_zum_on = ahora;
                zum_activo = 1;
            }

        }

        // Administrar buzzer y mensajes mientras continúa la alerta
        if (modo == 1 && (alerta == 1 || buzzer_latcheado)) {

            // Activar buzzer cada 5 segundos
            if ((TickType_t)(ahora - t_buzzer) >= pdMS_TO_TICKS(BUZZER_PERIODO)) {

                t_buzzer = ahora;

                gpio_set(GPIOB, GPIO14);
                t_zum_on = ahora;
                zum_activo = 1;
            }

            // Apagar buzzer después de 200 ms
            if (zum_activo &&
                (TickType_t)(ahora - t_zum_on) >= pdMS_TO_TICKS(BUZZER_DURACION)) {

                gpio_clear(GPIOB, GPIO14);
                zum_activo = 0;
            }

            // Actualizar mensaje cada 2 segundos
            if ((TickType_t)(ahora - t_msg) >= pdMS_TO_TICKS(MSG_PERIODO)) {

                t_msg = ahora;
                mostrar_alerta();
            }
        }

        modo_prev = modo;

        vTaskDelay(pdMS_TO_TICKS(ms_10)); //pequeños delay 
    }
}

void MostrarMax7219_task(void *args) {
    (void)args;
    uint32_t vrms_local = 0;

    for (;;) {

        /*seriedad de actualizacion de los datos*/
        taskENTER_CRITICAL();
        vrms_local = VRMS_data;
        taskEXIT_CRITICAL();

        max7219_mostrar_numero(SPI1, vrms_local, 3);//funcion de max7219.c
        vTaskDelay(pdMS_TO_TICKS(MSG_PERIODO));
    }
}

void tarea_LCD(void *args) {


    (void)args;  //z.<


    //gpio_set(GPIOB, GPIO13);        //la tarea del LCD corre

    lcd_init();
    lcd_clear();

   // gpio_set(GPIOB, GPIO14);        // lcd_init terminó (el zumbador sonará)

    if (bateriaHandle != NULL) {
        xTaskNotifyGive(bateriaHandle);
    }

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(MSG_PERIODO)); //para los 2S
                                                //z.c
    }
}


/*funciones de LCD.c*/
void mostrar_normal(void) {
    lcd_set_cursor(0, 0);
    lcd_print("OK. Conectado a ");

    lcd_set_cursor(1, 0);
    lcd_print("corriente       ");
}

void mostrar_alerta(void) {
    lcd_set_cursor(0, 0);
    lcd_print("Alerta. Usando  ");

    lcd_set_cursor(1, 0);
    lcd_print("bateria         ");

    //credito a DIANA -.-
}


/*
    Freertos
    cuando una tarea usa más memoria de su stack de la que reservaste al crearla (xTaskCreate), 
    pisa memoria vecina (otras pilas, el heap o variables globales) y provoca comportamientos impredecibles o hardFaults como le dicen

    Freerts revisa en cada cambio de contexto si el stack se desbordo
    si lo detecta va llamar a vApplicationStackOverflowHook() actualizando
        *xTask el handle de la tarea que desbordo su pila
        *pcTaskName su nombre en texto (por mostrarLCD)


        **el handler, ja como haendel <.<
        **es el identificador o puntero que apunta a la estructura interna de control de una tarea dentro de free
        **e la tarea en ejecucion
*/


void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    (void)xTask;
    (void)pcTaskName;

    //no es combeniente activarlo
    // taskDISABLE_INTERRUPTS();

    for (;;) {}
}


/*
    prototipo que sepreparo para optra cosa pero no se llego a usar
    me estaban mirando feo cuando la estaba creando <.<
*/
void tareas_display(void) {
    if (displayLCDHandle != NULL) {
        xTaskNotifyGive(displayLCDHandle);
    }
    if (displayMAXrmsHandle != NULL) {
        xTaskNotifyGive(displayMAXrmsHandle);
    }
}

int main(void) {

    BaseType_t ok = pdPASS; //una v¿banderita que se mete con los debortamientos de la pila al crear tareas

    delay_us_config(); //por esos delay en las funciones que no me di cuenta
                        // lo perdono <.<
    setup();


    /*
        la explicaciond e la verificacion es:
            si creamos demasiadas tareas o se asignan pilas muy grandes xtaskCreate va devolver
            errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY segun la documentacion


            por lo si falla, lo vamos a obligar a crear mas las demas tareas antes de entrar a pdPASS

            por eso en verificacion, bueno queria probar algo pero lo deje para luego <.<, lo deje pq no afecta de forma negativa
            tal
    */

    if (xTaskCreate(tarea_ADC, "ADC", 256, NULL, 1, &tarea_adc) != pdPASS) {
        ok = pdFAIL;
    }
    if (xTaskCreate(CalcularRMS_task, "VRMS_Task", 256, NULL, 2, &rmsHandle) != pdPASS) {
        ok = pdFAIL;
    }
    if (xTaskCreate(tarea_Alarma, "BATERIA", 256, NULL, 3, &bateriaHandle) != pdPASS) {
        ok = pdFAIL;
    }
    if (xTaskCreate(MostrarMax7219_task, "MAX7219_Task", 256, NULL, 4, &displayMAXrmsHandle) != pdPASS) {
        ok = pdFAIL;
    }
    if (xTaskCreate(tarea_LCD, "LCD", 256, NULL, 5, &displayLCDHandle) != pdPASS) {
        ok = pdFAIL;
    }

    if (ok != pdPASS) {
        for (;;) {}
    }

    //gpio_set(GPIOB, GPIO12);        //testeo



    /*
        Declarar a vTaskStartScheduler() arranca el motor de multitarea de FreeRTOS 
        cede el control de la CPU al planificador (scheduler)
        FreeRTOS empieza a ejecutar tus tareas segun su prioridad y sus tiempos de espera
        habilta:
            *crea las tareas internas del sistema
            *configura el reloj del sistema
            *lanza la primera tarea
    
    */
    vTaskStartScheduler();

    for (;;) {}
    return 0;
}
