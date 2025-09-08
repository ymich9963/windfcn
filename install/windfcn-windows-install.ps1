$WindFcn_install_path = 'C:\Program Files\windfcn'
$WindFcn_exe_link = "https://github.com/ymich9963/windfcn/releases/latest/download/windfcn.exe"

if (Test-Path -Path $WindFcn_install_path) {
    Write-Output "Removing previously installed executable."
    Remove-Item $WindFcn_install_path -r # rm command
}

New-Item -Path $WindFcn_install_path -ItemType Directory | Out-Null # make new dir and suppress output
curl -fsSLO $WindFcn_exe_link
Move-Item windfcn.exe $WindFcn_install_path # mv command
Write-Output "Downloaded executable." # echo command

$Sys_Env_Path_Value = Get-ItemProperty -Path 'HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment\' -Name Path 

# Change the backslashes to frontslashes so that -split can work
$WindFcn_install_path_frontslash = $WindFcn_install_path -replace "\\","/"
$Sys_Env_Path_Value_frontslash = $Sys_Env_Path_Value.Path -replace "\\", "/"

# Check if the install path exists by splitting the Path variable value
$WindFcn_path_check = $Sys_Env_Path_Value_frontslash -split $WindFcn_install_path_frontslash | Measure-Object 

if ($WindFcn_path_check.Count -igt 1) {
    Write-Output "Detected previous WindFcn installation."
    Write-Output "Nothing was added to the system Path variable."
} else {
    Write-Output "Detected no previous WindFcn install."
    Write-Output "Adding executable to system Path environment variable."
    $New_Path_Value = $Sys_Env_Path_Value.Path + ";" + $WindFcn_install_path + ";" 
    Set-ItemProperty -Path 'HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment\' -Name Path -Value $New_Path_Value # set the system environment variable for WindFcn 
}

Write-Output "Succesfully installed WindFcn."

Read-Host -Prompt "Press Enter to exit"

Exit
