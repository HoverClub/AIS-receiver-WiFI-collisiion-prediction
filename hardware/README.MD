Create the radio_config file using the SiLabs WDS program (Win64).

Select the correct Si4463 chip revision then load the si4463_revXX_direct_rx.xml and apply your modifications.

Save the project for "another" IDE then, from the created project folder, copy the ..\drivers\radio\Si446x\si446x_patch.h and ..\application/radio_config.h files to your main src directory.

Edit the radio_config.h file to point the #include to the si446x_patch,h file in your src directory..
