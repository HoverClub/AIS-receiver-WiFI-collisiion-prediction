## Description
Low cost single/twin channel AIS receiver using the ESP32 and one or two Si4463 radio modules - with WiFi extensions. You can make a simple (only 8 connections) single channel WiFi/USB AIS receiver for ~$10  (n/inc antenna).  Supports one or two radio modules monitoring both AIS channels (detects 2nd module automatically).  If pnly one radio module is installed it can 'hop' between the two channels or only monitor channel A or B.

Broadcasts AIS NMEA data on two WiFi networks simultaneously (a local user network and the built-in access point network) using UDP and TCP.  Also outputs data to USB serial (NMEA0183).  Accepts NMEA0183 input from an external device (connected to Serial port 1 - either RS232 or, with a convertor, RS422) and rebroadcasts to WiFi along with any AIS messages.

If a NMEA 0183 GPS device is added (or a connected browser is Chrome) a real-time collision web page map is available (includes audible collision warning).

Has Web configuration to set network, receiver and collision map parameters. Also displays live GPS & decoded AIS NMEA messages.

> **This is not an certified AIS system - it should not be used for navigation or relied upon for safety purposes and is offerred without any guarantee as to performance or function.**

## Hardware
A basic  system wiring diagram for the D1 Mini is in the project /hardware folder.
> To reduce RF noise affecting the radio the ESP32 WiFi antenna (on the end of the PCB) should be kept away from the radio board and aerial.

#### ESP32 board
An ESP32 Devkit C or WeMos D1 Mini - almost any ESP32 board will work with some careful GPIO pin allocation. The radio board is powered from the ESP32 board and uses less than 13mA in Rx mode (most ESP32 clone boards have a 300mA 3v3 regulator). 

> Some (most!) clone ESP32 boards use low current output 3.3V regulators. They are barely sufficient to power the ESP32 (during WiFi radio switch on they often cause brown out exceptions).  It is recommended that a 100uF capacitor is installed on the 3v3 supply on any ESP32 board type to help with the WiFi power surge.  If you still see brown outs then the only solution is a separate 3.3V regulator supplying the Si4463 module(s) - powered from the ESP32 board 5V Vcc.

