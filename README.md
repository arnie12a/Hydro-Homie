
# Hydro Homie 💧

## Team Members

- Arnav Karnik
- Vikki Wong
- Dawson Culberth

## Project Overview

Hydro homie is a water bottle accessory that tracks water intake throughout the day, and lets you know how close you are to getting to your goal. Drinking enough water is important for health, and we wanted to give people a fun and easy way to track their intake.

## Demo Video

[Watch our demo video on YouTube](https://youtu.be/S8MhyXGbO-g)

## How It Works

The system works by tracking the weight of the water in the bottle using a load cell mounted in a water bottle “boot” or sleeve. An accelerometer/gyroscope sensor tracks when the bottle is picked up and tilted and then set down, which changes the animation on the display screen, and registers that as a drink. After a drink, it measures the weight, calculates how much water was consumed, and then updates the display accordingly, increasing the progress bar and displaying the amount. The display also shows weekly consumption in the form of a bar graph.

Users interact with the system by picking up and drinking from the bottle, activating a weight sensor, and gyroscope and accelerometer sensor. The system provides feedback by updating the display with relevant information and animations.

## Hardware Components

- Arduino Nano ESP32
- Load Cell
- HX711 Amplifier
- GY-6500 Accelerometer and Gyroscope
- Waveshare 1.69-inch IPS LCD Display
- 1200 mAh LiPo Battery
- Water Bottle

## Software

The software for the hydration homie was developed in the Arduino IDE using C++ and ran on the Arduino Nano with ESP32 integration. The software integrates the load cell, accelerometer, gyroscope, and LCD display to track water consumption and provide interactive feedback to the user with regards to their water consumption trends.

The system uses a rule-based approach to detect whether the user is drinking water. It does this by monitoring the movement and orientation of the water bottle. Once the water bottle is placed down, the software compares the previous and current weight measurements to determine how much water was drank. An increase in weight would indicate that water was refilled into the water bottle rather it being drank by the user.

The LCD display features an animated character that changes its expression based on the user's progress towards their hydration goal which they can set for themselves. The display also includes a progress bar, total water consumption, and a weekly bar graph to visualize hydration habits. The trends visualization for weekly and daily patterns gets interchanged every five seconds.

During the development of the project, each hardware component was individually tested before integrating into a single Arduino Program. This allowed us to verify all the hardware components worked on their own making debugging a lot easier when incrementally designing the drinking detection logic.

The finished code is under the file directory 
/hydration_homie_dev/firmware/HydrationHomie

## Design and Development

### Model Design

Designing the 3D model was a challenge because it needed to fit on a real hydro flask, and the bottom could not be friction fit because the bottle needed to be able to “sink” freely into the weight sensor for accurate readings, thus it needed a “collar” of some kind to hold it to the top of the bottle. It also needed to be easily removable from the bottle, so the bottle could be cleaned. The bottom also had to hold the electronic components in place and provide adequate airflow.

Vikki’s design ultimately used “shelves” that slide into the bottom of the enclosure to hold the circuit board and the load cell mounting, and used side release buckles and straps cannibalized from thrifted fanny packs to secure the bottom of the enclosure to the top, to minimize 3d modeling complexity.

Dawson also came up with a design with a rigid side piece attaching the base to the collar, but it was not feasible to 3D print in its existing iteration, but with more iteration and testing it was also a viable design idea.

<p align="center">
  <img src="photos/design1.png" width="45%">
  <img src="photos/design2.jpg" width="45%">
</p>

### Circuit Build

Designing the circuit was just a matter of fitting everyone on a proto board small enough to fit under a real hydro flask without frying any of the components. For future projects, building a PCB is likely a better idea.

<p align="center">
  <img src="photos/circuit1.jpg" width="30%">
  <img src="photos/circuit2.jpg" width="30%">
  <img src="photos/circuit3.jpg" width="30%">
</p>

### Product Development

<p align="center">
  <img src="photos/development1.jpg" width="30%">
  <img src="photos/development2.jpg" width="30%">
  <img src="photos/development3.jpg" width="30%">
</p>

## Final Result

We got exactly one take of the project actually working as intended. In theory, it should run off of battery power, autonomously, without needing to be controlled through USBC, but we weren’t quiiiiite able to make it work. The enclosure did come together and was fully functional, which was good.

<p align="center">
  <img src="photos/result.jpg" width="45%">
</p>

## How to Run

In theory, make sure the battery is charged, put your 32oz Hydro Flask inside the enclosure, buckle it in, and drink away.

## Challenges and Limitations

We could have probably miniaturized the electronics a lot more to make the whole thing a lot smaller. Also, getting the load cell properly calibrated was a big challenge, and we weren’t quite successful. The straps interfered with the readings, so you have to be kind of finicky about the strap tightness with the current setup. The code didn’t work consistently when the Arduino was running off of battery power, which we didn’t have time to debug in the end.

## Future Improvements

For future iterations, we would make a PCB to make the circuit a lot smaller, add a way to recharge the battery without dismantling the entire assembly, and make the enclosure more elegant than using giant buckles.

## Acknowledgments

Developed as part of Inventing Interactive Systems at the University of Colorado Boulder.
