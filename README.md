Release Note v0.9.1rc1 
* demo mode

Release Note v0.8.1rc1 
* ota-https + nvs-bugfix

Release Note 0.7.14rc2
* Adjustment of motorblocked parameters

Release Note 0.7.14

* Adjustment of motorblocked parameters
* Different motorblocked parameters before and after 60% of the curve
* Added 3-point moving average filter before data processed 

Release Note 0.7.13
* NVS improvement and bugfix
* Motorblocked decision bugfix 

Release Note 0.7.10

* BLE communication interval reduced, improving connection times  - removed BLE connection interval negotiation with the app, so default interval is adopted
* OTA time reduced. New expected upgrade time from version 0.7.10rc1 to any other is around 40s - reaised packet size from 16bytes to 65kBytes
* Improved wi-fi connection with dual band (2.5&5GHz) access points - removed "n" protocol, now supporting only IEEE 802.11b/g

Release Note 0.7.9

* Tugging sensor improvement (added 18 seconds of sensor energization to stabilize the measurement)

Release Note 0.7.8
 
* motor sensor improvements

* False shackle error (false motorblocked feedback) - connection data exchange was causing noise to sensors signals. In this new version, Lock Requests an update in connection parameters as soon as the connection is established: interval 125ms (original from Android Centrios App was 45ms) timeout 800ms (was 500ms)
* Connection Error Pop-up: BLE Advertisement starts only after all the services are up and running

Release Note 0.7.7


Release Note 0.7.6rc1
* Motorblocked improvement
* shackle movement detecting before motor moving
* battery status improvement

Release Note 074
* ADC improvements and faster
* Battery read voltage faster 
* battery read improve precision
* Motorblocked improvement 
* motor control with PWM
* motor control with PWM updated with battery voltage to mantein constant voltage

Release Note 073

* Battery improve measure with lower number of sample counts 
* Hall inprove measure with lower power drain and faster measure
* Motorblocked at unlock command, reading shackle sensor before and after trying motor move
* Motorblocked improvement with derivated curves to decide block or free
* ADC improved bugfix when read bat and hall in the same time 
* WDT bugfix at sleep

Release Note 072rc3

* New Version build mode 
* factory reset without crypto on Dev version automated by version number 
* BLE disconnect improvements 
* Validate AES_key to correct "invalidTimestamp" and "wrongKey" bug 
* Low battery measure correction with 10% or less
* Full Battery measure correction with 75% or more
* Shackle sensor improvements and correction bug from inverted magnets
* ADC Filter improvements

Release Note 072rc2

* Battery correction and calibrate measure with lookuptable 
* Battery percent show at every 1%
* Motorblocked corrections and improvements 

Release Note 072rc1

•	BLE disconnection improvements 
•	Fixed wrong AES_key message from "invalidTimestamp" to "wrongKey" 
•	General Battery measurement improvements
•	Battery percentage showed in degreens of 1%
•	Shackle sensor improvements 
•	ADC Filter improvements
•	Motorblocked fixes and improvements

Release Note 0.7.1


* Sometimes the pop-up that appears when the user is trying to open the padlock with the shackle pulled brings a generic message instead of the specific error message.


Release Note 0.7.0:
•	Configurable SSID and Password for wi-fi firmware updates. Full documentation is being prepared.
o	Default values are SSID=AAB-OTA Pass=AAB_OTA1
o	Use option 10= Update Wi-Fi config. of the EXE app to  change default values
o	SSID and Password are case sensitive
o	Use option 3= OTA of the EXE app to perform a new OTA upgrade.
•	Improvements in wi-fi connectivity (retries, radio power, statuses).
•	Improvements in OTA (expected reduction of upgrade time from 2:30 minutes to 1:20 minutes.)
•	Changes in AES configuration updates: reset not needed anymore after changing AES key.
•	Changes in LED behavior (table below)
•	Disconnect and Sleep 60s after idle connection (see Bug 33077: Padlock not getting automatically disconnected after 60 seconds)
•	improvements in watch dog timer 
•	Touchpad autotune - lock will auto calibrate touch wake up threshold. More sensitivity is expected. Lock will not wake up if the brass is touched for a long time, under the water or during rain.
o	If draining the battery is needed, use function 6 = Drain battery of the EXE app
 


Release Note 0.5.4 

Bugfix: implemented Retry when get positive MotorBlocked.

Release Note 0.5.3 

Bugfix: Battery reading improvements.

Release Note 0.5.2 

Bugfix:  Changed threshold of Shackle sensor.

Release Note 0.5.1 

Bugfix: Changed threshold of MotorBlocked sensing mechanism.

Release Note 0.5.0 

New feature: MotorBlocked - padlock reports an error if the shackle is pulled, blocking the motor.

Release Note 0.4.3 

Bugfix: If battery level is 2% or less, report battery critical LE. Other minor battery reading improvements.

Release Note 0.4.2 

Bugfix: Configured wi-fi modem sleep to reduce power consumption.

Release Note 0.4.1 

Bugfix: New values for Factory defaults

Release Note 0.4.0 

New Feature: Upgrade lock firmware in Wi-FI modem mode.