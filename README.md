Technology-and-method-of-programming
# Сборка на Linux 

g++ -std=c++17 -O2 -Wall -Wextra Lab1.cpp -o Lab1
./Lab1

cmake -S Lab2 -B Lab2/build -DCMAKE_BUILD_TYPE=Release
cmake --build Lab2/build -j

cmake -S Lab3 -B Lab3/build -DCMAKE_BUILD_TYPE=Release
cmake --build Lab3/build -j

cmake -S Lab4 -B Lab4/build -DCMAKE_BUILD_TYPE=Release
cmake --build Lab4/build -j

#Cборка на Windows

g++ -std=c++17 -O2 -Wall -Wextra Lab1.cpp -o Lab1.exe
.\Lab1.exe

cmake -S Lab2 -B Lab2/build -G "Visual Studio 17 2022" -A x64
cmake --build Lab2/build --config Release

cmake -S Lab3 -B Lab3/build -G "Visual Studio 17 2022" -A x64
cmake --build Lab3/build --config Release

cmake -S Lab4 -B Lab4/build -G "Visual Studio 17 2022" -A x64
cmake --build Lab4/build --config Release
