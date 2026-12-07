#include <stdint.h>
#include "tm4c123gh6pm.h"

#define SET_RTC_ON_STARTUP  0

#define BCD_MASK       0x3C

#define DIGIT_MASK     0x3F

#define RTC_CE         0x10
#define RTC_CLK        0x20
#define RTC_DAT        0x40

#define GREEN_LED      0x01
#define RED_LED        0x02

#define SW1            0x10
#define SW2            0x01
#define SWITCH_MASK    (SW1 | SW2)

#define WEEK_SECONDS   604800UL
#define MAX_TIMER_SECONDS 43200UL

typedef struct
{
    uint8_t weekday;
    uint32_t start;
    uint32_t end;
} Class;

#define CLASS_COUNT 5

const Class timetable[CLASS_COUNT] =
{
    {3, 11 * 3600 + 30 * 60, 12 * 3600 + 25 * 60},
    {4,  8 * 3600 + 30 * 60,  9 * 3600 + 25 * 60},
    {5, 14 * 3600,           17 * 3600},
    {6,  9 * 3600 + 30 * 60, 10 * 3600 + 25 * 60},

    {7, 9* 3600 + 39 * 60, 9 * 3600 + 53 * 60}
};

typedef struct
{
    uint8_t hours;
    uint8_t minutes;
    uint8_t seconds;
    uint8_t weekday;
} RTC_Time;

typedef struct
{
    uint8_t active;
    uint32_t remaining;
} Countdown;

static uint8_t realtime_mode = 0U;

static uint8_t manual_active = 0U;
static uint32_t manual_end_week_seconds = 0U;

static uint8_t class_extension_active = 0U;
static uint32_t class_extension_end_week_seconds = 0U;

static uint8_t sw1_latched = 0U;
static uint8_t sw2_latched = 0U;

void delay_ms(uint32_t ms)
{
    while(ms--)
    {
        NVIC_ST_RELOAD_R = 15999;
        NVIC_ST_CURRENT_R = 0;
        NVIC_ST_CTRL_R = 0x05;

        while((NVIC_ST_CTRL_R & 0x00010000) == 0);
    }

    NVIC_ST_CTRL_R = 0;
}

void rtc_delay(void)
{
    volatile uint32_t i;

    for(i = 0; i < 20; i++);
}

void GPIO_Init(void)
{

    SYSCTL_RCGCGPIO_R |= 0x2F;

    while((SYSCTL_PRGPIO_R & 0x2F) != 0x2F);

    GPIO_PORTA_AFSEL_R &= ~BCD_MASK;
    GPIO_PORTA_AMSEL_R &= ~BCD_MASK;
    GPIO_PORTA_PCTL_R &= ~0x00FFFF00;
    GPIO_PORTA_DIR_R |= BCD_MASK;
    GPIO_PORTA_DEN_R |= BCD_MASK;

    GPIO_PORTB_AFSEL_R &= ~DIGIT_MASK;
    GPIO_PORTB_AMSEL_R &= ~DIGIT_MASK;
    GPIO_PORTB_PCTL_R &= ~0x00FFFFFF;
    GPIO_PORTB_DIR_R |= DIGIT_MASK;
    GPIO_PORTB_DEN_R |= DIGIT_MASK;

    GPIO_PORTC_AFSEL_R &= ~(RTC_CE | RTC_CLK | RTC_DAT);
    GPIO_PORTC_AMSEL_R &= ~(RTC_CE | RTC_CLK | RTC_DAT);
    GPIO_PORTC_PCTL_R &= ~0x0FFF0000;

    GPIO_PORTC_DIR_R |= (RTC_CE | RTC_CLK | RTC_DAT);
    GPIO_PORTC_DEN_R |= (RTC_CE | RTC_CLK | RTC_DAT);

    GPIO_PORTC_DATA_R &= ~(RTC_CE | RTC_CLK | RTC_DAT);

    GPIO_PORTD_LOCK_R = 0x4C4F434B;
    GPIO_PORTD_CR_R |= 0x01;
    GPIO_PORTD_LOCK_R = 0;

    GPIO_PORTD_AFSEL_R &= ~(GREEN_LED | RED_LED);
    GPIO_PORTD_AMSEL_R &= ~(GREEN_LED | RED_LED);
    GPIO_PORTD_PCTL_R &= ~0x000000FF;
    GPIO_PORTD_DIR_R |= (GREEN_LED | RED_LED);
    GPIO_PORTD_DEN_R |= (GREEN_LED | RED_LED);

    GPIO_PORTD_DATA_R &= ~(GREEN_LED | RED_LED);

    GPIO_PORTB_DATA_R &= ~DIGIT_MASK;

    GPIO_PORTF_LOCK_R = 0x4C4F434B;
    GPIO_PORTF_CR_R |= SW2;
    GPIO_PORTF_LOCK_R = 0;

    GPIO_PORTF_AFSEL_R &= ~SWITCH_MASK;
    GPIO_PORTF_AMSEL_R &= ~SWITCH_MASK;
    GPIO_PORTF_PCTL_R &= ~0x000F000F;
    GPIO_PORTF_DIR_R &= ~SWITCH_MASK;
    GPIO_PORTF_PUR_R |= SWITCH_MASK;
    GPIO_PORTF_DEN_R |= SWITCH_MASK;
}