#### Si4463 Radio Module(s)
[RF4463PRO-150](https://www.nicerf.com/fsk-front-end-module/rf-transmitter-and-receiver-module-rf4463pro.html) or [RF4463F30-150](https://www.nicerf.com/fsk-front-end-module/1w-rf-module-rf4463f30.html) - currently available on AliExpress at ~$6 ea.  Note that the RF30 has a power amplifier which isn't required in this application.  They are the 150MHz versions - also available with higher frequency antenna matching components which are NOT suitable for this application.  Any other Si4463 based module with an antenna switch (GPIO2/3) and 150-170MHz should work OK.  Spec for this application is:
- Uses a 30MHz oscillator
- Exposes the Si4463 GPIO0 & 1 pins.
- Has an RF switch (Tx/Rx antenna network switching) - GPIO2 high for Rx, GPIO3 high for Tx.
- Antenna connection tuned for 150-160MHx band. 
- Ideally, an SMA connector for easy antenna connection.

#### Antenna
You will need a decent antenna suitable for marine band VHF (150-162MHz, 50ohm impedance) or aplitter to uses an existing VHF antenna.  I've used a simple 45cm whip on a vessel which seems to work OK up to around 3 miles - good enough for small-vessel collision avoidance in most situations.
[Make your own](url=https://www.sailworldcruising.com/news/227075/Build-your-own-inexpensive-VHF-AIS-antenna)
[Make your own2](https://forums.ybw.com/threads/diy-antenna.600149/page-2)
[Make yourr own3](https://www.worldwideais.org/post/how-to-build-a-low-cost-ais-receiver-station-diy-guide-to-tracking-ships)

#### NMEA input Serial Port
You can connect a separate RS232 NMEA 0183 device to the ESP32 Serial1 port input (GPS module, etc.).  NMEA sentences received will be re-broadcast on WiFi, USB/serial port along with AIS data.  Make sure the device outputs **TTL RS232 at 3.3V** (or use a level converter).  You can configure the baud rate in the settings page.

Adding a low-cost GPS module such as a NEO-6M (connected to the Serial1 port as above) and a compass module (GY-0273) will enable the collision avoidance web page map.  Alternitively you can use a Chrome browser (see above) to provide geolocation data. 

## Configuration
![Configuration](/images/config.png)
A WiFi Access Point **AISWIFI** is available with a default password of `AISWIFI` (you can change the name and password from the settings page).  After connecting to the **AISWIFI** network you can access the settings web page at http://10.1.1.1 and modify any of the WiFi settings, including connecting the device to an existing WiFi network.
> For security, the network settings can only be accessed via the device's own **AISWIFI** network.

You can also change the USB serial output and NMEA input baud rates. 
> AIS radio data arrives at 9600bps. Using a lower rate than this should work provided less than half of the AIS transmission slots are in use at any one time (there are 2250 slots per minute). 

## Collision Map

![Collision Map](/images/colmap.png)The collision display map (available if a GPS input is available or the client Chrome browser has geolocation enabled) shows your vessel in the centre of the screen with your current course (including your CPA 'exclusion zone') upward.  The map tracks all vessels currently transmitting AIS data that are within the radio receivers range AND within the current map size.  Vessels on a collision course (will pass within the user-defined CPA distance) are shown in orange/red with course marker lines, closest passing distance (CPA) and time to closest approach (TCPA).  The vessel with the shortest TCPA is shown in red.  Vessels that will pass within 1.5 x CPA will be yellow-green (without course marker lines).

Click/tap a vessel to get more data.  The vessel icon size gives an indication of the vessels comparative size.  Page will beep when any vessel is on a collision course.

> If no tracked vessel AIS data is received for the maximum period allowed by ITU spec (dependent on SOG) then the code will estimate the vessels current position using its previous position/expired time/SOG/COG.  It will do this for up to 10x the maximum allowed period OR until it receives new AIS data from the vessel.  If the vessel data doesn't get updated in this time then the vessel will no longer be tracked.  Vessels whose postion has been estimated have a dotted outline on the map.

> If you have selected a browser as the geolocation data source then, currently, only the Chrome browser will work (and it requires a settings change):
![Configuration](/images/chrome_setting.png)
You will also need to affirm to geolocation when accessing the map page.  Note that this device is only deisgned for use on a secure local network.


### Settings
#### Default Values:
- Access Point - SSID: `AISWIFI`, password: `AISWIFI`
- Settings page IP address: 10.1.1.1
- Local network connection disabled.
- Debug mode OFF.
- Sumulation mode OFF.
- Preamble bits 8 (command `4` - see below).
- USB serial baud rate 115200
- NMEA device baud rate 38400

The device settings page can only be accessed using the Access Point address (eg. https://10.1.1.1)

### Debug and Simulation
You can change the firmware operating mode using a terminal/monitor (on the USB serial interface) OR via the settings web page.  Terminal single letter 'commands' (followed by c/rtn) are:
- `R` : Resets/restarts the device
- `D` : Toggle Debug output mode - when active it will output debug/status info to the USB port during operation.  It also decodes NMEA AIS types 1-3 & 5 messages showing the constituent parts (lat/long, COG, etc.) 
- `T` : Toggle simulation mode.  When enabled, the radio module is disabled, any GPS is ignored - the code will continuously generate NMEA AIS & GPS data from the tables `vessels[]` and `test_gps` in `main.cpp`. AIS track data for each vessel in the `vessel[]` table is automatically generated starting at the table lat/long using the course until the end of the GPS `test_gps` table when the tracks are reset to the start positions again.  GPS data is output once per second and each vessel AISdata sent every 2 seconds (any type5 msgs every 4 seconds).
- `F` : Resets the device to default settings (enter the `F` command + \<rtn> twice to confirm).
- `W` : Toggles WiFi on/off until device is power cycled.  
> If disabled, all Wifi will be turned off including the `AISWIFI` access point .  The only remaining communication possible will be via the USB serial interface.
- `1...5` : Specifies the number of preamble/training bits that the receiver requires before recognising the start of an AIS message packet. 1:4bits, 2:8bits, 3:12bits, 4:16bits, 5:20bits.
> AIS transmitters send 24 preamble bits - however, the first few (4-5) can be sent while the transmitter is ramping up output power so may not be detectable.  Shorter preamble bit counts will increase the number of 'false' packet start detections - the handler can then 'miss' the start of a real packet whilst it is readingg (and discarding) the false data - it will probably detect the real packet start flag as the false packet END flag!  Shorter counts are more reliant on the packet start/end flags and the CRC to discard invalid packet data.  Longer preamble counts will make it more difficult to detect packet starts in a noisy RF environment - but should be more reliable. 
- `A, B or X`  : If there is only one radio receiver then this sets the hop mode (A or B only monitors that channel, X hops between A & B). 
- `O, M or G`  : GPS data source for collision prediction:  `O` - GPS/collision disabled,`M` - onboard Serial1 port, `G` - Geoloacation data from collision web page browser.

When you change Simulation or WiFi modes the device is restarted.  All modes are 'sticky' (i.e. they survive power cycling/reset).  During startup, status & debug info is output to the USB port if **DEBUG** mode is enabled.  Normally, this won't cause any issues for any USB connected NMEA device as it should ignore non-NMEA format data.

If you only have one radio receiver module then channel swapping (between the two AIS channels) can be enabled.  It hops when the packet handler hasn't detected a valid preamble/start flag for `PH_CHAN_TIMEOUT` 104uSec clock periods OR when a good packet has just been received.


## Compiling

This is a PlatformIO project.  There are compile options for two types of ESP32 boards with debug and realease versions (debug versions will output ESP32 debug/status info if DEBUG mode is enabled.).

> The Si4463 radio chip is configured at starup using the `RADIO_CONFIG.h` file.  This file must be generated by the SiLabs WDS program (the configuration `.xml` source file is included in `/hardware` folder).  The current file defines the function of the GPIO pins on the Si4463 to suit the radio modules tested - other radio modules may require different definitions.

### Credits
dAISy (https://github.com/astuder/dAISy) 
Maiana AIS transponder (https://github.com/peterantypas/maiana)
AIS decoder (https://github.com/KimBP/AIS)
