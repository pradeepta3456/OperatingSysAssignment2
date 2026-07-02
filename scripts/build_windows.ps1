$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path "bin", "logs", "data" | Out-Null

$commonFlags = @("-std=c11", "-Wall", "-Wextra", "-Wpedantic", "-Iinclude")

gcc @commonFlags src/task1/process_threading.c -o bin/task1_process_threading.exe -pthread
gcc @commonFlags src/task2/memory_simulator.c -o bin/task2_memory_simulator.exe
gcc @commonFlags src/task3/secure_file_manager.c src/common/crypto_demo.c -o bin/task3_secure_file_manager.exe
gcc @commonFlags src/task4/client.c src/task4/protocol.c -o bin/task4_client.exe -lws2_32
gcc @commonFlags src/task4/server.c src/task4/protocol.c -o bin/task4_server.exe -pthread -lws2_32
gcc @commonFlags -DUNIT_TEST src/task2/memory_simulator.c tests/test_runner.c -o bin/test_runner.exe

Write-Host "Build complete. Executables are in bin/."
