; FL Studio 2026 on FruityStation
[application]
id = fl-studio
name = FL Studio
executable = C:\Program Files\Image-Line\FL Studio 2026\FL64.exe
working_directory = C:\Program Files\Image-Line\FL Studio 2026
prefix = fl-studio
runtime = wine-wow64
architecture = pe64
graphics = gdi

[display]
desktop = 1920x1080
scaling = fit
view = desktop
show_fps = false

[input]
mode = keyboard
map = 1
cross = mouse:left
circle = mouse:right
square = key:space
triangle = key:escape
l1 = none
r1 = none
l2 = key:ctrl
r2 = none
l3 = key:shift
r3 = key:alt
up = key:up
down = key:down
left = key:left
right = key:right
options = key:ctrl+s
create = none
touchpad_left = none
touchpad_right = none
left_stick = mouse
left_stick_speed = 1100
right_stick = wheel

[runtime]
; Windows' thread priorities count: FL Studio's sound goes before its pictures.
thread_scheduling = true
