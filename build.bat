@echo off
cd /d "c:\Users\samet\source\repos\SFML3"
"C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" SFML3.sln /p:Configuration=Debug /p:Platform=x64 /m
pause
