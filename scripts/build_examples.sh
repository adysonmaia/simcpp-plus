SCRIPT_ROOT=$(dirname "${BASH_SOURCE[0]}")/..
cd $SCRIPT_ROOT

g++ -O3 -w examples/example-minimal.cpp src/simcpp.cpp src/base_resource.cpp src/resource.cpp -I./src/ -o bin/example-minimal
g++ -O3 -w examples/example-resource.cpp src/simcpp.cpp src/base_resource.cpp src/resource.cpp -I./src/ -o bin/example-resource
g++ -O3 -w examples/example-container.cpp src/simcpp.cpp src/base_resource.cpp src/resource.cpp -I./src/ -o bin/example-container
g++ -O3 -w examples/example-store.cpp src/simcpp.cpp src/base_resource.cpp -I./src/ -o bin/example-store