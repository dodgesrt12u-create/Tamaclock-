## TAMACLOCK - inspired by classic Tamagotchi virtual pets ##

A portable retro styled clock inspired by tamagotchi made of ESP 32 c3 supermini,1.8inch TFT display,mpu6050 gyro,rtc module for sync time offline, ip5310 charging plus booster module , passive buzzer,5000mah lipo 3.7v battery. Instead of having a boring clock, tamagotchi clock has a interactive mochi faces and has alarm and it can interact when the gyro is shaked. It is controlled ky- 40 rotary encoder it is user-friendly and everyone can use easily.
It can keep time offline using rtc module 

## THE DESIGN ##

Here this is the 3d enclosure that hold the components it is made in retro style the dimensions of box is 100×70×40mm with chamfer of 4mm 


![SCreenshot on onshape](CAD/Screenshot_20261226-102555~2.jpg)
![](CAD/Screenshot_20261226-110133~2.jpg)
![](CAD/Screenshot_20261226-110122~2.jpg)


## SCHEMATIC ##

Since, the project has no PCB.Here is the schematic diagram 

![](hardware/schematic.jpg)

first assemble the components in the enclosure then connect them using jumper wires

## BILL OF MATERIALS ##

Also available in.csv format in BOM.csv!

Part,Type,Quantity,Unit price (INR),Line total (INR),Link,Vendor,Funding,Notes
ESP32-C3 Super Mini Development Board HW-466AB,Part,1,248.00,248.00,https://quartzcomponents.com/collections/nodemcu/esp32-c3-super-mini-development-board-with-soldered-headers-hw-466ab,Quartz Components,Grant,Main controller
1.8 Inch TFT LCD Module 128x160 with 4 IO,Part,1,282.00,282.00,https://robu.in/product-tag/128x160/,Robu,Grant,ST7735 SPI display
MPU6050 3-Axis Gyroscope Accelerometer Sensor Module,Part,1,127.00,127.00,https://quartzcomponents.com/collections/all/products/mpu6050-gyroscope-accelerometer-sensor,Quartz Components,Grant,AD0 HIGH for address 0x69
DS3231 RTC Module Without Coin Cell AT24C32,Part,1,266.00,266.00,https://quartzcomponents.com/products/ds3231-rtc-module,Quartz Components,Grant,I2C address 0x68
Rotary Encoder Module KY-040,Part,1,49.00,49.00,https://robocraze.com/products/rotary-encoder-module,Robocraze,Grant,Menu control
PCB Mounted Passive Buzzer Module,Part,1,29.00,29.00,https://robu.in/product/pcb-mounted-passive-buzzer-module/,Robu,Grant,Alarm sound
IP5310 5V 3A Lithium Battery Charging Boost Module,Part,1,131.00,131.00,https://robu.in/product/ip5310-5v-3a-lithium-battery-charging-boost-module/,Robu,Grant,Verify battery compatibility
3.7V 5000mAh Li-Po Rechargeable Battery 805060,Part,1,315.00,315.00,https://quartzcomponents.com/collections/lithium-polymer-cells?page=2,Quartz Components,Grant,Verify protection and compatibility
Slide Switch SS-12D00 1P2T,Part,1,1.61,1.61,https://robu.in/product/1-month-warranty-255/?gad_source=1&gad_campaignid=17427802703&gclid=Cj0KCQiAxbjZBhCtARIsAKOx9-7w1fGF4G64e0-gpGzcLk2TBW_hNXnVSLjGRkbHSpp8G-wzuTvgPHMaAhGGEALw_wcB,Robu,Grant,Exact product link to verify
100nF 50V Disc Capacitor,Part,2,1.03,2.06,https://robu.in/product/100nf-50v-disc-capacitor/?gad_source=1&gad_campaignid=17427802703&gclid=Cj0KCQiAxbjZBhCtARIsAKOx9-4s8cm7VfAILu3scuPYpEF3Pj-aGNlBqWsWr6A8ytu7oqKjwepQYyEaAswxEALw_wcB,Robu,Grant,Two capacitors
Female to Female Jumper Wires Set of 40,Part,2,50.00,100.00,https://quartzcomponents.com/collections/wires-cables/products/female-to-female-connecting-wires-jumper-wires-set-of-40,Quartz Components,Grant,Two sets
40 Pin Straight Female Header Pins,Part,1,12.00,12.00,https://quartzcomponents.com/products/40-pin-straight-female-berg-strips?_pos=1&_sid=dd46141d1&_ss=r,Quartz Components,Grant,40-pin strip
Shipping - Robu,Shipping,1,50.00,50.00,https://robu.in/product/100nf-50v-disc-capacitor/?gad_source=1&gad_campaignid=17427802703&gclid=Cj0KCQiAxbjZBhCtARIsAKOx9-4s8cm7VfAILu3scuPYpEF3Pj-aGNlBqWsWr6A8ytu7oqKjwepQYyEaAswxEALw_wcB,Robu,Grant,Shipping charge
Shipping - Quartz Components,Shipping,1,49.00,49.00,https://quartzcomponents.com,Quartz Components,Grant,Shipping charge
Shipping - Robocraze,Shipping,1,49.00,49.00,https://robocraze.com,Robocraze,Grant,Shipping charge
Total,,,,1710.67,,,,
