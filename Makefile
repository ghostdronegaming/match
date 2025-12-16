

default:
	clang++ main.cpp -o match -Llib -Iinclude -lraylib -lGL -lX11 -lpthread -lm -ldl -lrt -lXrandr -lXinerama -lXi -lXxf86vm -lXcursor -lXcomposite -lXrender -lXext -lXfixes
