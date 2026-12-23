/* Whack-a-Mole on LPC2138/2148
 * LEDs: P0.0-P0.3     Buttons: P0.4-P0.7 (active high)
 * LCD : RS P0.8, E P0.9, D0-D7 P1.16-P1.23, RW tied to GND */
#include <lpc214x.h>

#define PCLK_HZ    15000000UL   /* change if timing is off */
#define LED_MASK   0x0FUL
#define BTN_SHIFT  4
#define LCD_RS     (1UL << 8)
#define LCD_E      (1UL << 9)
#define LCD_DATA   (0xFFUL << 16)
#define WINDOW_MS  1500
#define MAX_MISSES 5

static unsigned int seed;

static void timer_init(void)            /* Timer0 counts milliseconds */
{
    T0TCR = 0x02;
    T0PR  = (PCLK_HZ / 1000) - 1;
    T0TCR = 0x01;
}

static void delay_ms(unsigned int ms)
{
    unsigned int start = T0TC;
    while (T0TC - start < ms);
}

static void lcd_write(unsigned char value, int is_data)
{
    if (is_data) IO0SET = LCD_RS;
    else         IO0CLR = LCD_RS;
    IO1CLR = LCD_DATA;
    IO1SET = (unsigned long)value << 16;
    IO0SET = LCD_E;
    delay_ms(2);
    IO0CLR = LCD_E;
    delay_ms(2);
}

static void lcd_cmd(unsigned char c) { lcd_write(c, 0); }

static void lcd_print(const char *s)
{
    while (*s) lcd_write(*s++, 1);
}

static void lcd_number(unsigned int n)
{
    if (n >= 10) lcd_number(n / 10);
    lcd_write('0' + n % 10, 1);
}

static void lcd_init(void)
{
    delay_ms(20);
    lcd_cmd(0x38);
    lcd_cmd(0x0C);
    lcd_cmd(0x06);
    lcd_cmd(0x01);
}

static unsigned int buttons(void)
{
    return (IO0PIN >> BTN_SHIFT) & 0x0F;
}

static void wait_release(void)
{
    while (buttons());
    delay_ms(20);                        /* debounce */
}

static unsigned int random_led(void)
{
    seed = seed * 1103515245u + 12345u;
    return (seed >> 16) & 3;
}

static void show_status(unsigned int score, unsigned int misses)
{
    lcd_cmd(0x01);
    lcd_print("Score: ");
    lcd_number(score);
    lcd_cmd(0xC0);
    lcd_print("Misses: ");
    lcd_number(misses);
}

int main(void)
{
    unsigned int score, misses, led, pressed, start;

    PINSEL0 = 0;                         /* P0.0-P0.15 as GPIO */
    PINSEL2 &= ~(1UL << 3);              /* P1.16-P1.25 as GPIO */
    IO0DIR |= LED_MASK | LCD_RS | LCD_E;
    IO0DIR &= ~(0x0FUL << BTN_SHIFT);
    IO1DIR |= LCD_DATA;
    IO0CLR = LED_MASK | LCD_E;

    timer_init();
    lcd_init();

    while (1) {
        lcd_cmd(0x01);
        lcd_print("Press any button");
        while (!buttons());
        seed = T0TC;                     /* press time varies the sequence */
        wait_release();

        score = 0;
        misses = 0;
        show_status(score, misses);

        while (misses < MAX_MISSES) {
            delay_ms(500);
            wait_release();

            led = random_led();
            IO0SET = 1UL << led;

            start = T0TC;
            pressed = 0;
            while (!pressed && T0TC - start < WINDOW_MS)
                pressed = buttons();
            IO0CLR = LED_MASK;

            if (pressed == (1u << led)) score++;
            else                        misses++;
            show_status(score, misses);
        }

        lcd_cmd(0x01);
        lcd_print("Game Over!");
        lcd_cmd(0xC0);
        lcd_print("Score: ");
        lcd_number(score);
        delay_ms(3000);
    }
}
