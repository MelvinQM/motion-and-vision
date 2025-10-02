## How to configure opencv in project
- First off have opencv compiled on your computer 
- Add 'c:\opencv\build\x64\vc16\bin' to PATH
- Then go into the Project->Properties (Make sure to check platform to Active(x64) or x64)
- Change the following settings:
	- C/C++ -> General -> Additional Include Directories: C:\opencv\build\include
	- Linker -> General -> Additional Library Directories: C:\opencv\build\x64\vc16\lib
	- Linker -> Input -> Additional Dependencies: (Add opencv_world4120d.lib;) # Depends on version of opencv