void rtc_write_byte(uint8_t data)
{
    uint8_t i;

    GPIO_PORTC_DIR_R |= RTC_DAT;

    for(i = 0; i < 8; i++)
    {
        GPIO_PORTC_DATA_R &= ~RTC_CLK;

        if(data & 0x01)
            GPIO_PORTC_DATA_R |= RTC_DAT;
        else
            GPIO_PORTC_DATA_R &= ~RTC_DAT;

        rtc_delay();

        GPIO_PORTC_DATA_R |= RTC_CLK;
        rtc_delay();

        data >>= 1;
    }

    GPIO_PORTC_DATA_R &= ~RTC_CLK;
}

uint8_t rtc_read_register(uint8_t command)
{
    uint8_t i;
    uint8_t data = 0;

    GPIO_PORTC_DATA_R &= ~(RTC_CE | RTC_CLK);

    GPIO_PORTC_DIR_R |= RTC_DAT;

    GPIO_PORTC_DATA_R |= RTC_CE;

    rtc_write_byte(command | 0x01);

    GPIO_PORTC_DIR_R &= ~RTC_DAT;

    for(i = 0; i < 8; i++)
    {
        GPIO_PORTC_DATA_R &= ~RTC_CLK;
        rtc_delay();

        if(GPIO_PORTC_DATA_R & RTC_DAT)
            data |= (1U << i);

        GPIO_PORTC_DATA_R |= RTC_CLK;
        rtc_delay();
    }

    GPIO_PORTC_DATA_R &= ~RTC_CE;
    GPIO_PORTC_DATA_R &= ~RTC_CLK;

    GPIO_PORTC_DIR_R |= RTC_DAT;
    GPIO_PORTC_DATA_R &= ~RTC_DAT;

    return data;
}

void rtc_write_register(uint8_t address, uint8_t data)
{
    GPIO_PORTC_DIR_R |= RTC_DAT;

    GPIO_PORTC_DATA_R &= ~(RTC_CE | RTC_CLK);

    GPIO_PORTC_DATA_R |= RTC_CE;

    rtc_write_byte(address);
    rtc_write_byte(data);

    GPIO_PORTC_DATA_R &= ~RTC_CE;
    GPIO_PORTC_DATA_R &= ~RTC_CLK;
}

uint8_t bcd_to_decimal(uint8_t value)
{
    return ((value >> 4) * 10) + (value & 0x0F);
}

void rtc_set_datetime(void)
{
    rtc_write_register(0x8E, 0x00);

    rtc_write_register(0x80, 0x00);
    rtc_write_register(0x82, 0x57);
    rtc_write_register(0x84, 0x17);

    rtc_write_register(0x86, 0x27);
    rtc_write_register(0x88, 0x11);
    rtc_write_register(0x8A, 0x06);
    rtc_write_register(0x8C, 0x26);

    rtc_write_register(0x8E, 0x80);
}

void rtc_read_time(RTC_Time *t)
{
    uint8_t raw;

    raw = rtc_read_register(0x81);
    t->seconds = bcd_to_decimal(raw & 0x7F);

    raw = rtc_read_register(0x83);
    t->minutes = bcd_to_decimal(raw & 0x7F);

    raw = rtc_read_register(0x85);
    t->hours = bcd_to_decimal(raw & 0x3F);

    raw = rtc_read_register(0x8B);
    t->weekday = bcd_to_decimal(raw & 0x07);
}

