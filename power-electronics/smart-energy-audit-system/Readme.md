# ⚡ Smart Energy Audit Monitoring System

IoT-Based Energy Monitoring, Protection & Remote Power Management using ESP32 and PZEM-004T

## Overview

The Smart Energy Audit Monitoring System is an IoT-enabled embedded solution designed to provide real-time electrical energy monitoring, anomaly detection, prepaid energy management, and remote power control.

The system combines the ESP32 microcontroller with the PZEM-004T energy monitoring module to measure voltage, current, power, and energy consumption while providing both local and web-based monitoring interfaces.

---

## Project Highlights

* Real-time voltage, current, power, and energy monitoring
* Web-based remote monitoring dashboard
* TFT display for local visualization
* Automatic relay-based power cutoff
* Prepaid energy management system
* Over-voltage and over-current protection
* RS485 / Modbus-RTU communication
* IoT-enabled smart energy auditing

---

## Problem Statement

Conventional residential and commercial energy meters provide limited visibility into real-time energy consumption and often lack intelligent control mechanisms.

Users cannot easily:

* Monitor live energy usage
* Detect abnormal electrical conditions
* Manage prepaid electricity balances
* Remotely control connected loads

This project addresses these challenges through an intelligent embedded energy monitoring platform.

---

## System Architecture

### Hardware Components

* ESP32 Development Board
* PZEM-004T V3.0 Energy Meter
* TFT LCD Display
* Relay Module
* Push Button
* RS485 Communication Interface

### Software Stack

* Arduino IDE
* PZEM004Tv30 Library
* Adafruit GFX
* Adafruit ST7735
* ESP32 WiFi Framework

---

## Hardware Design

### PZEM-004T Interface

| Signal | ESP32  |
| ------ | ------ |
| TX     | GPIO16 |
| RX     | GPIO17 |
| VCC    | 5V     |
| GND    | GND    |

### Relay Module

| Signal | ESP32 |
| ------ | ----- |
| IN     | GPIO4 |
| VCC    | 5V    |
| GND    | GND   |

### TFT Display

| TFT Pin | ESP32 Pin |
| ------- | --------- |
| CS      | GPIO5     |
| RST     | GPIO22    |
| DC      | GPIO21    |
| MOSI    | GPIO23    |
| SCK     | GPIO18    |

---

## Working Principle

### Step 1 – Energy Measurement

The PZEM-004T continuously measures:

* Voltage
* Current
* Active Power
* Energy Consumption

### Step 2 – Data Processing

The ESP32 receives measurement data through RS485 using the Modbus-RTU protocol and processes all calculations.

### Step 3 – Visualization

Data is displayed on:

* TFT LCD Interface
* Web Dashboard

### Step 4 – Protection Logic

The system automatically disconnects power when:

* User balance reaches threshold
* Over-voltage is detected
* Over-current is detected

### Step 5 – Remote Management

Users can:

* Recharge balance
* Toggle relay remotely
* Configure protection limits
* View live energy analytics

---

## Key Features

### Energy Monitoring

* Voltage Measurement
* Current Measurement
* Power Measurement
* Energy Consumption Tracking

### Safety Protection

* Over-voltage Detection
* Over-current Detection
* Automatic Relay Cutoff

### Remote Access

* WiFi-enabled Dashboard
* Remote Power Control
* Live Monitoring

### Smart Metering

* Prepaid Balance Management
* Energy Consumption Analytics

---

## Results

The system successfully demonstrated:

* Reliable real-time energy monitoring
* Stable RS485 communication
* Automatic protection functionality
* Remote web-based control
* Dual-interface operation (TFT + Web)

---

## Applications

* Smart Homes
* Smart Buildings
* Educational Laboratories
* Industrial Monitoring
* Energy Auditing
* Renewable Energy Systems

---

## Future Improvements

* Cloud Integration (AWS IoT / Firebase)
* Historical Data Analytics
* Machine Learning-Based Anomaly Detection
* Predictive Maintenance
* Multi-phase Monitoring
* Smart Grid Integration

---

## Technologies

ESP32 • Arduino • IoT • Embedded Systems • RS485 • Modbus RTU • PZEM-004T • Smart Metering • Energy Monitoring • Power Electronics

---

## Contributors

* Hafiza Laiba Faisal
* Areesha Sohail
* Mahnoor Riaz
* Azka Saleem

---

## Academic Context

Developed as a Power Electronics Laboratory Project at Lahore College for Women University (LCWU).
