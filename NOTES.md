# Motion-and-Vision Notes

## Things to know (Refreshers)
- Sine Cosine Tan
    - SOH (Sine): sin(angle) = Opposite / Hypotenuse
    - CAH (Cosine): cos(angle) = Adjacent / Hypotenuse
    - TOA (Tangent): tan(angle) = Opposite / Adjacent
    - **Hypotenuse**: The longest side of the right anfles triangle opposite of the right angle.
    - **Opposite side**: The side directly
    - **Adjacent side**: The side next to the angle which is not the hypotenuse

## Sensor storingen
Instead of trying to solve outliers in sensor readings first think of what is causing these outliers. 

Possible causes:
- Magnetic Fields in the room you are in


## Kinematics
- Iteratively move top segment then middle segment then bottom segment. Keep moving it closer until within allowed margin


### Dot product
2 ways of getting the Dot product of 2 vectors
- |V1||V2| * cos(a)
- (aV1 * aV2) + (bV1 * V2)
- cos(a) = ((aV1 * aV2) + (bV1 * V2)) / |V1||V2|

### Cross product
This product only counts in a 3D environment. Als je naar 2 vectoren kijkt zitten die in een 3d omgeving altijd in 1 vlak. Het uitwendig product berekent een nieuwe vector loodrecht op het vlak.

De Z Value die eruit komt bepaald welke kant we op draaien positief of negatief.

<!-- (WATCH OUT: Cross product can return number above 1 sometimes this needs to be handled as a cosinus of above 1 is not possible) -->

## Sensor readings
- Read from a sensor and store a value every interval in a buffer.
- When you need the sensor value in your code you can take it from the buffer by performing filtering on this buffer.
- Minimum sample frequency = * 2 the frequency of the error. For example you have a 50 hz interference you want to sample over 100 hz. 
- Laag OHM sensor hoef je meestal niet te filteren.

- Kalman Filter: Voorspelling van waarde doormiddel van voorgaande samples vergelijken met meting om fouten te verminderen.l

**FIR (Finite Impulse Response)**

![alt text](images/fir.png)

S is the sample
F is the factor (All factors added == 1)

Helpful tool with designing filters: http://t-filter.engineerjs.com/ 

Low pass filter: Filters high frequencies out