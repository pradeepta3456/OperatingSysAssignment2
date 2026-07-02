$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path "logs" | Out-Null

.\bin\task1_process_threading.exe | Tee-Object -FilePath logs\task1_process_threading.log
.\bin\task2_memory_simulator.exe COMPARE | Tee-Object -FilePath logs\task2_memory_comparison.log
.\bin\task3_secure_file_manager.exe demo | Tee-Object -FilePath logs\task3_secure_file_manager.log
.\bin\test_runner.exe | Tee-Object -FilePath logs\test_runner.log

$server = Start-Process -FilePath .\bin\task4_server.exe -ArgumentList "5050" -WorkingDirectory (Get-Location) -RedirectStandardOutput logs\task4_server.log -RedirectStandardError logs\task4_server_error.log -WindowStyle Hidden -PassThru
try {
    Start-Sleep -Seconds 1
    .\bin\task4_client.exe 127.0.0.1 5050 demo | Tee-Object -FilePath logs\task4_network_demo.log
}
finally {
    Stop-Process -Id $server.Id -Force -ErrorAction SilentlyContinue
}

Write-Host "Demo logs written to logs/."
