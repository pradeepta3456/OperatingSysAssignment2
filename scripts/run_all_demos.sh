#!/usr/bin/env sh
set -eu

mkdir -p logs
make all
./bin/task1_process_threading > logs/task1_process_threading.log
./bin/task2_memory_simulator COMPARE > logs/task2_memory_comparison.log
./bin/task3_secure_file_manager demo > logs/task3_secure_file_manager.log

echo "Core demos written to logs/"
echo "For Task 4, start ./bin/task4_server 5050 in one terminal."
echo "Then run ./bin/task4_client 127.0.0.1 5050 demo > logs/task4_network_demo.log"
