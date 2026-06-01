//3 INCISO A 


void spi_bus_init(void) {
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .sclk_io_num = PIN_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CH_AUTO);

    spi_device_interface_config_t dev_cfg = {
        .mode = 0,
        .clock_speed_hz = 10000000,
        .spics_io_num = PIN_CS,
        .queue_size = 1,
    };
    spi_bus_add_device(SPI2_HOST, &dev_cfg, &spi_handle);
}

//3 inciso b '
void mcp4132_write_register(uint8_t address, uint8_t value) {
    uint8_t tx[2];
    tx[0] = (address << 4) | 0x00;
    tx[1] = value;

    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = tx,
    };
    spi_device_transmit(spi_handle, &t);
}


//3 inciso c 
uint16_t mcp4132_read_register(uint8_t address) {
    uint8_t tx[2];
    uint8_t rx[2];

    tx[0] = (address << 4) | 0x0C;
    tx[1] = 0x00;

    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };
    spi_device_transmit(spi_handle, &t);

    uint16_t raw = ((uint16_t)rx[0] << 8) | rx[1];
    return raw & 0x01FF;
}


// punto 4 inciso a 
void mcp4132_set_wiper(uint8_t n) {
    if (n > 128) return;
    mcp4132_write_register(0x00, n);
}

void mcp4132_write_register(uint8_t address, uint8_t value) {
    uint8_t tx[2];
    tx[0] = (address << 4) | 0x00;
    tx[1] = value;

    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = tx,
    };
    spi_device_transmit(spi_handle, &t);
}

//punto 4 inciso b
void mcp4132_set_cutoff_frequency(float fc) {
    float rwb = 1.0f / (2.0f * M_PI * fc * 10e-9f);
    int16_t n = (int16_t)((rwb - 75.0f) * 128.0f / 10000.0f);

    if (n < 0) n = 0;
    if (n > 128) n = 128;

    mcp4132_set_wiper((uint8_t)n);
}

void mcp4132_set_wiper(uint8_t n) {
    if (n > 128) return;
    mcp4132_write_register(0x00, n);
}

void mcp4132_write_register(uint8_t address, uint8_t value) {
    uint8_t tx[2];
    tx[0] = (address << 4) | 0x00;
    tx[1] = value;

    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = tx,
    };
    spi_device_transmit(spi_handle, &t);
}


//punto 5 
void app_main(void) {
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC1_CHANNEL_0, ADC_ATTEN_DB_11);

    uart_config_t uart_cfg = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_driver_install(UART_NUM_0, 1024, 0, 0, NULL, 0);
    uart_param_config(UART_NUM_0, &uart_cfg);

    esp_timer_handle_t timer;
    esp_timer_create_args_t timer_cfg = {
        .callback = sampling_callback,
        .name     = "adc_timer",
    };
    esp_timer_create(&timer_cfg, &timer);
    esp_timer_start_periodic(timer, 1000);
}

static void sampling_callback(void *arg) {
    int raw = adc1_get_raw(ADC1_CHANNEL_0);
    float voltage = (raw / 4095.0f) * 3.3f;
    char msg[64];

    if (voltage > 1.4f) {
        mcp4132_set_wiper(95);
        snprintf(msg, sizeof(msg), "Wiper actualizado: N = 95\n");
        uart_write_bytes(UART_NUM_0, msg, strlen(msg));
    } else if (voltage < 0.9f) {
        mcp4132_set_wiper(42);
        snprintf(msg, sizeof(msg), "Wiper actualizado: N = 42\n");
        uart_write_bytes(UART_NUM_0, msg, strlen(msg));
    }
}