Countdown calculate_countdown(RTC_Time t)
{
    Countdown result;

    uint32_t current_time;
    uint32_t class_start;
    uint32_t class_end;
    uint32_t remaining;

    uint8_t offset;
    uint8_t day;
    uint8_t i;

    result.active = 0;
    result.remaining = 0;

    current_time =
        ((uint32_t)t.hours * 3600) +
        ((uint32_t)t.minutes * 60) +
        t.seconds;

    for(offset = 0; offset < 7; offset++)
    {
        day = ((t.weekday - 1 + offset) % 7) + 1;

        for(i = 0; i < CLASS_COUNT; i++)
        {
            if(timetable[i].weekday != day)
                continue;

            class_start = timetable[i].start;
            class_end = timetable[i].end;

            if(offset == 0)
            {

                if(current_time >= class_start &&
                   current_time < class_end)
                {
                    result.active = 1;
                    result.remaining = class_end - current_time;
                    return result;
                }

                if(current_time < class_start)
                {
                    result.active = 0;
                    result.remaining = class_start - current_time;
                    return result;
                }
            }
            else
            {

                remaining =
                    ((uint32_t)offset * 86400)
                    + class_start
                    - current_time;

                result.active = 0;
                result.remaining = remaining;

                return result;
            }
        }
    }

    return result;
}

void prepare_digits(Countdown c, uint8_t digits[6])
{
    uint32_t value;
    uint32_t days;
    uint32_t hours;
    uint32_t minutes;
    uint32_t seconds;

    if(c.active)
    {

        value = c.remaining;

        hours = value / 3600;
        minutes = (value % 3600) / 60;
        seconds = value % 60;

        digits[0] = (hours / 10) % 10;
        digits[1] = hours % 10;

        digits[2] = minutes / 10;
        digits[3] = minutes % 10;

        digits[4] = seconds / 10;
        digits[5] = seconds % 10;
    }
    else
    {

        value = (c.remaining + 59) / 60;

        days = value / 1440;
        hours = (value % 1440) / 60;
        minutes = value % 60;

        digits[0] = (days / 10) % 10;
        digits[1] = days % 10;

        digits[2] = hours / 10;
        digits[3] = hours % 10;

        digits[4] = minutes / 10;
        digits[5] = minutes % 10;
    }
}

void display_scan(uint8_t digits[6])
{
    uint8_t i;

    for(i = 0; i < 6; i++)
    {

        GPIO_PORTB_DATA_R &= ~DIGIT_MASK;

        GPIO_PORTA_DATA_R =
            (GPIO_PORTA_DATA_R & ~BCD_MASK) |
            ((digits[i] & 0x0F) << 2);

        GPIO_PORTB_DATA_R |= (1U << i);

        delay_ms(1);
    }

    GPIO_PORTB_DATA_R &= ~DIGIT_MASK;
}

void update_leds(Countdown c)
{
    if(!c.active)
    {

        GPIO_PORTD_DATA_R |= GREEN_LED;
        GPIO_PORTD_DATA_R &= ~RED_LED;
    }
    else
    {

        GPIO_PORTD_DATA_R &= ~GREEN_LED;

        if(c.remaining <= 600)
            GPIO_PORTD_DATA_R |= RED_LED;
        else
            GPIO_PORTD_DATA_R &= ~RED_LED;
    }
}

uint32_t rtc_week_seconds(RTC_Time t)
{
    uint32_t day_seconds;

    if(t.weekday < 1U || t.weekday > 7U)
        return 0U;

    day_seconds = ((uint32_t)t.hours * 3600U) +
                  ((uint32_t)t.minutes * 60U) +
                  (uint32_t)t.seconds;

    return (((uint32_t)t.weekday - 1U) * 86400U) + day_seconds;
}

uint32_t seconds_until_week_target(uint32_t target, uint32_t now)
{
    return (target + WEEK_SECONDS - now) % WEEK_SECONDS;
}

