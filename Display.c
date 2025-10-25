#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <string.h>

// Dirección I2C (cámbiala si es necesario)
#define I2C_ADDR 0x27

// Bus I2C (siempre 1 en Pi 2, 3, 4)
#define I2C_BUS "/dev/i2c-1"

// Constantes del LCD
#define LCD_CHR 1 // Modo: Enviar datos
#define LCD_CMD 0 // Modo: Enviar comando

#define LINEA_1 0x80 // Dirección DDRAM de la línea 1
#define LINEA_2 0xC0 // Dirección DDRAM de la línea 2

// Bit de luz de fondo (Backlight)
#define LCD_BACKLIGHT 0x08

int i2c_fd; // Descriptor de archivo del bus I2C

void lcd_toggle_enable(int bits) {
    // Pulso de Enable
    usleep(500);
    write(i2c_fd, (int[]){bits | 0x04 | LCD_BACKLIGHT}, 1);
    usleep(500);
    write(i2c_fd, (int[]){(bits & ~0x04) | LCD_BACKLIGHT}, 1);
    usleep(500);
}

void lcd_send_byte(int bits, int mode) {
    int bits_high = mode | (bits & 0xF0) | LCD_BACKLIGHT;
    int bits_low = mode | ((bits << 4) & 0xF0) | LCD_BACKLIGHT;

    // Enviar 4 bits altos
    write(i2c_fd, &bits_high, 1);
    lcd_toggle_enable(bits_high);

    // Enviar 4 bits bajos
    write(i2c_fd, &bits_low, 1);
    lcd_toggle_enable(bits_low);
}

void lcd_init() {
    // Inicialización en modo 4 bits
    lcd_send_byte(0x33, LCD_CMD);
    lcd_send_byte(0x32, LCD_CMD);
    lcd_send_byte(0x06, LCD_CMD);
    lcd_send_byte(0x0C, LCD_CMD);
    lcd_send_byte(0x28, LCD_CMD);
    lcd_send_byte(0x01, LCD_CMD); // Limpiar pantalla
    usleep(5000);
}

void lcd_display_string(const char *str, int line) {
    lcd_send_byte(line, LCD_CMD); // Mover a la línea
    while (*str) {
        lcd_send_byte(*(str++), LCD_CHR);
    }
}

void lcd_clear() {
    lcd_send_byte(0x01, LCD_CMD);
    usleep(5000);
}

int main() {
    if ((i2c_fd = open(I2C_BUS, O_RDWR)) < 0) {
        perror("Fallo al abrir el bus I2C");
        return 1;
    }

    if (ioctl(i2c_fd, I2C_SLAVE, I2C_ADDR) < 0) {
        perror("Fallo al comunicarse con el esclavo");
        return 1;
    }

    printf("Inicializando LCD en 0x%X...\n", I2C_ADDR);
    lcd_init();

    printf("Escribiendo en pantalla...\n");
    lcd_display_string("Hola desde C!", LINEA_1);
    lcd_display_string("Raspberry Pi 4", LINEA_2);

    sleep(5);

    printf("Limpiando pantalla.\n");
    lcd_clear();
    lcd_display_string("Adios!", LINEA_1);
    sleep(1);
    lcd_clear();

    close(i2c_fd);
    return 0;
}