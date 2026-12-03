@echo off
rem Runs a PowerShell script for the Axmol build with a process-only execution policy (no system change).
powershell.exe -NoProfile -ExecutionPolicy Bypass -File %*
