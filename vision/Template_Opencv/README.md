## How to configure opencv in project
- First off have opencv compiled on your computer 
- Then go into the Project->Properties
- Change the following settings:
	- C/C++ -> General -> Additional Include Directories: C:\opencv\build\include
	- Linker -> General -> Additional Library Directories: C:\opencv\build\x64\vc16\lib
	- Linker -> Input -> Additional Dependencies: (Add opencv_world470d.lib;)