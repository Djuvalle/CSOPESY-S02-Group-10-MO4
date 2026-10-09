# CSOPESY-S02-Group-10-MO4

Run the command below to compile and run
```
g++ main.cpp imgui/imgui.cpp imgui/imgui_demo.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp imgui/backends/imgui_impl_win32.cpp imgui/backends/imgui_impl_dx11.cpp -I. -Iimgui -Iimgui/backends -ld3d11 -ld3dcompiler -ldwmapi -lole32 -lgdi32 -o main
main
```