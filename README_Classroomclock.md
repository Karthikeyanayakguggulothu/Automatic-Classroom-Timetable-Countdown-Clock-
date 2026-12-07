# Automatic Classroom Timetable Countdown Clock

## Overview

The Automatic Classroom Timetable Countdown Clock is an embedded systems
project developed using the **Tiva C TM4C123GH6PM microcontroller** and
a **DS1302 Real-Time Clock (RTC)** module.

The main aim of this project is to display the time remaining until the
next scheduled class or the time left in an ongoing class. The system
follows a predefined weekly timetable and automatically switches between
waiting and class countdown modes.

It also uses LED indicators to provide a visual indication of waiting
periods and the final 10 minutes of a class.

## Features

-   Maintains the current time, date, and day using the DS1302 RTC.
-   Stores a predefined weekly timetable in the microcontroller's
    program memory.
-   Automatically identifies upcoming and ongoing classes.
-   Displays the countdown using six multiplexed 7-segment displays.
-   Automatically switches between waiting mode and class mode.
-   Uses blue and red LEDs to indicate different classroom timing
    conditions.
-   Includes push-button controls for additional functionality.

## Hardware Components

  -----------------------------------------------------------------------
  Component                           Purpose
  ----------------------------------- -----------------------------------
  Tiva C LaunchPad (TM4C123GH6PM)     Main microcontroller

  DS1302 RTC Module                   Real-time clock and calendar

  6 × SUN056CA 7-Segment Displays     Countdown display

  SN74LS47N Decoder                   BCD-to-7-segment decoding

  6 × PNP Transistors                 High-side digit selection

  6 × NPN Transistors                 Digit-driver control

  Blue LED                            Waiting period indication

  Red LED                             Final 10 minutes indication

  Resistors and connecting wires      Circuit connections and current
                                      limiting
  -----------------------------------------------------------------------

## Working Principle

The DS1302 RTC provides the current time and day to the Tiva C
microcontroller.

The microcontroller compares the RTC information with the predefined
weekly timetable and determines whether the system is waiting for the
next class or a class is currently in progress.

Based on this condition, it calculates the remaining time and displays
it on the six 7-segment displays.

The countdown is calculated using the current RTC time and the scheduled
event time rather than repeatedly decrementing a software counter. This
helps avoid accumulated timing drift.

### 1. Waiting Mode

-   Displays the time remaining until the next scheduled class.
-   Display format: `DD:HH:MM`
-   Blue LED: ON
-   Red LED: OFF

### 2. Class Mode

-   Displays the time remaining until the current class ends.
-   Display format: `HH:MM:SS`
-   Blue LED: OFF
-   Red LED: ON during the final 10 minutes of the class.
-   Both LEDs remain OFF when more than 10 minutes are left.

## Display Multiplexing

The project uses six 7-segment displays with a single SN74LS47N
BCD-to-7-segment decoder.

The microcontroller sends BCD data to the decoder and uses transistor
driver circuits to select individual displays. By rapidly scanning all
six displays, the system creates the appearance of a continuously
illuminated countdown display.

This approach reduces the number of decoder ICs and microcontroller
connections required.

## Push-Button Controls

Two push buttons provide additional control:

-   **SW1:** Switches the display to real-time clock mode.
-   **SW2:**
    -   During an ongoing class, each press extends the class duration
        by 5 minutes.
    -   During a waiting period, pressing the button creates a special
        one-hour class.

## Software Implementation

The firmware is developed in **Embedded C using Code Composer Studio
(CCS)**.

The main software modules include:

1.  GPIO initialization
2.  RTC communication and time reading
3.  RTC time-setting routine
4.  Weekly timetable definition
5.  Countdown calculation
6.  Decimal digit conversion
7.  Seven-segment display multiplexing
8.  LED control

## Applications

-   Classroom and lecture-hall countdown systems
-   Laboratory session timing
-   Examination countdown displays
-   Meeting and scheduled-event reminders
-   Automated timetable-based time management

## Conclusion

This project demonstrates how a microcontroller, RTC module, and
multiplexed 7-segment displays can be combined to build an automated
classroom countdown system.

It provided practical experience in Embedded C programming, GPIO
interfacing, RTC communication, display multiplexing, transistor-based
display driving, and real-time scheduling logic.

## Technologies Used

-   Embedded C
-   Tiva C TM4C123GH6PM
-   DS1302 RTC
-   Code Composer Studio (CCS)
-   SN74LS47N BCD Decoder
-   7-Segment Display Multiplexing