void switches_update(RTC_Time current_time, Countdown automatic_countdown)
{
    uint32_t now_week_seconds;

    now_week_seconds = rtc_week_seconds(current_time);

    if(((GPIO_PORTF_DATA_R & SW1) == 0U) && (sw1_latched == 0U))
    {
        delay_ms(20U);

        if((GPIO_PORTF_DATA_R & SW1) == 0U)
        {
            realtime_mode = (uint8_t)!realtime_mode;
            sw1_latched = 1U;
        }
    }
    else if(((GPIO_PORTF_DATA_R & SW1) != 0U) && (sw1_latched != 0U))
    {
        delay_ms(20U);

        if((GPIO_PORTF_DATA_R & SW1) != 0U)
            sw1_latched = 0U;
    }

    if(((GPIO_PORTF_DATA_R & SW2) == 0U) && (sw2_latched == 0U))
    {
        delay_ms(20U);

        if((GPIO_PORTF_DATA_R & SW2) == 0U)
        {
            if(manual_active != 0U)
            {

                manual_end_week_seconds =
                    (manual_end_week_seconds + 300U) % WEEK_SECONDS;
            }
            else if(automatic_countdown.active != 0U)
            {

                if(class_extension_active == 0U)
                {
                    class_extension_end_week_seconds =
                        (now_week_seconds + automatic_countdown.remaining + 300U)
                        % WEEK_SECONDS;
                    class_extension_active = 1U;
                }
                else
                {
                    class_extension_end_week_seconds =
                        (class_extension_end_week_seconds + 300U) % WEEK_SECONDS;
                }
            }
            else
            {

                manual_end_week_seconds =
                    (now_week_seconds + 3600U) % WEEK_SECONDS;
                manual_active = 1U;

                realtime_mode = 0U;
            }

            sw2_latched = 1U;
        }
    }
    else if(((GPIO_PORTF_DATA_R & SW2) != 0U) && (sw2_latched != 0U))
    {
        delay_ms(20U);

        if((GPIO_PORTF_DATA_R & SW2) != 0U)
            sw2_latched = 0U;
    }
}

void apply_class_extension(RTC_Time current_time, Countdown *countdown)
{
    uint32_t now_week_seconds;
    uint32_t remaining;

    if(class_extension_active == 0U)
        return;

    now_week_seconds = rtc_week_seconds(current_time);
    remaining = seconds_until_week_target(
                    class_extension_end_week_seconds,
                    now_week_seconds);

    if((remaining == 0U) || (remaining > MAX_TIMER_SECONDS))
    {
        class_extension_active = 0U;
        return;
    }

    countdown->active = 1U;
    countdown->remaining = remaining;
}

uint32_t manual_class_remaining(RTC_Time current_time)
{
    uint32_t now_week_seconds;
    uint32_t remaining;

    if(manual_active == 0U)
        return 0U;

    now_week_seconds = rtc_week_seconds(current_time);
    remaining = seconds_until_week_target(
                    manual_end_week_seconds,
                    now_week_seconds);

    if((remaining == 0U) || (remaining > MAX_TIMER_SECONDS))
    {
        manual_active = 0U;
        return 0U;
    }

    return remaining;
}

int main(void)
{
    RTC_Time current_time;
    Countdown countdown;
    Countdown display_countdown;

    uint8_t digits[6] = {0U, 0U, 0U, 0U, 0U, 0U};
    uint32_t manual_remaining;

    GPIO_Init();

#if SET_RTC_ON_STARTUP
    rtc_set_datetime();
#endif

    while(1)
    {

        rtc_read_time(&current_time);

        countdown = calculate_countdown(current_time);

        apply_class_extension(current_time, &countdown);

        switches_update(current_time, countdown);

        manual_remaining = manual_class_remaining(current_time);

        countdown = calculate_countdown(current_time);
        apply_class_extension(current_time, &countdown);

        if(manual_active != 0U)
        {
            display_countdown.active = 1U;
            display_countdown.remaining = manual_remaining;
        }
        else
        {
            display_countdown = countdown;
        }

        update_leds(display_countdown);

        if(realtime_mode != 0U)
        {
            display_countdown.active = 1U;
            display_countdown.remaining =
                ((uint32_t)current_time.hours * 3600U) +
                ((uint32_t)current_time.minutes * 60U) +
                (uint32_t)current_time.seconds;

            prepare_digits(display_countdown, digits);
        }
        else if(manual_active != 0U)
        {
            display_countdown.active = 1U;
            display_countdown.remaining = manual_remaining;
            prepare_digits(display_countdown, digits);
        }
        else
        {
            prepare_digits(countdown, digits);
        }

        display_scan(digits);
    }
}
